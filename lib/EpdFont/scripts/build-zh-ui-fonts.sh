#!/bin/bash
# build-zh-ui-fonts.sh
#
# Re-generate the 4 ubuntu_*.h UI fonts so they include the Traditional
# Chinese (TC) glyphs needed to render the strings in
# lib/I18n/translations/chinese.yaml.
#
# Output overwrites:
#   lib/EpdFont/builtinFonts/ubuntu_10_regular.h
#   lib/EpdFont/builtinFonts/ubuntu_10_bold.h
#   lib/EpdFont/builtinFonts/ubuntu_12_regular.h
#   lib/EpdFont/builtinFonts/ubuntu_12_bold.h
#
# Glyph stack (first match wins):
#   1. Ubuntu-{Regular,Bold}.ttf  -- Latin coverage (unchanged)
#   2. NotoSansCJKtc-zh-ui-subset.ttf -- CJK glyphs subset to the
#      ~351 codepoints actually used by chinese.yaml + common CJK punctuation
#
# To re-subset (e.g. after adding new ZH strings):
#   1. Add new chars to chinese.yaml, then run scripts/extract-zh-ui-chars.py
#   2. Re-run pyftsubset on /usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc
#      face index 3 (TC) -> NotoSansCJKtc-zh-ui-subset.ttf
#   3. Run this script
#
# Prereqs:
#   - python venv at lib/EpdFont/scripts/.venv  (or adjust PYTHON below)
#   - requirements.txt installed (fonttools + freetype-py)
#
set -e
cd "$(dirname "$0")"

PYTHON="${PYTHON:-./.venv/bin/python}"
SUBSET="../builtinFonts/source/NotoSansCJKtc-zh-ui-subset.ttf"

if [ ! -f "$PYTHON" ]; then
  echo "Python venv not found at $PYTHON"
  echo "Create with: python3 -m venv .venv && .venv/bin/pip install -r requirements.txt"
  exit 1
fi
if [ ! -f "$SUBSET" ]; then
  echo "Missing subset TTF: $SUBSET"
  exit 1
fi

CJK_INTERVALS=(
  --additional-intervals 0x4E00,0x9FFF   # CJK Unified Ideographs
  --additional-intervals 0xFF00,0xFFEF   # Halfwidth/Fullwidth Forms
  --additional-intervals 0x3000,0x303F   # CJK Symbols & Punctuation
)

for size in 10 12; do
  for style in Regular Bold; do
    out_name="ubuntu_${size}_$(echo $style | tr '[:upper:]' '[:lower:]')"
    out_path="../builtinFonts/${out_name}.h"
    src="../builtinFonts/source/Ubuntu/Ubuntu-${style}.ttf"
    echo "Generating $out_name ..."
    "$PYTHON" fontconvert.py "$out_name" "$size" "$src" "$SUBSET" \
      "${CJK_INTERVALS[@]}" \
      > "$out_path"
    SZ=$(stat -c%s "$out_path")
    printf "  -> %s (%'d bytes)\n" "$out_path" "$SZ"
  done
done

echo ""
echo "Done. UI fonts now include ~351 CJK glyphs for chinese.yaml UI text."
echo "Reader fonts (notosans / notoserif / opendyslexic) still have NO CJK."
echo "For reading Chinese books, see Phase 2: SD font runtime loader."
