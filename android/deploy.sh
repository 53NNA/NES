#!/bin/bash
# Build the current checkout and update one connected board on demand.
set -euo pipefail
cd "$(dirname "$0")"
roms=no
buttons=no
reboot=no
for arg in "$@"; do
    case "$arg" in
        --roms) roms=yes ;;
        --buttons) buttons=yes ;;
        --reboot) reboot=yes ;;
        *) echo 'Usage: ./android/deploy.sh [--roms] [--buttons [--reboot]]' >&2; exit 2 ;;
    esac
done
if [ "$reboot" = yes ] && [ "$buttons" != yes ]; then
    echo 'Use --reboot with --buttons for a full boot test.' >&2
    exit 2
fi
# Use the same board throughout the build even if the USB connection changes.
./device.sh check
if [ -z "${ANDROID_SERIAL:-}" ]; then
    ANDROID_SERIAL="$(./device.sh serial)"
    export ANDROID_SERIAL
fi
if [ "$buttons" = yes ]; then ./device.sh buttons-preflight; fi
./build.sh
if [ "$roms" = yes ]; then ./device.sh install --roms; else ./device.sh install; fi
if [ "$buttons" = yes ]; then
    ./device.sh buttons-install
    if [ "$reboot" = yes ]; then ./device.sh buttons-reboot; fi
fi
