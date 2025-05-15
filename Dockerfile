FROM ubuntu:24.04

RUN apt-get update && \
    apt-get install -y build-essential cmake git nlohmann-json3-dev
WORKDIR /app
COPY . /app

RUN mkdir build && cd build && \
    cmake .. && make

ENTRYPOINT ["./build/minimon"]
