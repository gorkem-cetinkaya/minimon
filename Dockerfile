# Dockerfile — build environment setup and application build steps
FROM ubuntu:24.04

RUN apt-get update && \
    apt-get install -y build-essential cmake git nlohmann-json3-dev
WORKDIR /app
COPY . /app

# create build directory, configure with CMake and compile
RUN mkdir build && cd build && \
    cmake .. && make

ENTRYPOINT ["./build/minimon"]
