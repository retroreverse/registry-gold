# Registry Gold 1.03 for Worldgroup 3 DOS: `ANXREG.DLL`

Byte-identical rebuild from C (`cmp -s` exit 0). **Do not publish or commit** `SRC/LICENSE.H`, `SRC/ANXACT.C`
(the vendor's activation check and its constants), `ref/`, `build/` or `ANXREG.DLL`.

| | |
|---|---|
| Archive | `Registry Gold 1.03 [W3REGIST].zip`, member `ANXREG.DL_` (compress(1) format) |
| Size | 55,325 bytes |
| SHA-256 | `a50a5c28909536501e6151c8bb520975d5f9fcef9823a556791325ce6c45fd31` |

    python3 build.py      # deletes build/, ref/ and ANXREG.DLL, builds, compares; exit 0 only when identical
    python3 compare.py    # the comparison alone, with a fresh copy from the archive

## Not covered

- **`Registry Gold 1.03a [W2REGIST].zip`** is not a twin. Its `ANXREG.DLL` (54,958 bytes, SHA-256 `eafa8d95...`) was
  linked by TLINK 6.1 with a 1991 Borland start-up, imports `MAJORBBS` instead of `WGSERVER`, and has other segment
  sizes throughout. It needs a Worldgroup 2 build of its own; not attempted.
- **`ANXFED2.DLL`** (FEdit II, the full-screen editor in the same zip) is a separate support library; not rebuilt.

## Toolchain

- Borland C++ 5.0 `BCC.EXE` (16-bit, run under Wine), TLINK 7.1 and IMPLIB (DOSBox), TASM 4.0 (start-up object only).
- Worldgroup 3.00 DOS SDK: headers, `WGSMSX`, `WGSERVER.DEF`, `GALGSBL.DEF`, `NODEF.DEF`. Phar Lap 286 3.12: `PHAPI.LIB`,
  and `MKLIB.BAT`, which turns Borland's `CH.LIB` into `BCH286.LIB`.
- Compiler flags are those of the SDK's `GCRULES.MAK`: `-2 -P-c -d -mh! -h -Tt -K -c -Ob -Oe -Os -k- -Ol -Op` and its
  defines. Linker: `/m /n /s /Twd`, libraries `PHAPI WGSERVER GALGSBL BCH286`.
- Link order: `C0WGDLL ANXREG ANXLOALK ANXGLFIX ANXACT ANXFE2`. TLINK packs the last four code segments into segment 3.

## Start-up object

The SDK links `bc5\lib\c0phdll.obj`; no copy is known here. `research/dos-gsbl-wg3/src96/c0wgdll.asm` (a reconstruction)
stands in. `prepare.py` changes a staged copy of it, as in the other WG3 DOS rebuilds: the names of Borland's `C0D.ASM`,
the `__setupio` external (it pulls in the stdio set-up code), a paragraph-aligned `_FPSEG`, the empty `FARORDER` segment.
This is the only assembler in the build. The match shows that it links the same, not that it is the same file.

## One step after the link: the version stamp

TLINK's output (`build/LINKED.DLL`, 55,300 bytes) is the first 55,300 bytes of the original. The last 25 bytes are a
stamp by a tool of annex.com: the string `[[[DLLVERSION=1.03]]]`, a zero, a blank, and the version as two bytes (minor,
major). All 41 Annex DLL copies found in the module archives end with the same record, each with its own version. The
original tool is lost. `TOOLS/VERSTAMP.C` stands in: it finds the version string inside the DLL just linked, derives the
record from it and appends it. It changes nothing in the image and holds no data of this DLL.

## The source

Original: the names of the exported functions, the message names (`ANXREG.MSG`), the strings. Ours: all other names, the
comments, the file names and the split of the headers. `Original:` in a comment marks behaviour that looks like a mistake
and is kept. The statement order and the early returns follow the compiler's jumps.

`analysis/`: `fdiff.py` (function-by-function difference; never shows the activation code), `nedis.py` (disassembler),
`mkprivate.py` (wrote `LICENSE.H` from the DLL without showing the values).
