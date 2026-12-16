#!/usr/bin/env bash
# Build the film-mode ML fork inside WSL (or any Linux) and collect the card
# files (autoexec.bin + ML/ folder, ready to copy to the card).
#
#   build_fork.sh                 EOS M          -> ml-dev/out/fork/
#   build_fork.sh 650D.104        another camera -> ml-dev/out/fork-650D.104/
#
# The film OS is a module on every camera (ML/modules/filmos.mo, loaded after
# boot): autoexec.bin keeps only Magic Lantern and three hooks, so it takes
# about as much of the camera's memory at power on as Magic Lantern alone
# (MEMORY.md). For trying things, not for release:
#   build_fork.sh 6D.116 --built-in
#                                 the film OS inside autoexec.bin, as every camera had it until 0.1.2 and
#                                 some until 0.1.6: ~210 KB more at boot, more than most cameras can give
#                                 -> ml-dev/out/fork-6D.116-builtin/
#   build_fork.sh 6D.116 --no-darkroom
#                                 without the in-camera darkroom -> ml-dev/out/fork-6D.116-nodark/
#
# The cameras are the folders under platform/ in magiclantern_simplified; the
# ones M-Film knows are listed in CAMERAS (ml-dev/cameras.txt).
set -euo pipefail

HERE="$(cd "$(dirname "$0")" && pwd)"
SRC="${ML_SRC:-$HOME/ml/magiclantern_simplified}"
PLAT="${1:-EOSM.202}"
NODARK=""
MODULE="--module"
for a in "${@:2}"; do
    case "$a" in
        --no-darkroom) NODARK="--no-darkroom" ;;
        --built-in)    MODULE="" ;;
        --module)      ;;               # what it does anyway (it was an option until 0.1.6)
        *) echo "unknown option $a"; exit 1 ;;
    esac
done
TAG="${NODARK:+-nodark}"
[ -n "$MODULE" ] || TAG="$TAG-builtin"
if [ "$PLAT" = "EOSM.202" ] && [ -z "$TAG" ]; then OUT="$HERE/out/fork"; else OUT="$HERE/out/fork-$PLAT$TAG"; fi
LOG="${LOG:-$HOME/ml/build_fork_$PLAT$TAG.log}"

# What the build needs besides the compiler, checked here rather than found
# missing after the long make:
#   rst2html (docutils)  the modules' help text (ML's modules/readme2modulestrings.py)
#   distutils            imported by that script: from Python 3.12 only setuptools has it
#   numpy                the films' colour tables (films/lut.py)
#   segno                the donation QR codes (filmos/tools/genqr.py)
#   zip, unzip           ML's make zips the card files (platform/Makefile), and they come out of it
# setup_wsl.sh installs them with apt: Ubuntu's own python3 has no pip, and pip
# won't install into it (PEP 668). In a venv, or the Python CI sets up, pip does.
APT=""
PIP=""
need() { APT="$APT $1"; PIP="$PIP${2:+ $2}"; }
command -v rst2html > /dev/null || command -v rst2html5 > /dev/null || command -v rst2html.py > /dev/null \
    || command -v rst2html5.py > /dev/null || need python3-docutils docutils
python3 -c "from distutils.spawn import find_executable" 2> /dev/null || need python3-setuptools setuptools
python3 -c "import numpy" 2> /dev/null || need python3-numpy numpy
python3 -c "import segno" 2> /dev/null || need python3-segno segno
command -v zip > /dev/null || need zip
command -v unzip > /dev/null || need unzip
if [ -n "$APT" ]; then
    echo "the build needs:$APT"
    echo "  on Ubuntu / WSL: sudo apt-get install$APT   (setup_wsl.sh installs them all)"
    if [ -n "$PIP" ]; then echo "  in a venv:       python3 -m pip install$PIP"; fi
    exit 1
fi

cp "$HERE"/fork/src/filmroll.{c,h} "$HERE"/fork/src/filmhook.c "$HERE"/filmos/fos*.{c,h} "$SRC/src/"
sed -i 's/\r$//' "$SRC"/src/filmroll.{c,h} "$SRC"/src/filmhook.c "$SRC"/src/fos*.{c,h}
# M-Film's version, one for the camera and the program (VERSION at the top of the repository)
VERSION=$(tr -d ' \r\n' < "$HERE/../VERSION")
printf '#define MFILM_VERSION "%s"\n' "$VERSION" > "$SRC/src/fos_version.h"
echo "M-Film $VERSION"
# this camera's own changes to Magic Lantern, where the base hasn't got them (fork/ml-patches/README.md).
# An earlier build in the same checkout leaves apply_fork.py's edits on shared files (boot-d45-am.c) and on
# platform/$PLAT/, which would block both git apply and its reverse check: step them back while checking.
PATCHES=("$HERE"/fork/ml-patches/"$PLAT"/*.patch)
if [ -e "${PATCHES[0]}" ]; then
    python3 "$HERE/fork/apply_fork.py" --undo "$SRC" "$PLAT"
    for P in "${PATCHES[@]}"; do
        if git -C "$SRC" apply --reverse --check "$P" 2> /dev/null; then
            echo "camera patch $(basename "$P"): already in the checkout"
        else
            git -C "$SRC" apply --whitespace=nowarn "$P" || { echo "camera patch $(basename "$P") doesn't apply to $SRC"; exit 1; }
            echo "camera patch $(basename "$P"): applied"
        fi
    done
fi
python3 "$HERE/fork/apply_fork.py" "$SRC" "$PLAT" $NODARK $MODULE

cd "$SRC/platform/$PLAT"
make clean >/dev/null
make -j"$(nproc)" FATAL_WARNINGS=y > "$LOG" 2>&1 || true
grep -E "error:|warning:" "$LOG" | grep -v "#warning FIXME" || true

ZIP=$(ls -t build/*.zip 2>/dev/null | head -1 || true)
if [ -z "$ZIP" ]; then
    echo "no zip produced, see $LOG; its end:"
    tail -60 "$LOG"
    exit 1
fi

# What autoexec.bin takes at boot: the camera gives ML everything from
# RESTARTSTART to the end of its bss out of Canon's own memory, and with too
# much it hangs at power on (card LED stays lit). The limit is known only
# where someone has found it on the camera (cameras.txt): on the EOS M,
# 727072 bytes is the largest build known to start (2026-10).
LIMIT=$(awk -v p="$PLAT" '$1 == p { print $3 }' "$HERE/cameras.txt")
RESTART=$(sed -n 's/^RESTARTSTART *= *//p' Makefile)
BSS_END=0x$(arm-none-eabi-nm build/magiclantern | awk '$3 == "_bss_end" { print $1 }')
USED=$((BSS_END - RESTART))
if [ -n "$LIMIT" ] && [ "$LIMIT" != "-" ]; then
    echo "ML takes $USED bytes at boot (limit $LIMIT)"
    if [ "$USED" -gt "$LIMIT" ]; then
        echo "TOO BIG: the camera may not start. Move code or data out of autoexec.bin."
        exit 1
    fi
else
    echo "ML takes $USED bytes at boot (no limit known for $PLAT yet: if the camera hangs at power on, it is too big)"
fi
mkdir -p "$HERE/out" && echo "$USED" > "$HERE/out/.size-$PLAT$TAG"

rm -rf "$OUT" && mkdir -p "$OUT"
(cd "$OUT" && unzip -q "$SRC/platform/$PLAT/$ZIP")
# modules that must never reach this camera's card (fork/ml-patches/<camera>/no-modules)
NOMOD="$HERE/fork/ml-patches/$PLAT/no-modules"
if [ -f "$NOMOD" ]; then
    for M in $(sed 's/#.*//' "$NOMOD"); do
        if [ -n "$(find "$OUT" -iname "$M.mo")" ]; then
            echo "$M.mo is in the card files, and must not be on a $PLAT ($NOMOD)"; exit 1
        fi
    done
fi

if [ -n "$MODULE" ]; then
    # the film OS as ML/modules/filmos.mo, built for this camera only (fork/module/Makefile)
    MOD="$SRC/modules/filmos"
    # every setting filmroll.c keeps must be in the module's list too, or the module forgets it at power off
    UNSAVED=$(comm -23 <(grep -o 'CONFIG_INT("filmroll\.[a-z_]*", *[a-z_]*' "$HERE/fork/src/filmroll.c" | sed 's/.*, *//' | sort) \
                       <(grep -o 'MODULE_CONFIG([a-z_]*)' "$HERE/fork/src/filmos_mod.h" | sed 's/MODULE_CONFIG(\(.*\))/\1/' | sort))
    if [ -n "$UNSAVED" ]; then
        echo "settings in filmroll.c missing from MODULE_CONFIGS in fork/src/filmos_mod.h:"; echo "$UNSAVED"; exit 1
    fi
    rm -rf "$MOD" && mkdir -p "$MOD"
    cp "$HERE"/fork/module/{Makefile,README.rst} "$HERE"/fork/src/filmroll.{c,h} "$HERE"/fork/src/filmos_mod.h \
       "$HERE"/filmos/fos*.{c,h} "$SRC"/src/fos_version.h "$MOD/"
    sed -i 's/\r$//' "$MOD"/*.c "$MOD"/*.h
    OBJS="filmroll.o fos_gfx.o fos_film.o fos_ui.o fos_shelf.o fos_pages.o fos_hud.o fos_print.o"
    if [ -n "$NODARK" ]; then OBJS="$OBJS fos_nodark.o"; else OBJS="$OBJS fos_dark.o fos_dev.o fos_lab.o fos_looks.o fos_jpeg.o"; fi
    make -C "$MOD" FILMOS_PLATFORM="$PLAT" FILMOS_OBJS="$OBJS" FATAL_WARNINGS=y >> "$LOG" 2>&1 || { tail -40 "$LOG"; echo "the film OS module didn't build, see $LOG"; exit 1; }
    # Only the module's entry points stay global: the loader refuses a module that defines a name
    # autoexec.bin already has (libgcc's helpers, pulled in with __powisf2).
    arm-none-eabi-objcopy --wildcard --keep-global-symbol='__module_*' \
        --keep-global-symbol=filmos_key_used --keep-global-symbol=filmos_menu_open \
        --keep-global-symbol=filmos_overlays "$MOD/build/filmos.mo"
    # libgcc's and libm's unwind tables: Magic Lantern's TCC crashes loading them, and the camera
    # hangs in its module loader with no film OS and no Modules tab (#46, #48). Nothing unwinds here.
    arm-none-eabi-objcopy --remove-section='.ARM.exidx*' --remove-section='.rel.ARM.exidx*' \
        --remove-section='.ARM.extab*' --remove-section='.rel.ARM.extab*' "$MOD/build/filmos.mo"
    if arm-none-eabi-readelf -SW "$MOD/build/filmos.mo" | grep -q "\.ARM\.ex"; then
        echo "the film OS module still has unwind tables, which the camera's loader can't load"; exit 1
    fi
    arm-none-eabi-readelf -sW "$MOD/build/filmos.mo" | awk '$5 == "GLOBAL" && $7 == "UND" {print $8}' | sort -u > "$MOD/build/filmos.dep"
    # every symbol the module needs must be in this camera's autoexec.bin, or the loader refuses it
    # the symbol file the camera's module loader reads (5D2_212.sym, t3_105.sym on the 1100D, EOSM2103.SYM on the EOS M2 ...)
    SYM="$OUT/ML/modules/$(cd "$SRC/platform/$PLAT/build" && find . -maxdepth 1 -iname '*.sym' -printf '%f\n' | grep -v '^magiclantern.sym$' | head -1)"
    [ -f "$SYM" ] || { echo "no symbol file for $PLAT in the card files"; exit 1; }
    MISSING=$(comm -23 <(sort -u "$MOD/build/filmos.dep") <(awk '{print $2}' "$SYM" | sort -u))
    if [ -n "$MISSING" ]; then
        echo "the film OS module needs symbols this camera's Magic Lantern doesn't export:"; echo "$MISSING"
        exit 1
    fi
    CLASH=$(comm -12 <(arm-none-eabi-readelf -sW "$MOD/build/filmos.mo" | awk '$5 == "GLOBAL" && $7 != "UND" {print $8}' | sort -u) <(awk '{print $2}' "$SYM" | sort -u))
    if [ -n "$CLASH" ]; then
        echo "the film OS module defines names autoexec.bin already has:"; echo "$CLASH"
        exit 1
    fi
    # link it as the camera's loader will, with ML's own TCC, where qemu-arm can run it (fork/module/linktest.c)
    if command -v qemu-arm > /dev/null; then
        arm-none-eabi-gcc -march=armv5te -O1 -I"$SRC/tcc" -o "$MOD/build/linktest" "$HERE/fork/module/linktest.c" \
            "$SRC/platform/$PLAT/build/tcc/libtccx.o" --specs=rdimon.specs -lc -lrdimon -lm >> "$LOG" 2>&1 \
            || { echo "linktest didn't build, see $LOG"; exit 1; }
        # semihosting hands the program its command line as one string, split at spaces: so only names
        # without a path go to it (a checkout under "Claude Projects" broke here)
        cp "$SYM" "$MOD/build/camera.sym"
        (cd "$MOD/build" && qemu-arm -cpu arm926 ./linktest filmos.mo camera.sym) || { echo "the camera's loader wouldn't take the film OS module"; exit 1; }
    else
        echo "(no qemu-arm: the module isn't link-tested; apt install qemu-user)"
    fi
    # next to ML's own modules, in the zip's spelling (the card doesn't care, a computer unzipping it does)
    mkdir -p "$OUT/ML/modules" "$OUT/ML/SETTINGS"
    cp "$MOD/build/filmos.mo" "$OUT/ML/modules/filmos.mo"
    : > "$OUT/ML/SETTINGS/filmos.en"        # enabled: ML's menu, where modules are switched on, is the film OS's
    echo "film OS module: $(stat -c %s "$OUT/ML/modules/filmos.mo") bytes, loaded after boot"
fi
