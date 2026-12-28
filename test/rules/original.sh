#!/bin/sh
# original.sh LOG SECONDS 'LUA': one run of the original in MAME's 128K Spectrum.
# PINESY is the emulator, SPELL_ROMS the folder of its ROM sets, with spec128.
: "${PINESY:=/Applications/Pinesy.app/Contents/MacOS/Pinesy}"
roms=$(dirname "$PINESY")/../Resources/roms
[ -d "$roms" ] && : "${SPELL_ROMS:=$roms}"
: "${SPELL_ROMS:?the folder that has the spec128 ROM set of MAME}"
here=$(cd "$(dirname "$0")" && pwd); root=$here/../..
mkdir -p "$root/build/test"; w=$(mktemp -d "$root/build/test/run.XXXXXX")
SPELL_TAPE="$root/original/Spellbound - 128k.tzx" SPELL_LOG=$1 SPELL_DO=$3 SDL_VIDEODRIVER=dummy \
timeout -k 5 "${SPELL_TIME:-58}" "$PINESY" -- spec128 -rompath "$SPELL_ROMS" -video none -sound none -nothrottle -frameskip 10 \
 -seconds_to_run "$2" -skip_gameinfo -noplugins -autoboot_script "$here/original.lua" -autoboot_delay 0 \
 -cfg_directory "$w" -nvram_directory "$w" -snapshot_directory "$w" > "$w/out" 2>&1
grep -i -E 'error|lua|cannot' "$w/out" | head -5; [ -f "$1" ] && grep '^error' "$1"; rm -r "$w"
