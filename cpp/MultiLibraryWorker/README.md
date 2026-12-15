# Multi-Library Worker Example using ArmoniK's C++ SDK

This project shows one worker image that serves several user libraries. The image is the SDK's DynamicWorker with two shared libraries added at build time. Each task names the library to load in its task options, and the worker loads it when the task runs. Nothing is uploaded and nothing is copied to a shared folder.

The two libraries are:

| Library | Symbols | Inputs |
|---|---|---|
| `libArmoniK.Samples.Cpp.MultiLibraryWorker.Arithmetic.so` | `add`, `multiply` | `num1`, `num2` |
| `libArmoniK.Samples.Cpp.MultiLibraryWorker.Powers.so` | `square`, `sqrt` | `x` |

The client computes $\sqrt{3^2 + 4^2} = 5$ in one session, alternating between the libraries:

1. `square(3)` and `square(4)` in the powers library.
2. `add` of the two squares in the arithmetic library. Its inputs are the result blobs of step 1.
3. `sqrt` of the sum in the powers library.

## How a task selects its library

The DynamicWorker reads three task options:

| Option | Value in this sample |
|---|---|
| `LibraryPath` | Path of the `.so` inside the worker image, for example `/app/libs/libArmoniK.Samples.Cpp.MultiLibraryWorker.Powers.so` |
| `Symbol` | Method to call in that library, for example `sqrt` |
| `ConventionVersion` | `v1` |

The client sets them with `TaskOptions::SetDynamicLibrary`, leaving `library_blob_id` empty:

```cpp
ArmoniK::Sdk::Common::DynamicLibrary lib;
lib.library_path = "/app/libs/libArmoniK.Samples.Cpp.MultiLibraryWorker.Powers.so";
lib.symbol = "sqrt";
options.SetDynamicLibrary(lib);
```

Without `LibraryBlobId`, the worker `dlopen`s `LibraryPath` as given. The other C++ dynamic samples set `LibraryBlobId` instead, and the worker writes the uploaded blob to a file before loading it.

The worker keeps one library loaded at a time. A task that names the loaded library reuses it. A task that names another one unloads the current library and loads the new one, which runs its service and session setup again. Group tasks by library when the switch cost matters. Libraries are opened with `RTLD_LOCAL`, so two libraries can define the same symbols, as these two do with the `armonik_*` entry points.

## Comparison with the other C++ samples

| | ChainedArithmetic | StaticWorker | MultiLibraryWorker |
|---|---|---|---|
| Worker image | SDK's DynamicWorker | this sample's image | SDK's DynamicWorker plus two libraries |
| Service code | `.so` uploaded by the client as a blob | compiled into the worker executable | `.so` files in the image, selected per task |
| Client task options | `SetDynamicLibrary(lib)` with a blob ID | `SetConvention("multiply")` | `SetDynamicLibrary(lib)` with an in-image path |

## Prerequisites

- ArmoniK.Extensions.Cpp 0.5.11 or later. The version in [`../versions.env`](../versions.env) selects both the SDK packages used to build the libraries and the DynamicWorker base image.
- An ArmoniK cluster deployed with the Helm charts of [ArmoniK.Infra](https://github.com/aneoconsulting/ArmoniK.Infra/tree/main/charts), and a partition that runs this sample's worker image. To add one to an existing deployment:

1. Build the worker image (see below) and make it available to your cluster.

2. Write the partition in a values file, `cppmultilib.yaml`:

    ```yaml
    partitions:
      cppmultilib:
        worker:
          image:
            repository: armonik-samples-cpp-multi-library-worker-worker
            tag: "0.0.0-sdk"
    ```

    The partition inherits the chart's defaults for the polling agent, resources and autoscaling. With these defaults it has no pod while it has no tasks. Override them under the same key if needed.

3. Install the partition as its own release of the `armonik-compute-plane` chart, in the namespace of your ArmoniK release:

    ```bash
    REPO=oci://registry-1.docker.io/dockerhubaneo
    VERSION=X.Y.Z   # the chart version of your ArmoniK release
    helm install cppmultilib $REPO/armonik-compute-plane --version $VERSION -n armonik \
      --set conf.source=armonik \
      -f cppmultilib.yaml
    ```

    `conf.source` names the umbrella release whose configuration the partition uses, `armonik` here. The release reuses that release's compute-plane ServiceAccount. If the umbrella release was installed with `compute-plane.enabled=false`, that account does not exist: add `serviceAccount.create: true` to the values file.

    Remove the partition with `helm uninstall cppmultilib -n armonik`.

    To add the partition to the umbrella release instead, put the same `partitions` block under `compute-plane:` and run `helm upgrade armonik $REPO/armonik --version $VERSION -n armonik --reuse-values -f cppmultilib.yaml`.

## Building and running the example

### Building the images

From this directory:

```bash
make build_worker   # worker image: armonik-samples-cpp-multi-library-worker-worker:0.0.0-sdk
make build_client   # client image: armonik-samples-cpp-multi-library-worker-client:0.0.0-sdk
```

The worker [Dockerfile](worker/Dockerfile) has two stages:

1. `builder` compiles the two libraries on UBI 8 against the gRPC, ArmoniK.Api and SDK RPM packages. Each library links the SDK worker part statically, so at runtime it needs only libc, libstdc++ and libgcc_s. The DynamicWorker image runs RHEL 8, so the libraries must be built with its toolchain: a library built on a newer distribution needs libstdc++ symbol versions that RHEL 8 lacks.
2. `runner` starts from `dockerhubaneo/armonik-sdk-cpp-dynamicworker:<SDK_VERSION>-redhat`, applies the pending security updates, and copies the libraries to `/app/libs`. The entrypoint and the non-root user come from the base image.

To add a library, put its sources in a new folder under `worker/`, add an `add_worker_library` line to [worker/CMakeLists.txt](worker/CMakeLists.txt), and copy the `.so` to `/app/libs` in the Dockerfile.

### Building in your system

1. Install the [ArmoniK.Api](https://github.com/aneoconsulting/ArmoniK.Api/releases) and [ArmoniK.Extensions.Cpp](https://github.com/aneoconsulting/ArmoniK.Extensions.Cpp/releases) packages for your distribution.

2. Compile the libraries and the client:

   ```bash
   cmake -B worker/build -S worker && cmake --build worker/build
   cmake -B client/build -S client && cmake --build client/build
   ```

   The libraries must still end up in the worker image, at the paths the client sends.

### Running the client

The client reads `client/appsettings.json`, then the environment:

| Key | Description | Default |
|---|---|---|
| `GrpcClient__Endpoint` | ArmoniK control plane endpoint | `http://localhost:5001` |
| `PartitionId` | Partition running the worker image | `cppmultilib` |
| `ArithmeticLibraryPath` | Path of the arithmetic library in the worker image | `/app/libs/libArmoniK.Samples.Cpp.MultiLibraryWorker.Arithmetic.so` |
| `PowersLibraryPath` | Path of the powers library in the worker image | `/app/libs/libArmoniK.Samples.Cpp.MultiLibraryWorker.Powers.so` |

The library paths are paths on the worker, not on the client machine.

```bash
docker run --rm \
  -e GrpcClient__Endpoint=http://<control-plane-ip>:5001 \
  armonik-samples-cpp-multi-library-worker-client:0.0.0-sdk
```

Expected output, with the relevant lines:

```
Square tasks submitted: <task-1>, <task-2>
Result for task <task-1>: 9.000000
Result for task <task-2>: 16.000000
Add task submitted: <task-3>
Result for task <task-3>: 25.000000
Sqrt task submitted: <task-4>
Result for task <task-4>: 5.000000
Task processing complete.
```

The worker log shows a `Successfully loaded library` line at each switch between the two libraries.
