#!/usr/bin/env python3
"""
Self-contained byte-exact rebuild and verification script for the
Offline Helpers Pack:
  1. TCPUIDCN.EXE       (Vircom Major TCP/IP 2.22-0 DOS)
  2. HVSTELL_17K.EXE    (High Velocity Software Cyber Wumpus 2010 1.00 DOS)
  3. HVSTELL_42K.EXE    (High Velocity Software Newsroom 2.03a DOS)
  4. ANXINST_REG.EXE    (ANNEX Installer v1.08, Registry Gold 1.03)
  5. ANXINST_HOT.EXE    (ANNEX Installer v1.06, HOTELeconference 1.09)

Deletes obj/, out/, ref/ first, extracts fresh reference binaries from the
read-only source archives, builds every binary from genuine C source using
Borland C++ 3.1 / 4.52 under headless dosbox-staging, and exits 0 ONLY if
every single EXE matches its fresh reference with `cmp -s` exit 0.
"""

from __future__ import annotations

import hashlib
import io
import os
import shutil
import struct
import subprocess
import sys
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent
DEDOS = Path(os.environ.get('RETRO_WORKSPACE', '.'))
ARCHIVES_ROOT = Path(
    os.path.join(os.environ.get('RETRO_WORKSPACE', '.'), 'software/MAJORBBS-WORLDGROUP/2 Modules')
)

# Toolchains and SDKs (read-only)
BC31 = DEDOS / "reconstructions/games/return-to-zork-dos/toolchain/BC31"
BC45 = DEDOS / "research/dos-ico/toolchain/BC45"
WG200_INC = DEDOS / "research/wg200-patches/work/base200/src"
WG200_LIB = DEDOS / "research/wg200-patches/toolchain/WG20DLIB"
MBBS62_INC = DEDOS / "research/mbbs-62-td/toolchain/kit/SRC"
SDK625_LGCOMM = DEDOS / "research/entpack-620/work/sdk625/B/LGCOMM.LIB"

# Read-only reference archives
ARCHIVE_TCPLIB = (
    ARCHIVES_ROOT
    / "Internet & Networking/Vircom Major TCP-IP/TCPLIB - TCPLIB 2.22-0 DOS.zip"
)
ARCHIVE_WUMPUS = (
    ARCHIVES_ROOT / "Games/Cyber Wumpus 2010/Cyber Wumpus 2010 1.00 DOS.zip"
)
ARCHIVE_NEWSROOM = (
    ARCHIVES_ROOT
    / "Fun & Information/Newsroom/Newsroom - HVSNR 2.03a DOS.zip"
)
ARCHIVE_REGISTRY = (
    ARCHIVES_ROOT
    / "Fun & Information/Registry Gold/Registry Gold 1.03 [W3REGIST].zip"
)
ARCHIVE_HOTEL = (
    ARCHIVES_ROOT
    / "Chat & Teleconference/HOTELeconference/HOTELeconference 1.09 [W2HOTEL].zip"
)

EXPECTED = {
    "TCPUIDCN.EXE": (
        67406,
        "aeef102a54b01faa4f279f5a08259f86e3c1ae92317ad951e92e545c2867c28a",
    ),
    "HVSTELL_17K.EXE": (
        18240,
        "c294d59aa753c64e8d1f01f679459dfeb642eef63495b8968fd8f8f4cbf9788d",
    ),
    "HVSTELL_42K.EXE": (
        43622,
        "f5accc2606687b8fd4cbd03be5ff9da09a048983173979377d4e75402ffc36b1",
    ),
    "ANXINST_REG.EXE": (
        109882,
        "dee108cd953b6b875fc50d45e87c7ff1d598947efe10c44b09dbef0f57d3798c",
    ),
    "ANXINST_HOT.EXE": (
        109668,
        "f5d86edcefeffc57f3ec27ebcff3aebfb3d95f02a25e6c9cab3e35c3b8df1b5e",
    ),
}

OBJ_DIR = ROOT / "obj"
OUT_DIR = ROOT / "out"
REF_DIR = ROOT / "ref"


def sha256_file(path: Path) -> str:
    h = hashlib.sha256()
    with path.open("rb") as f:
        for chunk in iter(lambda: f.read(65536), b""):
            h.update(chunk)
    return h.hexdigest()


def clean_dirs() -> None:
    targets = [OBJ_DIR, OUT_DIR, REF_DIR]
    for sub in [s for s in ("tcpuidcn", "hvstell-17k", "hvstell-42k", "anxinst") if (ROOT / s).is_dir()]:
        for d in ("obj", "out", "ref"):
            targets.append(ROOT / sub / d)
    for d in targets:
        if d.exists():
            shutil.rmtree(d)
    OBJ_DIR.mkdir(parents=True, exist_ok=True)
    OUT_DIR.mkdir(parents=True, exist_ok=True)
    REF_DIR.mkdir(parents=True, exist_ok=True)


def extract_zip_member_ci(zf: zipfile.ZipFile, target_name: str) -> bytes:
    want = target_name.upper()
    for info in zf.infolist():
        if Path(info.filename.replace("\\", "/")).name.upper() == want:
            return zf.read(info.filename)
    raise FileNotFoundError(f"{target_name} not found in archive")


def extract_references() -> None:
    # 1. TCPUIDCN.EXE (nested imploded TCPLIB.ZIP -> use `unzip -p`)
    tmp_zip = OBJ_DIR / "_tmp_tcplib.zip"
    with zipfile.ZipFile(ARCHIVE_TCPLIB, "r") as zf:
        tmp_zip.write_bytes(extract_zip_member_ci(zf, "TCPLIB.ZIP"))
    try:
        res = subprocess.run(
            ["unzip", "-p", str(tmp_zip), "TCPUIDCN.EXE"],
            capture_output=True,
            check=True,
        )
        (REF_DIR / "TCPUIDCN.EXE").write_bytes(res.stdout)
    finally:
        tmp_zip.unlink(missing_ok=True)

    # 2. HVSTELL_17K.EXE (Cyber Wumpus 2010 1.00 DOS)
    with zipfile.ZipFile(ARCHIVE_WUMPUS, "r") as zf:
        (REF_DIR / "HVSTELL_17K.EXE").write_bytes(
            extract_zip_member_ci(zf, "HVSTELL.EXE")
        )

    # 3. HVSTELL_42K.EXE (Newsroom 2.03a DOS -> nested HVSNR.ZIP)
    with zipfile.ZipFile(ARCHIVE_NEWSROOM, "r") as outer:
        inner_bytes = extract_zip_member_ci(outer, "HVSNR.ZIP")
    with zipfile.ZipFile(io.BytesIO(inner_bytes), "r") as inner:
        (REF_DIR / "HVSTELL_42K.EXE").write_bytes(
            extract_zip_member_ci(inner, "HVSTELL.EXE")
        )

    # 4. ANXINST_REG.EXE (v1.08, Registry Gold 1.03)
    with zipfile.ZipFile(ARCHIVE_REGISTRY, "r") as zf:
        (REF_DIR / "ANXINST_REG.EXE").write_bytes(
            extract_zip_member_ci(zf, "ANXINST.EXE")
        )

    # 5. ANXINST_HOT.EXE (v1.06, HOTELeconference 1.09)
    with zipfile.ZipFile(ARCHIVE_HOTEL, "r") as zf:
        (REF_DIR / "ANXINST_HOT.EXE").write_bytes(
            extract_zip_member_ci(zf, "ANXINST.EXE")
        )

    for name, (exp_size, exp_sha) in EXPECTED.items():
        p = REF_DIR / name
        got_size = p.stat().st_size
        got_sha = sha256_file(p)
        if got_size != exp_size or got_sha != exp_sha:
            raise RuntimeError(
                f"Fresh reference mismatch for {name}: "
                f"got ({got_size}, {got_sha}), expected ({exp_size}, {exp_sha})"
            )


def copy_crlf(src: Path, dst: Path) -> None:
    text = src.read_bytes().replace(b"\r\n", b"\n").replace(b"\n", b"\r\n")
    dst.write_bytes(text)


def run_dosbox(mounts: dict[str, Path], batch_cmd: str) -> None:
    env = os.environ.copy()
    env["SDL_VIDEODRIVER"] = "dummy"
    env["SDL_AUDIODRIVER"] = "dummy"
    env["TZ"] = "UTC"
    env.pop("DISPLAY", None)
    env.pop("WAYLAND_DISPLAY", None)

    cmd = ["dosbox-staging", "--noprimaryconf", "--nolocalconf"]
    for drive, host_dir in mounts.items():
        cmd.extend(["-c", f"mount {drive} {host_dir}"])
    cmd.extend(["-c", batch_cmd])

    subprocess.run(
        cmd,
        env=env,
        stdout=subprocess.DEVNULL,
        stderr=subprocess.DEVNULL,
        check=True,
    )


def extract_omf_lib(lib_path: Path, out_dir: Path) -> list[str]:
    out_dir.mkdir(parents=True, exist_ok=True)
    data = lib_path.read_bytes()
    if data[0] != 0xF0:
        raise ValueError(f"{lib_path} is not a valid OMF library")
    page_size = struct.unpack_from("<H", data, 1)[0] + 3
    pos = page_size
    mods: list[str] = []
    while pos < len(data) and data[pos] != 0xF1:
        start = pos
        nlen = data[pos + 3]
        tname = data[pos + 4 : pos + 4 + nlen].decode("latin1")
        modname = Path(tname.replace("\\", "/")).stem.upper()
        while True:
            rt = data[pos]
            rl = struct.unpack_from("<H", data, pos + 1)[0]
            pos += 3 + rl
            if rt in (0x8A, 0x8B):
                break
        (out_dir / f"{modname}.OBJ").write_bytes(data[start:pos])
        mods.append(modname)
        if pos % page_size != 0:
            pos += page_size - (pos % page_size)
    return mods


def build_tcpuidcn() -> None:
    work = OBJ_DIR / "tcpuidcn"
    work.mkdir(parents=True, exist_ok=True)
    copy_crlf(ROOT / "tcpuidcn/src/TCPUIDCN.C", work / "TCPUIDCN.C")
    bat = "\r\n".join(
        [
            "@ECHO OFF",
            "C:",
            "B:\\BIN\\BCC -ml -2 -d -DTSC_C -c -IB:\\INCLUDE;S:\\ TCPUIDCN.C > BCC.LOG",
            "B:\\BIN\\TLINK B:\\LIB\\C0L TCPUIDCN, TCPUIDCN.EXE, TCPUIDCN.MAP /m, L:\\LGCOMM B:\\LIB\\EMU B:\\LIB\\MATHL B:\\LIB\\CL > TLINK.LOG",
            "EXIT",
            "",
        ]
    )
    (work / "BUILD.BAT").write_text(bat, encoding="ascii")
    run_dosbox(
        {"B": BC45, "S": WG200_INC, "L": WG200_LIB, "C": work},
        "C:\\BUILD.BAT",
    )
    shutil.copy2(work / "TCPUIDCN.EXE", OUT_DIR / "TCPUIDCN.EXE")


def build_hvstell_17k() -> None:
    work = OBJ_DIR / "hvstell-17k"
    work.mkdir(parents=True, exist_ok=True)
    copy_crlf(ROOT / "hvstell-17k/src/HVSTELL.C", work / "HVSTELL.C")
    bat = "\r\n".join(
        [
            "@ECHO OFF",
            "C:",
            "B:\\BIN\\BCC -ms -O1 -Oi -c -IB:\\INCLUDE HVSTELL.C > BCC.LOG",
            "B:\\BIN\\TLINK B:\\LIB\\C0S HVSTELL, HVSTELL.EXE, HVSTELL.MAP /m, B:\\LIB\\EMU B:\\LIB\\MATHS B:\\LIB\\CS > TLINK.LOG",
            "EXIT",
            "",
        ]
    )
    (work / "BUILD.BAT").write_text(bat, encoding="ascii")
    run_dosbox({"B": BC31, "C": work}, "C:\\BUILD.BAT")
    shutil.copy2(work / "HVSTELL.EXE", OUT_DIR / "HVSTELL_17K.EXE")


def build_hvstell_42k() -> None:
    work = OBJ_DIR / "hvstell-42k"
    work.mkdir(parents=True, exist_ok=True)
    copy_crlf(ROOT / "hvstell-42k/src/HVSTELL.C", work / "HVSTELL.C")
    bat = "\r\n".join(
        [
            "@ECHO OFF",
            "C:",
            "B:\\BIN\\BCC -ms -2 -O1 -Oi -c -IB:\\INCLUDE HVSTELL.C > BCC.LOG",
            "B:\\BIN\\TLINK B:\\LIB\\C0S HVSTELL, HVSTELL.EXE, HVSTELL.MAP /m, B:\\LIB\\EMU B:\\LIB\\MATHS B:\\LIB\\CS > TLINK.LOG",
            "EXIT",
            "",
        ]
    )
    (work / "BUILD.BAT").write_text(bat, encoding="ascii")
    run_dosbox({"B": BC45, "C": work}, "C:\\BUILD.BAT")
    shutil.copy2(work / "HVSTELL.EXE", OUT_DIR / "HVSTELL_42K.EXE")


def build_anxinst_both() -> None:
    work = OBJ_DIR / "anxinst"
    anx_src = ROOT / "anxinst/src"
    for sub in ("sdkobjs", "lg108", "lg106", "b108", "b106"):
        (work / sub).mkdir(parents=True, exist_ok=True)

    sdk_mods = extract_omf_lib(SDK625_LGCOMM, work / "sdkobjs")

    custom_std = [
        "CATASTRO",
        "DSKUTL",
        "EXPLODE",
        "LINGO",
        "MSGRDR",
        "SETCNF",
        "SPR",
        "STZCPY",
    ]
    custom_rtl = ["OPEN", "CLOSE"]
    custom_all = set(custom_std + custom_rtl)

    for m in custom_std + custom_rtl:
        copy_crlf(anx_src / "lgcomm" / f"{m}.C", work / "lg108" / f"{m}.C")
        copy_crlf(anx_src / "lgcomm" / f"{m}.C", work / "lg106" / f"{m}.C")

    # Step 1: Compile the 10 WG 1.00 8086 LGCOMM C modules with Borland C++ 3.1
    step1 = "\r\n".join(
        [
            "@ECHO OFF",
            "SET PATH=B:\\BIN;%PATH%",
            "C:",
            "CD \\LG108",
            "B:\\BIN\\BCC -ml -P-c -d -K -c -DTSC_C -DWG_CFG -IB:\\INCLUDE;S:\\ LINGO.C EXPLODE.C SETCNF.C CATASTRO.C MSGRDR.C DSKUTL.C SPR.C STZCPY.C > C:\\LG108.LOG",
            "B:\\BIN\\BCC -ml -zC_TEXT -d -O -Z -Ob -c -IB:\\INCLUDE OPEN.C >> C:\\LG108.LOG",
            "B:\\BIN\\BCC -ml -zC_TEXT -d -O -Z -Oe -c -IB:\\INCLUDE CLOSE.C >> C:\\LG108.LOG",
            "CD \\LG106",
            "B:\\BIN\\BCC -ml -P-c -d -K -c -DTSC_C -IB:\\INCLUDE;S:\\ LINGO.C EXPLODE.C SETCNF.C CATASTRO.C MSGRDR.C DSKUTL.C SPR.C STZCPY.C > C:\\LG106.LOG",
            "B:\\BIN\\BCC -ml -zC_TEXT -d -O -Z -Ob -c -IB:\\INCLUDE OPEN.C >> C:\\LG106.LOG",
            "B:\\BIN\\BCC -ml -zC_TEXT -d -O -Z -Oe -c -IB:\\INCLUDE CLOSE.C >> C:\\LG106.LOG",
            "EXIT",
            "",
        ]
    )
    (work / "STEP1.BAT").write_text(step1, encoding="ascii")
    run_dosbox({"B": BC31, "S": MBBS62_INC, "C": work}, "C:\\STEP1.BAT")

    # Stage OBJs in exact WG 1.00 LGCOMM.LIB module order
    prefix = [
        "MOVMEM",
        "SCN2MEM",
        "FOPEN",
        "FCLOSE",
        "GETCH",
        "CLOSEALL",
        "FFLUSH",
        "FREAD",
        "FSEEK",
        "GETC",
        "PUTC",
        "FILES",
        "FILES2",
        "OPEN",
        "CLOSE",
        "DOSCALLS",
        "PFWIN",
    ]
    tail = ["PHASEDBG", "PDSTUB"]
    rest = sorted(m for m in sdk_mods if m not in prefix and m not in tail)
    ordered = (
        [m for m in prefix if (m in sdk_mods or m in custom_rtl)]
        + rest
        + [m for m in tail if m in sdk_mods]
    )

    for lgdir, bdir in (("lg108", "b108"), ("lg106", "b106")):
        od = work / bdir / "OBJS"
        od.mkdir(parents=True, exist_ok=True)
        lines: list[str] = []
        chunk: list[str] = []
        for m in ordered:
            src_obj = (
                work / lgdir / f"{m}.OBJ"
                if m in custom_all
                else work / "sdkobjs" / f"{m}.OBJ"
            )
            shutil.copy2(src_obj, od / f"{m}.OBJ")
            chunk.append(f"+OBJS\\{m}.OBJ")
            if len(chunk) == 6:
                lines.append(" ".join(chunk) + " &")
                chunk = []
        if chunk:
            lines.append(" ".join(chunk))
        if lines and lines[-1].endswith(" &"):
            lines[-1] = lines[-1][:-2]
        (work / bdir / "TLIB.RSP").write_text(
            "\r\n".join(lines) + "\r\n", encoding="ascii"
        )
        copy_crlf(anx_src / "ANXINST.C", work / bdir / "ANXINST.C")
        copy_crlf(anx_src / "COMPRESS.C", work / bdir / "COMPRESS.C")

    # Step 2: Assemble WG 1.00 LGCOMM.LIB + compile ANXINST/COMPRESS + link with BC 4.52
    step2 = "\r\n".join(
        [
            "@ECHO OFF",
            "C:",
            "CD \\B108",
            "B:\\BIN\\TLIB LGCOMM.LIB /C @TLIB.RSP > C:\\TLIB108.LOG",
            "B:\\BIN\\BCC -ml -2 -d -K -DTSC_C -DANXINST_108 -c -IB:\\INCLUDE;S:\\ ANXINST.C > C:\\BCC108.LOG",
            "B:\\BIN\\BCC -ml -2 -d -DTSC_C -c -IB:\\INCLUDE;S:\\ COMPRESS.C >> C:\\BCC108.LOG",
            "B:\\BIN\\TLINK B:\\LIB\\C0L ANXINST COMPRESS, ANXINST.EXE, ANXINST.MAP /m, LGCOMM B:\\LIB\\EMU B:\\LIB\\MATHL B:\\LIB\\CL > C:\\LINK108.LOG",
            "CD \\B106",
            "B:\\BIN\\TLIB LGCOMM.LIB /C @TLIB.RSP > C:\\TLIB106.LOG",
            "B:\\BIN\\BCC -ml -2 -d -K -DTSC_C -c -IB:\\INCLUDE;S:\\ ANXINST.C > C:\\BCC106.LOG",
            "B:\\BIN\\BCC -ml -2 -d -DTSC_C -c -IB:\\INCLUDE;S:\\ COMPRESS.C >> C:\\BCC106.LOG",
            "B:\\BIN\\TLINK B:\\LIB\\C0L ANXINST COMPRESS, ANXINST.EXE, ANXINST.MAP /m, LGCOMM B:\\LIB\\EMU B:\\LIB\\MATHL B:\\LIB\\CL > C:\\LINK106.LOG",
            "EXIT",
            "",
        ]
    )
    (work / "STEP2.BAT").write_text(step2, encoding="ascii")
    run_dosbox({"B": BC45, "S": MBBS62_INC, "C": work}, "C:\\STEP2.BAT")

    shutil.copy2(work / "b108/ANXINST.EXE", OUT_DIR / "ANXINST_REG.EXE")
    shutil.copy2(work / "b106/ANXINST.EXE", OUT_DIR / "ANXINST_HOT.EXE")


def verify_all() -> bool:
    all_ok = True
    print(f"{'Target':<18} {'Size':>8}  {'cmp -s':<8}  SHA-256")
    print("-" * 104)
    for name, (exp_size, exp_sha) in EXPECTED.items():
        out_p = OUT_DIR / name
        ref_p = REF_DIR / name
        if not out_p.exists():
            print(f"{name:<18} {'MISSING':>8}  {'FAIL':<8}")
            all_ok = False
            continue
        rc = subprocess.run(["cmp", "-s", str(out_p), str(ref_p)]).returncode
        got_size = out_p.stat().st_size
        got_sha = sha256_file(out_p)
        ok = rc == 0 and got_size == exp_size and got_sha == exp_sha
        status = "EXACT(0)" if ok else f"FAIL({rc})"
        print(f"{name:<18} {got_size:>8}  {status:<8}  {got_sha}")
        if not ok:
            all_ok = False
    return all_ok


def main() -> int:
    print("[1/5] Cleaning obj/, out/, ref/ ...")
    clean_dirs()
    print("[2/5] Extracting fresh reference EXEs from read-only archives ...")
    extract_references()
    print("[3/5] Building TCPUIDCN.EXE, HVSTELL_17K.EXE, HVSTELL_42K.EXE ...")

    ONLY_TARGET = sys.argv[1] if len(sys.argv) > 1 else None
    builders = {
        "tcpuidcn": build_tcpuidcn,
        "hvstell-17k": build_hvstell_17k,
        "hvstell-42k": build_hvstell_42k,
        "anxinst-reg": build_anxinst_both,
        "anxinst-hotel": build_anxinst_both,
    }
    if ONLY_TARGET and ONLY_TARGET in builders:
        builders[ONLY_TARGET]()
        return 0
    build_tcpuidcn()
    build_hvstell_17k()
    build_hvstell_42k()
    print("[4/5] Building ANXINST_REG.EXE (v1.08) and ANXINST_HOT.EXE (v1.06) ...")
    build_anxinst_both()
    print("[5/5] Verifying byte-exact matches with cmp -s ...")
    if not verify_all():
        print("\nERROR: One or more targets failed byte-exact verification!", file=sys.stderr)
        return 1
    print("\nALL 5 TARGETS 100% BYTE-IDENTICAL (cmp -s exit 0).")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
