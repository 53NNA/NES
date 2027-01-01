# Sourced by device.sh. Use Android 5.1's own Home preference screen.
home_row() {
    python3 -c '
import re, sys, xml.etree.ElementTree as ET
try:
    root = ET.fromstring(sys.stdin.buffer.read())
except ET.ParseError:
    sys.exit(1)
rows = []
for node in root.iter("node"):
    a = node.attrib
    if (a.get("package") != "com.android.settings" or a.get("text") != "53NNES"
            or a.get("enabled") != "true"):
        continue
    bounds = re.fullmatch(r"\[(\d+),(\d+)\]\[(\d+),(\d+)\]", a.get("bounds",""))
    if bounds:
        x,y,r,b = map(int, bounds.groups())
        if x<r and y<b:
            rows.append(((x+r)//2,(y+b)//2))
if len(rows)!=1:
    sys.exit(1)
print(*rows[0])'
}

set_console_home() {
    local mode=enable result pos file i
    if [ "$1" = home-off ]; then mode=disable; fi
    if [ "$mode" = enable ]; then command -v python3 >/dev/null || {
        echo 'Python 3 is needed on the Mac to locate the Home setting.' >&2; return 1;
    }; fi
    if ! board shell id | grep -q 'uid=0('; then
        trap 'board unroot || echo "Restart the board to end the root ADB session." >&2' EXIT
        board root
        board wait-for-device
        board shell id | grep -q 'uid=0(' || { echo 'ADB root unavailable.' >&2; return 1; }
    fi
    result="$(board shell pm "$mode" "$package/.HomeActivity" | tr -d '\r')"
    echo "$result"
    [[ "$result" == *"new state: ${mode}d"* ]] || return 1
    board shell input keyevent 224
    if [ "$mode" = disable ]; then
        board shell input keyevent 3
        echo '53NNES Home disabled. The original boot receiver is still available.'
        return
    fi
    # Never assume a particular monitor resolution or ordering of launchers.
    result="$(board shell am start --user 0 -W -a android.settings.HOME_SETTINGS | tr -d '\r')"
    echo "$result"
    [[ "$result" == *"Status: ok"* && "$result" == *"Activity: com.android.settings/"* ]] ||
        { echo 'Home settings did not open. No taps sent.' >&2; return 1; }
    file="/data/local/tmp/nes53-home-$$.xml"
    pos=
    for i in 1 2 3; do
        board shell rm -f "$file"
        board shell uiautomator dump "$file" >/dev/null
        pos="$(board exec-out cat "$file" | home_row)" || pos=
        board shell rm -f "$file"
        if [[ "$pos" =~ ^[0-9]+[[:space:]][0-9]+$ ]]; then break; fi
        sleep 1
    done
    if [ -z "$pos" ]; then
        echo 'No unique 53NNES row. Select it in Settings > Home, or run ./android/device.sh home-off.' >&2
        return 1
    fi
    if ! board shell dumpsys window windows | grep 'mCurrentFocus=' | grep -F 'com.android.settings/' >/dev/null; then
        echo 'Settings lost focus. No taps sent.' >&2
        return 1
    fi
    board shell input tap "${pos% *}" "${pos#* }"
    sleep 1
    result="$(board shell am start --user 0 -W -a android.intent.action.MAIN -c android.intent.category.HOME | tr -d '\r')"
    echo "$result"
    if [[ "$result" != *"Activity: $package/.HomeActivity"* ]]; then
        echo 'Could not confirm the Home activity. Check Settings > Home.' >&2
        return 1
    fi
    echo '53NNES selected as Home. Reboot once to check the transition.'
}
