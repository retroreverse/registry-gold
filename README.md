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
