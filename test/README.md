# Tests

They run the original on MAME's 128K Spectrum, and the game on its Next. All need the original tape in `original/`. None needs sound.

| Variable | What it is |
|---|---|
| `PINESY` | the emulator. Without it: Pinesy in `/Applications` |
| `SPELL_ROMS` | the folder with the ROM set `spec128`. Without it: the ROMs of the emulator |
| `PINESY_HARNESS` | the folder of the pinesy harness, for the tests on the Next |
| `PINESY_HARNESS_IMAGES` | a folder for the image of the SD card. `next/run.py` deletes the image after the run |

## The rules

`rules/rules.py` compares `src/rules/` with the original. It builds the rules for this computer, gives both programs the same bytes and the same choices by chance, and compares every window, text and number, and then the whole state.

```
SPELL_SEEDS=2 SPELL_FIRST=0 test/rules/rules.py -n 250 command
test/rules/rules.py -n 8 tick walk
```

`SPELL_FIRST` gives other cases, and `SPELL_TIME` is the limit in seconds for each run of the original. `original.sh LOG SECONDS LUA` runs the original alone, with the functions of `original.lua`.

## On the Next

`next/run.py SCENARIO [NEX]` puts the NEX and the tape on a new card and starts them from NextZXOS. The scenario is one of the harness, with its `autostart` lines. The harness runs the Lua file in `PINESY_HARNESS_PROBE`.

| File | What it does |
|---|---|
| `next/drive.lua` | plays from a script: `SPELL_DO` is the script, `SPELL_MAP` the link map of the NEX |
| `next/whole.lua` | a script for `drive.lua`: a game from the start room to the last spell. `SPELL_TAPE` is the tape file |
| `next/rooms.lua`, `next/rooms.py` | the solid cells of every room against the original |
| `next/ay.lua`, `next/ay.py` | the registers of the AY in each frame, against a log of the original |
| `next/beeper.lua` | the length of each sound of the speaker |

`SPELL_OUT` and `SPELL_AY` are the files that `rooms.lua` and `ay.lua` write.
