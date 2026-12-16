# Hello World Example using ArmoniK's C++ SDK

This project demonstrates a "Hello World" example using the ArmoniK C++ SDK. The client sends a task with the payload "Hello," and the worker takes this task, appending " World!" to the input.

## Prerequisites

To run this example, you need an ArmoniK cluster deployed with the Helm charts of [ArmoniK.Infra](https://github.com/aneoconsulting/ArmoniK.Infra/tree/main/charts), and a partition that runs the dynamic C++ worker provided by the SDK. The worker loads the library from `/data`, which the Helm charts do not mount: the partition mounts a directory of the node there. To add the partition to an existing deployment:

1. Write the partition in a values file, `cppdynamic.yaml`. Set `path` to the directory of the node that will hold the worker library:

    ```yaml
    partitions:
      cppdynamic:
        worker:
          image:
            repository: dockerhubaneo/armonik-sdk-cpp-dynamicworker
            tag: "0.5.11-ubuntu"
          extraVolumeMounts:
            - name: libraries
              mountPath: /data
              readOnly: true
        extraVolumes:
          - name: libraries
            hostPath:
              path: /path/to/armonik/data
              type: Directory
    ```

    A `hostPath` volume suits a single-node cluster. See [Giving the worker files from the node](../../helm-partitions.md#giving-the-worker-files-from-the-node) for other clusters.

2. Install the partition as its own release of the `armonik-compute-plane` chart, in the namespace of your ArmoniK release:

    ```bash
    REPO=oci://registry-1.docker.io/dockerhubaneo
    VERSION=X.Y.Z   # the chart version of your ArmoniK release
    helm install cppdynamic $REPO/armonik-compute-plane --version $VERSION -n armonik \
      --set conf.source=armonik \
      -f cppdynamic.yaml
    ```

    See [Adding a partition for a sample with Helm](../../helm-partitions.md) for the options of this command.

## Building and runnig the example

You have two options to build the example, either you install the ArmoniK API and SDK packages for your distribution and then compile
the client executable and the worker shared library directly in your system. Or, you might use docker containers. 

### Building in your system

1. Look and install for the right package for your distribution for:

    - [ArmoniK.Api](https://github.com/aneoconsulting/ArmoniK.Api/releases/tag/3.28.3)
    - [ArmoniK.Extensions.Cpp](https://github.com/aneoconsulting/ArmoniK.Extensions.Cpp/releases)

2. Compile the worker shared library and copy it to the directory mounted at `/data` in the workers

```bash
    cd worker && mkdir build
    cmake -B build -S .
    cmake --build ./build
```

This should produce shared object `libArmoniK.Samples.Cpp.Hello.SDK.Worker.so` that should be copied
to the node directory mounted at `/data` in the partition (`/path/to/armonik/data` above). The file must be readable by all users.

3. Compile the client

```bash
    cd client && mkdir build
    cmake -B build -S .
    cmake --build ./build
```

This should produce an executable `ArmoniK.Samples.Cpp.Hello.SDK.Client`, that requires the following
configuration variables to be set: 

- `GrpcClient__Endpoint`: Your cluster entry point
- `PartitionId`: The partition name for the dynamic Cpp worker

You can either define them as environment variables before running the client executable or you can create
a `appsettings.json` file in the same directory where the executable is located with the following information


```json

{
"GrpcClient":{
    "Endpoint": "http://xxx.xxx.xxx:5001 " 
    },
    "PartitionId": "cppdynamic"
}

```

### Using a Docker Container

The provided `Makefile` includes two recipes:
- **build_client**: This recipe compiles the client executable.
- **build_worker**: This recipe compiles the worker library, which depends on the dynamic worker provided by the SDK.

To run the client in a Docker container, use the following command:
```bash
docker run --rm -e GrpcClient__Endpoint=http://xxx.xxx.xxx:5001 -e PartitionId=cppdynamic armonik-samples-cpp-hello-client:0.0.0-sdk
```

You should see output similar to this:
```bash
2026-02-12T14:35:41.603825170z	[Info]	Starting Hello World ArmoniK Client...
2026-02-12T14:35:41.645418366z	[Info]	Session ID: 3fbeebca-083d-416a-b0db-f866d92d13f5
2026-02-12T14:35:41.707404226z	[Info]	Task Submitted: e4cdeead-5fb2-4892-a643-82cd17393e90
2026-02-12T14:35:42.224763338z	[Info]	HANDLE RESPONSE : Received result of size 13 for taskId e4cdeead-5fb2-4892-a643-82cd17393e90
Content : Hello, World!
Raw : 72 101 108 108 111 44 32 87 111 114 108 100 33 

2026-02-12T14:35:42.725067083z	[Info]	Task Processing Complete.

```

## Notes:
- Ensure that you replace http://xxx.xxx.xxx:5001 with the correct endpoint for your control plane.
- The tags used for all the containers are defined in the Makefile, you can modify them by defining suitable environment variables