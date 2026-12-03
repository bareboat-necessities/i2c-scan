# i2c-scan

A Linux I²C bus scanner written in C++20. It reports responding addresses and
lists candidate devices from the 220-entry catalog in the original
[Bareboat Necessities scanner][original]. Devices can share an address, so use
the matches to narrow down which parts might be on the bus.

## Install from EmbarcOS

The signed EmbarcOS APT repository publishes `i2c-scan` for Debian 12 (Bookworm)
and Debian 13 (Trixie) on `amd64`, `arm64` and `armhf`. Follow the
[EmbarcOS APT setup guide][apt] to add the repository and install the package.

```sh
sudo apt update
sudo apt install i2c-scan
```

The `i2c-scan-src` package installs the Debian source files under
`/usr/src/i2c-scan/`.

## Scan a bus

```sh
i2c-scan                            # /dev/i2c-1
i2c-scan 0                          # /dev/i2c-0
i2c-scan /dev/i2c-3                  # explicit device path
i2c-scan --all-addresses 1           # original 0x00–0x7f range
```

The bus must be exposed through Linux `i2c-dev`, and your account must have
read/write permission for the device node. The default scan covers `0x08`
through `0x77`. The scanner skips addresses claimed by kernel drivers and
reports when the adapter lacks a probe method needed for part of the range.

The scanner sends SMBus receive-byte probes at `0x30`–`0x37` and `0x50`–`0x57`
and SMBus quick-write probes elsewhere. These transactions can affect devices
on the bus. Check the attached devices before scanning, especially before using
`--all-addresses`, which includes reserved addresses. [Debian i2cdetect manual][i2cdetect]

A response at `0x68` includes the following candidates.

```text
Found Address 0x68
  AMG8833:  IR Thermal Camera Breakout
  BQ32000:  Real-Time Clock (RTC)
  DS1307:  64 x 8 Serial Real-Time Clock
```

## Build and test

You need CMake, a C++20 compiler and Linux I²C userspace headers. On Debian,
install `build-essential`, `cmake` and `linux-libc-dev`.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

The code is distributed under [GPL-3.0](LICENSE), following the license of the
original scanner. The catalog in that scanner was generated from
[i2cdevices.org][catalog].

[original]: https://github.com/bareboat-necessities/rust-modules/tree/4c0384f8f1a3ece5d89df26c84e11e00124339c2/rust-i2c-scan
[apt]: https://github.com/EmbarcOS/embarcos-repo-deb/blob/main/docs/debian-apt-setup.md
[catalog]: https://i2cdevices.org/devices
[i2cdetect]: https://manpages.debian.org/trixie/i2c-tools/i2cdetect.8.en.html
