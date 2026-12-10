#!/usr/bin/env bash
# Builds PureParser for Web (Emscripten) and installs artifacts into webMain resources.
#
# Maintainer-only: requires emsdk (emcc on PATH or EMSDK env).
#
# Usage:
#   ./web/build_emscripten.sh
#   EMSDK=~/emsdk ./web/build_emscripten.sh

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "$SCRIPT_DIR/.." && pwd)"
WEB_OUT_DIR="$REPO_ROOT/PureParser/src/webMain/resources"

resolve_emcc() {
    if command -v emcc >/dev/null 2>&1; then
        return 0
    fi

    local emsdk_root="${EMSDK:-$HOME/.emsdk}"
    if [[ -f "$emsdk_root/emsdk_env.sh" ]]; then
        # shellcheck disable=SC1090
        source "$emsdk_root/emsdk_env.sh" >/dev/null 2>&1 || true
    fi

    if ! command -v emcc >/dev/null 2>&1; then
        echo "emcc not found. Install emsdk and run: source emsdk_env.sh" >&2
        exit 1
    fi
}

exported_functions='[
  "_pure_parser_config_set_default",
  "_pure_parser_init",
  "_pure_parser_reset",
  "_pure_parser_destroy",
  "_pure_parser_assign_var",
  "_pure_parser_discard_var",
  "_pure_parser_enable_alias",
  "_pure_parser_discard_alias",
  "_pure_parser_execute_ex",
  "_pure_result_free",
  "_malloc",
  "_free"
]'

resolve_emcc

mkdir -p "$WEB_OUT_DIR"

echo "Building PureParser wasm with Emscripten..."
build_module() {
  emcc \
  "$REPO_ROOT/cpp_src/PureScanner.cpp" \
  "$REPO_ROOT/cpp_src/PureParser.cpp" \
  "$REPO_ROOT/c_wrapper/pure_parser.cpp" \
  -I "$REPO_ROOT/cpp_src" \
  -I "$REPO_ROOT/c_wrapper" \
  -std=c++17 \
  -Oz -flto --closure 1 \
  -s ENVIRONMENT=web \
  -s FILESYSTEM=0 \
  -s MODULARIZE=1 \
  -s EXPORT_NAME=createPureParserModule \
  -s SINGLE_FILE="$1" \
  -s WASM_ASYNC_COMPILATION=0 \
  -s EXPORTED_FUNCTIONS="$exported_functions" \
  -s EXPORTED_RUNTIME_METHODS='["ccall","cwrap","UTF8ToString","stringToUTF8","lengthBytesUTF8","setValue","getValue"]' \
  -o "$2"
}

# Keep the standalone binary in sync with the embedded runtime.
tmp_dir="$(mktemp -d)"
trap 'rm -rf "$tmp_dir"' EXIT
build_module 0 "$tmp_dir/pure_parser.js"
build_module 1 "$WEB_OUT_DIR/pure_parser.js"
cp "$tmp_dir/pure_parser.wasm" "$WEB_OUT_DIR/pure_parser.wasm"

wasm_file="$WEB_OUT_DIR/pure_parser.wasm"
js_file="$WEB_OUT_DIR/pure_parser.js"

if [[ ! -f "$js_file" ]]; then
    echo "Expected output file was not produced." >&2
    exit 1
fi

if [[ -f "$wasm_file" ]]; then
  wasm_bytes="$(wc -c < "$wasm_file" | tr -d ' ')"
  gzip_bytes="$(gzip -c "$wasm_file" | wc -c | tr -d ' ')"
else
  wasm_bytes=0
  gzip_bytes=0
fi

js_bytes="$(wc -c < "$js_file" | tr -d ' ')"

echo "Installed $js_file ($js_bytes bytes)"
if [[ -f "$wasm_file" ]]; then
  echo "Installed $wasm_file ($wasm_bytes bytes, gzip $gzip_bytes bytes)"
else
  echo "Embedded wasm in $js_file (SINGLE_FILE build)"
fi

if (( wasm_bytes > 0 && wasm_bytes > 307200 )); then
    echo "ERROR: pure_parser.wasm exceeds CI hard limit (300 KB)." >&2
    exit 1
fi

if (( wasm_bytes > 0 && wasm_bytes > 256000 )); then
    echo "WARNING: pure_parser.wasm exceeds target (250 KB)." >&2
fi

if (( gzip_bytes > 0 && gzip_bytes > 81920 )); then
    echo "WARNING: gzip exceeds target (80 KB)." >&2
fi

if (( js_bytes > 30720 )); then
    echo "WARNING: JS glue exceeds target (30 KB)." >&2
fi
