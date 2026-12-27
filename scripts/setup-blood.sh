#!/bin/sh
# Install the pinned Linux compiler beside the checkout's sources.
set -eu
cd "$(dirname "$0")/.."

version=0.0.19
checksum=1ed9c1a22f26a5de04901a0cd2ac4e5dc86fc74dc1151231d30cc01f88a1b9c8

if [ "$(uname -sm)" != "Linux x86_64" ]; then
    echo "This installer needs Linux x86-64. See docs/development.md." >&2
    exit 1
fi

if [ -e .toolchain ] || [ -L .toolchain ]; then
    if [ -x .toolchain/blood ] && [ -f .toolchain/std-store/sysroot.k2 ] &&
        .toolchain/blood --version 2>&1 | grep -Fq "blood $version "; then
        echo "Blood $version is already available in .toolchain"
        exit 0
    fi
    echo "Found an existing .toolchain. Check its contents before installing Blood $version." >&2
    exit 1
fi

tmp=$(mktemp -d ./.toolchain.XXXXXXXX)
trap 'rm -rf -- "$tmp"' EXIT
archive="blood-$version-linux-x86_64.tar.gz"
curl -fsSL --retry 3 "https://github.com/anomalyco/blood/releases/download/v$version/$archive" -o "$tmp/$archive"
echo "$checksum  $tmp/$archive" | sha256sum -c -
mkdir "$tmp/install"
tar -xzf "$tmp/$archive" -C "$tmp/install"
test -x "$tmp/install/blood"
test -s "$tmp/install/std-store/sysroot.k2"
mv -T "$tmp/install" .toolchain
echo 'Run this in the repository root to use Blood in this shell'
echo "export PATH=\"\$PWD/.toolchain:\$PATH\""
