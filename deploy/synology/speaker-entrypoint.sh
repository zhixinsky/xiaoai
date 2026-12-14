#!/bin/sh
set -eu
cd /opt/lx06
exec /usr/bin/qemu-arm-static ./xiaoai_plus_speaker.armv7 "$@"
