# Hello World Example using ArmoniK's C++ API

## Getting started

### Prerequisites

- Familiarity with Helm, Kubernetes, and Docker.
- CMake installed on WSL2.
- ArmoniK prerequisites, including Docker.

### Starting up ArmoniK

Deploy ArmoniK on your Kubernetes cluster with the Helm charts of ArmoniK.Infra, as described in the [ArmoniK Helm charts user guide](https://github.com/aneoconsulting/ArmoniK.Infra/blob/main/charts/user-guide.md).

### Building your application

To develop a C++ application for ArmoniK:

1. Clone the required repository and copy the `cpp` folder.
2. Use the provided `Makefile` for all necessary commands to build your app.
3. For autocomplete support, especially on WSL or Linux, run:

   ```bash
   make setup_dev_env
   ```

   This command builds the ArmoniK.Api shared libraries, copies generated protobuf files, and downloads additional dependencies into the `vendor` folder. Add these paths to your editor's include paths to enable autocomplete/intellisense. The command will take some time to download everything but you only need to run it once.

For Visual Studio Code, add or create a `c_cpp_properties.json` file in your `.vscode` folder with the following content:

```json
{
    "configurations": [
        {
            "name": "ArmoniK-cpp",
            "includePath": [
                "${workspaceFolder}/**",
                "${workspaceFolder}/armonik_api/include/armonik/worker/",
                "${workspaceFolder}/armonik_api/include/armonik/common/",
                "${workspaceFolder}/armonik_api/include/armonik/client/",
                "${workspaceFolder}/armonik_api/vendor/"
            ],
            "defines": [],
            "compilerPath": "/usr/bin/gcc",
            "cStandard": "c17",
            "cppStandard": "gnu++14",

        }
    ],
    "version": 4
}
```
Use the following commands to build your worker and client containers:

```bash
make build_worker
make build_client
```

You can modify the image names in the `Makefile` or pass them as parameters. By default this will build the images
`armonik-cpp-hello-worker:0.1.0-api` and `armonik-cpp-hello-client:0.1.0-api`


### Running your application on ArmoniK

Now add a partition that runs the C++ worker image to your ArmoniK deployment. These steps assume ArmoniK is deployed with the Helm charts of [ArmoniK.Infra](https://github.com/aneoconsulting/ArmoniK.Infra/tree/main/charts):

1. Make the worker image available to your cluster.

2. Write the partition in a values file, `hellocpp.yaml`:

    ```yaml
    partitions:
      hellocpp:
        worker:
          image:
            repository: armonik-cpp-hello-worker
            tag: "0.1.0-api"
    ```

3. Install the partition as its own release of the `armonik-compute-plane` chart, in the namespace of your ArmoniK release:

    ```bash
    REPO=oci://registry-1.docker.io/dockerhubaneo
    VERSION=X.Y.Z   # the chart version of your ArmoniK release
    helm install hellocpp $REPO/armonik-compute-plane --version $VERSION -n armonik \
      --set conf.source=armonik \
      -f hellocpp.yaml
    ```

    See [Adding a partition for a sample with Helm](../../helm-partitions.md) for the options of this command.

You can now run your client application to send tasks over to ArmoniK:

```
docker run --rm -e GrpcClient__Endpoint="http://{control-plane-ip}:5001" -e PartitionId=hellocpp armonik-cpp-hello-client:0.1.0-api
```

Replace ```{control-plane-ip}``` with the address of your ArmoniK control plane.

To use the `default` partition instead, which the client targets when `PartitionId` is not set, replace its worker image in the umbrella release:

```bash
helm upgrade armonik $REPO/armonik --version $VERSION -n armonik --reuse-values \
  --set compute-plane.partitions.default.worker.image.repository=armonik-cpp-hello-worker \
  --set compute-plane.partitions.default.worker.image.tag=0.1.0-api
```

That's it! You can now develop and run C++ applications on ArmoniK.

## Troubleshooting

### My worker hasn't updated after I redeployed it with the same tag

The partition's pods keep the image they started with, and Kubernetes does not pull an image again for a tag it already has. Give each build a new tag and upgrade the partition to it:

```
helm upgrade hellocpp $REPO/armonik-compute-plane --version $VERSION -n armonik \
  --reuse-values --set partitions.hellocpp.worker.image.tag=<new-tag>
```
