FROM ubuntu:22.04

# Rockbox build deps
RUN apt-get update && apt-get install -y \
    build-essential git wget curl unzip \
    libsdl1.2-dev libsdl-image1.2-dev libsdl-mixer1.2-dev \
    libfreetype6-dev libxml2-dev zlib1g-dev \
    bc bzip2 libtool automake autoconf \
    texinfo libgmp-dev libmpfr-dev libmpc-dev \
    flex bison \
    android-sdk-platform-tools adb fastboot \
    python3 python3-pip python3-venv \
    clang llvm cmake ninja-build
# mtkclient and spflash-tool are not available via apt; install from source or host if needed.

# Android NDK for native builds
RUN mkdir -p /opt/android-ndk && \
    cd /opt/android-ndk && \
    wget https://dl.google.com/android/repository/android-ndk-r25c-linux.zip && \
    unzip android-ndk-r25c-linux.zip && \
    rm android-ndk-r25c-linux.zip

ENV ANDROID_NDK=/opt/android-ndk/android-ndk-r25c
ENV PATH=$PATH:$ANDROID_NDK/toolchains/llvm/prebuilt/linux-x86_64/bin

# Python deps for automation
COPY requirements.txt /tmp/
RUN pip3 install -r /tmp/requirements.txt

WORKDIR /workspace
