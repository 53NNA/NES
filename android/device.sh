#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
sdk="${ANDROID_HOME:-${ANDROID_SDK_ROOT:-$HOME/Library/Android/sdk}}"
adb="${ADB:-$sdk/platform-tools/adb}"
if [ -z "${ADB:-}" ] && [ ! -x "$adb" ]; then
    adb="$(command -v adb || echo "$HOME/Downloads/platform-tools/adb")"
fi
if [ ! -x "$adb" ]; then
    echo "Set ADB to the absolute path to your adb executable." >&2
    exit 1
fi
# Use an explicit selection or require a single USB device. Ignore emulators.
if [ -n "${ANDROID_SERIAL:-}" ]; then
    serial="$ANDROID_SERIAL"
else
    serial="$("$adb" -d get-serialno 2>/dev/null || true)"
fi
board() { "$adb" -s "$serial" "$@"; }
if [ -z "$serial" ] || [ "$(board get-state 2>/dev/null || true)" != device ]; then
    "$adb" devices
    echo 'Connect one authorized USB board or set ANDROID_SERIAL to its serial.' >&2
    exit 1
fi
package=org.dragonnes.menu
roms="/sdcard/Android/data/$package/files/roms"
apk=app/build/outputs/apk/debug/app-debug.apk
# The stock Android build identifies this development board as msm8916.
# For custom images, explicitly select the target rather than guessing.
if [ -z "${ANDROID_SERIAL:-}" ]; then
    platform="$(board shell getprop ro.board.platform | tr -d '\r')"
    case "$platform" in
        msm8916|apq8016|apq8016e) ;;
        *) echo "Unexpected board platform '$platform'. Check adb devices -l and set ANDROID_SERIAL explicitly." >&2; exit 1 ;;
    esac
fi
launch() {
    local result
    result="$(board shell am start -W -S -n "$package/.GameActivity")"
    printf '%s\n' "$result"
    if grep -Eq 'Error:|Error type|Exception|Status: (timeout|error)' <<<"$result"; then exit 1; fi
}
sync_roms() {
    local f count=0
    board shell mkdir -p "$roms"
    for f in ../roms/*.[nN][eE][sS]; do
        [ -f "$f" ] && [ ! -L "$f" ] || continue
        board push "$f" "$roms/${f##*/}"
        count=$((count + 1))
    done
    echo "Copied $count ROMs. Existing files with other names were left in place."
}
case "${1:-}" in
    home-on|home-off)
        source home.sh
        set_console_home "$1" ;;
    serial) printf '%s\n' "$serial" ;;
    buttons-preflight|buttons-install|buttons-remove|buttons-status|buttons-reboot)
        # Reuse the already selected ADB transport.
        source board/setup.sh
        buttons_command "$1" ;;
    check) echo "Authorized board: $serial" ;;
    install)
        [ -f "$apk" ] || { echo 'Build first with ./android/build.sh.' >&2; exit 1; }
        # Preserve private app data. Never uninstall on a signing mismatch.
        board install -r "$apk"
        if [ "${2:-}" = --roms ]; then sync_roms; fi
        launch ;;
    sync) sync_roms; launch ;;
    launch) launch ;;
    --unplug)
        board shell id | grep -q 'uid=0(' || { echo 'Run adb root and adb wait-for-device first.'; exit 1; }
        helper=/data/local/tmp/nes53-unplug
        board push out/libs/arm64-v8a/padinput "$helper"
        board shell chmod 700 "$helper"
        result="$(board shell "$helper" --unplug)"
        printf '%s\n' "$result"
        grep -q 'Buttons ready for unplugging' <<<"$result" ;;
    --test-a|--test|--play)
        board shell id | grep -q 'uid=0(' || { echo 'GPIO helper needs a root ADB session.'; exit 1; }
        board push out/libs/arm64-v8a/padinput /data/local/tmp/nes53-pad
        board shell chmod 700 /data/local/tmp/nes53-pad
        board shell /data/local/tmp/nes53-pad "$1" ;;
    logs) board logcat -d -s NEShome Menu53 NESpad NESperf SDL SDLActivity AndroidRuntime DEBUG libc ;;
    *) echo 'Choose home-on, home-off, check, install, sync, launch, logs, --test-a, --test, --play --unplug, buttons-status, buttons-remove or buttons-reboot.' >&2; exit 2 ;;
esac
