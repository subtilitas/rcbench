#!/usr/bin/env bash
# Build the panel simulator: the panel's UI (user interface) C code and the
# simulator's loop, compiled to WebAssembly with Emscripten.
#
# Usage: web/panel-sim/build.sh [--emsdk DIR | --fetch-emsdk DIR] [OUT_DIR]
#   --emsdk DIR        use the emsdk at DIR; its active SDK must be 7.0.5
#   --fetch-emsdk DIR  clone emsdk at tag 7.0.5 into DIR, then install and
#                      activate SDK 7.0.5 there; an emsdk already at DIR
#                      with 7.0.5 active is used as it is
#   OUT_DIR            where index.html, sim.js and sim.wasm go; default
#                      web/panel-sim/out
#
# Without either option: emcc on PATH, else the emsdk at $EMSDK or
# ~/tools/emsdk.  Every way checks that emcc reports 7.0.5 and says which
# emsdk it took.  Needs git and curl for --fetch-emsdk (emsdk's own
# download), and uv or python3 for the source list (tools/ui_sources.py).
# Works from a clean checkout: nothing else is generated first.
#
# SPDX-License-Identifier: MIT
set -euo pipefail
# One order of the objects at the link, whatever the caller's locale: the
# same sources give the same sim.wasm.
export LC_ALL=C

HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(cd "$HERE/../.." && pwd)"
OBJ="$HERE/build/obj"
# The Emscripten release the page is built with; pages.yml reads the number
# for the key of its cache.
EMSDK_VERSION=7.0.5
EMSDK_URL=https://github.com/emscripten-core/emsdk.git

GIVEN=""
FETCH=""
while [ $# -gt 0 ]; do
    case "$1" in
        --emsdk) GIVEN="$2"; shift 2 ;;
        --fetch-emsdk) FETCH="$2"; shift 2 ;;
        -h|--help) sed -n '2,20p' "$0"; exit 0 ;;
        *) break ;;
    esac
done
OUT="${1:-$HERE/out}"

# Load the emsdk at $1 into this shell.
use_emsdk() {
    if [ ! -f "$1/emsdk_env.sh" ]; then
        echo "build.sh: no emsdk at $1" >&2
        exit 1
    fi
    # shellcheck disable=SC1091
    source "$1/emsdk_env.sh" >/dev/null 2>&1
}

if [ -n "$FETCH" ]; then
    if [ ! -f "$FETCH/emsdk_env.sh" ]; then
        git clone --depth 1 --branch "$EMSDK_VERSION" "$EMSDK_URL" "$FETCH"
    fi
    if ! (use_emsdk "$FETCH" && emcc --version 2>/dev/null \
          | grep -q " $EMSDK_VERSION "); then
        "$FETCH/emsdk" install "$EMSDK_VERSION"
        "$FETCH/emsdk" activate "$EMSDK_VERSION" >/dev/null
    fi
    use_emsdk "$FETCH"
    FROM="emsdk at $FETCH (--fetch-emsdk)"
elif [ -n "$GIVEN" ]; then
    use_emsdk "$GIVEN"
    FROM="emsdk at $GIVEN (--emsdk)"
elif command -v emcc >/dev/null 2>&1; then
    FROM="emcc on PATH ($(command -v emcc))"
else
    use_emsdk "${EMSDK:-$HOME/tools/emsdk}"
    FROM="emsdk at ${EMSDK:-$HOME/tools/emsdk}"
fi
EMCC_VERSION="$(emcc --version | head -1)"
if ! printf '%s\n' "$EMCC_VERSION" | grep -q " $EMSDK_VERSION "; then
    echo "build.sh: $FROM reports: $EMCC_VERSION" >&2
    echo "build.sh: the page is built with Emscripten $EMSDK_VERSION;" \
         "use --fetch-emsdk DIR to get it" >&2
    exit 1
fi
echo "build.sh: Emscripten $EMSDK_VERSION, $FROM"

if command -v uv >/dev/null 2>&1; then
    PY=(uv run --no-project python)
elif command -v python3 >/dev/null 2>&1; then
    PY=(python3)
else
    echo "build.sh: needs uv or python3 for tools/ui_sources.py" >&2
    exit 1
fi

# The screens' sources and include folders, as the host renderers take
# them, then what the simulator's bench runs of the control task's modules.
list() {
    (cd "$REPO/tools" && "${PY[@]}" -c "import ui_sources as u; print('\n'.join($1))")
}
mapfile -t SOURCES < <(list 'u.SOURCES')
mapfile -t INCLUDES < <(list 'u.INCLUDES')
SOURCES+=(
    shared/safety/arming.c
    shared/safety/stop_latch.c
    shared/outputs/servo_link.c
    shared/outputs/servo_page.c
    shared/bench/log_cadence.c
    shared/safety/cmd_queue.c
    shared/bench/servo_source.c
    protocols/pdmini/pdmini.c
    test/host/fm_fake.c
    test/host/files_host_io.c
    web/panel-sim/sim_bench.c
    web/panel-sim/sim_supply.c
    web/panel-sim/sim_example.c
    web/panel-sim/sim_card.c
    web/panel-sim/sim_iomcu.c
    web/panel-sim/sim_plane.c
    web/panel-sim/sim_real.c
    web/panel-sim/sim_routes.c
    web/panel-sim/sim_scroll.c
    web/panel-sim/sim_scroll_files.c
    web/panel-sim/sim_scroll_logs.c
    web/panel-sim/sim_main.c
)

# As tools/render_ui.py: no fused multiply-add, so a pixel lands where the
# panel's build puts it; the touch injector's texts, as the panel's
# default build has them.
CFLAGS=(-O2 -ffp-contract=off -DRCBENCH_TOUCH_INJECTOR=1
        -Wall -Wextra -Wshadow -Wconversion -Wno-sign-conversion
        -Wno-unknown-attributes -Wno-missing-field-initializers
        -Wno-enum-enum-conversion)
for inc in "${INCLUDES[@]}"; do
    CFLAGS+=(-I "$REPO/$inc")
done
CFLAGS+=(-I "$HERE" -I "$REPO/test/host")

rm -rf "$OBJ"
mkdir -p "$OBJ" "$OUT" "$HERE/build/tmp"
# Emscripten's own temporary files stay in the build folder.
export TMPDIR="$HERE/build/tmp"
start=$(date +%s)
export REPO OBJ
printf '%s\n' "${CFLAGS[@]}" > "$HERE/build/cflags"
n=0
for src in "${SOURCES[@]}"; do
    n=$((n + 1))
    printf '%s %s\n' "$n" "$src"
done | xargs -P "$(getconf _NPROCESSORS_ONLN 2>/dev/null || echo 4)" -L1 \
    bash -c 'mapfile -t F < "$OBJ/../cflags";
             emcc "${F[@]}" -c "$REPO/$1" -o "$OBJ/$0-$(basename "$1" .c).o"'

# The oldest browsers this Emscripten builds for: Chrome 85 (Android's
# WebView as well), Firefox 79 and Safari 15.
BROWSERS=(-sMIN_CHROME_VERSION=85 -sMIN_FIREFOX_VERSION=79
          -sMIN_SAFARI_VERSION=150000)
emcc -O2 "${BROWSERS[@]}" "$OBJ"/*.o -o "$OUT/sim.js" -lm \
    -sENVIRONMENT=web \
    -sSTACK_SIZE=1MB \
    -sINITIAL_MEMORY=64MB \
    -sALLOW_MEMORY_GROWTH=0 \
    -sEXPORTED_FUNCTIONS=_sim_init,_sim_touch,_sim_wheel,_sim_frame,_sim_paint,_sim_rgba,_sim_set_lang,_sim_lang,_sim_routes,_sim_route,_sim_route_label,_sim_go,_sim_start,_sim_where,_sim_real,_sim_state \
    -sEXPORTED_RUNTIME_METHODS=HEAPU8,ccall,UTF8ToString
cp "$HERE/index.html" "$OUT/index.html"
end=$(date +%s)

echo "build.sh: ${#SOURCES[@]} sources in $((end - start)) s"
ls -l "$OUT"
