# Registry Gold: DOS v1.03 vs. NT v1.03a (`ANXREG.DLL`)

## Exactness Tier Achieved

- **Target:** `ANXREG.DLL` (Registry Gold v1.03a for Worldgroup 3 NT, 13 May 1998)
- **Exactness Tier:** **Tier 1 -- Whole-File Exact (`cmp -s` exit 0)**
- **Size:** `40,960` bytes
- **SHA-256:** `ce06f70553a596839c2c90f67f4ec3ca0ad15b7ce59dc88818a09709c5af5685`
- **PE Timestamp:** `0x6a4b24ad` (Borland `TLINK32` DOS-packed date/time `1998-05-13 13:18:22`, 3 seconds after `__DATE__` / `__TIME__` = `May 13 1998 13:18:19`)
- **Toolchain:** Borland C++ 5.0 (Aug 8 1996 `BCC32.EXE` + `TLINK32.EXE` + `C0D32.OBJ` + `CW32MTI.LIB` + `IMPORT32.LIB`)
- **Compiler Flags:** `-c -w- -3 -a4 -WM -D_RTLDLL -DGCWINNT -d -K -k-`
- **Linker Flags:** `-Tpd -ap -c -m -V3.10` (output module name `anxreg.DLL` in `.edata`)
- **Link Order:** `C0D32.OBJ ANXREG.OBJ ANXLOALK.OBJ ANXGLFIX.OBJ ANXACT.OBJ ANXFE2.OBJ`
- **Import Libraries:** `CW32MTI.LIB IMPORT32.LIB wgserver.lib galgsbl.lib`

### Note on Companion `ANXFED2.DLL`

`ANXFED2.DLL` (FEdit II v2.05, 32,768 bytes, SHA-256 `cf514785cb7cd3a8d314569342445984158263378eea4fdd91204b76f1cc9044`) is a separate shared full-screen editor library not included in the DOS `registry-gold` baseline repository. `ANXREG.DLL` dynamically loads `ANXFED2.DLL` through `src/ANXFE2.C`.

### Note on `LICENSE.H`

Private activation constants are never stored in `src/`. `mkprivate.py` extracts `obj/LICENSE.H` on the fly from the reference `ANXREG.DLL` at build time without printing any values.

---

## Summary of DOS v1.03 -> NT v1.03a Differences

### 1. Version & Build Metadata
- `REGVER` changed from `"1.03"` to `"1.03a"`; embedded `dllversion[]` changed from `"[[[DLLVERSION=1.03]]]"` to `"[[[DLLVERSION=1.03a]]]"`.
- NT does not append a trailing 25-byte `VERSTAMP` record to the end of the DLL; the marker lives only in `DATA` (`dllversion[]`).
- `REGDATE` / `REGTIME` come directly from `__DATE__` / `__TIME__` (`May 13 1998` / `13:18:19`).

### 2. Win32 Dynamic Loading (Replacing Phar Lap `DosGetModHandle` / `DosGetProcAddr`)
- **`src/ANXLOALK.C` (`anxLoaderInit`):**
  - Export name is mixed-case `_anxLoaderInit` (case-sensitive in Win32 PE vs. uppercased NE16 exports).
  - Checks `GetFileAttributes("anxloadr.mdf") != 0xFFFFFFFFUL`, then calls `LoadLibrary("anxloadr")` and `GetProcAddress(loader, "_anxInformInit")`.
  - Binds all 15 `_anx*` loader function pointers via `GetProcAddress` with mixed-case names (`_anxRegisterModule`, `_anxUnregisterModule`, etc.) without checking each individual pointer for `NULL`.
- **`src/ANXGLFIX.C`:**
  - Uses `GetModuleHandle("ANXGLFIX")` and `GetProcAddress` via a shared static helper `get_glfix_proc()`.
  - Adds two new exported-forwarding helpers alongside `anxglobalfix`: `anxglobalfixcyc` (`_GlobalFixCycfunc`) and `anxevaltvar` (`_evaltvar`, with fallback to `findtvar()` / `txtvars[i].varrou()`).
- **`src/ANXFE2.C` (`find_editor`):**
  - Uses `LoadLibrary("ANXFED2.DLL")` and `GetProcAddress` with mixed-case names (`_CheckEditorVersion`, `_SessionShow`, `_SessionHide`, `_SessionExit`, `_SessionDrawField`, `_SessionDrawError`, `_SessionActivateField`, `_SessionPadString`).

### 3. 16-bit vs. 32-bit Types & Struct Layout (`-a4`)
Because Win32 `int` is 32-bit while DOS `int` and Worldgroup NT `GBOOL`/`short` are 16-bit:
- **`struct record` (`src/REGISTRY.H`):** `date`, `offset[MAXFLD]`, `flags` are `short`. Under `-a4` alignment, 2 bytes of padding appear between `flags` (`+0x60`) and `long picture` (`+0x64`), moving `HDRSIZ` from `0x6A` (106) to `0x6C` (108). `TXTSIZ` was reduced from `1934` to `1932` so `sizeof(struct record)` remains `2040` (`0x7F8`) bytes.
- **`struct field`:** `nchoices`, `size`, `offset` are `short` (total `68` bytes under `-a4`).
- **`struct fldinfo`, `struct allinfo`, `struct version`:** 16-bit integer fields are `short` to match the wire/C-S dynapak formats (`CVTFLD_SHORT`) and `ASKVERS` ABI.
- **`struct fe2field`, `struct fe2session` (`src/ANXFE2.H`):** coordinate/flag/count fields are `short` to match `ANXFED2.DLL`.
- **`struct search`, `struct regvda`, `struct regreq`:** `search.since`, `search.nwords`, `regvda.choice[MAXFLD]`, and `regreq.kind` are `short` (`sizeof(struct regvda) == 3820`, `sizeof(struct regreq) == 36`); `regvda.field` and `regreq.option` remain `int`.
- **Globals & Return Types:**
  - `blocked`, `anxreloader`, `fe2linked`, `actchecked`, `activated`, `demodays`, `updatedays`, and `reload__anxreg`'s `static loaded` are `short`.
  - `use_editor`, `show_gender`, `use_record` are `GBOOL` (`short`).
  - `anxversion__me`, `anxreload__me`, `anxunload__me`, `anxLoaderInit`, `find_editor`, `decode`, and the 25 boolean helper functions in `ANXREG.C` (`get_entry`, `look_up`, `delete_entry`, `list_entry`, `ask_search`, `is_match`, `search_entry`, `show_entry`, `ask_look`, `ask_delete`, `show_menu`, `menu_choice`, `show_fields`, `show_question`, `edit_entry`, `ask_edit`, `pick_field`, `change_field`, `create_field`, `full_screen`, `ask_abort`, `ask_export`, `export_entry`, `ask_import`, `import_entry`) return `short`/`GBOOL`.
  - `send_flags()` writes an `unsigned short` (`sizeof(short)` = 2 bytes) into `rsptmp`.
  - `anxrequest__me(ASKUSERS, ...)` zeros and writes a `short *` array (`nterms * sizeof(short)`).
  - `field_text()` leaves `static char text[4][80];` uninitialized (BSS) instead of `={""}` (`DATA`).

### 4. Behavioral / Source Additions in NT v1.03a
- **New diagnostic helper `debug_command()` in `src/ANXREG.C`:** Called at the start of `registry_command()`. When `margc == 2` and `sameas(margv[0], "%s\\r")`, prints `bturno`, `"ANXREG"`, `l2as(activated)`, and `anxevaltvar(margv[1])`.
- **Control-flow / codegen shapes:** Several functions use early returns (`agent_read`, `agent_write`, `send_match`, `send_picture`, `send_thumb`, `send_sound`, `registry_logon`, `start_listing`, `is_match`, `search_entry`, `ask_look`, `show_command`, `registry_command`, `edit_entry`, `full_screen`, `ask_abort`, `import_entry`, `anxrequest__me`), `for` loops with comma increments in `read_field` and `ask_search`, and explicit `((prodday&16)>>2)*ACTKEY3+ACTKEY3` in `checkact`.
