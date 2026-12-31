# Registry Gold (`ANXREG.DLL`)

Unified MajorBBS / Worldgroup source repository (DOS + NT + support utilities).

## Status Summary

| Field | Value |
|---|---|
| **Module / Game** | Registry Gold |
| **DLL / Binary ID(s)** | `ANXREG.DLL` |
| **Version(s)** | 1.03 (WG3 DOS) / 1.03a (WG3 NT) |
| **DOS Platform** | Yes (BC++ 5.0 NE16) |
| **NT Platform** | Yes (BC++ 5.0 PE32) |
| **DOS Byte-Exact** | Tier 1 -- Whole-File Exact (`cmp -s` exit 0; private `LICENSE.H` extracted at build time) |
| **NT Byte-Exact** | Tier 1 -- Whole-File Exact (`cmp -s` exit 0; private `LICENSE.H` extracted at build time) |
| **Humanization** | Full |
| **Source Unification** | Unified `src/` (`#ifdef GCWINNT`) |
| **Support Utilities** | 1 attached utility pack(s) |

## Follow-Up Sweep Notes

- `LICENSE.H` (private vendor activation constants) is intentionally omitted from the git repository and extracted on the fly from the read-only reference DLL at build time (`analysis/mkprivate.py` for DOS, `nt/mkprivate.py` for NT).

## Build & Verification

```bash
python3 build.py                 # build & verify all targets (DOS, NT, utils)
python3 build.py --target dos    # DOS only (or BUILD_TARGET=dos)
python3 build.py --target nt     # NT only  (or BUILD_TARGET=nt)
python3 build.py --target utils  # support utilities only
```

Original per-target handoff and recovery notes are preserved in `dos/`, `nt/`, `utils/`, or `docs/`.

## Known Original Bugs & DOS/NT Notes

> Preserved verbatim to maintain byte-exactness (`cmp -s` exit 0) against the original binaries.

- **Unified `src/` (`#ifdef GCWINNT`):** Both DOS v1.03 (`ANXREG.DLL`, 55,325 bytes, SHA-256 `a50a5c28909536501e6151c8bb520975d5f9fcef9823a556791325ce6c45fd31`) and NT v1.03a (`ANXREG.DLL`, 40,960 bytes, SHA-256 `ce06f70553a596839c2c90f67f4ec3ca0ad15b7ce59dc88818a09709c5af5685`) build byte-identically from the single unified `src/` tree.
- See [HANDOFF.md](HANDOFF.md) for DOS v1.03 build/verstamp notes and [nt/DIFF_DOS_VS_NT.md](nt/DIFF_DOS_VS_NT.md) for full DOS v1.03 vs. NT v1.03a differences.
- Preserved original quirks include: `sessiondrawerror` assigned twice in `forget_editor()` (`src/ANXFE2.C`), `send_thumb()` checking `PICOK` instead of `THMOK` (`src/ANXREG.C`), and `struct regvda.screen[MAXFLD+3]` off-by-one sizing (`src/REGISTRY.H`).

## Preservation & Rights Disclaimer

I claim **no ownership, copyright, or rights of any kind** over this software or this reconstructed source code. All rights remain with the original author(s) and rights holder(s).

This full decompilation is shared solely for historical preservation, education, bug fixing, and keeping decades-old software running on modern systems where the original source code is no longer publicly available. With modern LLMs, anyone can already decompile legacy binaries like this on their own—by sharing the finished reconstruction, I hope to save others from repeating the exact same compute-heavy experiments, wasting time, money, and electricity, and driving up power and GPU prices for everyone else.

- **If you are the original rights holder and lost your source code:** You are completely free to take this reconstruction and make it your own.
- **If you are the original rights holder and do not want this code hosted here:** Please contact me and I will gladly remove the reconstructed source code right away. If removed, I will replace it with a deterministic decompiler and script pipeline so that anyone who already owns an original binary can regenerate the code locally without needing an LLM—avoiding the wasted power, money, time, and hardware/energy cost of repeating the work.
