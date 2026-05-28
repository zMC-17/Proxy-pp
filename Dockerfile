FROM debian:bookworm-slim AS build

ARG DEBIAN_FRONTEND=noninteractive

RUN apt-get update && apt-get install -y --no-install-recommends \
    build-essential \
    ca-certificates \
    cmake \
    git \
    libcpp-httplib-dev \
    libssl-dev \
    nlohmann-json3-dev \
    pkg-config \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /src
COPY . .

RUN cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DPROXYPP_BUILD_TESTS=ON \
    && cmake --build build --parallel \
    && mkdir -p build/config \
    && cp -R config/. build/config/ \
    && ctest --test-dir build --output-on-failure \
    && cmake --install build --prefix /opt/proxypp

FROM debian:bookworm-slim AS runtime

RUN apt-get update && apt-get install -y --no-install-recommends \
    ca-certificates \
    libcpp-httplib0.11 \
    libssl3 \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /opt/proxypp/bin

COPY --from=build /opt/proxypp /opt/proxypp

EXPOSE 8080

ENTRYPOINT ["/opt/proxypp/bin/proxy++"]
CMD ["--host", "0.0.0.0", "--port", "8080"]