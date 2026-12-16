# Hello World Worker - Java SDK Sample

This sample demonstrates how to create a simple ArmoniK worker using the Java SDK. The worker receives a name as input and returns a greeting message.

## Prerequisites

- Java 17 or higher
- Maven 3.9+
- Docker
- A running ArmoniK cluster (see [Local Deployment](https://armonik.readthedocs.io/en/latest/content/getting-started/installation/local.html))

## Project Structure

```
hello-world-worker/
├── pom.xml
└── src/main/java/fr/aneo/armonik/worker/samples/
    ├── HelloWorldProcessor.java
    └── Main.java
```

## How It Works

The `HelloWorldProcessor` implements the `TaskProcessor` interface from the ArmoniK Java Worker SDK:

```java
public class HelloWorldProcessor implements TaskProcessor {
  @Override
  public TaskOutcome processTask(TaskContext taskContext) {
    // Read input named "name"
    var name = taskContext.getInput("name").asString(UTF_8);

    // Compute result
    var result = "Hello " + name + ". Welcome to Armonik Java Worker !!";

    // Write output named "greeting"
    taskContext.getOutput("greeting").write(result.getBytes(UTF_8));

    return TaskOutcome.SUCCESS;
  }
}
```

The `Main` class bootstraps the worker server:

```java
public static void main(String[] args) throws IOException, InterruptedException {
    var armoniKWorker = ArmoniKWorker.withTaskProcessor(new HelloWorldProcessor());
    armoniKWorker.start();
    armoniKWorker.blockUntilShutdown();
}
```

## Building the Worker

### Build the JAR and Docker Image

```bash
./mvnw clean package
```

This command:
1. Compiles the Java code
2. Creates a shaded JAR with all dependencies
3. Builds a Docker image named `hello-world-worker:latest` using Jib

### Verify the Docker Image

```bash
docker images | grep hello-world-worker
```

Expected output:
```
hello-world-worker   1.0.0-SNAPSHOT   <image-id>   <date>   <size>
hello-world-worker   latest           <image-id>   <date>   <size>
```

## Deploying to ArmoniK

### Step 1: Deploy ArmoniK

Deploy ArmoniK with the Helm charts of ArmoniK.Infra, as described in the [ArmoniK Helm charts user guide](https://github.com/aneoconsulting/ArmoniK.Infra/blob/main/charts/user-guide.md).

### Step 2: Write the Partition

ArmoniK uses partitions to group workers with specific configurations. You need to create a partition that references your `hello-world-worker` Docker image.

Write the partition in a values file, `helloworld.yaml`:

```yaml
partitions:
  helloworld:
    socketType: tcp
    worker:
      image:
        repository: hello-world-worker
        tag: "latest"
```

The partition inherits the chart's defaults for the polling agent, resources and autoscaling. With these defaults it has no pod while it has no tasks. Override them under the same key if needed.

### Step 3: Install the Partition

Install the partition as its own release of the `armonik-compute-plane` chart, in the namespace of your ArmoniK release:

```bash
REPO=oci://registry-1.docker.io/dockerhubaneo
VERSION=X.Y.Z   # the chart version of your ArmoniK release
helm install helloworld $REPO/armonik-compute-plane --version $VERSION -n armonik \
  --set conf.source=armonik \
  -f helloworld.yaml
```

See [Adding a partition for a sample with Helm](../../../helm-partitions.md) for the options of this command, and how to make a locally built image available to the cluster.

### Step 4: Verify the Partition

Open the ArmoniK Admin GUI in your browser and navigate to the **Partitions** section. You should see your `helloworld` partition listed with its configuration.

## Running a Client

To test the worker, use the Java Client sample that submits tasks to the `java-hello-world` partition.

See the [Java Client Sample](../../client/README.md) for detailed instructions on how to run a client that interacts with this worker.

## Learn More

- [ArmoniK Documentation](https://armonik.readthedocs.io/)
- [ArmoniK Java SDK](https://github.com/aneoconsulting/ArmoniK.Extensions.Java)
- [Adding a partition for a sample with Helm](../../../helm-partitions.md)
- [ArmoniK Helm charts user guide](https://github.com/aneoconsulting/ArmoniK.Infra/blob/main/charts/user-guide.md)
- [ArmoniK Samples Repository](https://github.com/aneoconsulting/ArmoniK.Samples)
