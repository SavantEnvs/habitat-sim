# syntax=docker/dockerfile:1.7
#
# Commit image for habitat-sim: the `habitat_sim` static library (Magnum/Corrade, Recast/Detour,
# rapidjson, tinyxml2) built with ASan+UBSan, plus libFuzzer harnesses over its file parsers.
FROM ghcr.io/savantenvs/base:20261023

ARG COMMIT
ARG REPO_URL
ARG SOURCE_DATE_EPOCH
ARG SANITIZER_FLAGS
ARG COVERAGE_FLAGS=
ARG MAYHEM_JOBS=

# Magnum is configured with EGL on Linux and habitat_sim links Magnum's windowless EGL
# application, so EGL/OpenGL (libglvnd) headers and libs are needed at link time; the
# harnesses never create a GL context.
USER root
RUN [ -n "$SOURCE_DATE_EPOCH" ] && repro-sources-list.sh || true ; \
    apt-get update && apt-get install -yq --no-install-recommends \
        libegl-dev libgl-dev libopengl-dev libglvnd-dev \
    && rm -rf /var/lib/apt/lists/*

# The git submodules habitat-sim's CMake needs (src/deps/*), pinned to the gitlink commits of
# this checkout and cached in-image, so build.sh works offline even when the build context was
# checked out without submodules. build.sh links an empty src/deps/<name> to these.
COPY --chown=0:0 mayhem/deps.txt /tmp/deps.txt
RUN set -e; mkdir -p /opt/toolchains/deps; \
    grep -v '^#' /tmp/deps.txt | while read -r name repo sha sum; do \
      d=/opt/toolchains/deps/$name-$(echo $sha | cut -c1-7); mkdir -p "$d/src"; \
      curl -fsSL -o /tmp/dep.tgz "https://github.com/$repo/archive/$sha.tar.gz"; \
      echo "$sum  /tmp/dep.tgz" | sha256sum -c -; \
      tar -xzf /tmp/dep.tgz --strip-components=1 -C "$d/src"; rm -f /tmp/dep.tgz; \
    done; chmod -R a+rX /opt/toolchains/deps
USER mayhem

WORKDIR /mayhem
COPY --chown=2000:2000 . /mayhem

RUN if [ -x /opt/mayhem/ccache/prefill ]; then /opt/mayhem/ccache/prefill bash mayhem/build.sh; \
    else bash mayhem/build.sh; fi

RUN if [ -f mayhem/test.sh ]; then bash mayhem/test.sh; else echo "no mayhem/test.sh — repo ships no functional tests"; fi

LABEL org.opencontainers.image.source="${REPO_URL}" \
      org.opencontainers.image.revision="${COMMIT}" \
      rlenv.tier="commit" \
      rlenv.source_date_epoch="${SOURCE_DATE_EPOCH}" \
      rlenv.user="mayhem"

USER mayhem
WORKDIR /mayhem
