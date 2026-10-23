#!/usr/bin/env bash
# Android build -> android/app/build/outputs/apk/{release,debug}/
#
# Usage: scripts/android/build.sh [release|debug] [--clean] [--abi <abi>] \
#                                  [extra gradle args...]
#
# Needs: a JDK, the Android SDK (platform 36 is what app/build.gradle asks
# for), and NDK 29.0.14206865 (the version build.gradle pins). The native build
# is self-contained: android/CMakeLists.txt generates ui_min_text_size.gen.h
# with a host-compiled tool when no desktop build tree is present, so this
# script does NOT require scripts/linux/build.sh or scripts/windows/build.bat
# to have run first.
#
# SDK discovery: $ANDROID_HOME, then $ANDROID_SDK_ROOT, then android/local.properties
# (created from the env var when missing; it is gitignored).
#
# Examples:
#   scripts/android/build.sh                       # Release, all ABIs
#   scripts/android/build.sh --abi arm64-v8a       # Release, one device
#   scripts/android/build.sh debug --clean         # debug APK, fresh native tree
set -euo pipefail
cd "$(dirname "$0")/../.."

BUILD_TYPE=Release
CLEAN=0
ABI=""
GRADLE_ARGS=()

while [[ $# -gt 0 ]]; do
    case "$1" in
        debug|--debug)     BUILD_TYPE=Debug ;;
        release|--release) BUILD_TYPE=Release ;;
        --clean)           CLEAN=1 ;;
        --abi)
            if [[ $# -lt 2 ]]; then
                echo "error: --abi needs a value (e.g. arm64-v8a)" >&2
                exit 2
            fi
            ABI="$2"
            shift
            ;;
        --abi=*)           ABI="${1#--abi=}" ;;
        *)                 GRADLE_ARGS+=("$1") ;;
    esac
    shift
done

git submodule update --init --recursive

SDK="${ANDROID_HOME:-${ANDROID_SDK_ROOT:-}}"
if [[ -z "$SDK" && -f android/local.properties ]]; then
    SDK="$(sed -n 's/^sdk\.dir=//p' android/local.properties | head -n1)"
fi
if [[ -z "$SDK" ]]; then
    echo "error: Android SDK not found. Set ANDROID_HOME or ANDROID_SDK_ROOT." >&2
    exit 2
fi
if [[ ! -d "$SDK" ]]; then
    echo "error: Android SDK directory does not exist: $SDK" >&2
    exit 2
fi
if [[ ! -f android/local.properties ]]; then
    printf 'sdk.dir=%s\n' "$SDK" > android/local.properties
fi
if [[ ! -d "$SDK/ndk/29.0.14206865" ]]; then
    echo "note: NDK 29.0.14206865 is not installed; Gradle will try to fetch it." >&2
fi

TASK="assemble${BUILD_TYPE}"
GRADLE_ARGS+=(":app:${TASK}")
[[ -n "$ABI" ]] && GRADLE_ARGS+=("-PwhisperAbis=${ABI}")

cd android

if [[ "$CLEAN" -eq 1 ]]; then
    echo "Cleaning Gradle and native build directories..."
    rm -rf app/.cxx app/build build
    ./gradlew clean
fi

echo "Running ./gradlew --console=plain ${GRADLE_ARGS[*]}"
./gradlew --console=plain "${GRADLE_ARGS[@]}"

echo
echo "APKs:"
find app/build/outputs/apk -name '*.apk' -printf '  %p\n' 2>/dev/null || true
