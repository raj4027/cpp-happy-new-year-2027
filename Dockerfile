
FROM emscripten/emsdk:3.1.64

# Install build dependencies
RUN apt-get update && \
    apt-get install -y \
    cmake \
    ninja-build \
    git && \
    rm -rf /var/lib/apt/lists/*

WORKDIR /project

# Copy application source
COPY . .

# Configure WebAssembly build
RUN emcmake cmake \
    -S . \
    -B build-web \
    -G Ninja \
    -DCMAKE_BUILD_TYPE=Release

# Compile C++ application
RUN cmake --build build-web --parallel

# Prepare deployment directory
RUN mkdir -p dist

RUN cp build-web/dist/hny2027.html dist/index.html

RUN cp build-web/dist/hny2027.js dist/

RUN cp build-web/dist/hny2027.wasm dist/

RUN cp build-web/dist/hny2027.data dist/

# Copy generated website to mounted output directory
CMD ["sh", "-c", "mkdir -p /out && cp -a /project/dist/. /out/"]