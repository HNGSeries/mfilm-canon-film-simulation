#!/usr/bin/env bash
# M-Film for the PowerShots in the browser (mfilm.app): site/fos/ps/, a program for each of the ten cameras,
# with the data they share. build.sh runs it.
#   ml-dev/filmos/web/ps.sh [out dir] [camera ...]          default: site/fos/ps, all ten
#
# Their film OS is this repository's, at the revision that M-Film's CHDK repository was made on, with the changes
# in chdk/core there: the same sources, patch and settings as on the cameras (chdk/build_core.sh). ps.c is the port.
# MFILM_CHDK: a clone of that repository. Without it CHDK_REV is fetched from GitHub, where it is public.
set -euo pipefail
CHDK_REV=f6735b2                # github.com/HNGSeries/mfilm-canon-film-simulation-CHDK: what the page plays
CHDK_URL=https://github.com/HNGSeries/mfilm-canon-film-simulation-CHDK
HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$HERE/../../.." && pwd)
OUT=$(realpath -m "${1:-$ROOT/site/fos/ps}")
SYSROOT=${WASI_SYSROOT:-/usr}
CC=${CC:-clang}
W="$HERE/out/ps"
rm -rf "$W"
mkdir -p "$W/src" "$OUT/lang"

if [ -z "${MFILM_CHDK:-}" ]; then
    MFILM_CHDK="$W/repo"
    git clone -q --filter=blob:none --no-checkout "$CHDK_URL" "$MFILM_CHDK"
fi
mkdir -p "$W/chdk"
git -C "$MFILM_CHDK" archive "$CHDK_REV" chdk src | tar -x -C "$W/chdk"
CORE="$W/chdk/chdk/core"
FOS_REV=$(sed -n 's/^FOS_REV=\([0-9a-f]*\).*/\1/p' "$W/chdk/chdk/build_core.sh")
git -C "$ROOT" cat-file -e "$FOS_REV^{commit}" 2>/dev/null || git -C "$ROOT" fetch -q --depth 1 origin "$FOS_REV"
git -C "$ROOT" archive "$FOS_REV" ml-dev/filmos ml-dev/films | tar -x -C "$W/src"
patch -s -d "$W/src/ml-dev" -p1 --no-backup-if-mismatch < "$CORE/filmos.patch"
FOS="$W/src/ml-dev/filmos"

# the card's data, as chdk/build_core.sh makes it. The page has one set of fonts, films, canisters and colour tables
# (by a film's place) for all cameras, in ../. When this repository's fonts or canisters have moved on, these
# cameras get their own (ps/camera.js reads OWN.json); the films must be the same, for the tables are theirs
gcc -O2 -w -I"$FOS" -o "$W/fontblob" "$FOS/tools/fontblob.c"
"$W/fontblob" "$W/FOSFONT.BIN"
python3 "$FOS/tools/genfilms.py" "$W/FOSFILMS.BIN" >/dev/null
cp "$FOS/cans/FOSCANS.BIN" "$W/"
cmp "$W/FOSFILMS.BIN" "$OUT/../FOSFILMS.BIN" || {
    echo "ps.sh: the films here are not the PowerShots' any more: release those with the same films, then CHDK_REV"; exit 1; }
own=""
for f in FOSFONT FOSCANS; do
    rm -f "$OUT/$f.BIN"
    cmp -s "$W/$f.BIN" "$OUT/../$f.BIN" || { cp "$W/$f.BIN" "$OUT/"; own="$own${own:+, }\"$f.BIN\""; }
done
echo "[$own]" > "$OUT/OWN.json"
cp "$CORE/covers/FOSCOVER.BIN" "$OUT/"
cp "$FOS"/lang/pack/*.BIN "$OUT/lang/"

# the shutter: a CR2 as the PowerShots write it
WASM="--target=wasm32-wasi --sysroot=$SYSROOT -O2 -std=gnu11 -w"
# the page's frames are a quarter of the sensor each way, so the light starts a quarter as far in, not at the
# sensor's own column (shot->lit): a black strip down the left of every print otherwise
sed -i 's/(shot ? shot->lit : \(CROP_L - 12 \* RAW_W \/ 5280\))/(\1)/' "$FOS/sim/tools/mkcr2.c"
! grep -q 'shot->lit' "$FOS/sim/tools/mkcr2.c" || { echo "ps.sh: mkcr2.c has changed: see shot->lit"; exit 1; }
$CC $WASM -o "$W/mkcr2.wasm" "$FOS/sim/tools/mkcr2.c" -lm
wasm-opt -O2 "$W/mkcr2.wasm" -o "$OUT/mkcr2.wasm"

SRC="$HERE/ps.c"
for s in gfx film ui shelf spr pages hud print dark dev lab looks jpeg lang; do SRC="$SRC $FOS/fos_$s.c"; done
for s in eos_pages eos_dark touch tfont dial lite lens; do SRC="$SRC $CORE/fos_$s.c"; done
compile() {     # camera, stage, source
    mkdir -p "$W/$1"
    $CC $WASM -DFOS_POWERSHOT -DFOS_LOWMEM "-DCAMERA_$1=1" "-DMF_STAGE=\"$2\"" -I"$FOS" -I"$CORE" -I"$W/chdk/src" \
        -c -o "$W/$1/$(basename "$3" .c).o" "$3"
}
link() {
    $CC $WASM -mexec-model=reactor -Wl,--gc-sections -Wl,-z,stack-size=1048576 -o "$W/$1.raw.wasm" "$W/$1"/*.o -lm
    # fos_port_sleep and a file the page still has to fetch wait on the page (build.sh)
    wasm-opt -O2 --asyncify --pass-arg=asyncify-imports@web.sleep,web.need "$W/$1.raw.wasm" -o "$OUT/$1.wasm"
}
export -f compile link
export CC WASM FOS CORE W HERE OUT
CAMS="${*:2}"
[ -n "$CAMS" ] || CAMS=$(python3 "$CORE/cameras.py")
for c in $CAMS; do
    stage=$(python3 "$CORE/cameras.py" "$c" stage)
    for s in $SRC; do echo "$c $stage $s"; done
done | xargs -P "$(nproc)" -L 1 bash -c 'compile "$@" || exit 255' _
printf '%s\n' $CAMS | xargs -P "$(nproc)" -n 1 bash -c 'link "$@" || exit 255' _
cp "$W/chdk/LICENSE" "$OUT/LICENSE.txt" 2>/dev/null || cp "$ROOT/LICENSE" "$OUT/LICENSE.txt"
ls -la "$OUT"
