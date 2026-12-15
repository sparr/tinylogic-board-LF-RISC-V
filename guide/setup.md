# Setup

## The project

1. Start a new project named `LF-RISC-V`.

Everything in this guide is made inside this one project. Later chips are built from earlier ones, and chips belong to the project they were made in.

## The bench

You build and test every chip in a chip of its own, the `BENCH`, never on the project's main board. The main board is where the CPU will go, and it fills up with tags such as `CLK` and `RST`. A tag joins every tag with the same name on the same board, so a test circuit with its own `CLK` tag on the main board would be joined to the CPU's clock. A chip's inside is a board of its own, and its tags join only each other.

Make the bench once:

1. On the main board, place a `TOGGLE` and a `BIT LIGHT` (press `Space` to open the parts window, type the name, press `Enter`, and click to drop it).
2. Select both (drag a box around them), press `C` to open the `CREATE COMPONENT` window, name the chip `BENCH`, and press `Enter`.
3. Delete the toggle and the bit light from the main board, and place a `BENCH` from the parts window.
4. Double-click the `BENCH` to step inside it. Delete the toggle and the bit light in there too: the bench starts empty.
5. Press `Esc` to step back out.

How the bench is used:

- **Double-click the `BENCH` to work in it, and `Esc` to come back out.** Every chapter's building happens in there.
- **Making a chip in the bench leaves the parts behind.** After building a circuit in the bench, you drag a box to select the parts then press `C` to create a new chip in the project. The circuit will stay on the bench, so you can modify it and save another chip.
- **To make a new chip from an existing chip** you have to open it (press `Tab` repeatedly to navigate all boards/chips, or place it then double-click it and later delete it), select the contents, copy with `Ctrl+C`, then exit the chip and paste them onto the `BENCH` with `Ctrl+V` before modifying them. Don't make changes inside the existing chip; they would immediately apply to every instance of that chip and be saved with it.
- **Clear the bench when you finish a chapter** (or a session): select everything inside it and press `Delete`.

## Text in the game

The game shows all text in capitals, so this guide writes everything you see or type in the game in capitals too: part names (`TOGGLE`, `BIT LIGHT`), the names you give parts (`A`, `OUT`), and chip names (`NAND`, `BENCH`). In formulas, a name in capitals is one you can find in the game: a toggle, a light, a chip's pin, or a tag that names a wire. A lowercase name is a wire that has no name in the game, only in this guide, such as the point where two transistors meet.

The course's signals are named like `$src1_value`. Where this guide builds one, it names it the same way in capitals, without the `$`: `SRC1_VALUE`. This guide does not put spaces in names.
