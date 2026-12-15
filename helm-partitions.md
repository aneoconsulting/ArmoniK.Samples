# Adding a partition for a sample with Helm

Most samples need a partition that runs their worker image. This page shows how to add one to an ArmoniK cluster deployed with the Helm charts of [ArmoniK.Infra](https://github.com/aneoconsulting/ArmoniK.Infra/tree/main/charts). Each sample's README gives the values file for its own partition.

## Writing the values file

A values file lists partitions under `partitions`. Each key is a partition name. Each value sets the worker image and anything that differs from the chart's defaults:

```yaml
partitions:
  mypartition:
    worker:
      image:
        repository: my-registry/my-worker
        tag: "1.0.0"
```

The partition inherits the chart's defaults for the polling agent, resources and autoscaling. With these defaults it has no pod while it has no tasks. Override them under the same key if needed, for example:

```yaml
partitions:
  mypartition:
    socketType: tcp          # agent-worker channel, unixdomainsocket by default
    nodeSelector:
      service: workers
    worker:
      image:
        repository: my-registry/my-worker
        tag: "1.0.0"
      resources:
        limits:
          cpu: "2000m"
          memory: "4096Mi"
        requests:
          cpu: "500m"
          memory: "512Mi"
      extraEnv:
        - name: Worker__SomeSetting
          value: "value"
    hpa:
      maxReplicaCount: 10
```

The [values of the `armonik-compute-plane` chart](https://github.com/aneoconsulting/ArmoniK.Infra/blob/main/charts/armonik-compute-plane/values.yaml) list every key, under `partitionCommon`.

A values file can hold several partitions: they are installed in the same release.

## Installing the partition

Install the partitions as their own release of the `armonik-compute-plane` chart, in the namespace of your ArmoniK release:

```bash
REPO=oci://registry-1.docker.io/dockerhubaneo
VERSION=X.Y.Z   # the chart version of your ArmoniK release
helm install mypartition $REPO/armonik-compute-plane --version $VERSION -n armonik \
  --set conf.source=armonik \
  -f mypartition.yaml
```

`conf.source` names the umbrella release whose configuration the partition uses, `armonik` here. The release reuses that release's compute-plane ServiceAccount. If the umbrella release was installed with `compute-plane.enabled=false`, that account does not exist: add `serviceAccount.create: true` to the values file.

Change the partition with `helm upgrade` and the same arguments. Remove it with `helm uninstall mypartition -n armonik`.

To add the partitions to the umbrella release instead, put the same `partitions` block under `compute-plane:` and run:

```bash
helm upgrade armonik $REPO/armonik --version $VERSION -n armonik --reuse-values -f mypartition.yaml
```

The worker image must be available to the cluster. For an image you built locally, push it to a registry the cluster can pull from, or import it into the cluster's container runtime (for example `k3d image import` or `kind load docker-image`).

## Giving the worker files from the node

The Helm charts do not mount a shared data folder in the workers. A worker that reads files from a fixed path, such as the C++ DynamicWorker that loads libraries from `/data`, needs a volume. On a single-node cluster, a `hostPath` volume mounts a directory of the node:

```yaml
partitions:
  mypartition:
    worker:
      image:
        repository: my-registry/my-worker
        tag: "1.0.0"
      extraVolumeMounts:
        - name: data
          mountPath: /data
          readOnly: true
    extraVolumes:
      - name: data
        hostPath:
          path: /path/on/the/node
          type: Directory
```

The worker runs as a non-root user, so the files must be readable by all users. On a cluster with several nodes, use a volume every node can reach, such as a PersistentVolumeClaim backed by a network file system, or put the files in the worker image.

## Learn more

- [ArmoniK Helm charts user guide](https://github.com/aneoconsulting/ArmoniK.Infra/blob/main/charts/user-guide.md), section "Compute planes as independent releases"
