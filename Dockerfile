FROM debian:bookworm-slim AS build
RUN apt-get update && apt-get install -y --no-install-recommends \
        clang cmake make ca-certificates && \
    rm -rf /var/lib/apt/lists/*
WORKDIR /src
COPY . .
RUN cmake -B build -S . -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_BUILD_TYPE=Release && \
    cmake --build build -j && \
    ctest --test-dir build --output-on-failure

FROM python:3.11-slim AS final
WORKDIR /app
RUN apt-get update && apt-get install -y --no-install-recommends \
        libstdc++6 ca-certificates && \
    rm -rf /var/lib/apt/lists/* && \
    useradd -m -u 1001 svf
COPY --from=build /src/build/scenario_race /usr/local/bin/scenario_race
COPY --from=build /src/build/scenario_leak /usr/local/bin/scenario_leak
COPY --from=build /src/build/scenario_uaf /usr/local/bin/scenario_uaf
COPY --from=build /src/build/scenario_double_free /usr/local/bin/scenario_double_free
COPY python/pyproject.toml python/README.md ./
COPY python/sysvalidation ./sysvalidation
RUN pip install --no-cache-dir -e .
USER svf
ENTRYPOINT ["svf"]
