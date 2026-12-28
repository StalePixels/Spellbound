# Spellbound Enhancer

A mod of the Spectrum 128K game Spellbound for the ZX Spectrum Next. The Magic Knight has a castle in 256 colours, with a different wall on each floor, and he walks as a hardware sprite. The rules, the texts and the music are those of the original, from your own copy of its tape. The start-up is that of [SPO/OGE](https://github.com/StalePixels/SPOOGE).

<img src="docs/screenshots/roof_garden.png" width="256" height="192" alt="The roof garden at night"> <img src="docs/screenshots/ballroom.png" width="256" height="192" alt="The balls of the ballroom"> <img src="docs/screenshots/most_magic_room.png" width="256" height="192" alt="Gimbal in his white-out">

## Get the game

The game is on SPUN, the Next's package manager: [Spellbound Enhancer](https://spun.nextbestnetwork.com/catalogue/3g8vpa). On a Next with SPUN:

```
.spun get 3g8vpa
```

Or download the [zip](https://spun.nextbestnetwork.com/catalogue/3g8vpa/download) and copy its files to a folder on the SD card. The game's page is [www.stalepixels.com/dev/spooge/spellbound](https://www.stalepixels.com/dev/spooge/spellbound/).

## Start it

Open `Spellbound.nex` in the NextZXOS Browser. The first run downloads the original tape file through the Next's WiFi and saves it as `Spellbound - 128k.tzx`, beside the NEX. Later runs need no network. You can also put the file there yourself. The game checks it at each start, and never writes over a file that is on the card.

## Keys

| Key | What it does |
|---|---|
| N, M | left, right |
| A | jump, and up in a menu |
| Z | down in a menu |
| SPACE | opens the commands, and chooses |
| CAPS SHIFT + SPACE | ends the game |

The title has a Kempston joystick, a cursor joystick and Sinclair joystick 1 too. "Change game options" has new keys, the music, and the knight in plain white. In a game, read the prism for the same menu. It also saves and loads the game there, in `Spellbound.sav` beside the NEX. There is one saved game.

To see your strength and what you carry, carry the mirror.

## Build

You need Docker, with the image `z88dk/z88dk:latest`, git and Python 3.9 or later. After a clone, get the framework:

```
git submodule update --init
```

`make` builds `build/debug/Spellbound.nex` and `make release` builds `build/release/Spellbound.nex`. The build does not need the original tape file. The tools for the pictures do, in `original/`, and they need Pillow.

[docs/map.md](docs/map.md) describes the original, and [AGENTS.md](AGENTS.md) how the game works. [gfx/README.md](gfx/README.md) is about the pictures and [test/README.md](test/README.md) about the tests.

## Licence

The framework in the program, Git Init to Games Hit, is Copyright (c) 2026 Xalior/Stale Pixels, under the [MIT licence](https://github.com/StalePixels/gitinit2gameshit/blob/main/LICENSE).
