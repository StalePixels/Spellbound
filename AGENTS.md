# Spellbound

A NEX program for the ZX Spectrum Next, written in C for z88dk with zsdcc. It uses
the framework at `lib/gitinit2gameshit` (the `sp_` functions).

## Where to read

- The framework's `README.md`, then `docs/tools.md` and `docs/getting-started.md`.
- One doc per library folder in the framework's `docs/`. Read a folder's doc
  before you call its functions: it gives each function's arguments, the MMU
  slots and registers it changes, the library functions it calls, and where it
  may be linked.

## How this project is built

- `Makefile` is the hand-written build. It includes `banks.mk`.
- `banks.mk` belongs to `sp.py`. Do not edit it; run `sp.py` to change it.
- `src/main.lst` lists the files compiled into main memory. Each bank has
  `src/<bank>/<bank>.lst`. Paths in a `.lst` are relative to the `.lst`.
  A line `@path.lst` takes in another list; `sp.py lib add` writes one for a
  library function with a list of its own (the framework's docs/tools.md).
- `make` builds `build/debug/Spellbound.nex`. `make release` builds `build/release/Spellbound.nex`,
  with zsdcc's slower, deeper register allocator search. Each type builds only
  what changed in its own folder: change type without `make clean`.

## Use sp.py, not hand edits

`sp.py` is `lib/gitinit2gameshit/tools/sp.py`. Run it from this directory.

- `sp.py bank add NAME NUMBER` makes a 16K bank and adds it to `banks.mk`.
  `sp.py bank add NAME PAGE --page` makes an 8K page instead.
- `sp.py bank list` shows main memory and the banks, with their files.
- `sp.py lib add FUNCTION BANK` adds a library function, and every library
  function it calls, to a list. `BANK` is a bank name, a bank number, a page
  name, or `main`. Read its warnings: they quote the doc rules about where the
  function may be linked.
- `sp.py core set VERSION` states the core version the project requires, for
  example 3.03.03. A framework folder that needs a newer core stops the build.
- `sp.py check` compiles every framework file.
- `sp.py size` lists the bytes that each bank and page uses and has free, after
  a build. With a bank or page name, or `main`, it lists what is in it.
- `sp.py trk compile SONG.spm --out FILE` compiles a song for the music player,
  the framework's `tracker` folder (`docs/tracker.md`).

Your own `.c` files go in the `.lst` of the bank, or of main memory, where they
belong. Code in a bank runs at 0xC000; call it from main memory with `sp_far16`
or `sp_far16_ptr`. Code in a page runs at 0xC000 too; call it with `sp_far8` or
`sp_far8_ptr` (see the framework's `docs/mem.md`).

## The original game

The program reads its graphics and data from the original files on the SD card.

**Nothing of the original goes into git, the NEX or a release zip**: no code, no
data, no picture made from it. `.gitignore` covers the original files and the
finished PNGs. Masks and palettes are tracked.

- `game.cfg` has the original files, their size and CRC32, the server, the
  start-up screen's text and colours, and the place of the loading screen.
  `tools/config.py` checks it and writes `src/config.h`.
- A `.z80` file is unpacked to RAM at start-up, from its `page` in `game.cfg` on.
  A place in it is a place in the unpacked memory, in every table, tool and call.
  `tools/originals.py` gives the tools those bytes.
- `src/spooge.h` has the memory plan, the results and the start-up.
- `src/disk/disk.h` is the interface for the game: load a group of pictures and
  its data, load a palette, find a picture, read any bytes of an original file.
- `gfx/pictures.json` has the tables of the pictures and the data.
  `tools/pack.py` writes `src/disk/pics.h` and `src/disk/regions.h` from it.
  `gfx/README.md` describes the tables, the masks and `tools/masks.py`.
- `gfx/own/` has data of our own, for `own_load`. `make` writes the numbers of its files in
  `src/disk/own.h`.
- `spooge.py lib add` of SPO/OGE adds library functions: the original's memory, `own_load`,
  file calls without the ROM, the original's time, a menu before the game and a text reader. SPO/OGE's `docs/library.md` describes
  them, and the tools `dis.py`, `z80.h` and `leaks.py`.
- `spooge.mk` has the build rules for all of these. The `Makefile` includes it.

Do not edit `src/config.h`, `src/disk/pics.h`, `src/disk/regions.h` or `src/disk/own.h`:
`make` writes them. A change to the tables can change the numbers in them.

The pages `boot` (40) and `disk` (41) run at 0xC000. Main memory calls them with
`sp_far8` and `sp_far8_ptr`, and a request or a file name for them is in main
memory. The start-up runs with interrupts off. `src/boot/net.lst` has the
network functions, and `make` leaves it out when no file has an `nbn_path`.

RAM from page 48 up is the game's. `gfx/pictures.json` gives out the pages that
the original's data and pictures use, and `game.cfg` those of a `.z80`.
`src/spooge.h` has the ones below.

## How the game works

`docs/map.md` describes the original: its tables, rules, texts and music. The
engine is built from it.

| Part | What it does |
|---|---|
| `src/main.c` | the start, the interrupt, sprites, beeper, and the functions that take the rules to the other banks |
| `src/keys.c`, `src/music.c` | the controls, and the tune on the first AY. The interrupt calls both |
| `src/rules/` (bank 17, `state.c` in main memory) | the state, the clock, the knight, the commands. They never draw |
| `src/view/` (bank 16) | windows, texts, menus, rooms, shows. It reads the state and changes only `solid` |
| `src/load/` (bank 18) | makes the pictures at the start, loads walls and full screens, saves a game |
| `src/game.h` | the page plan, the state, and every function that one part has for another |

- `game` has the bytes of the original's state in the original's order, and
  `more` the rest. `rd` and `wr` reach a byte of the original's memory by bank
  and address, so no text and no table of the original is in the source.
- A command of the menu ends with `stop`, from any depth. It jumps back to
  `main`, which draws the room again. That costs the knight strength, as in the
  original.
- The faults of the original stay. Each has a comment that starts with "Fault".

**Time.** A step is a fiftieth of a second, and `step_wait` waits for the next.
The interrupt counts them: one for each picture at 50 Hz, 50 in 60 pictures at
60 Hz. The rules move the knight once in a pass, and `sprites_move` spreads the
2 pixels over its 3 steps.

**Pictures.** A room is drawn in pages 64 to 69 and then copied to Layer 2 in
one go. Windows open on Layer 2 only. The knight and the balls are sprites. The
colours of windows have the priority bit, so windows cover the sprites. A place
that a sprite must cross never has those colours, also not for black.

**Colours.** 0 to 127 are common and the same for the sprites, 128 to 191 are
the wall of the floor, 192 to 226 are windows, 227 is transparent, and 244 to
255 change all the time: letters that flash, and flames. `src/view/view.h` and
`tools/art/colours.py` have the details.

**Sound.** The game stops for a sound of the beeper, as the original does. The
music goes on.

## Rules for a change

- An index into an array of a 16K bank makes z80asm warn "integer range". The
  sites with `WORKAROUND(z88dk #3217)` have a pointer to the array instead.
- Give a `static` name another name than any function of another bank has:
  `sp.py audit` reads names only.
- After a change in `src/rules/`, run `test/rules/rules.py`. After one in
  `src/view/room.c`, run `test/next/rooms.lua`.
- No text and no table of the original goes in a source file, also not a short
  one: read it with `rd`.

## The art

`tools/art/` paints everything: `paint.py` the pictures over the original's
shapes, with the materials in `looks.py`, `walls.py` the walls, `screens.py` the
full screens. They write PNGs to `art/`. Then:

```
tools/masks.py make         the masks of gfx/pictures.json, in gfx/masks/
tools/scenery.py make       data/scenery.z: the packed pictures and the tiles. paint.py runs it
```

`walls.py` writes `data/walls.z`. Both files in `data/` go in the NEX before
the data of SPO/OGE, and `src/load/load.c` counts back from there.

`tools/map/tables.py` writes `gfx/pictures.json` and `src/load/scenery.h`.
