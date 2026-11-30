#!/usr/bin/env bash
# Erzeugt die generierten Dateien der Demo neu:
#   OD.c / OD.h                       aus demo_io.eds (CANopenNode v4)
#   meta.c / meta.h / meta.json /
#   meta_glyphs.txt                   aus demo_io.xui (Anzeigetexte, siehe ../AGENTS.md)
#   ../App/ui_font_*.c                Schriften mit allen Zeichen aus meta_glyphs.txt
#
# Aufruf:  od/regenerate.sh /pfad/zu/EDSSharp.dll [Ordner der LVGL-Quellen]
# Braucht dotnet, npx (lv_font_conv) und die LVGL-Quellen (Vorgabe: build/_deps/lvgl-src,
# vorhanden nach "cube cmake --preset Debug").
set -euo pipefail
cd "$(dirname "$0")"

EDSSHARP_DLL="${1:?Pfad zu EDSSharp.dll fehlt}"
LVGL_DIR="${2:-../build/_deps/lvgl-src}"
FONT_DIR="$LVGL_DIR/scripts/generators/built_in_font"

dotnet "$EDSSHARP_DLL" --export-project --infile demo_io.eds --outdir . --od OD
rm -f OD.json # Proto-JSON des Exports, in der Firmware nicht verwendet

dotnet "$EDSSHARP_DLL" --export-project --infile demo_io.xui --odfile demo_io.eds \
    --outdir . --glyphs meta_glyphs.txt

gcc -std=c99 -Wall -Wextra -Werror -pedantic -fsyntax-only meta.c

# Schriften (AGENTS.md "Fonts"): ASCII, alle Zeichen der Anzeigetexte und die
# LVGL-Symbole (gleiche Liste wie built_in_font_gen.py in LVGL)
SYMBOLS="61441,61448,61451,61452,61452,61453,61457,61459,61461,61465,61468,61473,61478,61479,61480,61502,61507,61512,61515,61516,61517,61521,61522,61523,61524,61543,61544,61550,61552,61553,61556,61559,61560,61561,61563,61587,61589,61636,61637,61639,61641,61664,61671,61674,61683,61724,61732,61787,61931,62016,62017,62018,62019,62020,62087,62099,62212,62189,62810,63426,63650"
for size in 16 22; do
    npx --yes lv_font_conv --size "$size" --bpp 4 --format lvgl --no-compress \
        --font "$FONT_DIR/Montserrat-Medium.ttf" \
        --range 0x20-0x7E --symbols "$(cat meta_glyphs.txt)" \
        --font "$FONT_DIR/FontAwesome5-Solid+Brands+Regular.woff" \
        --range "$SYMBOLS" --lv-include lvgl.h --force-fast-kern-format \
        -o "../App/ui_font_$size.c"
done

echo "Fertig: OD.c/.h, meta.c/.h, meta.json, meta_glyphs.txt, ../App/ui_font_16.c, ../App/ui_font_22.c"
