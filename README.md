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

- **Documented match-only forms, quirks & divergences (from original handoff/recovery docs):**
  - *Summary & Verification Results:*
    - 8 standard modules (`LINGO.C`, `EXPLODE.C`, `SETCNF.C`, `CATASTRO.C`, `MSGRDR.C`, `DSKUTL.C`, `SPR.C`, `STZCPY.C`):
    - 2 `_TEXT` file-open counter overrides (`OPEN.C`, `CLOSE.C`):
    - `BCC -ml -zC_TEXT -d -O -Z -Ob -c -IB:\INCLUDE OPEN.C`

## Preservation & Rights Disclaimer

I claim **no ownership, copyright, or rights of any kind** over this software or this reconstructed source code. All rights remain with the original author(s) and rights holder(s).

This full decompilation is shared solely for historical preservation, education, bug fixing, and keeping decades-old software running on modern systems where the original source code is no longer publicly available. With modern LLMs, anyone can already decompile legacy binaries like this on their own—by sharing the finished reconstruction, I hope to save others from repeating the exact same compute-heavy experiments, wasting time, money, and electricity, and driving up power and GPU prices for everyone else.

- **If you are the original rights holder and lost your source code:** You are completely free to take this reconstruction and make it your own.
- **If you are the original rights holder and do not want this code hosted here:** Please contact me and I will gladly remove the reconstructed source code right away. If removed, I will replace it with a deterministic decompiler and script pipeline so that anyone who already owns an original binary can regenerate the code locally without needing an LLM—avoiding the wasted power, money, time, and hardware/energy cost of repeating the work.
