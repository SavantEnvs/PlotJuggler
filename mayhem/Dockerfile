# syntax=docker/dockerfile:1.7
# Commit image for PlotJuggler: builds pj_datastore (with the plotjuggler_sdk and nanoarrow it links), the
# marketplace archive extractor and the URDF parser (QtCore/QtXml from Debian), the JPEG/PNG image codecs (turbojpeg/libpng from Debian),
# the layout-file readers and the Luau filter engine as fuzz harnesses, plus
# upstream's gtest runners for those modules as the oracle. Everything the upstream CMake would FetchContent is
# cached under /opt/toolchains/deps so mayhem/build.sh runs offline.
FROM ghcr.io/savantenvs/base:20261023

ARG COMMIT
ARG REPO_URL
ARG SOURCE_DATE_EPOCH
ARG SANITIZER_FLAGS
ARG COVERAGE_FLAGS=
ARG MAYHEM_JOBS=

USER root
RUN [ -n "$SOURCE_DATE_EPOCH" ] && repro-sources-list.sh || true ; \
    apt-get update && apt-get install -yq --no-install-recommends \
      cmake ninja-build nlohmann-json3-dev libzstd-dev libfmt-dev libfast-float-dev libgtest-dev \
      qt6-base-dev libarchive-dev libglm-dev libturbojpeg0-dev libpng-dev \
 && rm -rf /var/lib/apt/lists/*

# plotjuggler_sdk (pj_base): upstream pins v1.2.0 by this sha256 in its root CMakeLists.txt.
ARG PJ_SDK_VER=1.2.0
ARG PJ_SDK_SHA256=a1b8cf3891ad876dce8a8af6d59127c8f3299fde52c3811af00ccc51176e60e9
# nanoarrow 0.9.0 (+IPC, vendored flatcc): pinned in pj_datastore/cmake/PjNanoarrow.cmake.
ARG NANOARROW_VER=0.9.0
ARG NANOARROW_SHA256=801200a0e95e869d5c4bdeb5b535dba58551482bb782b7dc8bd599c8b6e8cacf
# tsl-robin-map 1.4.0 (conanfile.txt pin; Debian has no package). Header-only, installed with its CMake config.
ARG TSL_VER=1.4.0
ARG TSL_SHA256=7930dbf9634acfc02686d87f615c0f4f33135948130b8922331c16d90a03250c
# Luau 0.747 (recipes/luau/recipe.yaml pin; not in Debian). Static libs, uninstrumented, -gdwarf-3.
ARG LUAU_VER=0.747
ARG LUAU_SHA256=2c72471f91c42af7f2c07cc4cc602b27c215346d491d7ab3d80da63050ad43f2
RUN set -e; \
    d=/opt/toolchains/deps/plotjuggler_sdk-${PJ_SDK_VER}; mkdir -p "$d/src"; \
    curl -fsSL -o /tmp/sdk.tgz https://github.com/PlotJuggler/plotjuggler_sdk/archive/refs/tags/v${PJ_SDK_VER}.tar.gz; \
    echo "${PJ_SDK_SHA256}  /tmp/sdk.tgz" | sha256sum -c -; \
    tar -xzf /tmp/sdk.tgz --strip-components=1 -C "$d/src"; \
    d=/opt/toolchains/deps/nanoarrow-${NANOARROW_VER}; mkdir -p "$d/src"; \
    curl -fsSL -o /tmp/na.tgz https://github.com/apache/arrow-nanoarrow/releases/download/apache-arrow-nanoarrow-${NANOARROW_VER}/apache-arrow-nanoarrow-${NANOARROW_VER}.tar.gz; \
    echo "${NANOARROW_SHA256}  /tmp/na.tgz" | sha256sum -c -; \
    tar -xzf /tmp/na.tgz --strip-components=1 -C "$d/src"; \
    d=/opt/toolchains/deps/tsl-robin-map-${TSL_VER}; mkdir -p "$d/src"; \
    curl -fsSL -o /tmp/tsl.tgz https://github.com/Tessil/robin-map/archive/refs/tags/v${TSL_VER}.tar.gz; \
    echo "${TSL_SHA256}  /tmp/tsl.tgz" | sha256sum -c -; \
    tar -xzf /tmp/tsl.tgz --strip-components=1 -C "$d/src"; \
    cmake -S "$d/src" -B /tmp/tsl-build -DCMAKE_INSTALL_PREFIX="$d" && cmake --install /tmp/tsl-build; \
    d=/opt/toolchains/deps/luau-${LUAU_VER}; mkdir -p "$d/src" "$d/lib" "$d/include"; \
    curl -fsSL -o /tmp/luau.tgz https://github.com/luau-lang/luau/archive/refs/tags/${LUAU_VER}.tar.gz; \
    echo "${LUAU_SHA256}  /tmp/luau.tgz" | sha256sum -c -; \
    tar -xzf /tmp/luau.tgz --strip-components=1 -C "$d/src"; \
    CC=clang CXX=clang++ cmake -G Ninja -S "$d/src" -B /tmp/luau-build -DCMAKE_BUILD_TYPE=None \
      -DCMAKE_C_FLAGS="-O1 -g -gdwarf-3" -DCMAKE_CXX_FLAGS="-O1 -g -gdwarf-3" \
      -DLUAU_BUILD_CLI=OFF -DLUAU_BUILD_TESTS=OFF -DLUAU_BUILD_WEB=OFF; \
    cmake --build /tmp/luau-build --target Luau.Common Luau.VM Luau.Bytecode Luau.Compiler Luau.Ast; \
    for c in Common VM Bytecode Compiler Ast; do cp /tmp/luau-build/libLuau.$c.a "$d/lib/"; \
      cp -r "$d/src/$c/include/." "$d/include/"; done; \
    rm -rf /tmp/*.tgz /tmp/tsl-build /tmp/luau-build; chmod -R a+rX /opt/toolchains/deps

# pocketfft (header-only; pj_scripting/cmake/PjPocketfft.cmake pins this commit and sha256, not in Debian), for the
# Luau marker engine upstream's luau_sandbox_test runs.
ARG POCKETFFT_REV=4d865cba24359b05b37da4e75aee24498c3b78e7
ARG POCKETFFT_SHA256=db236e44b1020dd0b415e5040ce10d8be604fefb7ce83ec0b32bc0f78975aa2f
RUN set -e; d=/opt/toolchains/deps/pocketfft-4d865cb; mkdir -p "$d/src"; \
    curl -fsSL -o /tmp/pocketfft.tgz https://github.com/mreineck/pocketfft/archive/${POCKETFFT_REV}.tar.gz; \
    echo "${POCKETFFT_SHA256}  /tmp/pocketfft.tgz" | sha256sum -c -; \
    tar -xzf /tmp/pocketfft.tgz --strip-components=1 -C "$d/src"; rm -f /tmp/pocketfft.tgz; chmod -R a+rX "$d"

USER mayhem
WORKDIR /mayhem
COPY --chown=2000:2000 . /mayhem

RUN if [ -x /opt/mayhem/ccache/prefill ]; then /opt/mayhem/ccache/prefill bash mayhem/build.sh; \
    else bash mayhem/build.sh; fi

RUN if [ -f mayhem/test.sh ]; then bash mayhem/test.sh; else echo "no mayhem/test.sh"; fi

LABEL org.opencontainers.image.source="${REPO_URL}" \
      org.opencontainers.image.revision="${COMMIT}" \
      rlenv.tier="commit" \
      rlenv.source_date_epoch="${SOURCE_DATE_EPOCH}" \
      rlenv.user="mayhem"

USER mayhem
WORKDIR /mayhem
