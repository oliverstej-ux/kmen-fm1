#!/bin/sh
# the package for the FM-1: kmen/build/kmen.fwsc (needs JieLi's toolchain, see README.md; on macOS Docker or podman)
cd "$(dirname "$0")"; export X0X_FONTSET=terminus
exec python3 base/tools/build.py kmen "$@"
