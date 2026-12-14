FROM debian:bookworm-slim
RUN apt-get update && apt-get install -y --no-install-recommends qemu-user-static \
    && rm -rf /var/lib/apt/lists/*
WORKDIR /opt/lx06
ADD xiaoai-lx06-o2-server-armv7.tar.gz ./
RUN mv xiaoai_plus_speaker xiaoai_plus_speaker.armv7
COPY deploy/synology/speaker-entrypoint.sh ./xiaoai_plus_speaker
RUN chmod 755 xiaoai_plus_speaker
ENTRYPOINT ["./xiaoai_plus_speaker", "-c", "/data/xiaoai-plus/config.ini"]
