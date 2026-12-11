# Worker image: the SDK's DynamicWorker (RHEL 8) with two user libraries baked in.
# Each task names the library to load through its LibraryPath task option.
ARG SDK_VERSION

# Build the two libraries on UBI 8, the same libstdc++ (GCC 8) and glibc as the DynamicWorker image.
# Libraries built on a newer distribution need symbol versions that RHEL 8 lacks.
FROM registry.access.redhat.com/ubi8/ubi:8.10-1796232539 AS builder

RUN dnf install -y --nodocs \
    https://dl.fedoraproject.org/pub/epel/epel-release-latest-8.noarch.rpm && \
    dnf install -y --nodocs \
    cmake \
    make \
    wget \
    gcc \
    gcc-c++ \
    && dnf clean all

# aneo's gRPC packages for EL8, checked against the SHA-256 from cpp/versions.env.
ARG GRPC_RPM_VERSION
ARG GRPC_RPM_SHA256
ARG GRPC_DEVEL_RPM_SHA256
WORKDIR /pkgs
RUN GRPC_RPM="${GRPC_RPM_VERSION%.*}-1.el8.x86_64.rpm" && \
    wget -q "https://github.com/aneoconsulting/grpc-rpm/releases/download/${GRPC_RPM_VERSION}/grpc-${GRPC_RPM}" \
        "https://github.com/aneoconsulting/grpc-rpm/releases/download/${GRPC_RPM_VERSION}/grpc-devel-${GRPC_RPM}" && \
    printf '%s  %s\n' \
        "${GRPC_RPM_SHA256}" "grpc-${GRPC_RPM}" \
        "${GRPC_DEVEL_RPM_SHA256}" "grpc-devel-${GRPC_RPM}" | sha256sum -c - && \
    dnf install -y "grpc-${GRPC_RPM}" "grpc-devel-${GRPC_RPM}" && \
    rm "grpc-${GRPC_RPM}" "grpc-devel-${GRPC_RPM}"

# ArmoniK.Api packages, checked against the SHA-256 from cpp/versions.env
ARG API_VERSION
ARG LIBARMONIK_RPM_SHA256
ARG LIBARMONIK_DEVEL_RPM_SHA256
RUN wget -q "https://github.com/aneoconsulting/ArmoniK.Api/releases/download/${API_VERSION}/libarmonik-${API_VERSION}-Linux.rpm" \
        "https://github.com/aneoconsulting/ArmoniK.Api/releases/download/${API_VERSION}/libarmonik-devel-${API_VERSION}-Linux.rpm" && \
    printf '%s  %s\n' \
        "${LIBARMONIK_RPM_SHA256}" "libarmonik-${API_VERSION}-Linux.rpm" \
        "${LIBARMONIK_DEVEL_RPM_SHA256}" "libarmonik-devel-${API_VERSION}-Linux.rpm" | sha256sum -c - && \
    dnf install -y libarmonik-${API_VERSION}-Linux.rpm libarmonik-devel-${API_VERSION}-Linux.rpm && \
    rm libarmonik-${API_VERSION}-Linux.rpm libarmonik-devel-${API_VERSION}-Linux.rpm

# ArmoniK.Extensions.Cpp package, checked against the SHA-256 from cpp/versions.env
ARG SDK_VERSION
ARG ARMONIKSDK_RPM_SHA256
RUN wget -q "https://github.com/aneoconsulting/ArmoniK.Extensions.Cpp/releases/download/${SDK_VERSION}/armoniksdk-${SDK_VERSION}.rpm" && \
    printf '%s  %s\n' "${ARMONIKSDK_RPM_SHA256}" "armoniksdk-${SDK_VERSION}.rpm" | sha256sum -c - && \
    dnf install -y armoniksdk-${SDK_VERSION}.rpm && \
    rm armoniksdk-${SDK_VERSION}.rpm

WORKDIR /app
COPY CMakeLists.txt ./
COPY arithmetic ./arithmetic
COPY powers ./powers
RUN cmake -B build -S . && cmake --build build -j

# The DynamicWorker image of the same SDK version, with the libraries added.
# Its entrypoint, user (armonikuser) and configuration are inherited.
FROM dockerhubaneo/armonik-sdk-cpp-dynamicworker:${SDK_VERSION}-redhat AS runner

# Apply the security updates published since the base image was built
USER root
RUN dnf upgrade -y --nodocs && dnf clean all && rm -rf /var/cache/dnf
USER armonikuser

# Root-owned and world-readable: the worker user can load them but not replace them
COPY --from=builder /app/build/libArmoniK.Samples.Cpp.MultiLibraryWorker.Arithmetic.so \
                    /app/build/libArmoniK.Samples.Cpp.MultiLibraryWorker.Powers.so \
                    /app/libs/
