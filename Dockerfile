# Une seule image pour la passerelle et le simulateur (même build CMake).
FROM debian:bookworm-slim AS build
RUN apt-get update \
    && apt-get install -y --no-install-recommends build-essential cmake \
    && rm -rf /var/lib/apt/lists/*
WORKDIR /src
COPY CMakeLists.txt ./
COPY firmware firmware
COPY gateway gateway
RUN cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON \
    && cmake --build build -j \
    && ctest --test-dir build --output-on-failure

FROM debian:bookworm-slim
RUN useradd --system --no-create-home souffle
WORKDIR /app
COPY --from=build /src/build/gateway/souffle-gateway /src/build/firmware/souffle-sim /usr/local/bin/
COPY common common
COPY gateway/web gateway/web
USER souffle
CMD ["souffle-gateway"]
