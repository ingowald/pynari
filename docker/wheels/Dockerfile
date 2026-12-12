# build environment for pynari linux wheels (see build-linux-wheels.sh):
# manylinux_2_28 + CUDA toolkit + ANARI SDK. pynari and barney sources
# are NOT part of the image; they get mounted when building wheels.
FROM quay.io/pypa/manylinux_2_28_x86_64:latest

# 12.8 so that the embedded PTX also loads on older drivers; a newer
# CUDA needs a correspondingly new driver on the *user's* machine
ARG CUDA_VERSION=12-8
# tag, branch, or full commit hash
ARG ANARI_VERSION=e0e371d1198dc5e00b704a6556cf9ade34c72bf6
# parallel compile jobs (default: all cores)
ARG JOBS=

# CUDA toolkit (compiler + static runtime only; no driver)
RUN dnf -y install dnf-plugins-core \
 && dnf config-manager --add-repo \
      https://developer.download.nvidia.com/compute/cuda/repos/rhel8/x86_64/cuda-rhel8.repo \
 && dnf -y install \
      cuda-nvcc-${CUDA_VERSION} \
      cuda-cudart-devel-${CUDA_VERSION} \
      cuda-driver-devel-${CUDA_VERSION} \
      cuda-nvrtc-devel-${CUDA_VERSION} \
      cuda-crt-${CUDA_VERSION} \
      cuda-cccl-${CUDA_VERSION} \
      ccache \
 && dnf clean all
ENV CUDA_HOME=/usr/local/cuda
ENV PATH=/usr/local/cuda/bin:${PATH}

# ANARI SDK (libanari, helium, and the code-gen scripts barney uses
# for its device queries)
RUN git init -q /tmp/anari \
 && git -C /tmp/anari fetch --depth 1 \
      https://github.com/KhronosGroup/ANARI-SDK.git ${ANARI_VERSION} \
 && git -C /tmp/anari checkout -q FETCH_HEAD \
 && cmake -S /tmp/anari -B /tmp/anari/build \
      -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_INSTALL_PREFIX=/opt/anari \
      -DBUILD_SHARED_LIBS=ON \
      -DBUILD_HELIDE_DEVICE=OFF \
      -DBUILD_REMOTE_DEVICE=OFF \
      -DBUILD_EXAMPLES=OFF \
      -DBUILD_TESTING=OFF \
      -DBUILD_VIEWER=OFF \
      -DBUILD_CTS=OFF \
      -DINSTALL_CODE_GEN_SCRIPTS=ON \
      -DPython3_EXECUTABLE=/opt/python/cp312-cp312/bin/python \
 && cmake --build /tmp/anari/build -j"${JOBS:-$(nproc)}" \
 && cmake --install /tmp/anari/build \
 && rm -rf /tmp/anari

ENV CMAKE_PREFIX_PATH=/opt/anari
ENV LD_LIBRARY_PATH=/opt/anari/lib64:/opt/anari/lib:${LD_LIBRARY_PATH}
