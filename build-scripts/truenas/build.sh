#!/usr/bin/env bash

set -euo pipefail
set -x

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_ROOT="${TRUENAS_BUILD_ROOT:-$SCRIPT_DIR/build}"
version_path="${1:?missing TrueNAS version path}"
source_ref="${2:-master}"

major_version="${version_path#*/}"
major_version="${major_version%%.*}"

# Match the Debian release (and gcc) that the TrueNAS kernel was built with.
if [ "$major_version" -ge 27 ]; then
    debian_release=trixie
else
    debian_release=bookworm
fi

mkdir -p "$BUILD_ROOT"

docker build --build-arg DEBIAN_RELEASE="$debian_release" --tag "$debian_release-build" "$SCRIPT_DIR"
docker run \
    --rm \
    --mount type=bind,source="$BUILD_ROOT",target=/build \
    --mount type=bind,source="$SCRIPT_DIR/build-truenas-kmod.sh",target=/build.sh,readonly \
    --mount type=bind,source="$SCRIPT_DIR/extract-truenas-headers.sh",target=/extract-truenas-headers.sh,readonly \
    "$debian_release-build" \
    bash -c 'cd /build && bash /build.sh "$@"' _ "$version_path" "$source_ref"
