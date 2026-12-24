# Build environment for Debian 12 (bookworm) artifacts: AppImage, .run, .deb.
# Everything (Qt, AVRDUDE, build tools) lives inside the image/container;
# the host system libraries are never touched.
FROM debian:12

ENV DEBIAN_FRONTEND=noninteractive
# AppImage tools (linuxdeploy, plugin-qt, appimagetool) are run without FUSE in containers.
ENV APPIMAGE_EXTRACT_AND_RUN=1

RUN apt-get update && apt-get install -y --no-install-recommends \
        build-essential cmake ninja-build pkg-config \
        qt6-base-dev qt6-base-dev-tools qt6-wayland \
        libgl1-mesa-dev libegl1-mesa-dev libxkbcommon-dev \
        binutils-avr \
        curl file patchelf dpkg-dev ca-certificates libfuse2 \
    && rm -rf /var/lib/apt/lists/*
