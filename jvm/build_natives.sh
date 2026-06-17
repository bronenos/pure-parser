#!/usr/bin/env bash
# Builds JVM JNI shared libraries and copies them into jvmMain/resources/natives/.
#
# Usage:
#   ./jvm/build_natives.sh                 # host platform only
#   ./jvm/build_natives.sh macos-arm64     # explicit platform
#   ./jvm/build_natives.sh linux-x64 macos-arm64
#
# Supported platforms: linux-x64, macos-arm64, macos-x64, windows-x64

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "$SCRIPT_DIR/.." && pwd)"
OUT_BASE="$REPO_ROOT/PureParser/src/jvmMain/resources/natives"

detect_host_platform() {
    local os arch
    os="$(uname -s)"
    arch="$(uname -m)"
    case "$os" in
        Darwin)
            case "$arch" in
                arm64) echo "macos-arm64" ;;
                x86_64) echo "macos-x64" ;;
                *) echo "Unsupported macOS architecture: $arch" >&2; exit 1 ;;
            esac
            ;;
        Linux)
            case "$arch" in
                x86_64) echo "linux-x64" ;;
                *) echo "Unsupported Linux architecture: $arch" >&2; exit 1 ;;
            esac
            ;;
        MINGW*|MSYS*|CYGWIN*)
            case "$arch" in
                x86_64) echo "windows-x64" ;;
                *) echo "Unsupported Windows architecture: $arch" >&2; exit 1 ;;
            esac
            ;;
        *)
            echo "Unsupported host OS: $os" >&2
            exit 1
            ;;
    esac
}

library_name_for_platform() {
    case "$1" in
        windows-x64) echo "pure_parser.dll" ;;
        macos-*) echo "libpure_parser.dylib" ;;
        linux-x64) echo "libpure_parser.so" ;;
        *) echo "Unsupported platform: $1" >&2; exit 1 ;;
    esac
}

resolve_java_home() {
    if [[ -n "${JAVA_HOME:-}" ]]; then
        echo "$JAVA_HOME"
        return
    fi

    if command -v /usr/libexec/java_home >/dev/null 2>&1; then
        /usr/libexec/java_home
        return
    fi

    echo "${JAVA_HOME:-}"
}

cmake_toolchain_args() {
    local platform="$1"
    case "$platform" in
        macos-arm64)
            echo -DCMAKE_OSX_ARCHITECTURES=arm64
            ;;
        macos-x64)
            echo -DCMAKE_OSX_ARCHITECTURES=x86_64
            ;;
        linux-x64)
            ;;
        windows-x64)
            echo -G "MinGW Makefiles"
            ;;
        *)
            echo "Unsupported platform: $platform" >&2
            exit 1
            ;;
    esac
}

build_platform() {
    local platform="$1"
    local host_platform
    host_platform="$(detect_host_platform)"

    if [[ "$platform" == "linux-x64" && "$host_platform" != "linux-x64" ]]; then
        echo "Skipping $platform on host $host_platform (build on Linux or via Docker)." >&2
        return 0
    fi
    if [[ "$platform" == "windows-x64" && "$host_platform" != "windows-x64" ]]; then
        echo "Skipping $platform on host $host_platform." >&2
        return 0
    fi

    local build_dir="$SCRIPT_DIR/build/$platform"
    local java_home
    java_home="$(resolve_java_home)"
    if [[ -z "$java_home" ]]; then
        echo "JAVA_HOME is not set and could not be detected." >&2
        exit 1
    fi

    echo "Building JVM native library for $platform..."
    mkdir -p "$build_dir"

    # shellcheck disable=SC2046
    cmake -S "$SCRIPT_DIR" -B "$build_dir" \
        -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_JAVA_HOME="$java_home" \
        $(cmake_toolchain_args "$platform")

    cmake --build "$build_dir" --config Release

    local lib_name
    lib_name="$(library_name_for_platform "$platform")"
    local built_lib="$build_dir/$lib_name"
    if [[ ! -f "$built_lib" ]]; then
        built_lib="$(find "$build_dir" -maxdepth 2 -name "$lib_name" -print -quit)"
    fi
    if [[ -z "$built_lib" || ! -f "$built_lib" ]]; then
        echo "Built library not found for $platform (expected $lib_name)." >&2
        exit 1
    fi

    local out_dir="$OUT_BASE/$platform"
    mkdir -p "$out_dir"
    cp "$built_lib" "$out_dir/$lib_name"
    echo "Installed $out_dir/$lib_name"
}

if [[ $# -eq 0 ]]; then
    set -- "$(detect_host_platform)"
fi

for platform in "$@"; do
    build_platform "$platform"
done
