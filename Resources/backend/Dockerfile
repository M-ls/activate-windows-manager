FROM mcr.microsoft.com/dotnet/sdk:8.0-jammy AS toolchain
ARG UBUNTU_MIRROR=https://mirrors.tuna.tsinghua.edu.cn/ubuntu
RUN echo "deb ${UBUNTU_MIRROR} jammy main universe" > /etc/apt/sources.list \
    && apt-get -o Acquire::https::Timeout=20 -o Acquire::CompressionTypes::Order::=xz update \
    && apt-get -o Acquire::https::Timeout=30 install -y --no-install-recommends gcc-mingw-w64-x86-64-posix

FROM toolchain AS build
WORKDIR /src
ARG REV=4fb981d69a48bd79d08812a072dad759ab8311f5
RUN curl -fsSL --retry 2 --max-time 60 -o /tmp/source.tar.gz \
    "https://codeload.github.com/MrGlockenspiel/activate-linux/tar.gz/${REV}" \
    && tar -xzf /tmp/source.tar.gz --strip-components=1
COPY windows.patch overlay.c draw.c ./
RUN sed -i 's/\r$//' windows.patch src/i18n.c src/activate_linux.c \
    && git apply --unidiff-zero windows.patch \
    && x86_64-w64-mingw32-gcc -std=gnu11 -Os -Wall -Werror -DGDI -D_WIN32_WINNT=0x0601 -municode -Isrc \
        src/activate_linux.c src/options.c src/color.c src/i18n.c src/log.c overlay.c draw.c \
        -o /activate_windows.exe -lgdi32 -luser32 -static -s -Wl,--no-insert-timestamp

FROM scratch AS binary
COPY --from=build /activate_windows.exe /
