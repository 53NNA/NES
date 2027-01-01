# 53NNES on Android

Run the commands below from the root of the Git checkout on your Mac. You can
keep using Bazel for desktop development. The Android build compiles the same
`src/*/*.cpp` files with the NDK. It substitutes `android/native/entry.cpp`
for the desktop entry point and gives the existing App the board's ROM and save
directories. If a new module requires additional libraries or a deeper directory,
update `android/native/Android.mk` as well as its Bazel target.

## First handheld installation

The optional `--buttons` flag is specific to the DragonBoard 410c running the
stock MSM8916 Android 5.1.1 LMY47V userdebug build 90. It temporarily uses root
ADB, writes a backup and updates Qualcomm's post-boot script on `/system`.
The `--reboot` flag restarts the board and checks the result. Use steady
power, save any progress and leave USB connected through verification.

1. Install Android Studio, Android SDK Platform-Tools (ADB) and the Android
   SDK Command-line Tools (latest).
   The build uses JDK 17 or 21, SDK Platform 35, Build Tools 35.0.0 and NDK
   27.0.12077973. It checks for these SDK packages and asks sdkmanager to
   install missing ones. Review any license prompts. The board runs Android
   5.1.1, so keep both the minimum Android API and the NDK platform at 22.
2. Use a checkout path without spaces. Put individual `.nes` files directly
   in the top-level `roms/` folder. Unzip archives first. The emulator starts with an empty menu
   if there are no games.
3. Boot the DragonBoard into Android and connect it over USB with debugging
   enabled. Check the HDMI screen for a prompt to authorize the Mac.
4. Set screen lock to None on this dedicated board. Wire all eight 1.8 V
   inputs with individual pull-ups. Release the buttons and run this from the
   repository root. The first build downloads Gradle, SDL2 and Android
   dependencies on the Mac. Use the same signing key for updates.

```sh
./android/deploy.sh --roms --buttons --reboot
```

Wait for **New boot verified**. The check requires a different Linux boot ID,
Android boot completion and a log entry from the running app after reading
all eight inputs. Press Up and Down to move the cursor and B to start a game.
Check the actual switches before unplugging USB. Future cold starts should
bring up the menu and buttons using just the power supply.

For an app-only installation with games, omit both `--buttons` and `--reboot`.
If the script prints zero ROMs copied, check the top-level `roms/` folder.
Games, saves and signing keys stay out of Git.

## Optional console Home screen

After deploying the app on the Android 5.1.1 board, connect the Mac over USB,
save your game and leave the board unlocked. Run `./android/device.sh home-on`.
This one-time command needs Python 3 on the Mac and a root-capable ADB session.
It enables only the optional 53NNES Home component and selects it through
Settings. If the layout is different, choose 53NNES manually in Settings > Home.

Android now opens a black fullscreen window while storage becomes available,
then starts the NES menu. The device splash and Android boot animation can
still appear. The Home button now returns to the emulator. Use
`adb shell am start --user 0 -a android.settings.SETTINGS` for Android settings.
Run `./android/device.sh home-off` to disable the optional Home component and
restore the normal launcher. Neither command removes the stock launcher or
changes the GPIO setup. Changes persist across reboots.

## Default startup on Android 5.1.1 (console Home off)

The installer opens the app once. On later boots the app starts after Android
broadcasts BOOT_COMPLETED, so you may briefly see the normal home screen. Set
the screen lock to None on this dedicated board. The activity keeps the screen
awake while visible. Home still returns to the stock launcher. To leave the
app via ADB, run `adb shell input keyevent 3`. If the app was force-stopped,
open it manually once to restore boot delivery.

To turn off automatic opening without uninstalling the app or losing saves,
run `adb shell pm disable org.dragonnes.menu/.BootReceiver` from a root ADB
session on this userdebug board. Use `pm enable` with the same component
to re-enable it. The APK runs as a normal application. It cannot export
the GPIO pins or access /dev/uinput on its own.

## Update on demand

Save your progress and return to the menu with Start + Select before updating.
Each install restarts the app. The build uses the **current working tree**,
including uncommitted changes. It never pulls, commits or pushes Git changes.

| Goal | Command |
|---|---|
| Install the local code and copy ROMs | `./android/deploy.sh --roms` |
| Build, install and relaunch the local code without copying ROMs | `./android/deploy.sh` |
| Fast-forward the current branch and deploy it | `git pull --ff-only && ./android/deploy.sh` |
| Copy ROMs and restart without compiling | `./android/device.sh sync` |
| Build without a board connected | `./android/build.sh` |
| Retry installing the last build | `./android/device.sh install` |
| Show launch diagnostics | `./android/device.sh logs` |

Use the fast-forward command from a clean checkout of the branch you want.
The APK is at `android/app/build/outputs/apk/debug/app-debug.apk`.
The debug application ID remains `org.dragonnes.menu`. Updates use
`adb install -r` and keep the app's private saves when signed with the same
key. Keep the Mac's debug keystore private and back it up securely. If another
developer gets a signing mismatch, deploy from the original Mac or arrange
a consistent signing key outside Git. Uninstalling or clearing data can erase
games and saves. No deployment step uninstalls the app.

Only --roms and sync copy games. They replace same-named files without
deleting others in `/sdcard/Android/data/org.dragonnes.menu/files/roms`.
This path uses the board's shared internal storage. No microSD card is required.

## Device selection and physical controls

The default is one authorized USB board. If the board identification check
fails, confirm the correct serial with `adb devices -l`, then run
`export ANDROID_SERIAL=your_board_serial`. This explicitly selects the target.
Use ADB to specify an absolute path to the adb executable if autodetection fails.
Use ANDROID_HOME for a custom Android SDK path.

### How automatic buttons work

During setup, the installer checks the firmware fingerprint, GPIO controller,
stock root service, SELinux mode and read-only system mount. It expects the
original 72,084-byte `/system/etc/init.qcom.post_boot.sh`. It saves a copy
with the suffix `.nes53-original`, stages and checks the new script, then
renames it into place and remounts the partition read-only. Reinstalling
the same setup is a no-op. It refuses unexpected changes. Do not interrupt
a system update. The installer does not change SELinux or verified boot.

At startup, `board/gpio-boot.sh` runs once inside the Qualcomm script.
It looks up the installed package's group and grants it read access to eight
GPIO value files. An unavailable pin aborts setup and releases only the pins
just exported. The original vendor code still runs. No permanent root daemon
is needed. The unprivileged app polls these files and sends SDL events
locally. A button held at boot is ignored until released. No ADB connection
is required during play. GPIO 927 (J8 pin 30) remains reserved for the display.

### Verify or undo

Run from the checkout used for installation, with the board connected.

| Goal | Command |
|---|---|
| Check the running app's GPIO readiness | `./android/device.sh buttons-status` |
| Reboot and repeat the boot test | `./android/device.sh buttons-reboot` |
| View app and input logs | `./android/device.sh logs` |
| Restore the original post-boot script | `./android/device.sh buttons-remove` |

Reboot once after removal to release the pins. This leaves the app and saves
installed. If verification times out, check the logs for `NESpad`, confirm the
board is unlocked and check USB authorization. If any input reads held, check
the pull-ups. A ready message verifies readable inputs, not the wiring of
each switch.

### Manual mode without system changes

Before provisioning automatic buttons, or after removal and reboot, the
standalone helper can test the wiring. In a root ADB session, use
`./android/device.sh --test` for raw transitions. Stop the test before using
`./android/device.sh --play` or `./android/device.sh --unplug` for a temporary
system-wide virtual keyboard. Do not start the helper when the automatic
setup owns the pins.
