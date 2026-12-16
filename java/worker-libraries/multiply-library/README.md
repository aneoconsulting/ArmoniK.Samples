# Multiply Library - Java SDK Dynamic Loading Sample

This sample demonstrates how to create a dynamically loaded library for ArmoniK using the Java SDK. The library contains a `MultiplyProcessor` that multiplies two numbers.

Unlike the [Hello World Worker](../../workers/hello-world-worker/README.md) sample where you build your own worker container, this approach uses ArmoniK's **dynamic library loading** feature. The library JAR is uploaded as a blob and loaded at runtime by a generic Java dynamic worker.

## Prerequisites

- Java 17 or higher
- Maven 3.9+
- A running ArmoniK cluster with the Java dynamic worker partition (see [Deploying to ArmoniK](#deploying-to-armonik))

## Project Structure

```
multiply-library/
├── pom.xml
└── src/main/java/fr/aneo/armonik/worker/library/samples/
    └── MultiplyProcessor.java
```

## How It Works

The `MultiplyProcessor` implements the `TaskProcessor` interface:

```java
public class MultiplyProcessor implements TaskProcessor {

  @Override
  public TaskOutcome processTask(TaskContext taskContext) {
    // Read inputs
    var num1 = Integer.parseInt(taskContext.getInput("num1").asString(UTF_8));
    var num2 = Integer.parseInt(taskContext.getInput("num2").asString(UTF_8));

    // Compute result
    var result = num1 * num2;

    // Write output named "result"
    taskContext.getOutput("result").write(String.valueOf(result), UTF_8);

    return TaskOutcome.SUCCESS;
  }
}
```

### Dynamic Loading Workflow

1. The library is packaged as a **ZIP file** containing the shaded JAR
2. The client uploads the ZIP as a **blob** to ArmoniK
3. When submitting tasks, the client specifies:
  - `LibraryBlobId`: The blob ID of the uploaded ZIP
  - `LibraryName`: The JAR filename inside the ZIP
  - `ClassName`: The fully qualified class name of the `TaskProcessor` implementation
4. The generic Java dynamic worker loads the library at runtime and executes tasks

## Building the Library

### Build the JAR and ZIP

```bash
./mvnw clean package
```

This command:
1. Compiles the Java code
2. Creates a shaded JAR with all dependencies
3. Packages the JAR into a ZIP file: `target/multiply-library.zip`

### Verify the Build Output

```bash
ls -la target/multiply-library.zip
unzip -l target/multiply-library.zip
```

Expected output:
```
Archive:  target/multiply-library.zip
  Length      Date    Time    Name
---------  ---------- -----   ----
    XXXXX  YYYY-MM-DD HH:MM   multiply-library-1.0.0-SNAPSHOT.jar
---------                     -------
    XXXXX                     1 file
```

## Deploying to ArmoniK

### Step 1: Deploy ArmoniK

Deploy ArmoniK with the Helm charts of ArmoniK.Infra, as described in the [ArmoniK Helm charts user guide](https://github.com/aneoconsulting/ArmoniK.Infra/blob/main/charts/user-guide.md).

### Step 2: Write the Partition

ArmoniK uses partitions to group workers with specific configurations. ArmoniK provides a pre-built Java dynamic worker that can load libraries at runtime. You need to create a partition that uses this worker image.

Write the partition in a values file, `javadynamic.yaml`:

```yaml
partitions:
  javadynamic:
    socketType: tcp
    worker:
      image:
        repository: dockerhubaneo/armonik-dynamic-java-worker
        tag: "latest"
```

The partition inherits the chart's defaults for the polling agent, resources and autoscaling. With these defaults it has no pod while it has no tasks. Override them under the same key if needed.

### Step 3: Install the Partition

Install the partition as its own release of the `armonik-compute-plane` chart, in the namespace of your ArmoniK release:

```bash
REPO=oci://registry-1.docker.io/dockerhubaneo
VERSION=X.Y.Z   # the chart version of your ArmoniK release
helm install javadynamic $REPO/armonik-compute-plane --version $VERSION -n armonik \
  --set conf.source=armonik \
  -f javadynamic.yaml
```

See [Adding a partition for a sample with Helm](../../../helm-partitions.md) for the options of this command, and how to make a locally built image available to the cluster.

### Step 4: Verify the Partition

Open the ArmoniK Admin GUI in your browser and navigate to the **Partitions** section. You should see your `javadynamic` partition listed with its configuration.

You can also check the partition details to verify that the worker image is `dockerhubaneo/armonik-dynamic-java-worker:latest`.

## Running a Client

To test the library, use the Java Client sample that demonstrates dynamic library loading.

See the [Java Client Sample](../../client/README.md) for detailed instructions, particularly the `DynamicLibrary` example that shows how to:
1. Upload the library ZIP as a blob
2. Submit tasks with the dynamic loading configuration
3. Retrieve the computation results

## Learn More

- [ArmoniK Documentation](https://armonik.readthedocs.io/)
- [ArmoniK Java SDK](https://github.com/aneoconsulting/ArmoniK.Extensions.Java)
- [Adding a partition for a sample with Helm](../../../helm-partitions.md)
- [ArmoniK Helm charts user guide](https://github.com/aneoconsulting/ArmoniK.Infra/blob/main/charts/user-guide.md)
- [ArmoniK Samples Repository](https://github.com/aneoconsulting/ArmoniK.Samples)
