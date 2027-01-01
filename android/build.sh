#!/bin/bash
# Build the shared emulator for the 410c. This command does not touch the board.
set -euo pipefail
cd "$(dirname "$0")"
root="$PWD"
case "$root" in *" "*) echo 'ndk-build requires a checkout path without spaces.'; exit 1;; esac
export ANDROID_HOME="${ANDROID_HOME:-${ANDROID_SDK_ROOT:-$HOME/Library/Android/sdk}}"
export ANDROID_SDK_ROOT="$ANDROID_HOME"
studio="/Applications/Android Studio.app/Contents/jbr/Contents/Home"
found_java=0
for candidate in "${JAVA_HOME:-}" "$studio" "$(/usr/libexec/java_home -v 21 2>/dev/null || true)" "$(/usr/libexec/java_home -v 17 2>/dev/null || true)"; do
    if [ -z "$candidate" ] || [ ! -x "$candidate/bin/javac" ]; then continue; fi
    major="$("$candidate/bin/javac" -version 2>&1 | awk '/^javac /{print $2}' | cut -d. -f1)"
    case "$major" in
        17|18|19|20|21|22|23) export JAVA_HOME="$candidate"; found_java=1; break;;
    esac
done
if [ "$found_java" = 0 ]; then
    echo 'Gradle 8.11.1 needs a compatible JDK. Install a JDK 21 for macOS ARM64, then rerun this command.'; exit 1
fi
export PATH="$JAVA_HOME/bin:$PATH"
echo "Using Java $major"
ndk="$ANDROID_HOME/ndk/27.0.12077973"
sdkmanager="$ANDROID_HOME/cmdline-tools/latest/bin/sdkmanager"
if [ ! -x "$ndk/ndk-build" ] || [ ! -f "$ANDROID_HOME/platforms/android-35/android.jar" ] || [ ! -x "$ANDROID_HOME/build-tools/35.0.0/aapt2" ]; then
    if [ ! -x "$sdkmanager" ]; then
        echo "In Android Studio > SDK Manager > SDK Tools, install Android SDK Command-line Tools (latest)."
        echo "SDK path checked: $ANDROID_HOME"; exit 1
    fi
    echo 'Requesting SDK 35, Build Tools 35.0.0 and NDK 27.0.12077973. Review any license prompts.'
    "$sdkmanager" --sdk_root="$ANDROID_HOME" 'platforms;android-35' 'build-tools;35.0.0' 'ndk;27.0.12077973'
fi
[ -x "$ndk/ndk-build" ] || { echo 'NDK missing. Check SDK Manager.'; exit 1; }
mkdir -p vendor out
fetch_checked() {
    local url="$1" file="$2" sha="$3"
    if [ ! -f "$file" ]; then
        curl -fL --proto '=https' --proto-redir '=https' --retry 2 "$url" -o "$file.part"
        printf '%s  %s\n' "$sha" "$file.part" | shasum -a 256 -c -
        mv "$file.part" "$file"
    else
        printf '%s  %s\n' "$sha" "$file" | shasum -a 256 -c -
    fi
}
fetch_checked https://www.libsdl.org/release/SDL2-2.32.10.tar.gz vendor/SDL2.tar.gz 5f5993c530f084535c65a6879e9b26ad441169b3e25d789d83287040a9ca5165
fetch_checked https://services.gradle.org/distributions/gradle-8.11.1-bin.zip vendor/gradle.zip f397b287023acdba1e9f6fc5ea72d22dd63669d59ed4a289a29b1a76eee151c6
if [ ! -e vendor/.sdl-ready ]; then tar -xzf vendor/SDL2.tar.gz -C vendor; touch vendor/.sdl-ready; fi
if [ ! -e vendor/.gradle-ready ]; then unzip -oq vendor/gradle.zip -d vendor; touch vendor/.gradle-ready; fi
"$ndk/ndk-build" -j4 NDK_PROJECT_PATH="$root" APP_BUILD_SCRIPT="$root/native/Android.mk" \
    NDK_APPLICATION_MK="$root/native/Application.mk" NDK_OUT="$root/out/obj" NDK_LIBS_OUT="$root/out/libs"
# Stage only app libraries. The optional GPIO helper stays outside the APK.
mkdir -p out/jniLibs/arm64-v8a
cp out/libs/arm64-v8a/lib{main,SDL2}.so out/jniLibs/arm64-v8a/
vendor/gradle-8.11.1/bin/gradle --no-daemon :app:assembleDebug
apk=app/build/outputs/apk/debug/app-debug.apk
for f in lib/arm64-v8a/libSDL2.so lib/arm64-v8a/libmain.so; do
    unzip -Z1 "$apk" | grep -Fx "$f" >/dev/null
done
"$ANDROID_HOME/build-tools/35.0.0/apksigner" verify --min-sdk-version 22 "$apk"
echo "Built and verified APK signature for API 22: $root/$apk"
