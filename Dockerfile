# Build and test
FROM ubuntu:24.04 AS build
RUN apt-get update && apt-get install -y --no-install-recommends \
    ca-certificates cmake g++ ninja-build libgtest-dev
WORKDIR /src
COPY . .
RUN cmake -S . -B /out -G Ninja -DCMAKE_BUILD_TYPE=Release \
    && cmake --build /out \
    && ctest --test-dir /out --output-on-failure

# Small runtime image
FROM ubuntu:24.04
COPY --from=build /out/bin/logforge /usr/local/bin/logforge
USER 65534:65534
ENTRYPOINT ["logforge"]
CMD ["--help"]
