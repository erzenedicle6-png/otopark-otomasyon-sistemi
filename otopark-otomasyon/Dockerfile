# =============================================================================
# Otopark Otomasyon Sistemi - Dockerfile
# Cloud Code / Skaffold tarafından "Run on Kubernetes" ve
# "Debug on Kubernetes" akışlarında otomatik olarak kullanılır.
# =============================================================================

# ---- 1. Aşama: Build (derleme) ----
FROM ubuntu:22.04 AS builder

RUN apt-get update && apt-get install -y --no-install-recommends \
    build-essential \
    cmake \
    git \
    ca-certificates \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app

# Önce bağımlılık tanımını kopyala (cache verimliliği için)
COPY CMakeLists.txt .
COPY src ./src

RUN cmake -B build -DCMAKE_BUILD_TYPE=Release \
    && cmake --build build --config Release -j"$(nproc)"

# ---- 2. Aşama: Çalışma zamanı (runtime) ----
FROM ubuntu:22.04 AS runtime

RUN apt-get update && apt-get install -y --no-install-recommends \
    ca-certificates \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app
COPY --from=builder /app/build/otopark_api ./otopark_api

ENV TOTAL_CAPACITY=50
ENV PORT=8080

EXPOSE 8080

ENTRYPOINT ["./otopark_api"]
