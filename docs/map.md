# The map of the original

The original is `Spellbound - 128k.tzx`, 112484 bytes, CRC32 0xE3154424. It is a Spectrum 128K game. Addresses are those of the running game. `n` is the number of a room, an object or a person. Numbers with `0x` are hexadecimal.

`tools/map/` reads the file through this map: `orig.py` gives the memory, `dis.py` lists the code, `text.py` prints the texts, and `scene.py` draws the pictures and the rooms. `items.py` writes `map.json`, the list of every item with its place in the file, and `check.py` decodes each item and lists the bytes that are in none.

## The tape

Every block is a standard block 10 with plain data. An offset is that of the first byte after the flag.

| What | Offset and length | In memory |
|---|---|---|
| BASIC loader | 40:514 | starts at line 10 |
| loading screen | 585:6912 | the screen |
| RAM bank 1 | 7528:16384 | 0xC000 in bank 1 |
| RAM bank 3 | 23943:16384 | 0xC000 in bank 3 |
| RAM bank 4 | 40358:16384 | 0xC000 in bank 4 |
| RAM bank 6 | 56773:16384 | 0xC000 in bank 6 |
| main memory | 73188:39295 | 0x6680 to 0xFFFE |

BASIC starts the game at 0x6803. Offset in the file = 73188 + address - 0x6680 for main memory.

| Bank | What it has |
|---|---|
| 1 | two screens of 6912 bytes, at 0xC000 and 0xE000: pictures of two other games of the author |
| 3 | the tile maps of the rooms at 0xC000, the tiles at 0xE3A0 |
| 4 | the music at 0xC000, the messages of an ending at 0xC800, the dictionary for them at 0xCB49 |
| 6 | all other texts at 0xC000, the dictionary at 0xE8F9 |
| 7 | free on the tape. The game keeps a copy of the top third of the screen at 0xE000 |

## Tables in main memory

| Address | What |
|---|---|
| 0x6680 | the address of each of the 192 lines of the screen, 2 bytes each |
| 0x9712 | the number of each command on the menu, then at 0x9722 its routine |
| 0x9742 | the state of the player at the start, 8 bytes: x, y, picture, half, dx, dy, attribute |
| 0x974A | what the player carries, 5, and wears, 5, then what each of 8 people has, 5 each |
| 0x977C | where the people start, 3 bytes each: room, column, row |
| 0x9794 | where the 50 objects start, 3 bytes each: room, column, row |
| 0x982A | the rooms to the left and the right of each room, 2 bytes. 0xFF is none |
| 0x989E | the speeds of a jump |
| 0x98AD | the windows, 8 bytes each: left and right column, top and bottom row, first character and attribute of the frame, rows of the title, attribute of the inside |
| 0x99D5 | the start values of the player's strength and magic, 8 bytes |
| 0x99DD | the people, 8 bytes each |
| 0x9A1D | the objects, 8 bytes each |
| 0x9BAD | where a person appears in each room, 2 bytes: column, row |
| 0x9C1F | the address of the scenery list of each room |
| 0xA1F9 | the ink blocks, 4 bytes each |
| 0xA353 | the solid blocks, 4 bytes each |
| 0xA6F6 | the routine of each room that runs on every pass |
| 0xAAB2 | how the numbers of the people change each minute |
| 0xB700 | the font, characters of 8 bytes. The code of a character has its top bit cut off |
| 0xBB00 | the font of the tiles |
| 0xC544 | the pictures, 4 bytes each |
| 0xF9F4 | the knight |

A room, person or object number 99 (0x63) as a room means nowhere: somebody has it, or it is gone. 100 (0x64) is a person who has gone home, or the banshee before the bottle breaks.

## Pictures

**Packed.** An entry at 0xC544 has the width and the height in cells and an address. The data is in the order of the cells, 8 bytes for each. A byte 0 or 255 has a count after it.

**With a mask.** An entry has the address of the pixels, then the address of the AND mask. Objects are 2x2 cells and people 2x4 cells, in rows of 2 bytes.

**The knight** is 3 cells wide and 32 lines high, so that 4 frames of 2 pixels each cover a step of 8. The pixels are at 0xF9F4 + 96 * frame, plus 384 when he goes left, and the masks 0x300 above that. The frame is bits 1 and 2 of x.

## Rooms

There are 57. Room 0 is the lift. The others are floors of 8 rooms: the roof is 1 to 8, then 9 to 16, down to the basement at 49 to 56. The leftmost room of a floor joins the lift when it is there.

**Tiles.** Bank 3 has 160 bytes for each room at 0xC000: 10 rows of 16 tiles. A tile is 2x2 cells, and the first row is row 5 of the screen. Only the top half of the last row shows. A tile has 8 bytes at 0xE3A0: attribute, solid value, a bit for each of its 4 cells that is solid, a byte without use, 4 characters of the tile font.

Two faults of the original decide where the knight can stand. The lower cells of a tile are never solid. All tiles of the last row write their solid value to the first two cells of that row, and the others keep 0xFE from the start.

**Scenery.** The list of a room has records until a 0:

| First byte | Bytes | What |
|---|---|---|
| below 0xFB | 6 | picture, ink block, solid block, column, row, mirror (bit 0 left and right, bit 1 up and down) |
| 0xFB | 6 | the blocks without a picture |
| 0xFC | 6 | a horizontal line, from column to column |
| 0xFD | 7 | a line from point to point |
| 0xFE | 6 | one character |
| 0xFF | 7 | one character some times |

After the 0 come pairs of column and row until 0xFF: cells with an ink that changes. These are the flames of the candles. Each interrupt gives them the next ink from 1 to 7. The lift also has one, on row 10 + floor of the panel.

An ink or solid block has a width, a height and an address of pairs of count and value until a count of 0.

**The door.** In the leftmost room of a floor, when the lift is not there, character 0x68 closes column 1 from row 19 to 22 with the solid value 0x40.

**Start of a game.** Tile 0 gets attribute 0x45 and tile 16 gets 0x7F. Both change back in the game. Two tiles of room 29 and two of room 42 become walls, tile 0x13: a helper opens them.

**Solid values**, bits of the byte for a cell: 0x80 floor, 0x40 wall, 0x10 ceiling, 0x20 the thing stays in front of the knight's ink.

## The knight

The state is at 0x630A: x and y in pixels from the top left, dx at 0x630E, dy at 0x630F. He starts at x 120, y 152 in room 21.

One draw takes one interrupt, so 50 draws a second are the most. A pass of the main loop:

1. The routine of the room runs.
2. He falls or stands. The cell under his feet is at column (x + 4) / 8 and the next one, row (y + 32) / 8, or a row more when y is not a multiple of 8. With bit 7 in one of them he stands, and y becomes a multiple of 8.
3. The keys: left, right, jump, down, menu.

| What he does | Draws in a pass | Movement |
|---|---|---|
| stands | 2 | none |
| walks | 3 | 2 pixels |
| is in the air | 1 | 2 pixels to the side, when he jumped with a direction |

A jump goes up by 7, 7, 6, 6, 5, 5, 4, 4, 3, 3, 2, 2, 1 and 1 pixels, then he falls with the same numbers in the other order, and keeps 7. A cell with bit 4 over his head ends the rise. In the air he keeps his direction until a wall.

A wall stops him: bit 6 in any of the 4 cells beside him, or 5 when y is not a multiple of 8. The columns are those of x + dx and x + dx + 15. There is no wall when x is below 5 or from 230 on, so that he can leave.

At x below 3 he goes to the room on the left and gets x 228. From x 231 on he goes to the room on the right and gets x 4. With no room there, he stops.

## Rooms with rules

| Room | Rule |
|---|---|
| 12, 37, 51 | four balls fly |
| 19, 50 | one ball flies |
| 15, 18 | the light goes out and the knight dies, unless his armour shines, or he carries the glowing bottle (16), or the candle (33) burns and he carries it. A burning candle that lies in room 18 is good for both rooms |
| 34 | gas. Without the spell Fumaticus Protectium he dies |
| 46 | the pit: he dies at y 152. The message is at 0xE1C1 in bank 4, in the older copy of the texts of bank 6 |
| 47 | at y 152 and x below 209 he falls to room 55, and gets y 48 |
| 54 | at y 152 he moves 2 pixels to the right by himself |

A ball has 8 bytes at 0x8EE6: x, y, dx, dy, picture from 0x74 to 0x77. The routine of the room moves it once in a pass, and once in each draw while the knight is in the air. It turns at x 0 and 0xF4 and at y 0xAC and 0x28. It touches the knight when x + 6 - his x is below 21 and y - his y is below 39. Then there is a noise, and his strength goes down by 1 unless he wears the shield (47).

## The player's numbers

| Address | What |
|---|---|
| 0x62C2 | strength, 100 at the most, 70 at the start. Each new room takes 1. At 0 with the brass ankh (24) worn it becomes 60, and without it he dies |
| 0x62C5 | magic, 62 at the start. It goes up by 10 each minute, and by 30 when he wears the magic talisman (12) |

The panel shows the strength as a bar and the five carried objects, only when he carries the mirror (35).

## Objects

50 objects, with 0 for nothing. The 8 bytes:

| Byte | What |
|---|---|
| 0 | weight in the low 4 bits. Bit 4: cannot be dropped. Bit 5: can be read. Bit 6: can be blown |
| 1 | bits for the commands of the menu, below. Bit 3: can be worn. Bit 5: can be thrown. Bit 6: kills the person that it is thrown at, and the game is over. Bit 7: a crystal, for Gimbal |
| 2 | not used by the rules |
| 3 | the number of the text to read |
| 4 | which of its 4 cells have its colour and its solid value |
| 5 | the solid value |
| 6 | the attribute |
| 7 | the picture |

To pick one up it has to be at the row of his feet and in one of the 5 columns from 2 before his own. The weight of all that he carries and the new one must be less than his strength. He has 5 places. The strange liquid (34) cannot be picked up. A fault of the original: the message for a room with nothing in it never shows, because its count starts at 128.

A dropped object goes to his column, one more when x is not a multiple of 8, and to the row of his feet. The glowing bottle breaks when it is dropped or thrown, becomes object 14, and lets the banshee out into that room.

## People

| n | Who | Has at the start |
|---|---|---|
| 0 | Gimbal | nothing |
| 1 | Thor | nothing |
| 2 | Florin | the axe (4) |
| 3 | Orik | nothing |
| 4 | Samsun | the platform (29), the horn (38) |
| 5 | Elrand | Miolnir (3), the bread (28) |
| 6 | Rosmar | the fuse (18), the ankh (24) |
| 7 | the banshee | nothing |

The knight starts with the advert (43).

The bytes: strength, happiness, stamina, magic, attribute, picture, food, and the number of the text that describes the person. Bit 7 of the food is set when the person sleeps. Bit 7 of the magic is set when the favour is done. A number is from 0 to 100, and a change stops at these limits.

**Each minute** all of them get the 4 values at 0xAAB2 for awake or asleep. At stamina 0 a person falls asleep, and at 100 wakes up. When a strength reaches 0 the person dies, and the game is over.

**They walk.** Each second the next person has a turn, also while a window is open. One who sleeps, or has gone home, stays. A person goes left when the time that is left plus the number is odd, and right when it is even, 2 columns at a time, and to the next room at the edge. A wall stops the person. One who was sent away comes back 28 rooms from the knight. Gimbal does not walk until he is free, and the banshee not until she is out. A fault of the original: the banshee rests when Thor sleeps, not when she does.

**Commands to a person.** Each one but the last needs a happiness: 30 to go to sleep or wake up, 20 to go away, 10 to help. One who does not have it refuses. A person who sleeps can only be woken.

| Command | Needs | Does |
|---|---|---|
| go to sleep | awake, stamina below 70 | sleeps |
| wake up | stamina from 30 | awake |
| go away | stamina from 20. Not Gimbal when he is not free | happiness down by 3 more, then to nowhere |
| help | the favour below, stamina from 10 | the helper's own act |
| eat and drink | food, stamina from 20, happiness from 30 | food becomes strength, up to 100 |
| be happy | stamina from 30, happiness from 5 | happiness 100, 70, 80, 40, 50, 98 or 90 |

**Give.** A person has 5 places, and can hold what the strength allows. The happiness must be 20. Some gifts are a favour, and only after it the person helps: Gimbal the ankh (24), Thor Miolnir (3), Florin the broken talisman (11), Samsun the javelin (8), Elrand the trumpet (40), Rosmar the laser (36). A fault of the original: any gift to Elrand is the favour. After his favour, Thor has text 10.

**Take.** The person must have happiness 30. Some things they keep: Florin 5, 10, 11 and 30, Orik 2, Samsun 8 and 29, Elrand 40, Rosmar 18 and 36. Taking Miolnir (3) from Thor kills the knight. Taking the bottle (26) from Florin gives the knight strength 96.

**Happiness** changes with what the knight does to a person: 4 up for a gift, 3 down for a thing taken, 5 up for a look, 2 up for a command, 3 down for a summon.

**Help.**

| Who | Where | Does |
|---|---|---|
| Thor | the lift | mends the lift, so that it goes to the ground floor and the basement |
| Thor | room 9 | weakens the wall of the tower |
| Florin | anywhere, when he has the glue (10) and the broken talisman (11) | makes the magic talisman (12) from the glue and the broken one |
| Samsun | room 46 | puts the platform (29) in the pit, at column 15, row 16 |
| Elrand | room 29, after Thor in room 9 | the trumpet opens the wall |
| Rosmar | room 42 | the laser opens the wall, and the fuse (18) is used |
| the banshee | anywhere | one of 16 hints, by the clock |

## Spells

A spell that is missing something gives one message for all causes. Each one takes magic.

| Spell | Magic | Needs | Does |
|---|---|---|---|
| Crystallium Spectralis | 55 | the knight, Gimbal and Orik in one room, Orik has the crystal ball (6), the knight wears the white gold ring (32) | crystals can be thrown at Gimbal |
| Candelium Illuminatus | 20 | the four leaf clover (27) in the room, and the candle (33) carried. The knight wears the shield (47), or the candle kills him | the candle burns |
| Armouris Photonicus | 10 | beside the strange liquid (34) | the armour shines: attribute 0x47 for the knight, for tile 0, and for objects 14 and 49. The liquid is gone |
| Fumaticus Protectium | 35 | the plant (46) and the fish (19) carried, and not in the first 5 minutes of a game | safe from the gas |
| Project physical body | 70 | the ball (6) carried, the talisman (12) worn, the person in another room | to the person |
| Release spell | 95 | the first four spells, Gimbal free, 12 and 32 worn | Gimbal can send people home |
| Quiticus Gamus | none | nothing | ends the game |

**The crystals** can be thrown at Gimbal after Crystallium. The green one (21), the blue one (22) and the red one (23) each remove their colour from his white-out, the attribute of tile 16, and are gone. When all three are gone he is free: he stands on row 19 and has text 11.

**Home.** After the release spell, the horn (38) summons the people one at a time. The order is 5, 4, 1, 6, 7, 2, 3, 0. Each in turn goes home. After the last one the game is won.

**Summon.** A person comes when awake, with happiness 35 and stamina 25, and when the knight is not at the place where a person appears. It takes 4 from strength, 3 from happiness, 7 from stamina and 3 from the magic of the knight. The banshee has none of these needs.

## Other commands

The menu shows a command only when its bit is set. Pick up, drop, take, give and examine are always there. The rest, in order:

| Command | There when |
|---|---|
| command a character | he carries the wand (7) |
| locate a character | he carries the crystal ball (6), not in the lift |
| teleport | he carries the teleport key (48) |
| read | something that he carries can be read |
| throw | something that he carries can be thrown |
| cast | he has magic |
| blow | something that he carries can be blown |
| wear, unwear | something can be worn, or is worn |
| move lift | in the lift |
| call lift | in the leftmost room of a floor |

**Teleport** goes to the place of the teleport pad (49), unless somebody has it.

**The lift** goes to 7 floors. The ground floor and the basement need Thor's help first. Each minute, when the knight is not in it or in the leftmost room of a floor, it goes to a floor by a random number. Of 8 results one does nothing, and two more do nothing before Thor's help.

**Throw.** The sticky bun (5) and the glue (10) stick to the armour. An object of weight 12 or more kills the knight. Any other lands 3 rows below the place of the person.

**Read.** Byte 3 of the object has the text, but some objects have another one when the knight has the right thing:

| Object | With | Text |
|---|---|---|
| scroll (1) | the candle (33) carried, and alight | 8 |
| candle (33) | the broken glass (14) carried | 9 |
| runestone (13) | the book of runes (15) carried | 10 |
| crystal ball (6) | always | the low 5 bits of its byte 3, which starts at 0x8B and goes up each minute. 16 becomes 11. A fault: with bit 7 set it is not 16 after five minutes, so the ball goes on to the texts of other objects |
| advert (43) | always | its text, then the two screens of bank 1, each until fire |
| instruction book (41) | always | the instructions |
| prism (37) | always | the options menu, with save and load |

## The clock and the end

The interrupt counts 50 to a second and 60 seconds to a minute. The time that is left starts at 48 and goes down by 1 each 5 minutes, so a game takes 4 hours of real time at the most. The game shows it as hours. At 0 it is over. A window that is open does not stop the clock.

When a game ends, a message gives the part of the game that is done, in percent, and the time. The part is the number of rooms he saw, of 57, less 1, plus these: 4 for Crystallium, 2 each for Candelium, Armouris and Fumaticus, 16 for release, 10 when Gimbal is free, and 1 for each person who went home.

The order of the ending: the screen clears, the knight falls through stars, and the message says that he will be in Knight Tyme.

Random numbers: the word at 0x5C76 gets the word at 0x5C77 added. The result is the sum of its two bytes.

## Texts

A text ends with a 0. Codes:

| Code | What |
|---|---|
| 0x09 | a space that the cursor steps over |
| 0x0D, 0x0E | a new line |
| 0x10, 0x11 | ink, paper, with the number in the next byte. A paper is 8 times its number |
| 0x12, 0x13 | bright and flash, on or off |
| 0x1C to 0x1F | the room, the object, the person with title, the person |
| 0x20 to 0x5A | a character |
| from 0x5B | a word of the dictionary, which can have words in it |

The first byte of a message is the number of its lines. In a list, item `n` comes after `n` zeros. A word that does not fit goes to the next line.

## Music

The routine for each interrupt is at 0xC006 in bank 4. Channel A plays the list of parts at 0xC201. B and C play the list at 0xC21F, and B is one octave higher. A part has pairs of note and length until 0xFF, a list has addresses of parts until 0xFFFF, and then both start again. A length is in interrupts. The period of a note is the word at 0xC175 + note for A and C, and at 0xC18D + note for B. The volumes are 14, 14 and 11. A note is silent in its last interrupt, and a note 1 is silent.

The option in the menu turns the music off. The game's other sounds are on the beeper: a high and a low tone for each window, and noises for the lift, a spell, the lightning and an answer.

## What no code uses

`map.json` has these as `unused`: older copies of texts and code at the ends of banks 3, 4 and 6, but for the message of the pit, and at 0xC075, zeros after each screen of bank 1, and zeros at 0xB33C and 0xEDBB. The bytes at 0xBE00 become the interrupt table. The bytes that are in no item are these:

| Address | What |
|---|---|
| 0x690C, 0x93D3, 0xAD09 | variables, and code that nothing calls |
| 0x744A, 0x7580, 0x766C, 0x8976, 0x89B4, 0x9543, 0xB1AA, 0xB1E6 | code that nothing calls |
| 0xB023 to 0xB0E7 | the number of a window after each call to the message routine at 0xB17E |
| 0xC761, 0xCD21, 0xD061 | pictures with a mask that no object has |
| 0xDB92, 0xE47D, 0xE5F3 | packed pictures 0x3A, 0x55, 0x56, 0x58, 0x59 and 0x5A, in no room |
| 0xFFF4 | the place of the jump to the interrupt routine |
| single bytes from 0xD4AB to 0xED7B | the byte after the end of a packed picture |
