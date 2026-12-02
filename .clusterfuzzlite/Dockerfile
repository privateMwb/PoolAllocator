# ============================================================
# .clusterfuzzlite/Dockerfile
# Base image for building the fuzz harnesses under ClusterFuzzLite.
# ============================================================

FROM gcr.io/oss-fuzz-base/base-builder@sha256:418fb26ed23f0bd75d002ac0954684ccf2de766d72d3c809ff3f4a5ae2906bfd

COPY . $SRC/PoolAllocator
COPY .clusterfuzzlite/build.sh $SRC/

WORKDIR $SRC/PoolAllocator
