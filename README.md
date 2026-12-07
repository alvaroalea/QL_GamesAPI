# QL GamesAPI

A set of small, self-contained libraries for writing **games on the Sinclair QL** (Motorola 68008 @ 7.5 MHz, Mode 8: 256×256, 8 colours, and Mode 4: 512×256, 4 colours) in C, with the hot paths in 68000 assembly.

The goal is to make game development on the QL **easier for both humans and AIs**:

- Every module is a **small C89 API** (built with XTC68 / `qcc` and `as68`) that hides the painful parts of the hardware: screen layout, clipping, fonts, 3D projection, sound chips.
- Every module has a **portable C reference implementation** that also builds on a PC with `gcc`, so code can be tested quickly and the assembly can be verified bit by bit against it.
- Every module ships **two sets of documentation**: `doc/` for people (guides, API reference, internals) and `claude/` for AI assistants (short operational summaries, contracts, pitfalls, and how to verify changes). An AI can pick up a module, use it and modify it safely by reading just `claude/README.md`.

> **Status:** work in progress. Everything is tested on a PC and in an emulated QL (sQLux). **Nothing has been verified yet on real QL hardware.**

## Modules

| Module | What it does | Status |
|---|---|---|
| [`ql3d/`](ql3d) | Flat-shaded 3D engine with back-face culling for small convex objects (ships, rocks, simple buildings), *Elite*-style. Full engine in 68000 assembly, bit-exact against the C reference, about 5× faster than it (≈19 ms per average frame at 128×128). Includes a model builder (`qlmodel.py`), optional hardware double buffering (Minerva + F3) and a demo with 31 models. | Working |
| [`qltext/`](qltext) | Text output for Mode 8 and Mode 4: opaque / transparent / XOR drawing, pixel-exact positioning and clipping, fixed and proportional fonts, left/centre/right alignment, justification and word wrap, inline colour codes, shadow and outline, cursor mode, fast 8×8 cell path. Ships with fonts extracted from classic QL games as `QLF1` blocks. | Working |
| [`qlsound/`](qlsound) | Music and sound effects for an AY-3-8910-compatible PSG added to the QL (QLiont/Next, PiStorm, QSound, QIMSI Gold): board detection, 3-channel music player, SFX, pause and fade, optional 50 Hz interrupt hook. Includes a PT3 → `PSG1` converter. | Player tested on PC; board detection **not tested on hardware** |
| `qlgame/` | Reserved for the game-level layer (main loop, input, timing, glue between modules). | Empty |
| [`qlmouse/`](qlmouse) | Mouse for Mode 8 and Mode 4: QIMSI, QIMI (QLiont/Next), mICE, Thor, plus keyboard emulation (cursors, F1–F5 / StarMouse) behind one API. Absolute position, 3 buttons + wheel + double click, 50 Hz / external interrupt hooks, customizable pointers with background save/restore compatible with Minerva double buffering (F3). | PC-tested; assembly tested in sQLux; **not tested on real hardware** |

## Repository layout

```
QL_GamesAPI/
├── ql3d/       3D engine        (include/ src/ asm/ examples/ tools/ tests/ doc/ claude/)
├── qltext/     text and fonts   (include/ src/ asm/ fonts/ examples/ tools/ tests/ doc/ claude/)
├── qlsound/    PSG music + SFX  (include/ src/ examples/ tools/ tests/ doc/ claude/)
├── qlmouse/    mouse + pointer  (include/ src/ examples/ tests/ qltest/ doc/ claude/)
└── qlgame/     (planned)
```

Each module follows the same conventions:

| Folder | Contents |
|---|---|
| `include/` | Public headers: the only thing you need to `#include`. |
| `src/` | C sources; the C version is the *reference* and wins over the assembly if they differ. |
| `asm/` | `as68` assembly, usually **generated** by `tools/gen_asm.py`. |
| `tools/` | Python helpers (model builder, font extractor, PT3 converter, generators). |
| `examples/` | Minimal usage examples plus fuller demos; most can run on PC as well as on the QL. |
| `tests/`, `qltest/` | PC tests, and tests that run **inside the emulated QL**. |
| `doc/` | Documentation for humans. |
| `claude/` | Documentation for AI assistants. |
| `Makefile` | `make test`, `make ql`, `make ql-check`, … |

## Quick taste

```c
#include "qltext.h"
#include "qltext_fonts.h"

qt_font f; qt_ctx c;
qt_font_init(&f, qtf_xcom_s);              /* 6x9 font */
qt_open(&c, (void *)0x20000, QT_MODE8);    /* QL screen */
qt_set_font(&c, &f);
qt_set_colors(&c, QT_WHITE, QT_BLACK);
qt_puts(&c, 10, 20, "Hello, QL");
```

```c
#include "ql3d.h"

ql3d_init(back, (u8 *)0, 48, 31, 160, 128);   /* 160x128 window, back = 32 KB buffer */
ql3d_set_projection(110, 192);
for (;;) {
    ql3d_begin(0);
    ql3d_mat_euler(rot, 20, angle, 5);
    ql3d_draw(model_ship, rot, 0, 0, 220);
    ql3d_end();
    ql3d_blit_to((u8 *)0x20000);
}
```

```c
#include "psg.h"

const psg_desc_t *d = psg_search();           /* NULL if there is no PSG */
if (d && psg_init(d) == 0) psg_play(song, 1); /* 1 = loop */
/* 50 times per second (interrupt or game loop): */
psg_tick();
```

## Requirements

- **Target (QL):** [XTC68](https://github.com/stefanhaustein/xtc68) (`qcc`, `as68`, linker).
- **Development (PC):** `gcc`, `make`, `python3`.
- **Emulator:** sQLux, for the in-emulator tests (`make qltest` in `ql3d` and `qltext`; the 3D one takes over 15 minutes).

## Building and testing

Run from inside each module directory:

```sh
make test        # PC tests of the C reference (qltext, qlsound)
make host        # PC tests (ql3d)
make ql          # build QL objects (ql3d; needs XTC68)
make ql-check    # check everything compiles and links with xtc68 (qltext, qlsound)
make qltest      # assembly == C reference, bit by bit, in the emulated QL
```

See each module's `README.md` for the exact commands and the list of files you need to copy into your own project. All modules are meant to be copied or referenced from a game's Makefile with `-I<module>/include`.

## Documentation

| Module | For humans | For AIs |
|---|---|---|
| ql3d | [`ql3d/doc/README.md`](ql3d/doc/README.md) | [`ql3d/claude/README.md`](ql3d/claude/README.md), [`ql3d/CLAUDE.md`](ql3d/CLAUDE.md) |
| qltext | [`qltext/doc/README.md`](qltext/doc/README.md) | [`qltext/claude/README.md`](qltext/claude/README.md) |
| qlsound | [`qlsound/doc/README.md`](qlsound/doc/README.md) | [`qlsound/claude/README.md`](qlsound/claude/README.md) |

## Design principles

1. **C first, assembly second.** The C reference defines the behaviour; the assembly must match it exactly.
2. **Small, independent modules.** Use only the ones your game needs; no module depends on a heavy runtime.
3. **No hidden system takeover.** For example, `qlsound` never claims an interrupt unless you opt in to its hook.
4. **Verified, not assumed.** Tests compare against oracles (pixel-by-pixel, bit-by-bit), and anything not yet tested on real hardware is labelled as such.
5. **Documented for two audiences**, so an AI assistant can build or modify QL games without guessing.

## Origins

The text and 3D modules grew out of an analysis of the author's QL games (QL_Elite, QL_XCom, QL_SCUMM, QL_FS), gathering the techniques each one used into reusable libraries.

## License

Released under the GNU Lesser General Public License (LGPL); see [`LICENSE`](LICENSE).
