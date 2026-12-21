#!/usr/bin/env bash
# Compile LYODRA ROLEPLAY ke gamemodes/lyodra.amx.
# Butuh pawncc + include SA-MP (samp-stdlib, zcmd, sscanf2, a_mysql) di folder includes/.
set -euo pipefail
cd "$(dirname "$0")"

PAWNCC="${PAWNCC:-tools/pawnc-3.10.10-linux/bin/pawncc}"
PAWN_LIB="$PWD/tools/pawnc-3.10.10-linux/lib"
export LD_LIBRARY_PATH="$PAWN_LIB:${LD_LIBRARY_PATH:-}"

mkdir -p gamemodes

"$PAWNCC" gamemode.pwn \
    -iincludes/samp-stdlib \
    -iincludes/zcmd \
    -iincludes/sscanf \
    -iincludes/SA-MP-MySQL \
    -iincludes/compiler/include \
    -d3 -';+' -'(+' \
    -ogamemodes/lyodra.amx

echo "Build selesai: gamemodes/lyodra.amx"
