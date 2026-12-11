#!/usr/bin/env bash
# Build a standalone disc with the production driver and fixed sound map.
set -euo pipefail
cd "$(dirname "$0")/../.."
root=$PWD
dir=$root/build/dance-metal
mkdir -p "$dir/cd" "$dir/jo_engine"
# Keep the harness engine objects separate from normal game builds.
cp -p .deps/joengine/jo_engine/*.c "$dir/jo_engine/"
cp -Rp .deps/joengine/jo_engine/jo "$dir/jo_engine/"
python3 - "$dir/cd/STAGE.SEQ" <<'PY'
from pathlib import Path
import re
import sys

size = int(re.search(r"^#define MF_STAGE_SEQ_BYTES (\d+)$",
                     Path("src/music_data.h").read_text(), re.M)[1])
score = Path("assets/dance-metal/DANCE.SEQ").read_bytes()
assert len(score) <= size
Path(sys.argv[1]).write_bytes(score.ljust(size, b"\0"))
PY
cp assets/cd/{FX.SEQ,FX.TON,STAGE.TON,CUSTOM.MAP} "$dir/cd/"
cp tools/dance-metal/listening-main.c "$dir/"
# Compile the production audio transport, with no gameplay frontend.
makefile=$root/tools/dance-metal/listening.mk
make -C "$dir" -f "$makefile" MAKEFILE="$makefile" -j2 \
    "VPATH=$root/src" "DFLAGS=-I$root/src" \
    "MKISOFS=${MKISOFS:-genisoimage}" game.iso
cp "$dir/game.iso" "$dir/dance-metal.bin"
cat > "$dir/dance-metal.cue" <<'CUE'
FILE "dance-metal.bin" BINARY
  TRACK 01 MODE1/2048
    INDEX 01 00:00:00
    POSTGAP 00:02:00
CUE
test "$(head -c 16 "$dir/dance-metal.bin")" = 'SEGA SEGASATURN '
cmp "$dir/game.raw" "$dir/cd/0.bin"
