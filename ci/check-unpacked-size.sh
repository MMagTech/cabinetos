#!/usr/bin/env bash
#
# Whether an update still fits in the room consoles make for it (#900).
#
# A console makes room for three times an update's download before it starts
# (system_files/usr/libexec/cabinetos-update, room_for). That holds only while
# the system unpacks to less than three times its packed size, so this
# compares the two for the image just pushed and warns when they get close.
# It never fails a build: the image is fine, the number in room_for is what
# needs raising, in an update consoles take while there is still room to.
#
# Usage: ci/check-unpacked-size.sh <image> <pushed image>
#   e.g. localhost/cabinetos:testing docker://ghcr.io/mmagtech/cabinetos@sha256:...
#
# Run by build.yml after each push. Needs podman, skopeo and jq.

set -euo pipefail

IMAGE="${1:?usage: ci/check-unpacked-size.sh <image> <pushed image>}"
PUSHED="${2:?usage: ci/check-unpacked-size.sh <image> <pushed image>}"

unpacked=$(podman image inspect --format '{{.Size}}' "${IMAGE}")
packed=$(skopeo inspect --raw "${PUSHED}" | jq '[.layers[].size] | add')

# What it takes on the drive is a little more than its files: 2026.12.29.2
# wrote 16.9 GB for 15.6 GB of them, 8% on top (measured 2026-12-29).
on_drive=$(( unpacked * 108 / 100 ))
times=$(awk -v d="${on_drive}" -v p="${packed}" 'BEGIN { printf "%.2f", d / p }')
gb() { awk -v b="$1" 'BEGIN { printf "%.1f GB", b / 1e9 }'; }
said="The whole system is $(gb "${packed}") to download and takes $(gb "${on_drive}") on the drive, ${times} times"

if (( on_drive * 100 > packed * 285 )); then
    echo "::warning::${said}. Consoles make room for 3 times (#900): raise it in cabinetos-update's room_for, and docs/wiki/install.md's 55 GB, before it is reached."
else
    echo "${said}; consoles make room for 3 times"
fi
