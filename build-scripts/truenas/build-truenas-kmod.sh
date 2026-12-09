#!/usr/bin/env bash

set -x
set -euo pipefail

# $1 is the TrueNAS version path, e.g. "TrueNAS-SCALE-Goldeye/25.10.4".
version_path="${1:?missing TrueNAS version path}"
source_ref="${2:-master}"
# Version number is the part after the slash, e.g. "25.10.4".
version="${version_path##*/}"

url_prefix="https://download.truenas.com/${version_path}/"
update_file="TrueNAS-SCALE-${version}.update"
iso_file="TrueNAS-${version}.iso"
output_root="$(pwd)"
workdir="$(mktemp -d)"

cleanup() {
    rm -rf "$workdir"
}
trap cleanup EXIT

# Return 1 if the file is not published (HTTP error, wget exit 8); exit on any
# other failure.
fetch() {
    wget -nv "${url_prefix}$1" && return
    local rc=$?
    [ "$rc" -eq 8 ] && return 1
    exit "$rc"
}

cd "$workdir"

# Headers come from the .update squashfs (published even without Packages.gz,
# e.g. 25.10.4); releases without one (e.g. 27.0.0) ship it inside the ISO.
if fetch "${update_file}"; then
    wget -nv "${url_prefix}${update_file}.sig"
    input_file="${update_file}"
elif fetch "${iso_file}"; then
    wget -nv "${url_prefix}${iso_file}.gpg"
    input_file="${iso_file}"
else
    echo "Neither ${update_file} nor ${iso_file} is published for ${version_path}"
    exit 0
fi

# Build linux-headers-truenas-production-amd64.deb from the .update (or ISO).
extract_log="${workdir}/extract-truenas-headers.log"
if ! bash /extract-truenas-headers.sh "${input_file}" . 2>&1 | tee "${extract_log}"; then
    if grep -q "Error: header files missing" "${extract_log}"; then
        headers_missing_file="${output_root}/headers-missing.txt"
        touch "${headers_missing_file}"
        if ! grep -Fxq -- "${version_path}" "${headers_missing_file}"; then
            printf '%s\n' "${version_path}" >> "${headers_missing_file}"
        fi
        echo "Header files missing for ${version_path}; skipping because headers match a previous release."
        exit 0
    fi

    exit 1
fi

mkdir tmp
dpkg-deb -R linux-headers-truenas-production-amd64_*.deb tmp

git clone https://github.com/miskcoo/ugreen_leds_controller.git
cd ugreen_leds_controller
git -c advice.detachedHead=false checkout "$source_ref"
cd kmod

cat <<EOF > Makefile
TARGET = led-ugreen
obj-m += led-ugreen.o
ccflags-y := -std=gnu11

all:
	make -C ../../tmp/usr/src/$(ls ../../tmp/usr/src/) M=$(pwd) modules

EOF

make

if [ "$source_ref" = "master" ]; then
    ref_output_root="$output_root"
else
    ref_output_root="$output_root/tags/${source_ref#refs/tags/}"
fi

mkdir -p "${ref_output_root}/${version_path}"
cp ./*.ko "${ref_output_root}/${version_path}"
