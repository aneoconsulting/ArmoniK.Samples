# Java Client Samples

This project demonstrates how to use the ArmoniK Java Client SDK to submit tasks and retrieve results.

## Prerequisites

- Java 17 or higher
- Maven 3.9+
- A running ArmoniK cluster (see [Local Deployment](https://armonik.readthedocs.io/en/latest/content/getting-started/installation/local.html))
- Deployed worker partitions (see [Partition Setup](#partition-setup))

## Project Structure

```
client/
├── pom.xml
└── src/main/java/fr/aneo/armonik/client/samples/
    ├── listener/
    │   └── SimpleBlobListener.java
    ├── HelloWorld.java
    ├── SharedBlob.java
    ├── TaskDependencies.java
    ├── DynamicLibrary.java
    └── CppDynamicLibrary.java
```

## Samples Overview

| Sample | Description | Required Partition |
|--------|-------------|-------------------|
| `HelloWorld` | Basic task submission with inline input | `helloworld` |
| `SharedBlob` | Reuse a blob across multiple tasks | `sum` |
| `TaskDependencies` | Chain tasks using outputs as inputs | `sum` |
| `DynamicLibrary` | Load a library JAR at runtime | `javadynamic` |
| `CppDynamicLibrary` | Java client calling a C++ dynamic worker (interoperability) | `cppdynamic` |
| `RangeSum` | Library that submits its own subtasks (recursive range sum) | `javadynamic` |

## Partition Setup

Before running the samples, you need to configure the required partitions in your ArmoniK deployment.

Write the partitions in a values file, `java-samples.yaml`:

```yaml
partitions:
  # partition for HelloWorld sample
  helloworld:
    socketType: tcp
    worker:
      image:
        repository: hello-world-worker
        tag: "latest"
  # partition for sum worker
  sum:
    socketType: tcp
    worker:
      image:
        repository: sum-worker
        tag: "latest"
  # partition for Worker Library sample (uses pre-built image from Docker Hub)
  javadynamic:
    socketType: tcp
    worker:
      image:
        repository: dockerhubaneo/armonik-dynamic-java-worker
        tag: "latest"
  # partition for CppDynamicLibrary sample (C++ DynamicWorker from the ArmoniK C++ SDK)
  cppdynamic:
    socketType: tcp
    worker:
      image:
        repository: dockerhubaneo/armonik-sdk-cpp-dynamicworker
        tag: "0.5.11-ubuntu"
```

The partitions inherit the chart's defaults for the polling agent, resources and autoscaling. With these defaults a partition has no pod while it has no tasks.

Install them as one release of the `armonik-compute-plane` chart, in the namespace of your ArmoniK release:

```bash
REPO=oci://registry-1.docker.io/dockerhubaneo
VERSION=X.Y.Z   # the chart version of your ArmoniK release
helm install java-samples $REPO/armonik-compute-plane --version $VERSION -n armonik \
  --set conf.source=armonik \
  -f java-samples.yaml
```

See [Adding a partition for a sample with Helm](../../helm-partitions.md) for the options of this command.

Verify partitions are created in the **Partitions** section of the ArmoniK Admin GUI.

## Building the Client

```bash
./mvnw clean package
```

## Running the Samples

### HelloWorld

Submits a single task with an inline input and waits for the greeting output.

```bash
./mvnw compile exec:java -Dexec.mainClass="fr.aneo.armonik.client.samples.HelloWorld"
```

Expected output:
```
Blob completed - id: <blob-id>, data: Hello John. Welcome to Armonik Java Worker !!
```

### SharedBlob

Demonstrates creating a blob once and reusing it across multiple task inputs.

```bash
./mvnw compile exec:java -Dexec.mainClass="fr.aneo.armonik.client.samples.SharedBlob"
```

Expected output:
```
Blob completed - id: <blob-id>, data: 4
Blob completed - id: <blob-id>, data: 5
```

### TaskDependencies

Creates a task graph where a third task depends on the outputs of two previous tasks:

```
task1 (1+2=3) ──┐
                ├──► task3 (3+7=10)
task2 (3+4=7) ──┘
```

```bash
./mvnw compile exec:java -Dexec.mainClass="fr.aneo.armonik.client.samples.TaskDependencies"
```

Expected output:
```
Blob completed - id: <blob-id>, data: 3
Blob completed - id: <blob-id>, data: 7
Blob completed - id: <blob-id>, data: 10
```

### DynamicLibrary

Uploads a library ZIP at runtime and executes tasks using it.

**Setup:** Copy the multiply library ZIP to the resources folder:

```bash
cp ../worker-libraries/multiply-library/target/multiply-library.zip src/main/resources/
```

**Run:**

```bash
./mvnw compile exec:java -Dexec.mainClass="fr.aneo.armonik.client.samples.DynamicLibrary"
```

Expected output:
```
Blob completed - id: <blob-id>, data: 6
```

### CppDynamicLibrary

Demonstrates Java-to-C++ interoperability: the Java client uploads a C++ shared library (`.so`) as a blob, then submits a task to the C++ DynamicWorker which loads the library at runtime and calls the specified function.

**Setup:** Build the C++ worker shared library from the `cpp/ChainedArithmetic` sample. Then provide its path via the `fr.aneo.armonik.client.samples.dynlib.path` system property.

**Run:**

```bash
./mvnw compile exec:java \
  -Dexec.mainClass="fr.aneo.armonik.client.samples.CppDynamicLibrary" \
  -Dfr.aneo.armonik.client.samples.dynlib.path=/path/to/libArmoniK.Samples.Cpp.ChainedArithmetic.Worker.so
```

Expected output:
```
Blob completed - id: <blob-id>, data: 6
```

### RangeSum

Submits one task computing $\sum_{i=1}^{N} i^2$ to the Java dynamic worker. The
[range sum library](../worker-libraries/range-sum-library/README.md) splits the range recursively by submitting
subtasks; the client only waits for the root result.

**Setup:** The `javadynamic` partition must run `dockerhubaneo/armonik-dynamic-java-worker:0.2.0` or later (see the
[library requirements](../worker-libraries/range-sum-library/README.md#requirements)). Build the library:

```bash
cd ../worker-libraries/range-sum-library && mvn package
```

**Run:**

```bash
./mvnw compile exec:java -Dexec.mainClass="fr.aneo.armonik.client.samples.RangeSum" \
  -Dfr.aneo.armonik.client.samples.endpoint=http://<ingress-ip>:5001
```

Optional system properties, prefixed with `fr.aneo.armonik.client.samples.`: `partition` (default `javadynamic`),
`library.path` (default `../worker-libraries/range-sum-library/target/range-sum-library.zip`), `n` (default `1000`),
`grain` (default `100`).

Expected output:
```
Result: 333833500, expected: 333833500
```

## Key Concepts

### ArmoniKClient

The entry point for interacting with the ArmoniK cluster:

```java
var config = ArmoniKConfig.builder()
                          .endpoint("http://localhost:5001")
                          .build();

try (var client = new ArmoniKClient(config)) {
    // Use client...
}
```

### SessionDefinition

Defines a session with target partitions, default task configuration, and a completion listener:

```java
var sessionDefinition = new SessionDefinition(
    Set.of("partition-name"),
    TaskConfiguration.defaultConfigurationWithPartition("partition-name"),
    new SimpleBlobListener()
);
var session = client.openSession(sessionDefinition);
```

### TaskDefinition

Defines a task with inputs and outputs:

```java
var taskDefinition = new TaskDefinition()
    .withInput("inputName", InputBlobDefinition.from("data".getBytes(UTF_8)))
    .withOutput("outputName");

session.submitTask(taskDefinition);
```

### WorkerLibrary (Dynamic Loading)

Specifies a library to load at runtime:

```java
var libraryBlob = session.createBlob(InputBlobDefinition.from(zipFile));

var library = new WorkerLibrary(
    "library.jar",                    // JAR filename inside ZIP
    "com.example.MyProcessor",        // Fully qualified class name
    libraryBlob                       // Blob containing the ZIP
);

var taskDefinition = new TaskDefinition()
    .withWorkerLibrary(library)
    .withInput("num1", InputBlobDefinition.from("2".getBytes(UTF_8)))
    .withOutput("result");
```

### BlobCompletionListener

Receives notifications when output blobs are completed:

```java
public class SimpleBlobListener implements BlobCompletionListener {
    @Override
    public void onSuccess(Blob blob) {
        System.out.println("Data: " + new String(blob.data(), UTF_8));
    }

    @Override
    public void onError(BlobError blobError) {
        System.out.println("Error: " + blobError.cause().getMessage());
    }
}
```

## Learn More

- [ArmoniK Documentation](https://armonik.readthedocs.io/)
- [ArmoniK Java SDK](https://github.com/aneoconsulting/ArmoniK.Extensions.Java)
- [Adding a partition for a sample with Helm](../../helm-partitions.md)
- [ArmoniK Helm charts user guide](https://github.com/aneoconsulting/ArmoniK.Infra/blob/main/charts/user-guide.md)
- [Hello World Worker Sample](../workers/hello-world-worker/README.md)
- [Sum Worker Sample](../workers/sum-worker/README.md)
- [Multiply Library Sample](../worker-libraries/multiply-library/README.md)
- [Range Sum Library Sample](../worker-libraries/range-sum-library/README.md)
- [ArmoniK Samples Repository](https://github.com/aneoconsulting/ArmoniK.Samples)
