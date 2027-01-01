# BEGIN 53NNES GPIO v1
# Run once from qcom-post-boot. Never change the vendor script's environment.
(
    PATH=/system/bin
    cd /sys/class/gpio || exit 1
    [ "$(cat gpiochip902/label)" = msm_tlmm_gpio ] || exit 1
    [ "$(cat gpiochip902/ngpio)" = 122 ] || exit 1

    # Android assigns the app's UID as its primary group. Resolve it again
    # after every boot, so an uninstalled app doesn't leave a hardcoded ID.
    app_group=
    while read -r package number rest; do
        if [ "$package" = org.dragonnes.menu ]; then
            app_group=$number
            break
        fi
    done < /data/system/packages.list
    case "$app_group" in
        1[0-9][0-9][0-9][0-9]) ;;
        '') exit 0 ;;
        *) exit 1 ;;
    esac

    # Never take over a GPIO already claimed by another driver. On failure
    # release only the pins exported in this invocation. Never drive an output.
    owned=
    trap 'for n in $owned; do echo "$n" > unexport; done' 0
    for n in 926 930 938 914 915 971 937 936; do
        [ ! -e "gpio$n" ] || exit 1
        echo "$n" > export || exit 1
        owned="$owned $n"
        echo in > "gpio$n/direction" || exit 1
        [ "$(cat "gpio$n/direction")" = in ] || exit 1
        chmod 0440 "gpio$n/value" || exit 1
        chown "0:$app_group" "gpio$n/value" || exit 1
    done
    trap - 0
    log -t NESpad "GPIO inputs configured" || :
) || /system/bin/log -t NESpad "Could not configure GPIO inputs" || :
# END 53NNES GPIO v1
