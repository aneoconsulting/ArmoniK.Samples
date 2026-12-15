# Chained Arithmetic Example using ArmoniK's C++ SDK

This project demonstrates task chaining using the ArmoniK C++ SDK. The client submits two independent `multiply` tasks (3×3 and 4×4), waits for their results, then submits an `add` task whose inputs are the blob outputs of the multiply tasks. The expected final result is 3×3 + 4×4 = 25.

The worker is compiled as a shared library loaded dynamically by the ArmoniK DynamicWorker. It exposes two methods: `multiply` and `add`.

## Prerequisites

An ArmoniK cluster deployed with the Helm charts of [ArmoniK.Infra](https://github.com/aneoconsulting/ArmoniK.Infra/tree/main/charts), and a partition that runs the dynamic C++ worker provided by the SDK. The client uploads the worker library as a blob, so the worker needs no file of its own. To add the partition to an existing deployment:

1. Write the partition in a values file, `cppdynamic.yaml`:

    ```yaml
    partitions:
      cppdynamic:
        worker:
          image:
            repository: dockerhubaneo/armonik-sdk-cpp-dynamicworker
            tag: "0.5.11-ubuntu"
    ```

2. Install the partition as its own release of the `armonik-compute-plane` chart, in the namespace of your ArmoniK release:

    ```bash
    REPO=oci://registry-1.docker.io/dockerhubaneo
    VERSION=X.Y.Z   # the chart version of your ArmoniK release
    helm install cppdynamic $REPO/armonik-compute-plane --version $VERSION -n armonik \
      --set conf.source=armonik \
      -f cppdynamic.yaml
    ```

    See [Adding a partition for a sample with Helm](../../helm-partitions.md) for the options of this command.

## Building and running the example

You can build either directly on your system or using Docker containers.

### Building in your system

1. Install the right packages for your distribution:

   - [ArmoniK.Api](https://github.com/aneoconsulting/ArmoniK.Api/releases/latest)
   - [ArmoniK.Extensions.Cpp](https://github.com/aneoconsulting/ArmoniK.Extensions.Cpp/releases)

2. Compile the worker shared library:

   ```bash
   cd worker && mkdir build
   cmake -B build -S .
   cmake --build ./build
   ```

   This produces `libArmoniK.Samples.Cpp.ChainedArithmetic.Worker.so`. The client uploads it, so set `Worker__LibraryPath` to its path on the client machine.

3. Compile the client:

   ```bash
   cd client && mkdir build
   cmake -B build -S .
   cmake --build ./build
   ```

   This produces `ArmoniK.Samples.Cpp.ChainedArithmetic.Client`. It reads the following configuration from environment variables or from an `appsettings.json` file placed next to the executable:

   ```json
   {
     "GrpcClient__Endpoint": "http://xxx.xxx.xxx:5001",
     "PartitionId": "cppdynamic",
     "Worker__LibraryPath": "/absolute/path/to/libArmoniK.Samples.Cpp.ChainedArithmetic.Worker.so"
   }
   ```

4. Run the client:

   ```bash
   ./ArmoniK.Samples.Cpp.ChainedArithmetic.Client
   ```

### Using Docker containers

The provided `Makefile` builds both images:

```bash
make build_worker
make build_client
# or both at once
make all
```

The client uploads the worker library, so it needs the library file. Copy it out of the worker image into a local `libs` directory:

```bash
mkdir -p libs
docker run --rm \
  -v "$PWD/libs:/host" \
  --entrypoint sh armonik-samples-cpp-chained-arithmetic-worker:0.0.0-sdk \
  -c "cp /app/libArmoniK.Samples.Cpp.ChainedArithmetic.Worker.so /host/"
```

Run the client with that directory mounted:

```bash
docker run --rm \
  -v "$PWD/libs:/libs:ro" \
  -e GrpcClient__Endpoint=http://xxx.xxx.xxx:5001 \
  -e PartitionId=cppdynamic \
  -e Worker__LibraryPath=/libs/libArmoniK.Samples.Cpp.ChainedArithmetic.Worker.so \
  armonik-samples-cpp-chained-arithmetic-client:0.0.0-sdk
```

Expected output:

```
[Info]  Starting DynamicLibrary ArmoniK Client...
[Info]  Library uploaded, blob ID: <blob-id>
[Info]  Session ID: <session-id>
[Info]  Multiply tasks submitted: <task-id-1>, <task-id-2>
[Info]  Result for task <task-id-1>: 9.000000
[Info]  Result for task <task-id-2>: 16.000000
[Info]  Add task submitted: <task-id-3>
[Info]  Result for task <task-id-3>: 25.000000
[Info]  Task processing complete.
```

## Notes

- Replace `http://xxx.xxx.xxx:5001` with the correct endpoint for your control plane.
- The package versions and their SHA-256 checksums are defined in [`cpp/versions.env`](../versions.env), and the image tags in the `Makefile`. The image tags can be overridden with environment variables (`CLIENT_IMAGE_TAG`, `WORKER_IMAGE_TAG`). To use other package versions, edit `cpp/versions.env` and run [`cpp/update-checksums.sh`](../update-checksums.sh): the image builds check every downloaded package against these checksums.
