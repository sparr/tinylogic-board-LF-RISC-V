# I/O map test

Checks the devices of the board with one Big Memory against the I/O map the game ports use (`../common/README.md`, "Devices"). `iotest.s` loads every device address, stores to every output device, and keeps loading the inputs in a loop. `mod/` writes the program into the Big Memory, resets and runs the CPU in a sandboxed game, and reads the results back.

## The program

`iotest.s` writes its results to words from byte `0x40000`, the first writable word:

| Byte | What |
|---|---|
| `0x40000` | `D0` load (real-time clock), refreshed every pass of the loop |
| `0x40004` | `D4` load (1 kHz counter), refreshed every pass |
| `0x40008` | `D8` load (touch), refreshed every pass |
| `0x4000C` to `0x40018` | `E0` to `EC` loads (KEYS0 to KEYS3) |
| `0x4001C` | `F0` load (dial) |
| `0x40020` | `F4` load (nothing; 0 expected) |
| `0x40024` to `0x4003C` | `C0`, `C4`, `C8`, `CC`, `DC`, `F8`, and `FC` loads |
| `0x40040` | passes of the loop |
| `0x40044` | `0x600D600D` once the stores are done |

Stores: `0x12345678` to the number screen, `OK` to the text screen, colours 1 to 4 of the palette (red, green, blue, white), a diagonal on the vector screen, and a 40x40 square of each of those colours in the pixel screen's four corners.

It can also be pasted into the Big Memory's ASM tab and run by hand.

## Running it

```sh
TINYLOGIC_DIR=<install dir> TL_TOOLS=<Tiny Logic tools dir> ./run.sh <project.tlc> parts.json
```

`run.sh` assembles `iotest.s` with `clang`, writes the words into the mod's config with the part ids from `parts.json`, runs the mod with `run-mod.sh` on a copy of the project, and prints the mod's log. Output goes to `build/`.

`parts.json` names the board's parts by id:

```json
{"big": 1227, "cpuclk": 13, "rst": 18, "dial": 724, "pix": 1152, "vec": 1001, "text": 689,
 "msclk": 1465, "msreg": 1466, "zoom": 0.9}
```

| Key | Part |
|---|---|
| `big` | the Big Memory |
| `cpuclk` | the CPU's clock |
| `rst` | the reset input |
| `dial` | the dial at `F0`; the mod sets it to `CAFE1234` |
| `pix`, `vec`, `text` | the pixel, vector, and text screens |
| `msclk`, `msreg` | optional: the 1 kHz clock, started with the CPU's, and its counter register |
| `zoom` | optional: the camera's zoom on the pixel screen at the end, for a screenshot (`TL_RUN_SHOT`) |
| `step` | optional: step the CPU this many clocks first, logging `PC`, `INSTR`, and `IO_SCREEN` (part ids 76, 30, and 683 of one board) |

The ids above are those of the project as of 2026-12-16; `$TL_TOOLS/dump-board.sh` lists a project's parts.

The log gives each address's value two seconds and five seconds after the start, how much the 1 kHz counter and the loop count rose in between, the 32-bit outputs, the text and vector screens, and the host's time for comparing with the real-time clock.

## Results

On the project as of 2026-12-16 (320x200 screen):

- `D0` counts seconds (+3 in 3 s), `D4` milliseconds (+3006 in 3.01 s), and `F0` gives the dial's `CAFE1234`.
- The number screen shows `12345678`, and the four squares are red, green, blue, and white in the right corners, so the palette's byte order and the screen's width are right.
- Loads with no device read 0.
- Not checked by the mod: the text and vector screens' contents, touch while pressed, and keys while held.
