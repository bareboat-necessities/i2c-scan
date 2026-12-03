#!/bin/bash
set -euo pipefail
export DEBIAN_FRONTEND=noninteractive

suite=${1:?Debian suite required}
arch=${2:?Debian architecture required}
directory=$(realpath "${3:?artifact directory required}")
. /etc/os-release
test "$ID" = debian
test "$VERSION_CODENAME" = "$suite"
test "$(dpkg --print-architecture)" = "$arch"

shopt -s nullglob
packages=("$directory"/i2c-scan_*_"$arch".deb)
test "${#packages[@]}" -eq 1
runtime=${packages[0]}
test "$(dpkg-deb -f "$runtime" Package)" = i2c-scan
test "$(dpkg-deb -f "$runtime" Architecture)" = "$arch"
version=$(dpkg-deb -f "$runtime" Version)

apt-get update
apt-get install -y --no-install-recommends "$runtime"
test "$(dpkg-query -W -f='${Version}' i2c-scan)" = "$version"
test -x /usr/bin/i2c-scan

work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
i2c-scan --help > "$work/help"
grep -Fq 'i2c-scan' "$work/help"
test "$(i2c-scan --version)" = "i2c-scan ${version%%+*}"
if i2c-scan /dev/null > "$work/not-i2c" 2>&1; then
    exit 1
fi
grep -Fq 'cannot query I2C adapter capabilities' "$work/not-i2c"
if i2c-scan /dev/null/i2c > "$work/absent-adapter" 2>&1; then
    exit 1
fi
grep -Fq 'cannot open /dev/null/i2c' "$work/absent-adapter"

if [[ "$arch" = amd64 ]]; then
    source_package="$directory/i2c-scan-src_${version}_all.deb"
    apt-get install -y --no-install-recommends dpkg-dev "$source_package"
    test "$(dpkg-query -W -f='${Architecture} ${Version}' i2c-scan-src)" = "all $version"
    source_dir=/usr/src/i2c-scan
    cmp "$source_dir/i2c-scan_$version.dsc" "$directory/i2c-scan_$version.dsc"
    cmp "$source_dir/i2c-scan_$version.tar.xz" "$directory/i2c-scan_$version.tar.xz"
    dpkg-source --require-strong-checksums -x "$source_dir/i2c-scan_$version.dsc" "$work/i2c-scan"
    test -s "$work/i2c-scan/src/main.cpp"
    test "$(dpkg-parsechangelog -l "$work/i2c-scan/debian/changelog" -S Version)" = "$version"
fi
