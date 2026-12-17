# Elite: The New Kind patches

Elite: The New Kind is Christian Pinder's C reimplementation of Elite (2001), a game Frontier and Ian Bell hold rights in. A port of it runs on the guide's RV32I CPU with the [vector screen](../../additions/vector-screen.md) and [keyboard](../../additions/keyboard.md) additions. The port itself is not published here, only its patches to New Kind:

| Patch | What it changes |
|---|---|
| `0001-planet-sun-flags.patch` | the planet and the sun (ship types -1 and -2) no longer read `initial_flags` out of bounds |
| `0002-fixed-point.patch` | fixed point in place of `double`: the CPU has no floating point |
| `0003-text-log.patch` | messages also go to `gfx_log_text`, for the text screen |
| `0004-randint-no-divide.patch` | `randint` without a divide, with the same results |

## Source and applying the patches

New Kind is at https://github.com/fesh0r/newkind, commit `847521462059a116ca82c80098010331e510a638` (the 2003 import of release 1.0). `fetch.sh` clones it into `newkind/` and applies the patches in order:

```
git clone https://github.com/fesh0r/newkind.git newkind
git -C newkind checkout 847521462059a116ca82c80098010331e510a638
for p in patches/*.patch; do git -C newkind apply "../$p"; done
```

`fetch.sh` also fetches LLVM's compiler-rt builtins into `compiler-rt/`, which the other ports' runtime uses (`../common/README.md`).

## Shared files

Also here, and used by the other ports: `emu/rvemu.c`, the emulator for the guide's CPU; `platform/keymap.h`, the key numbers of the [key-part keyboard](../../additions/keyboard.md); and `rt/udivsi3.S`, unsigned division for RV32I.
