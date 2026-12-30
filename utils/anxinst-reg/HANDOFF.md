# Byte-Exact Whole-EXE Reconstruction — Offline Helpers Pack

All **5** distinct DOS offline helper executables across `TCPUIDCN.EXE`, `HVSTELL.EXE` (17K and 42K versions), and `ANXINST.EXE` (v1.08 Registry Gold and v1.06 HOTELeconference versions) have been reconstructed from genuine C source and verified **100% byte-identical (`cmp -s` exit 0, exact SHA-256)** against fresh extractions from their read-only source archives.

No post-link binary patching and no `db` machine-code blobs are used anywhere.

## Summary & Verification Results

| Target | Built Output | Fresh Reference | Size (bytes) | `cmp -s` | SHA-256 |
|---|---|---|---:|:---:|---|
| `TCPUIDCN.EXE` (Vircom TCPLIB 2.22-0) | `out/TCPUIDCN.EXE` | `ref/TCPUIDCN.EXE` | 67,406 | `0` (EXACT) | `aeef102a54b01faa4f279f5a08259f86e3c1ae92317ad951e92e545c2867c28a` |
| `HVSTELL.EXE` 17K (Cyber Wumpus 2010 1.00) | `out/HVSTELL_17K.EXE` | `ref/HVSTELL_17K.EXE` | 18,240 | `0` (EXACT) | `c294d59aa753c64e8d1f01f679459dfeb642eef63495b8968fd8f8f4cbf9788d` |
| `HVSTELL.EXE` 42K (Newsroom 2.03a) | `out/HVSTELL_42K.EXE` | `ref/HVSTELL_42K.EXE` | 43,622 | `0` (EXACT) | `f5accc2606687b8fd4cbd03be5ff9da09a048983173979377d4e75402ffc36b1` |
| `ANXINST.EXE` v1.08 (Registry Gold 1.03) | `out/ANXINST_REG.EXE` | `ref/ANXINST_REG.EXE` | 109,882 | `0` (EXACT) | `dee108cd953b6b875fc50d45e87c7ff1d598947efe10c44b09dbef0f57d3798c` |
| `ANXINST.EXE` v1.06 (HOTELeconference 1.09) | `out/ANXINST_HOT.EXE` | `ref/ANXINST_HOT.EXE` | 109,668 | `0` (EXACT) | `f5d86edcefeffc57f3ec27ebcff3aebfb3d95f02a25e6c9cab3e35c3b8df1b5e` |

## Source Archives (Read-Only)

All archives are under `/home/retroreverse/Claude/ibw/bbs/software/MAJORBBS-WORLDGROUP/2 Modules/`:

1. **`TCPUIDCN.EXE`**:
   `Internet & Networking/Vircom Major TCP-IP/TCPLIB - TCPLIB 2.22-0 DOS.zip` -> inner `TCPLIB.ZIP` (imploded; extracted with `unzip -p`) -> `TCPUIDCN.EXE`
2. **`HVSTELL_17K.EXE`**:
   `Games/Cyber Wumpus 2010/Cyber Wumpus 2010 1.00 DOS.zip` -> `HVSTELL.EXE`
3. **`HVSTELL_42K.EXE`**:
   `Fun & Information/Newsroom/Newsroom - HVSNR 2.03a DOS.zip` -> inner `HVSNR.ZIP` -> `HVSTELL.EXE`
4. **`ANXINST_REG.EXE` (v1.08)**:
   `Fun & Information/Registry Gold/Registry Gold 1.03 [W3REGIST].zip` -> `ANXINST.EXE`
5. **`ANXINST_HOT.EXE` (v1.06)**:
   `Chat & Teleconference/HOTELeconference/HOTELeconference 1.09 [W2HOTEL].zip` -> `ANXINST.EXE`

## Directory Layout

- `build.py` — Self-contained build & verification harness. Deletes `obj/`, `out/`, `ref/` first, extracts fresh reference EXEs from the read-only source archives, compiles and links all 5 EXEs under headless `dosbox-staging`, runs `cmp -s` on all 5 targets, and exits `0` only if every binary matches byte-for-byte.
- `tcpuidcn/src/TCPUIDCN.C` — Vircom Major TCP/IP User-ID converter (`TCPUIDCN.EXE`).
- `hvstell-17k/src/HVSTELL.C` — High Velocity Software `HVSTELL.EXE` (17K / BC 3.1 build).
- `hvstell-42k/src/HVSTELL.C` — High Velocity Software `HVSTELL.EXE` (42K / BC 4.52 build).
- `anxinst/src/ANXINST.C` — ANNEX module installer (`-DANXINST_108` selects v1.08; unset selects v1.06).
- `anxinst/src/COMPRESS.C` — ANNEX LZSS/Huffman archive decompressor linked into `ANXINST.EXE`.
- `anxinst/src/lgcomm/*.C` — 10 reconstructed Galacticomm Worldgroup 1.00 8086 `LGCOMM.LIB` C modules (`CATASTRO.C`, `CLOSE.C`, `DSKUTL.C`, `EXPLODE.C`, `LINGO.C`, `MSGRDR.C`, `OPEN.C`, `SETCNF.C`, `SPR.C`, `STZCPY.C`) that differ from the MajorBBS 6.25 SDK `LGCOMM.LIB`.

## Compilers, Flags, & Link Orders

All DOS builds run inside `dosbox-staging --noprimaryconf --nolocalconf` with `SDL_VIDEODRIVER=dummy`, `SDL_AUDIODRIVER=dummy`, `TZ=UTC`, and `DISPLAY`/`WAYLAND_DISPLAY` unset.

### 1. `TCPUIDCN.EXE` (67,406 bytes)
- **Compiler / Linker**: Borland C++ 4.52 (`research/dos-ico/toolchain/BC45`)
- **Headers / Libs**: Worldgroup 2.00 headers (`research/wg200-patches/work/base200/src`), Worldgroup 2.00 `LGCOMM.LIB` (`research/wg200-patches/toolchain/WG20DLIB`)
- **Compile**: `BCC -ml -2 -d -DTSC_C -c -IB:\INCLUDE;S:\ TCPUIDCN.C`
- **Link**: `TLINK B:\LIB\C0L TCPUIDCN, TCPUIDCN.EXE, TCPUIDCN.MAP /m, L:\LGCOMM B:\LIB\EMU B:\LIB\MATHL B:\LIB\CL`

### 2. `HVSTELL_17K.EXE` (18,240 bytes)
- **Compiler / Linker**: Borland C++ 3.1 (`reconstructions/games/return-to-zork-dos/toolchain/BC31`)
- **Compile**: `BCC -ms -O1 -Oi -c -IB:\INCLUDE HVSTELL.C`
- **Link**: `TLINK B:\LIB\C0S HVSTELL, HVSTELL.EXE, HVSTELL.MAP /m, B:\LIB\EMU B:\LIB\MATHS B:\LIB\CS`

### 3. `HVSTELL_42K.EXE` (43,622 bytes)
- **Compiler / Linker**: Borland C++ 4.52 (`research/dos-ico/toolchain/BC45`)
- **Compile**: `BCC -ms -2 -O1 -Oi -c -IB:\INCLUDE HVSTELL.C`
- **Link**: `TLINK B:\LIB\C0S HVSTELL, HVSTELL.EXE, HVSTELL.MAP /m, B:\LIB\EMU B:\LIB\MATHS B:\LIB\CS`

### 4 & 5. `ANXINST_REG.EXE` (v1.08, 109,882 bytes) & `ANXINST_HOT.EXE` (v1.06, 109,668 bytes)
- **Program Compiler / Linker**: Borland C++ 4.52 (`research/dos-ico/toolchain/BC45`) with MajorBBS 6.2x headers (`research/mbbs-62-td/toolchain/kit/SRC`)
- **8086 `LGCOMM.LIB` Compiler**: Borland C++ 3.1 (`reconstructions/games/return-to-zork-dos/toolchain/BC31`)
  - 8 standard modules (`LINGO.C`, `EXPLODE.C`, `SETCNF.C`, `CATASTRO.C`, `MSGRDR.C`, `DSKUTL.C`, `SPR.C`, `STZCPY.C`):
    `BCC -ml -P-c -d -K -c -DTSC_C [-DWG_CFG] -IB:\INCLUDE;S:\ ...`
    (`-DWG_CFG` selects `"WGSERV.CFG"` for v1.08; unset selects `"MJRBBS.CFG"` for v1.06)
  - 2 `_TEXT` file-open counter overrides (`OPEN.C`, `CLOSE.C`):
    - `BCC -ml -zC_TEXT -d -O -Z -Ob -c -IB:\INCLUDE OPEN.C`
    - `BCC -ml -zC_TEXT -d -O -Z -Oe -c -IB:\INCLUDE CLOSE.C`
  - Assembled via BC 4.52 `TLIB LGCOMM.LIB /C @TLIB.RSP` together with the unchanged `.OBJ` modules from `research/entpack-620/work/sdk625/B/LGCOMM.LIB` in exact Worldgroup 1.00 module order (`MOVMEM, SCN2MEM, FOPEN, FCLOSE, GETCH, CLOSEALL, FFLUSH, FREAD, FSEEK, GETC, PUTC, FILES, FILES2, OPEN, CLOSE, DOSCALLS, PFWIN`, then alphabetical, ending with `PHASEDBG, PDSTUB`).
- **Program Compile**:
  - `BCC -ml -2 -d -K -DTSC_C [-DANXINST_108] -c -IB:\INCLUDE;S:\ ANXINST.C`
  - `BCC -ml -2 -d -DTSC_C -c -IB:\INCLUDE;S:\ COMPRESS.C`
- **Link**:
  - `TLINK B:\LIB\C0L ANXINST COMPRESS, ANXINST.EXE, ANXINST.MAP /m, LGCOMM B:\LIB\EMU B:\LIB\MATHL B:\LIB\CL`

## Reproducing

```bash
python3 -I /home/retroreverse/agent/dedos/reconstructions/utilities/offline-helpers/build.py
```
