# Sourced by device.sh, which selects one ADB serial before any operation.
# This installer is specific to the stock Android image of the DragonBoard.
post=/system/etc/init.qcom.post_boot.sh
backup=$post.nes53-original
stage=$post.nes53-new
block=/dev/block/bootdevice/by-name/system
fingerprint='Android/msm8916_64/msm8916_64:5.1.1/LMY47V/90:userdebug/test-keys'

die() { echo "$*" >&2; exit 1; }
# Android 5's shell doesn't report remote exit codes. Check a positive reply.
remote() { board shell "$1" </dev/null | tr -d '\r'; }
confirmed() {
    local response
    response="$(remote "( $1 ) && echo NES53_OK")" || return 1
    if [ "${response##*$'\n'}" != NES53_OK ]; then
        echo "$response" >&2
        return 1
    fi
}
require_board() {
    [ "$(remote 'getprop ro.build.fingerprint')" = "$fingerprint" ] ||
        die 'Automatic GPIO requires the DragonBoard 410c LMY47V build 90.'
    [ "$(remote 'getprop sys.boot_completed')" = 1 ] || die 'Wait for Android to finish booting.'
    [ "$(remote 'getprop init.svc.qcom-post-boot')" = stopped ] ||
        die 'Qualcomm post-boot service missing or still running.'
    [ "$(remote 'cat /sys/class/gpio/gpiochip902/label')" = msm_tlmm_gpio ] &&
        [ "$(remote 'cat /sys/class/gpio/gpiochip902/ngpio')" = 122 ] ||
        die 'GPIO controller mismatch.'
}
system_mode() {
    remote 'cat /proc/mounts' | awk -v src="$block" '$1==src && $2=="/system" && $3=="ext4" {split($4,a,","); print a[1]}'
}
remount() {
    confirmed "mount -t ext4 -o remount,$1 $block /system" &&
        [ "$(system_mode)" = "$1" ]
}
restore_mount=no
restore_adb=no
scratch=
finish_setup() {
    local status=$?
    trap - EXIT HUP INT TERM
    set +e
    if [ "$restore_mount" = yes ]; then
        if [ "$(system_mode)" = rw ]; then
            confirmed "rm -f $stage && sync"
            remount ro
        fi
        if [ "$(system_mode)" != ro ]; then
            echo 'Could not verify /system returned to read-only. Reconnect and reboot the board.' >&2
            status=1
        fi
    fi
    if [ "$restore_adb" = yes ]; then
        board unroot || status=1
        board wait-for-device || status=1
    fi
    if [ -n "$scratch" ]; then rm -rf "$scratch"; fi
    exit "$status"
}
root_session() {
    trap finish_setup EXIT
    trap 'exit 1' HUP INT TERM
    scratch="$(mktemp -d "${TMPDIR:-/tmp}/nes53.XXXXXXXX")"
    if [[ "$(remote id)" != uid=0\(* ]]; then
        restore_adb=yes
        board root
        board wait-for-device
    fi
    [[ "$(remote id)" = uid=0\(* ]] || die 'This board needs a root-capable debug ADB session.'
}
read_back() {
    board pull "$1" "$2" >/dev/null
    [ -s "$2" ] || die "Cannot read $1"
}
verify_copy() {
    read_back "$1" "$scratch/readback"
    cmp -s "$scratch/readback" "$2" || die "Verification failed for $1"
}
configure_boot() {
    local action="$1" saved=no
    require_board
    root_session
    [ "$(system_mode)" = ro ] || die 'Expected the stock read-only ext4 /system mount.'
    if [ "$action" = install ]; then
        [ "$(remote getenforce)" = Permissive ] ||
            die 'Unexpected security policy. Leaving it unchanged.'
        confirmed 'test -r /data/system/packages.list && test -d /data/data/org.dragonnes.menu' ||
            die 'Install the emulator first.'
    fi
    confirmed "test -f $post && test ! -L $post && test ! -e $stage && test ! -L $stage && test ! -L $backup" ||
        die 'Unexpected boot files. No system files changed.'
    remote 'cat /init.qcom.rc /init.rc' > "$scratch/init"
    awk '
        $1=="service" {q=($2=="qcom-post-boot" && $3=="/system/bin/sh" && $4=="/system/etc/init.qcom.post_boot.sh")}
        q && $1=="user" && $2=="root" {found=1}
        END {exit !found}
    ' "$scratch/init" || die 'Expected root post-boot script was not found.'
    read_back "$post" "$scratch/current"
    local backup_state
    backup_state="$(remote "if [ -f $backup ]; then echo present; elif [ ! -e $backup ]; then echo absent; fi")"
    case "$backup_state" in present|absent) ;; *) die 'Cannot establish backup status.' ;; esac
    if [ "$backup_state" = present ]; then
        read_back "$backup" "$scratch/original"
        saved=yes
    else
        cp "$scratch/current" "$scratch/original"
    fi
    [ "$(wc -c < "$scratch/original" | tr -d ' ')" = 72084 ] ||
        die 'Unexpected Qualcomm script size. Refusing to overwrite it.'
    if grep -q 'BEGIN 53NNES' "$scratch/original"; then die 'Invalid original backup.'; fi
    # Android launches this file via /system/bin/sh. Run our bounded setup
    # in a subshell first, then leave every original vendor byte intact.
    cat board/gpio-boot.sh "$scratch/original" > "$scratch/combined"
    if cmp -s "$scratch/current" "$scratch/combined"; then
        [ "$saved" = yes ] || die 'Missing original backup.'
        if [ "$action" = install ]; then echo 'Button setup already installed.'; return; fi
    elif ! cmp -s "$scratch/current" "$scratch/original"; then
        die 'The vendor script changed since installation. Refusing to overwrite it.'
    elif [ "$action" = remove ] && [ "$saved" = no ]; then
        echo 'No boot setup installed.'
        return
    fi

    restore_mount=yes
    remount rw || die 'Cannot remount /system. No verification or security policies were changed.'
    if [ "$action" = install ]; then
        if [ "$saved" = no ]; then
            confirmed "cp $post $backup && chmod 0644 $backup && sync" || die 'Backup failed.'
        fi
        verify_copy "$backup" "$scratch/original"
        board push "$scratch/combined" "$stage" >/dev/null
        confirmed "chown 0:0 $stage && chmod 0644 $stage && /system/bin/sh -n $stage && sync" ||
            die 'Staged script validation failed.'
        verify_copy "$stage" "$scratch/combined"
        verify_copy "$post" "$scratch/current"
        confirmed "mv $stage $post && restorecon $post && sync" ||
            die "Install incomplete. The original is in $backup. Run ./android/device.sh buttons-remove."
        verify_copy "$post" "$scratch/combined"
        echo "Button setup installed. Backup: $backup"
        echo 'Reboot once to activate. After that, leave USB disconnected for play.'
    else
        verify_copy "$backup" "$scratch/original"
        verify_copy "$post" "$scratch/current"
        confirmed "mv $backup $post && restorecon $post && sync" || die 'Restore failed.'
        verify_copy "$post" "$scratch/original"
        echo 'Original vendor script restored. Reboot once to release the pins.'
    fi
}
buttons_status() {
    local pid
    pid="$(remote ps | awk '$NF=="org.dragonnes.menu" {print $2; exit}')"
    [ -n "$pid" ] || return 1
    board logcat -d -s NESpad | tr -d '\r' | awk -v pid="$pid" '
        $0 ~ ("NESpad[(] *" pid "[)]") || $3==pid || $2==pid {
            if (/8 inputs ready/) ready=1
            if (/Waiting for GPIO|Input read failed/) ready=0
        }
        END {exit !ready}
    ' || return 1
    echo "Emulator running with 8 GPIO inputs ready (PID $pid)."
}
boot_test() {
    local old now i
    require_board
    old="$(remote 'cat /proc/sys/kernel/random/boot_id')"
    [[ "$old" =~ ^[0-9a-fA-F-]{36}$ ]] || die 'Cannot read current boot ID.'
    echo 'Rebooting to verify app and GPIO startup without manual input.'
    board reboot
    for ((i=0; i<90; ++i)); do
        sleep 2
        [ "$(board get-state 2>/dev/null || true)" = device ] || continue
        now="$(remote 'cat /proc/sys/kernel/random/boot_id' 2>/dev/null || true)"
        [[ "$now" =~ ^[0-9a-fA-F-]{36}$ && "$now" != "$old" ]] || continue
        [ "$(remote 'getprop sys.boot_completed' 2>/dev/null || true)" = 1 ] || continue
        if buttons_status; then echo 'New boot verified. You can unplug USB.'; return; fi
    done
    die 'Could not verify automatic startup. Keep USB connected and run ./android/device.sh logs.'
}
buttons_command() {
    case "$1" in
        buttons-preflight) require_board ;;
        buttons-install) configure_boot install ;;
        buttons-remove) configure_boot remove ;;
        buttons-reboot) boot_test ;;
        buttons-status) buttons_status || die 'No ready message for the current app. Run ./android/device.sh logs.' ;;
    esac
}
