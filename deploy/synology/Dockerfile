FROM debian:bookworm-slim AS build
RUN apt-get update && apt-get install -y --no-install-recommends \
    build-essential ca-certificates cmake curl git libeigen3-dev libssl-dev \
    libwebrtc-audio-processing-dev pkg-config zlib1g-dev && rm -rf /var/lib/apt/lists/*

WORKDIR /src
COPY xiaoai-plus/toolchain/sherpa-kws-observability.patch /tmp/sherpa.patch
RUN git clone --depth 1 --branch v1.12.25 https://github.com/k2-fsa/sherpa-onnx.git /sherpa \
    && git -C /sherpa apply --ignore-whitespace /tmp/sherpa.patch \
    && cmake -S /sherpa -B /sherpa-build -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/opt/sherpa \
      -DBUILD_SHARED_LIBS=OFF -DSHERPA_ONNX_ENABLE_C_API=ON -DSHERPA_ONNX_ENABLE_BINARY=OFF \
      -DSHERPA_ONNX_ENABLE_TESTS=OFF -DSHERPA_ONNX_ENABLE_PYTHON=OFF -DSHERPA_ONNX_ENABLE_TTS=OFF \
      -DSHERPA_ONNX_ENABLE_SPEAKER_DIARIZATION=OFF -DSHERPA_ONNX_ENABLE_PORTAUDIO=OFF \
      -DSHERPA_ONNX_ENABLE_WEBSOCKET=OFF \
    && cmake --build /sherpa-build --parallel 2 && cmake --install /sherpa-build

COPY xiaoai-plus /src
RUN libs="/usr/lib/$(gcc -dumpmachine)" \
    && cmake -S . -B /build -DCMAKE_BUILD_TYPE=Release -DSHERPA_ONNX_STATIC_ROOT=/opt/sherpa \
      -DZLIB_STATIC_LIB="$libs/libz.a" -DSSL_STATIC_LIB="$libs/libssl.a" -DCRYPTO_STATIC_LIB="$libs/libcrypto.a" \
      -DWEBRTC_STATIC_LIB="$libs/libwebrtc_audio_processing.a" \
    && cmake --build /build --parallel 2 --target xiaoai_plus_speaker \
    && strip /build/xiaoai_plus_speaker

RUN set -eu; \
    model=sherpa-onnx-kws-zipformer-zh-en-3M-2025-12-20; \
    curl -fLsS --retry 3 "https://github.com/k2-fsa/sherpa-onnx/releases/download/kws-models/$model.tar.bz2" -o /tmp/model.tar.bz2; \
    tar -xjf /tmp/model.tar.bz2 -C /tmp; \
    mkdir -p /runtime/assets /runtime/keywords; \
    cp "/tmp/$model/encoder-epoch-13-avg-2-chunk-16-left-64.int8.onnx" /runtime/assets/encoder.onnx; \
    cp "/tmp/$model/decoder-epoch-13-avg-2-chunk-16-left-64.onnx" /runtime/assets/decoder.onnx; \
    cp "/tmp/$model/joiner-epoch-13-avg-2-chunk-16-left-64.int8.onnx" /runtime/assets/joiner.onnx; \
    cp "/tmp/$model/tokens.txt" /runtime/assets/; \
    cp /etc/ssl/certs/ca-certificates.crt /runtime/assets/; \
    cp keywords/keywords_doubao_repeat_end.txt /runtime/keywords/; \
    install -m 755 /build/xiaoai_plus_speaker /runtime/

FROM debian:bookworm-slim
RUN apt-get update && apt-get install -y --no-install-recommends libstdc++6 \
    && rm -rf /var/lib/apt/lists/*
WORKDIR /opt/lx06
COPY --from=build /runtime/ ./
ENTRYPOINT ["./xiaoai_plus_speaker", "-c", "/data/xiaoai-plus/config.ini"]
