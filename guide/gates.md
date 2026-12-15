# Gates

The course starts with logic gates: an [inverter](https://github.com/stevehoover/LF-Building-a-RISC-V-CPU-Core-Course/blob/main/course.md#lab-inverter), then `AND`, `OR`, `XOR`, `NAND`, `NOR`, and `XNOR` in its [Logic Gates](https://github.com/stevehoover/LF-Building-a-RISC-V-CPU-Core-Course/blob/main/course.md#lab-logic-gates) lab, each written as one line of TL-Verilog. In Tiny Logic you build them, from transistors, the way real RISC-V chips are built: in **CMOS**. This chapter makes fifteen gate chips, including those and a few more that will come in handy later. Everything you build later will start with these basic building blocks.

![The course's table of logic gates: NOT, AND, OR, XOR, NAND, NOR, and XNOR, with their symbols and truth tables](images/Logic_Gates.png)

| Gate | Function | In the course | Built from |
|---|---|---|---|
| `NOT` | `NOT(A)` | `! $a` | 2 transistors |
| `NAND` | `NOT(AND(A, B))` | `!($a & $b)` | 4 transistors |
| `NAND3` | `NOT(AND(A, B, C))` | | 6 transistors |
| `AOI21` | `NOT(OR(AND(A, B), C))` | | 6 transistors |
| `AOI22` | `NOT(OR(AND(A, B), AND(C, D)))` | | 8 transistors |
| `NOR` | `NOT(OR(A, B))` | `!($a \| $b)` | 4 transistors |
| `NOR3` | `NOT(OR(A, B, C))` | | 6 transistors |
| `OAI21` | `NOT(AND(OR(A, B), C))` | | 6 transistors |
| `OAI22` | `NOT(AND(OR(A, B), OR(C, D)))` | | 8 transistors |
| `AND` | `AND(A, B)` | `$a & $b` | a `NAND` and a `NOT` |
| `AND3` | `AND(A, B, C)` | | a `NAND3` and a `NOT` |
| `OR3` | `OR(A, B, C)` | | a `NOR3` and a `NOT` |
| `OR` | `OR(A, B)` | `$a \| $b` | a `NOR` and a `NOT` |
| `XOR` | `XOR(A, B)` | `$a ^ $b` | a `NOR` and an `AOI21` |
| `XNOR` | `NOT(XOR(A, B))` | `!($a ^ $b)` | a `NAND` and an `OAI21` |

Built in this order, each gate has a lot in common with a previous gate, usually the one right before it, so you can modify each circuit on the bench as you save each version as a new gate chip.

## How CMOS gates work

A **transistor** is an electronic switch that connects to three wires. One of the wires, the **gate**, takes an input signal, and controls whether power can flow between the other two wires. The game has two kinds, and CMOS ("complementary metal-oxide-semiconductor") uses both:

- The **`N-MOSFET`** conducts when its gate is **1**. It connects things to ground.
- The **`P-MOSFET`** conducts when its gate is **0**. It connects things to power.

Every CMOS gate has an output with two networks of transistors connecting it to the input(s):

- A **pull-up network** of `P-MOSFET`s between `POWER` and the output. When this network conducts, the output is "pulled up" to the circuit voltage (5V in the Tiny Logic simulation), a logical **1**.
- A **pull-down network** of `N-MOSFET`s between the output and `GROUND`. When this network conducts, the output is "pulled down" to ground, a logical **0**.

Each input drives one transistor in each network. The two networks are built in complementary fashion. Everywhere one has transistors in series, the other has them in parallel, and vice versa.

- A group of transistors in **series** only conducts as a group if power can flow through **all** of them. This is a logical **`AND`**.
- A group of transistors in **parallel** conducts as a group if power can flow through **any** of them. This is a logical **`OR`**.

Because the networks complement each other, for every combination of inputs exactly one of them conducts: the output is always driven, to 1 or to 0, and there is never a circuit path from power directly to ground. In a real chip, this minimizes power loss for a circuit when it's not changing state. That is why CMOS gained popularity over older logic gate technologies even though it requires more transistors.

The nature of CMOS networks leads to the following emergent properties:

- **Every CMOS gate inverts.** `AND` and `OR` might seem like the simplest building blocks of logic, but with CMOS the single stage gates turn out to be `NOT`, `NAND`, `NOR`, etc. You will use those with an additional `NOT` to build the "simpler" gates. Most logic circuits will be optimized to minimize the number of extra inverters, and so they will naturally invert once at each stage. If you follow a "true" signal through a circuit it will often alternate between 1 and 0.
- **Any series and parallel network works,** not just all-series or all-parallel. `AOI21` is `NOT(OR(AND(A, B), C))` in one stage with six transistors, while the version built from three separate gates would take fourteen transistors. The Tiny Logic simulation abstracts away individual transistors, but in a real circuit this is an important metric to optimize, so real chips frequently use these compound gates.
- **Gate networks stay small.** In a real chip, it takes time for a signal to propagate through transistors in series. Every gate you chain together slows down the circuit. The reduction from 3 gates to 1 in the previous paragraph also makes the circuit faster.
- **If the game reports a short circuit** (red flashing wires), a pull-up and a pull-down network are conducting at the same time. One of them has a series pair where it needs a parallel pair, or the other way around.

## Parts

| Part | Pins | How it's used |
|---|---|---|
| `POWER` | `OUT` | the top of every pull-up network |
| `GROUND` | `IN` | the bottom of every pull-down network |
| `P-MOSFET` | `GATE (CONTROL)`, `SOURCE (TOP, FROM +)`, `DRAIN (BOTTOM, OUT)` | pull-up transistors |
| `N-MOSFET` | `GATE (CONTROL)`, `DRAIN (TOP, IN)`, `SOURCE (BOTTOM, OUT)` | pull-down transistors |
| `TOGGLE` | `OUT` | a gate input |
| `BIT LIGHT` | `IN` | the gate's output, named `OUT` |

Both transistors are drawn the same way by default: power at the top, ground at the bottom. So in every diagram in this chapter, a transistor's top pin is the one wired upward and its bottom pin the one wired downward, whichever kind it is.

Use as many `POWER` and `GROUND` parts as is convenient: every `POWER` is the same power, and every `GROUND` is the same ground, as if you had wired them all together.

## Game Notes

The following points apply specifically to Tiny Logic:

- **Default chip pin order comes from part position.** By default, a chip's input pins are ordered by where its `TOGGLE`s and `DIAL`s sit: top to bottom and left to right. In this chapter the upper network transistors are arranged so that you could attach toggles to them and get the desired default pin order of `A`, `B`, `C`, etc. The `CHIP STUDIO` window, which restyles chips, will let you move chip pins around, but this should be avoided until later in the project when designing more complex chips.
- **Leave room between parts.** At this stage we are going to run "physical" wires to make every connection. Those take space on the board, and can't intersect components or pins. Leave gaps between components, and extra space around pins, so wires have room to route without taking the long way around.
- **At most 12 input wires** in a chip that contains transistors and other electrical components. This is a limit of the game feature that abstracts chips into truth tables to speed up the simulation. All the gates in this chapter are well within the limit, but keep it in mind if you start to experiment.
- **Least significant bits go on the top and right**. The game parts that deal with multiple bits put the lowest (the "1s digit") at the top or the right, depending on the orientation. Your chips should follow this convention to avoid unnecessary crossing of wires.
- The only exception to this is in the `CREATE COMPONENT` window, where the `IN:` pins are listed with the lowest pin on the left. This can be confusing, because it sits next to the truth table, which follows the convention for inputs and lists the lowest input on the right. Outputs in the truth table are the other way around: the first output is on the left.
- **Truth tables are read left to right.** A truth table tells you what output is produced by every combination of inputs. An entry of "001 10" for a chip with 3 inputs and 2 outputs means that if only the first input (the top pin, written last) is on then only the first output is on. The `CREATE COMPONENT` window shows the truth table for the chip you are making. The table is arranged to be read left to right, then top to bottom, so "000" is the start of the first row, then "001" is next on the first row, etc. This chapter will present truth tables in both the traditional format (one column, pins ordered as in the chip) for educational purposes and the game format (two columns, left to right, pins ordered bottom first) for comparison.

## Making a gate chip

1. If you're on the main board, double-click the `BENCH` to work inside it.
2. Place a `TOGGLE` for each input, named `A`, `B`, and so on, in a column on the left, leaving gaps of at least three tiles for additional components or wires later.
3. Place a `BIT LIGHT` to the right and name it `OUT`.
4. Place the transistors, `POWER`s, and `GROUND`s, and wire them as the gate's diagram shows. Wire each toggle to the `GATE (CONTROL)` pin of every transistor marked with its name (the `->` arrows in the diagrams), and the output node to `OUT`.
5. Try every input combination and check `OUT` against the gate's table.
6. Select all of the gate's parts (drag a box around them), press `C` to open the `CREATE COMPONENT` window, name the chip, and press `Enter`. Check that the truth table the window shows matches.

The parts stay on the bench after step 6. The next gate starts from them.

In the diagrams, `A -> P-MOSFET` is a wire from toggle `A` to that transistor's `GATE (CONTROL)` pin. Wires join only at `+`; where one line crosses another, they do not connect.

## `NOT`

Remember that every CMOS gate inverts? This one doesn't do anything else, simply outputting the opposite of its input. It is the simplest CMOS gate and a good starting point.

```
       POWER
         |
A -> P-MOSFET
         |
         +-----> OUT
         |
A -> N-MOSFET
         |
      GROUND
```

Build this gate circuit in the bench as explained earlier, with one `P-MOSFET` from `POWER` to the output, one `N-MOSFET` from the output to `GROUND`, and `A` connected to both gates. When `A` is 0 the top one conducts and the bottom one doesn't, connecting `OUT` to `POWER`, outputting a logical 1; when `A` is 1 the bottom one conducts and the top one doesn't, connecting `OUT` to `GROUND`, outputting a logical 0.

Here is the traditional truth table for this gate:

| A | NOT |
|---|---|
| 0 | 1 |
| 1 | 0 |

Select all of the parts and press `C` ("Make a chip"). In the `CREATE COMPONENT` window, make sure the truth table matches:

```
0 1    1 0
```

Name the chip `NOT`, optionally put it in a category like `LOGIC GATES`, then click `CREATE`. You might get a warning about another chip of the same name in the game's chip library; that is safe to proceed past.

Congratulations, you've made a reusable component. You never have to build a `NOT` gate from two transistors again. Any time you need it in the future, you can add it from the parts window.

Next, **copy the circuit** before proceeding. Press `Ctrl+C` to put the still-selected components on the clipboard. The `NAND` family below grows out of this circuit. When it comes time to build `NOR`, you'll want to start over from here, and having it copied will save you needing to place a `NOT` to copy it out then. Don't copy anything else until then. You can still use `Ctrl+D` to duplicate components without putting them on the clipboard.

## `NAND`

`AND` would tell us when both inputs are on. As explained earlier, we're starting with the simpler-in-CMOS `NAND`, which addresses the same question with the opposite answer.

```
       POWER           POWER
         |               |
A -> P-MOSFET   B -> P-MOSFET
         |               |
         +---------------+-----> OUT
         |
A -> N-MOSFET
         |
B -> N-MOSFET
         |
      GROUND
```

Starting from the `NOT` circuit that's still on the bench:

1. Add toggle `B` below `A`.
2. Add a second `P-MOSFET`, in **parallel** beside the first: top pin to a `POWER`, bottom pin to the output, gate from `B`. You might need to move the output farther to the right to keep your wires tidy.
3. Add a second `N-MOSFET`, in **series** between the first and the `GROUND`. You will probably need to move the `GROUND` farther down to make room. Connect `B` to the new gate.

`OUT` is 0 only when both `N-MOSFET`s conduct, which is when `A` and `B` are both 1. At the same time, both `P-MOSFET`s are off, cutting off the path from `POWER` to `OUT`.

| A B | NAND |
|---|---|
| 0 0 | 1 |
| 0 1 | 1 |
| 1 0 | 1 |
| 1 1 | 0 |

In the `CREATE COMPONENT` window, with the bottom pin first:

```
00 1    01 1
10 1    11 0
```

Make the chip `NAND`.

## `NAND3`

Like `NAND`, but with three inputs. The 3-input gates are for later convenience; you could put two or three smaller gates together to build them as needed, but your later boards will be more compact and easy to understand if you use these. Also they present the same sort of transistor savings as the more complex compound gates.

```
       POWER           POWER           POWER
         |               |               |
A -> P-MOSFET   B -> P-MOSFET   C -> P-MOSFET
         |               |               |
         +---------------+---------------+-----> OUT
         |
A -> N-MOSFET
         |
B -> N-MOSFET
         |
C -> N-MOSFET
         |
      GROUND
```

From the `NAND`: add toggle `C` below `B`, a third `P-MOSFET` in parallel, and a third `N-MOSFET` in series, the same way as before.

`OUT` is 0 only when `A`, `B`, and `C` are all 1.

| A B C | NAND3 |
|---|---|
| 0 0 0 | 1 |
| 0 0 1 | 1 |
| 0 1 0 | 1 |
| 0 1 1 | 1 |
| 1 0 0 | 1 |
| 1 0 1 | 1 |
| 1 1 0 | 1 |
| 1 1 1 | 0 |

In the `CREATE COMPONENT` window:

```
000 1    001 1
010 1    011 1
100 1    101 1
110 1    111 0
```

Make the chip `NAND3`.

## `AOI21`

This is a compound gate chip. It is the first of a family of similar chips with slightly different counts and arrangements of internal gates.

```
       POWER           POWER
         |               |
A -> P-MOSFET   B -> P-MOSFET
         |               |
         +-------+-------+
                 |
          C -> P-MOSFET
                 |
         +-------+-------+-----> OUT
         |               |
A -> N-MOSFET            |
         |               |
B -> N-MOSFET   C -> N-MOSFET
         |               |
      GROUND          GROUND
```

`OUT = NOT(OR(AND(A, B), C))`.

From the `NAND3`, move the `C` transistors from one kind of connection to the other:

1. Pull-up: `C`'s `P-MOSFET` goes in **series** with the `A` and `B` pair. Delete the wires from `A`'s and `B`'s bottom pins to the output, and the wire from `C`'s top pin to `POWER`. Wire `A`'s bottom pin, `B`'s bottom pin, and `C`'s top pin together. `C`'s bottom pin stays on the output.
2. Pull-down: `C`'s `N-MOSFET` comes out of the series chain and goes in **parallel** with the `A`-`B` series pair. Delete the wire between `B`'s bottom pin and `C`'s top pin. Wire `B`'s bottom pin to `GROUND`, and `C`'s top pin to the output.

Check the complementary nature of the two halves of the circuit: in the pull-up, `A` and `B` are in parallel and that pair is in series with `C`; in the pull-down, `A` and `B` are in series and that pair is in parallel with `C`.

**What it does.** The output is 0 when `C` is 1, or when `A` and `B` are both 1. The name spells out the steps: **A**ND (`A` with `B`), then **O**R (with `C`), then **I**nvert. "21" means one 2-input AND group plus 1 single input.

| A B C | AOI21 |
|---|---|
| 0 0 0 | 1 |
| 0 0 1 | 0 |
| 0 1 0 | 1 |
| 0 1 1 | 0 |
| 1 0 0 | 1 |
| 1 0 1 | 0 |
| 1 1 0 | 0 |
| 1 1 1 | 0 |

In the `CREATE COMPONENT` window:

```
000 1    001 1
010 1    011 0
100 0    101 0
110 0    111 0
```

Make the chip `AOI21`.

**What it is for:** any condition of the form "this, or both of those", especially when inverted output is needed. At the end of this chapter you will use one to build `XOR`: its output is 0 when both inputs are 1 (the AND pair) or when both are 0 (a `NOR` of the inputs on `C`).

## `AOI22`

This chip extends the second group of the `AOI21` from 1 input to 2.

```
       POWER           POWER
         |               |
A -> P-MOSFET   B -> P-MOSFET
         |               |
         +---------------+
         |               |
C -> P-MOSFET   D -> P-MOSFET
         |               |
         +---------------+-----> OUT
         |               |
A -> N-MOSFET   C -> N-MOSFET
         |               |
B -> N-MOSFET   D -> N-MOSFET
         |               |
      GROUND          GROUND
```

`OUT = NOT(OR(AND(A, B), AND(C, D)))`.

From the `AOI21`:

1. Add toggle `D` below `C`.
2. Pull-up: a `P-MOSFET` for `D` in **parallel** with `C`'s: top pin connected to the top of `C` and the bottoms of `A` and `B`, bottom pin to the output.
3. Pull-down: an `N-MOSFET` for `D` in **series** below `C`'s: move `C`'s `GROUND` down to it, as you did for `NAND`.

**What it does.** Two AND groups of two inputs each ("22"), ORed, then inverted, in one stage of eight transistors.

| A B C D | AOI22 |
|---|---|
| 0 0 0 0 | 1 |
| 0 0 0 1 | 1 |
| 0 0 1 0 | 1 |
| 0 0 1 1 | 0 |
| 0 1 0 0 | 1 |
| 0 1 0 1 | 1 |
| 0 1 1 0 | 1 |
| 0 1 1 1 | 0 |
| 1 0 0 0 | 1 |
| 1 0 0 1 | 1 |
| 1 0 1 0 | 1 |
| 1 0 1 1 | 0 |
| 1 1 0 0 | 0 |
| 1 1 0 1 | 0 |
| 1 1 1 0 | 0 |
| 1 1 1 1 | 0 |

In the `CREATE COMPONENT` window:

```
0000 1    0001 1
0010 1    0011 0
0100 1    0101 1
0110 1    0111 0
1000 1    1001 1
1010 1    1011 0
1100 0    1101 0
1110 0    1111 0
```

Make the chip `AOI22`.

**What it is for:** any condition of the form "both of these, or both of those". The standard example is an arithmetic carry. In the next chapter you will build a circuit that adds two numbers, and it needs to "carry" (send a +1 to the addition of the next higher digits) if both digits are 1, OR if exactly one of them is 1 AND it received a carry from the lower digits. This chip is also the core of a **multiplexer**, which uses one signal to choose between two others. More on that later when you build the `MUX2` chip.

## Starting over from `NOT`

`AOI22` was the last chip based on `NAND`.

Delete all of the components on the bench, then press `Ctrl+V` to paste back the `NOT` you copied earlier. If you've lost it from your clipboard you may need to go back into the `NOT` chip to copy it first.

## `NOR`

Like `NAND`, `NOR` comes before `OR` because CMOS logic makes it the simpler of the two.

```
       POWER
         |
A -> P-MOSFET
         |
B -> P-MOSFET
         |
         +---------------+-----> OUT
         |               |
A -> N-MOSFET   B -> N-MOSFET
         |               |
      GROUND          GROUND
```

You might recognize this as `NAND` turned upside down. The pull-up `P-MOSFET`s are in series and the pull-down `N-MOSFET`s in parallel.

From the pasted `NOT`:

1. Add toggle `B` below `A`.
2. Pull-up: a second `P-MOSFET` in **series** below the first. Delete the wire from the first one's bottom pin to the output; wire that pin to the new one's top pin, and the new one's bottom pin to the output.
3. Pull-down: a second `N-MOSFET` in **parallel** with the first: top pin to the output, bottom pin to a `GROUND`.

`OUT` is 1 only when both `P-MOSFET`s conduct. `OUT` is 0 when either `N-MOSFET` conducts.

| A B | NOR |
|---|---|
| 0 0 | 1 |
| 0 1 | 0 |
| 1 0 | 0 |
| 1 1 | 0 |

In the `CREATE COMPONENT` window:

```
00 1    01 0
10 0    11 0
```

Make the chip `NOR`.

Every step of the `NOR` family involves similar changes to the earlier steps of the `NAND` family with series and parallel swapped.

## `NOR3`

```
       POWER
         |
A -> P-MOSFET
         |
B -> P-MOSFET
         |
C -> P-MOSFET
         |
         +---------------+---------------+-----> OUT
         |               |               |
A -> N-MOSFET   B -> N-MOSFET   C -> N-MOSFET
         |               |               |
      GROUND          GROUND          GROUND
```

From the `NOR`: add toggle `C` below `B`, a third `P-MOSFET` in series at the bottom of the chain, and a third `N-MOSFET` in parallel.

`OUT` is 1 only when all three inputs are 0.

| A B C | NOR3 |
|---|---|
| 0 0 0 | 1 |
| 0 0 1 | 0 |
| 0 1 0 | 0 |
| 0 1 1 | 0 |
| 1 0 0 | 0 |
| 1 0 1 | 0 |
| 1 1 0 | 0 |
| 1 1 1 | 0 |

In the `CREATE COMPONENT` window:

```
000 1    001 0
010 0    011 0
100 0    101 0
110 0    111 0
```

Make the chip `NOR3`.

## `OAI21`

```
       POWER           POWER
         |               |
A -> P-MOSFET            |
         |               |
B -> P-MOSFET   C -> P-MOSFET
         |               |
         +---------------+-----> OUT
         |               |
A -> N-MOSFET   B -> N-MOSFET
         |               |
         +-------+-------+
                 |
          C -> N-MOSFET
                 |
              GROUND
```

`OUT = NOT(AND(OR(A, B), C))`: `AOI21` with series and parallel swapped.

From the `NOR3`:

1. Pull-up: `C`'s `P-MOSFET` comes out of the series chain and goes in **parallel** with the `A`-`B` pair. Delete the wire between `B`'s bottom pin and `C`'s top pin. Wire `B`'s bottom pin to the output, and `C`'s top pin to a new `POWER`.
2. Pull-down: `C`'s `N-MOSFET` goes in **series** below the `A` and `B` pair. Delete the wires from `A`'s and `B`'s bottom pins to their `GROUND`s (delete those `GROUND`s), and the wire from `C`'s top pin to the output. Wire `A`'s bottom pin, `B`'s bottom pin, and `C`'s top pin together. `C`'s bottom pin stays on its `GROUND`.

**What it does.** **O**R (`A` with `B`), then **A**ND (with `C`), then **I**nvert: the output is 0 when `C` is 1 and at least one of `A` and `B` is 1.

| A B C | OAI21 |
|---|---|
| 0 0 0 | 1 |
| 0 0 1 | 1 |
| 0 1 0 | 1 |
| 0 1 1 | 0 |
| 1 0 0 | 1 |
| 1 0 1 | 0 |
| 1 1 0 | 1 |
| 1 1 1 | 0 |

In the `CREATE COMPONENT` window:

```
000 1    001 1
010 1    011 1
100 1    101 0
110 0    111 0
```

Make the chip `OAI21`.

**What it is for:** The `OAI21` fills the same role as the `AOI21` when the input signals are inverted. The alternating inversions of CMOS mean that you will choose between these two chips depending on whether they come first/third in a chain of gates or second/fourth.

## `OAI22`

```
       POWER           POWER
         |               |
A -> P-MOSFET            |
         |               |
B -> P-MOSFET   C -> P-MOSFET
         |               |
         |      D -> P-MOSFET
         |               |
         +---------------+-----> OUT
         |               |
A -> N-MOSFET   B -> N-MOSFET
         |               |
         +-------+-------+
         |               |
C -> N-MOSFET   D -> N-MOSFET
         |               |
      GROUND          GROUND
```

(The offset `C` and `D` up top are to honor the game's default pin placement rules, if you're putting toggles directly on the top gates instead of down the left side.)

`OUT = NOT(AND(OR(A, B), OR(C, D)))`: `AOI22` with series and parallel swapped.

From the `OAI21`:

1. Add toggle `D` below `C`.
2. Pull-up: a `P-MOSFET` for `D` in **series** below `C`'s: delete the wire from `C`'s bottom pin to the output; wire that pin to the new one's top pin, and the new one's bottom pin to the output.
3. Pull-down: an `N-MOSFET` for `D` in **parallel** with `C`'s: top pin to the node where `A`, `B`, and `C` meet, bottom pin to a `GROUND`.

| A B C D | OAI22 |
|---|---|
| 0 0 0 0 | 1 |
| 0 0 0 1 | 1 |
| 0 0 1 0 | 1 |
| 0 0 1 1 | 1 |
| 0 1 0 0 | 1 |
| 0 1 0 1 | 0 |
| 0 1 1 0 | 0 |
| 0 1 1 1 | 0 |
| 1 0 0 0 | 1 |
| 1 0 0 1 | 0 |
| 1 0 1 0 | 0 |
| 1 0 1 1 | 0 |
| 1 1 0 0 | 1 |
| 1 1 0 1 | 0 |
| 1 1 1 0 | 0 |
| 1 1 1 1 | 0 |

In the `CREATE COMPONENT` window:

```
0000 1    0001 1
0010 1    0011 1
0100 1    0101 0
0110 0    0111 0
1000 1    1001 0
1010 0    1011 0
1100 1    1101 0
1110 0    1111 0
```

Make the chip `OAI22`.

## No more transistors

Congratulations, you've placed your last transistor.

Technically you could have built just `NAND` or `NOR` and nothing else, since those are each functionally complete and every other gate can be built from them. (Wikipedia [NAND Logic](https://en.wikipedia.org/wiki/NAND_logic) and [NOR Logic](https://en.wikipedia.org/wiki/NOR_logic))

Clear the bench. From here on out, you'll be using the gates you've built to assemble increasingly complex circuits, starting with the "basic" non-inverted gates.

Use the menu in the top right to visit the `MY CHIPS` window. Select each chip you made, click `FAMILY`, then press `Enter` to accept the default family name which is the chip name minus any trailing numbers. This will allow you to switch between different sizes of similar chips in the board editor without having to redo all of the wiring.

## `AND`, `AND3`, `OR3`, and `OR`

You will build these non-inverted gates by inverting the inverted gates you already built. That sounds redundant, but it's necessary since one of the inversions is implicit. You will start with `AND`:

```
       +-------+
A ---->|       |
       | NAND  |---->[ NOT ]-----> OUT
B ---->|       |
       +-------+
```

1. Place toggles `A` and `B` in a column on the left, and a `BIT LIGHT` named `OUT` on the right.
2. Place a `NAND` with `A` and `B` connected to its inputs, and a `NOT` on its output, into `OUT`. Check the table, and make the chip `AND`.
3. Add toggle `C` below `B`. Right-click the `NAND` to do a family replacement to a `NAND3`, then wire `C` to it. Make the chip `AND3`.
4. Replace the `NAND3` with a `NOR3` and rewire it. Make the chip `OR3`.
5. Delete toggle `C`, and family replace the `NOR3` with a `NOR`. Make the chip `OR`.

### Truth tables

`AND`:

| A B | AND |
|---|---|
| 0 0 | 0 |
| 0 1 | 0 |
| 1 0 | 0 |
| 1 1 | 1 |

In the `CREATE COMPONENT` window:

```
00 0    01 0
10 0    11 1
```

`AND3`:

| A B C | AND3 |
|---|---|
| 0 0 0 | 0 |
| 0 0 1 | 0 |
| 0 1 0 | 0 |
| 0 1 1 | 0 |
| 1 0 0 | 0 |
| 1 0 1 | 0 |
| 1 1 0 | 0 |
| 1 1 1 | 1 |

In the `CREATE COMPONENT` window:

```
000 0    001 0
010 0    011 0
100 0    101 0
110 0    111 1
```

`OR3`:

| A B C | OR3 |
|---|---|
| 0 0 0 | 0 |
| 0 0 1 | 1 |
| 0 1 0 | 1 |
| 0 1 1 | 1 |
| 1 0 0 | 1 |
| 1 0 1 | 1 |
| 1 1 0 | 1 |
| 1 1 1 | 1 |

In the `CREATE COMPONENT` window:

```
000 0    001 1
010 1    011 1
100 1    101 1
110 1    111 1
```

`OR`:

| A B | OR |
|---|---|
| 0 0 | 0 |
| 0 1 | 1 |
| 1 0 | 1 |
| 1 1 | 1 |

In the `CREATE COMPONENT` window:

```
00 0    01 1
10 1    11 1
```

Clear the bench.

## `XOR` and `XNOR`

`XOR` means "eXclusive OR", "this or that but not both". Put another way, `XOR` tells you when the inputs are not the same.

A simple, obvious logical formula for `XOR` might be `OR(AND(A, NOT(B)), AND(B, NOT(A)))`, but that would be inefficient to produce physically. Instead, you will take advantage of the inverting logic gates by building the much cheaper (in terms of transistors) `NOT(OR(AND(A, B), NOR(A, B)))`.

```
              +-------+
A ---+------->| A     |
     |        |       |
B ---|--+---->| B     |
     |  |     | AOI21 |---> OUT
     |  |  +->| C     |
     |  |  |  +-------+
     |  |  +-------------+
     |  |     +-------+  |
     +--|---->| A     |  |
        |     |  NOR  |--+
        +---->| B     |
              +-------+
```

1. Place toggles `A` and `B` in a column on the left and a `BIT LIGHT` named `OUT` on the right.
2. An `AOI21` with `A` and `B` on its AND pair (its `A` and `B` pins) and its output to `OUT`.
3. A `NOR` with inputs `A` and `B` and its output to the `AOI21`'s `C` input.

| A B | NOR | XOR |
|---|---|---|
| 0 0 | 1 | 0 |
| 0 1 | 0 | 1 |
| 1 0 | 0 | 1 |
| 1 1 | 0 | 0 |

In the `CREATE COMPONENT` window:

```
00 0    01 1
10 1    11 0
```

Make the chip `XOR`.

4. Replace the `NOR` with a `NAND`, and the `AOI21` with an `OAI21`, wired the same way.

`OUT = NOT(AND(OR(A, B), NAND(A, B)))`: 1 when both inputs are the same, otherwise 0.

| A B | NAND | XNOR |
|---|---|---|
| 0 0 | 1 | 1 |
| 0 1 | 1 | 0 |
| 1 0 | 1 | 0 |
| 1 1 | 0 | 1 |

In the `CREATE COMPONENT` window:

```
00 1    01 0
10 0    11 1
```

Make the chip `XNOR`.

**What they are for:** `XOR` is the 1s digit of the result when adding two bits. `XOR` allows one wire to conditionally flip another wire, a toggling `NOT`, which the branch chapter uses to flip a comparison. `XNOR` is 1 when two bits are equal: a 1-bit equality test.

Clear the bench. The chapter's fifteen chips are done.

Visit the `MY CHIPS` window again and give `AND`, `AND3`, `OR3`, and `OR` families the same way as before, so that `AND` and `AND3`, and `OR` and `OR3`, can be swapped for each other.

## Using these gates

The course writes `&`, `|`, and `^`, and lets a tool pick the gates to build the resulting chip. In this guide, you'll be designing the chip yourself, with the following guidelines:

- **Prefer the inverting gates.** `NAND`, `NOR`, and the compound gates are one stage; `AND` and `OR` are two. Two inverting stages in a row cancel out while flipping the `AND`/`OR` nature of the later one. Distributing the outer `NAND` of `NAND(NAND(A, B), NAND(C, D))` converts the inner `NAND`s to `AND`s (the canceled inversion) and the outer `NAND` to `OR` (the flipped nature), resulting in `OR(AND(A, B), AND(C, D))`.
- **Carry a signal inverted when the next gate wants it that way**, and **indicate inverted signals by name**. This guide uses `/A` to represent an inverted `A` signal, but other conventions exist.
- **Use one compound gate** (`AOI21`, `OAI21`, `AOI22`, `OAI22`) where possible to avoid building similar functionality from individual gates.

A gate's inputs are interchangeable within a group (e.g. the two inputs of a `NAND`, the AND pair of an `AOI21`). The guide tends to order inputs and components to reduce crossing wires. This usually means data buses at the top, then inputs from other chips in the order they output them, then other data bits, followed by reset, enable/disable, and clock inputs.
