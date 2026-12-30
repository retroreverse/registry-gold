# Registry Gold (`ANXREG.DLL`)

Unified MajorBBS / Worldgroup source repository (DOS + NT + support utilities).

## Status Summary

| Field | Value |
|---|---|
| **Module / Game** | Registry Gold |
| **DLL / Binary ID(s)** | `ANXREG.DLL` |
| **Version(s)** | 1.03 (WG3 DOS) |
| **DOS Platform** | Yes (BC++ 5.0 NE16) |
| **NT Platform** | No |
| **DOS Byte-Exact** | Whole-DLL Exact (private LICENSE.H omitted from git) |
| **NT Byte-Exact** | N/A |
| **Humanization** | Full |
| **Source Unification** | Single-platform clean repository |
| **Support Utilities** | 1 attached utility pack(s) |

## Follow-Up Sweep Notes

- `SRC/LICENSE.H` (private vendor license data) intentionally omitted from git repository.

## Build & Verification

```bash
python3 build.py                 # build & verify all targets (DOS, NT, utils)
python3 build.py --target dos    # DOS only (or BUILD_TARGET=dos)
python3 build.py --target nt     # NT only  (or BUILD_TARGET=nt)
python3 build.py --target utils  # support utilities only
```

Original per-target handoff and recovery notes are preserved in `dos/`, `nt/`, `utils/`, or `docs/`.

## Known Original Bugs & DOS/NT Divergences (For Future Light-Patch Pass)

> Kept verbatim in this repository to preserve byte-exactness (`cmp -s` exit 0). Planned for cleanup in a future light-patch branch.

- **DOS→NT uppercase type macros / search-and-replace artifacts:** Uses `USHORT` (often from lazy DOS 16-bit `int`/`long` → NT Win32 search-and-replace porting).
- **Documented match-only forms, quirks & divergences (from original handoff/recovery docs):**
  - *Summary & Verification Results:*
    - 8 standard modules (`LINGO.C`, `EXPLODE.C`, `SETCNF.C`, `CATASTRO.C`, `MSGRDR.C`, `DSKUTL.C`, `SPR.C`, `STZCPY.C`):
    - 2 `_TEXT` file-open counter overrides (`OPEN.C`, `CLOSE.C`):
    - `BCC -ml -zC_TEXT -d -O -Z -Ob -c -IB:\INCLUDE OPEN.C`

