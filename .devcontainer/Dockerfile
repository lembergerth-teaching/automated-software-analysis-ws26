# Build from the repository root with .devcontainer as build context:
#   docker build -t ghcr.io/lembergerth-teaching/automated-software-analysis-ws26/codeql:latest .devcontainer
FROM ubuntu:26.04

ENV LANG=C.UTF-8 \
    LC_ALL=C.UTF-8 \
    CC=clang-21 \
    CXX=clang++-21 \
    PATH="/usr/lib/llvm-21/bin:${PATH}"

RUN apt-get update \
    && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends \
        build-essential \
        ca-certificates \
        clang-21 \
        clang-format-21 \
        clang-tidy-21 \
        clang-tools-21 \
        clangd-21 \
        cmake \
        curl \
        emacs \
        file \
        gdb \
        git \
        graphviz \
        less \
        llvm-21 \
        llvm-21-dev \
        llvm-21-tools \
        neovim \
        openjdk-25-jdk-headless \
        openssh-client \
        procps \
        python3 \
        python3-venv \
        ripgrep \
        sudo \
        unzip \
        zstd \
    && rm -rf /var/lib/apt/lists/*

# Do not assume UID 1000 is free in the upstream Ubuntu image.
RUN useradd --create-home --user-group --shell /bin/bash student \
    && printf '%s\n' 'student ALL=(ALL) NOPASSWD:ALL' > /etc/sudoers.d/student \
    && chmod 0440 /etc/sudoers.d/student \
    && visudo -cf /etc/sudoers.d/student

ARG CHECKSTYLE_VERSION=14.3.0
ARG CHECKSTYLE_SHA256=754e218ab1fcabb1e1c5f8530e9d3aa37636806c22987bb279dd907a6ee749b2

# The official all.jar bundles dependencies and works on both amd64 and arm64.
RUN mkdir -p /opt/checkstyle \
    && curl --fail --show-error --silent --location --retry 3 \
        "https://github.com/checkstyle/checkstyle/releases/download/checkstyle-${CHECKSTYLE_VERSION}/checkstyle-${CHECKSTYLE_VERSION}-all.jar" \
        --output /opt/checkstyle/checkstyle.jar \
    && printf '%s  %s\n' "${CHECKSTYLE_SHA256}" /opt/checkstyle/checkstyle.jar > /opt/checkstyle/checkstyle.sha256 \
    && sha256sum --check /opt/checkstyle/checkstyle.sha256

ARG TARGETARCH
ARG CODEQL_VERSION=2.27.5

# The CodeQL bundle contains the CLI and the precompiled standard query packs
# (codeql/cpp-all, codeql/cpp-queries), so queries run without network access.
RUN case "$TARGETARCH" in \
        amd64) archive=codeql-bundle-linux64.tar.zst; checksum=141e6eb4e99c8498a1258e282e6f7b59c747b4b1a7eabc7cbf7d1aa92792edf0 ;; \
        arm64) archive=codeql-bundle-linux-arm64.tar.zst; checksum=bf4d478810886959783c114a39cb0f95f1f5ca19f6baa84d64c86283ef20fded ;; \
        *) printf 'Unsupported CodeQL architecture: %s\n' "$TARGETARCH" >&2; exit 1 ;; \
    esac \
    && curl --fail --show-error --silent --location --retry 3 \
        "https://github.com/github/codeql-action/releases/download/codeql-bundle-v${CODEQL_VERSION}/${archive}" \
        --output /tmp/codeql.tar.zst \
    && printf '%s  %s\n' "$checksum" /tmp/codeql.tar.zst > /tmp/codeql.sha256 \
    && sha256sum --check /tmp/codeql.sha256 \
    # GNU tar in Ubuntu 26.04 fails here with "Cannot mkdir: Function not
    # implemented" on some Docker hosts; Python's tarfile uses plain syscalls.
    && zstd -dc /tmp/codeql.tar.zst \
        | python3 -c 'import sys, tarfile; tarfile.open(fileobj=sys.stdin.buffer, mode="r|").extractall("/opt", filter="tar")' \
    && test -x /opt/codeql/codeql \
    && rm -f /tmp/codeql.tar.zst /tmp/codeql.sha256

# PySMT builds SMT formulas; the z3-solver wheel provides Z3 as its solver
# for both amd64 and arm64.
# The graphviz Python package draws graphs with the dot binary from apt.
RUN python3 -m venv /opt/jupyter \
    && /opt/jupyter/bin/python -m pip install --no-cache-dir \
        'jupyterlab>=4,<5' nbclient 'pysmt>=0.10,<0.11' 'z3-solver>=5,<6' \
        graphviz

ENV PATH="/opt/jupyter/bin:/opt/codeql:${PATH}"

# Example programs for exercise sheet 8 with their example data.
COPY --chown=student:student data/gradestat /data/gradestat
COPY --chown=student:student data/gradebook /data/gradebook

USER student
WORKDIR /workspaces
RUN codeql version && codeql resolve packs | grep -q 'codeql/cpp-all' \
    && clang-tidy --version && scan-build --help >/dev/null \
    && java -jar /opt/checkstyle/checkstyle.jar --version && jupyter lab --version \
    && python -c 'from pysmt.shortcuts import Symbol, Not, is_sat; assert not is_sat(Symbol("p") & Not(Symbol("p")))' \
    && python -c 'from graphviz import Digraph; d = Digraph(); d.edge("a", "b"); d.pipe(format="svg")'
EXPOSE 8888

CMD ["sleep", "infinity"]
