"""Write the build inputs of ANXREG.DLL (Registry Gold 1.03, Worldgroup 3 DOS) into build/: the sources from src/, the
staged vendor files, BUILD.LNK and the two batch files.  orig_build.py writes INC.CFG."""
from hashlib import sha256
from pathlib import Path
import os, re, shutil, time
import archive

HERE = Path(__file__).resolve().parent
SRC, OUT, REF = HERE / 'src', HERE / 'build', HERE / 'ref'
DEDOS = Path(os.environ.get('RETRO_WORKSPACE') or HERE.parents[2])
SDK = Path(os.environ.get('WG3_DOS_SDK', str(Path.home().joinpath('agent/wgmod/wg312-recovery/older-cd/dos/unpacked/GALSRC'))))     # Worldgroup 3.00 DOS SDK
BC5LIB = DEDOS / 'research/wg313-nt/toolchain/BC5/LIB'
PHAR = DEDOS / 'research/dos-ico/toolchain/PHAR312'                 # Phar Lap 286|DOS-Extender 3.12
# BCH286.LIB is made as Phar Lap documents it: MKLIB.BAT puts the modules of TMPH.LIB into Borland's CH.LIB
KIT = ['TMPH.LIB', 'EXTMODS.LBC', 'INSMODS.LBC', 'MKLIB.BAT', 'REMOBJS.BAT']
BCH_SHA = 'dc7ef487d16b78d77a763fa850c6244dc3a34b561af7307542898db4a7f46bfc'
SHA = 'a50a5c28909536501e6151c8bb520975d5f9fcef9823a556791325ce6c45fd31'
OBJECTS = ['ANXREG', 'ANXLOALK', 'ANXGLFIX', 'ANXACT', 'ANXFE2']    # in link order
DEFS = ['WGSERVER', 'GALGSBL']
# The start-up object of the Worldgroup 3 kit (bc5\lib\c0phdll.obj) is lost; this is the workspace's
# reconstruction of it, with the empty far-data segment that Borland's C0DL.OBJ declares as well.
C0ASM = DEDOS / 'research/dos-gsbl-wg3/src96/c0wgdll.asm'
C0ASM_SHA = 'c587051caa0e38f11fb90a87581c01d3baf27420454e570415761a2f93fed540'
C0OBJ_SHA = '53a70dcc29a952e9139cc89851de7f2eedbc710664885f33afa3b8b8e5a8f90f'
FARORDER = "FARORDER segment word public 'FAR_DATA'\nFARORDER ends\n"
C0ASM_TIME = (2026, 12, 11, 8, 38, 56, 0, 0, -1)                   # TASM stores the file time in the object
# GCRULES.MAK of the SDK, OS=DOS MODEL=P
CFIG = ['-2 -DGCDOS -DGCDOSP -DPACSOFT -P-c -d -DTSC_C -mh! -h -Tt', '-K -c -Ob -Oe -Os -k- -Ol -Op',
        '-w-sus -w-sig -w-pin -w-pro -g0']


def put(name, lines):
    (OUT / name).write_bytes(('\r\n'.join(lines) + '\r\n').encode('ascii'))


def parse_def(src, defined=('GCDOS',)):
    """Resolve the #ifdef blocks of the SDK's .DEF templates (one template serves all systems)."""
    out, live = [], [True]
    for line in src.read_text('cp437').splitlines():
        word = line.split()
        if word[:1] == ['#ifdef']: live.append(live[-1] and word[1] in defined)
        elif word[:1] == ['#ifndef']: live.append(live[-1] and word[1] not in defined)
        elif word[:1] == ['#else']: live[-1] = live[-2] and not live[-1]
        elif word[:1] == ['#endif']: live.pop()
        elif line.startswith('#'): raise ValueError(line)
        elif live[-1]: out.append(line.rstrip())
    assert len(live) == 1
    return out


def reference():
    """A fresh copy of the released DLL (for the comparison) and its message file (for the message numbers)."""
    data, msg = archive.read('ANXREG.DLL', 'ANXREG.MSG')
    assert sha256(data).hexdigest() == SHA, 'reference DLL changed'
    REF.mkdir(exist_ok=True)
    (REF / 'ANXREG.DLL').write_bytes(data)
    (OUT / 'ANXREG.MSG').write_bytes(msg)


def put_startup():
    """The workspace's start-up source, with the changes that HANDOFF.md lists."""
    raw = C0ASM.read_bytes()
    assert sha256(raw).hexdigest() == C0ASM_SHA, f'{C0ASM} changed'
    text = raw.decode('ascii').replace('\r\n', '\n')

    def swap(old, new):
        nonlocal text
        assert text.count(old) == 1, old
        text = text.replace(old, new)

    # the names of Borland's C0D.ASM, its __setupio external, the paragraph-aligned _FPSEG and the empty
    # far-data segment: the same changes as in the other Worldgroup 3 DOS rebuilds of this workspace
    text = re.sub(r'\b__cleanup\b', '__checknull', text)
    text = re.sub(r'\b__terminate\b', '__cleanup', text)
    text = re.sub(r'\bdllxit\b', '__terminate', text)
    swap('LibEntry, __GetDGROUP, __cleanup', 'LibEntry, __GetDGROUP, __cleanup, __terminate')
    swap('_FPSEG  segment word', '_FPSEG  segment para')
    swap('        public  LibEntry,', '        extrn   __setupio:near          ; required! (C0D.ASM)\n\n'
         '        public  LibEntry,')
    assert text.count('_TEXT   ends\n') == 2
    put('C0WGDLL.ASM', text.replace('_TEXT   ends\n', '_TEXT   ends\n' + FARORDER, 1).removesuffix('\n').split('\n'))
    os.utime(OUT / 'C0WGDLL.ASM', (time.mktime(C0ASM_TIME),) * 2)


def main():
    if OUT.exists(): shutil.rmtree(OUT)
    OUT.mkdir()
    reference()
    for f in SRC.iterdir(): put(f.name, f.read_text('ascii').splitlines())
    if not (OUT / 'LICENSE.H').exists():
        import importlib.util
        spec = importlib.util.spec_from_file_location('dos_mkprivate', HERE / 'analysis/mkprivate.py')
        mod = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(mod)
        mod.extract_license(REF / 'ANXREG.DLL', OUT / 'LICENSE.H')
    put('VERSTAMP.C', (HERE / 'TOOLS/VERSTAMP.C').read_text('ascii').splitlines())
    for n in ('C0H.OBJ', 'CH.LIB'): shutil.copyfile(BC5LIB / n, OUT / n)     # only for VERSTAMP.EXE
    for name in DEFS: put(name + '.DEF', parse_def(SDK / f'SRC__DLIBDOS.ZIP/DLIB/{name}.DEF'))
    shutil.copyfile(SDK / 'SRC__DLIBDOS.ZIP/DLIB/NODEF.DEF', OUT / 'NODEF.DEF')
    shutil.copyfile(PHAR / 'BC4/LIB/PHAPI.LIB', OUT / 'PHAPI.LIB')
    (OUT / 'bch/BC5').mkdir(parents=True)
    shutil.copyfile(BC5LIB / 'CH.LIB', OUT / 'bch/BC5/CH.LIB')
    for n in KIT: shutil.copyfile(PHAR / 'BC4/LIB' / n, OUT / 'bch' / n)
    shutil.copyfile(SDK / 'SRC__TOOLSDOS.ZIP/WGTOOLS/WGSMSX.EXE', OUT / 'WGSMSX.EXE')
    put_startup()
    put('BUILD.LNK', ['C0WGDLL.OBJ +'] + [o + ' +' for o in OBJECTS[:-1]] +
        [OBJECTS[-1], 'ANXREG.DLL', 'ANXREG.MAP', 'PHAPI WGSERVER GALGSBL BCH286 /m /n /s /Twd', 'NODEF.DEF'])
    put('STAGE1.BAT', ['@echo off', 'path i:\\bin', 'WGSMSX ANXREG.MSG nul ANXREG.H > MSX.LOG'] +
        [f'i:\\bin\\implib {d}.LIB {d}.DEF >> IMPLIB.LOG' for d in DEFS] +
        ['t:\\bin\\tasm /m2 C0WGDLL.ASM > TASM.LOG', 'cd bch', 'call MKLIB.BAT h BC5 > MKLIB.LOG', 'cd ..',
         'copy bch\\BCH286.LIB BCH286.LIB > nul', 'exit'])
    put('STAGE2.BAT', ['@echo off', 'path i:\\bin', 'i:\\bin\\tlink @BUILD.LNK > LINK.LOG', 'if errorlevel 1 goto failed',
        'copy ANXREG.DLL LINKED.DLL > nul', 'i:\\bin\\tlink C0H VERSTAMP, VERSTAMP.EXE, nul, CH > STAMP.LOG',
        'if errorlevel 1 goto failed', 'VERSTAMP ANXREG.DLL >> STAMP.LOG', 'if errorlevel 1 goto failed',
        'echo 0 > LINK.RC', 'goto done', ':failed', 'echo 1 > LINK.RC', ':done', 'exit'])


if __name__ == '__main__':
    main()
