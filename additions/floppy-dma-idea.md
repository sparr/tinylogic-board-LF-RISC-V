# Idea: loading a floppy by DMA (set aside, 2026-12-16)

A design for loading a program from the `FLOPPY DRIVE`, worked out in detail and then set aside for one where the running CPU reads the drive one byte at a time. Kept for reference; nothing was built.

## The idea

One store starts the load. The CPU stalls while a circuit copies the drive's whole byte stream, gaps and sector headers included, into the Big Memory at a byte every 2 clocks (`SPEED` `2 CLK`). Then a loader in the write-protected first 64K words finds the sectors in the capture, copies their data down to where the program runs, clears the capture, and jumps to the program.

- **Start:** a store to an unused I/O slot (`sw t0, -36(zero)`, address `FFFFFFDC`) starts the load. It holds the CPU on the store through the same signals that `HALT` gates (`PC`, `IS_S`, `IS_LOAD`, `RF_WR_EN`), with the store decoded from `IS_S` before the gate to avoid a combinational loop.
- **Counter:** the stored register is the write address. The held store keeps reading it on read port 2, and an `ADD32` writes it back plus 1 for each byte. A `MUX2X8` points `WRITE REGISTER` at `RS2` during the load, since a store's `RD` bits are part of its offset. A store from `x0` doesn't start a load, so `x0` can't be counted in.
- **Sequence:** seek to track 0 stepping on `byte ready`, wait for the rising edge of `index`, then capture. Each later rising edge of `index` switches sides, and steps in after side 1, so the capture is in the `.img` file's order.
- **Stop:** when the counter's bit 23 turns on, so the capture always ends at `00800000`, and the software picks the start (`00800000` minus the raw size). No end register or comparator.
- **Writes:** muxes on port A's address, data, and byte enables, and a second `STORE_BYTES` for the drive's bytes.
- **Loader:** clear memory, start the load, find the first `A1 A1 A1 FE`, check each track side's header, copy the sectors to `00040000` with aligned word copies, clear the capture, and jump. About 5.5 s for a 2.88 MB disk, 2.8 s of it the capture.

## Variants considered

- **The `NUMBER_SCREEN` register as the counter**, as first drafted, in place of a register in the register file.
- **A capture that ends anywhere:** a custom `custom-0` instruction with start and end registers, and a second `TAKEN_BR` as the comparator. Too big a change.
- **An end register fixed by the offset:** `RD` (`x28` for `-36`) muxed onto read port 1 as the end. Needs `/LOADING` in `MEM_W`, or the finishing store writes into memory.
- **Reading outward and stopping on `track 0`:** step in for a full turn (the head stops at track 79), capture outward, and stop at the end of track 0, side 1. The capture can start anywhere and needs no end. But the track sides come out in reverse order, so the capture and the destination must not overlap. Otherwise the loader needs a second pass that reverses the blocks in place.

## Why it was set aside

Every variant either fixes where the capture goes or needs space apart from the destination and an extra copy, and the hardware touches the register file, port A, and the stall. Reading with the CPU, one load a byte timed to the drive ([floppy.md](floppy.md)), puts each sector straight where it belongs, with less hardware.

## Findings that still hold

From sandbox runs on 2026-12-16 (details in [floppy.md](floppy.md)'s checks):

- The stream layout: 16 gap bytes, then a 556-byte slot per sector, data 14 bytes after the end of `A1 A1 A1 FE`.
- `byte ready` is high one clock of every 2 at `2 CLK`, and `read data` holds its byte until the next.
- Switching sides and stepping take effect at once, at the same point of the turn.
- The head stops at track 79 when stepped in and at track 0 when stepped out. It never wraps.
- `index` is 8 clocks long, once a turn.
- With the drive's `clock` straight from the clock and its other inputs on toggles, the board stays `PATH FAST`. Logic on those inputs wasn't tested.
