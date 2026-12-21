#!/usr/bin/env bash
# Compila as telas para o PC e gera PNGs em docs/preview.
# Uso: tools/simulator/build_preview.sh [pasta_do_LovyanGFX]
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
LGFX="${1:-$ROOT/.pio/libdeps/es3c28p/LovyanGFX}"
BUILD="$ROOT/.pio/simulator"
mkdir -p "$BUILD/obj" "$ROOT/docs/preview"

FLAGS=(-O1 -DLGFX_LINUX_FB -I"$LGFX/src" -I"$ROOT/src")
shopt -s nullglob
SOURCES=("$LGFX"/src/lgfx/v1/*.cpp "$LGFX"/src/lgfx/v1/misc/*.cpp "$LGFX"/src/lgfx/utility/*.c
         "$LGFX"/src/lgfx/Fonts/*/*.c "$ROOT"/src/ui/*.cpp "$ROOT"/src/model/*.cpp "$ROOT"/src/ui/fonts/*.cpp
         "$ROOT"/tools/simulator/main.cpp)

OBJECTS=()
for source in "${SOURCES[@]}"; do
  object="$BUILD/obj/$(echo "$source" | md5sum | cut -c1-12).o"
  OBJECTS+=("$object")
  [ "$object" -nt "$source" ] && [[ "$source" == "$LGFX"* ]] && continue
  # Avisos silenciados só na biblioteca; no projeto, tela fora do switch é erro
  [[ "$source" == "$LGFX"* ]] && WARN=(-w) || WARN=(-Werror=switch)
  if [[ "$source" == *.c ]]; then gcc "${FLAGS[@]}" "${WARN[@]}" -c "$source" -o "$object"
  else g++ -std=c++17 "${FLAGS[@]}" "${WARN[@]}" -c "$source" -o "$object"; fi
done
g++ "${OBJECTS[@]}" -o "$BUILD/simulator"

python3 - "$BUILD" "$ROOT/docs/preview" <<'PY'
import subprocess
import sys
from pathlib import Path

from PIL import Image

build, target = Path(sys.argv[1]), Path(sys.argv[2])

for old in build.glob("*.ppm"):
    old.unlink()
subprocess.run([build / "simulator", build], check=True)
for ppm in sorted(build.glob("*.ppm")):
    image = Image.open(ppm)
    image.resize((image.width * 2, image.height * 2), Image.NEAREST).save(target / f"{ppm.stem}.png")
print("telas geradas em", target)
PY
