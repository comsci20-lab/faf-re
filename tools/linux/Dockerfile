# The Linux build and headless image: the pinned toolchain (cmake/settings/tools.cmake)
# installed by tools/linux/toolchain.sh, with the client's headers.
#
#   docker build -t scfa-linux:22.04 -f tools/linux/Dockerfile .
FROM ubuntu:22.04@sha256:076e7bf82319619f28dd0aa9c02ab34b055ad37100395b4f49a2ffba04fb5e11
COPY tools/linux/toolchain.sh /tmp/scfa/tools/linux/
COPY cmake/settings/tools.cmake /tmp/scfa/cmake/settings/
RUN bash /tmp/scfa/tools/linux/toolchain.sh --client && rm -rf /var/lib/apt/lists/* /tmp/*
WORKDIR /home/dev/faf
