"""Build ANXREG.DLL (Registry Gold 1.03a for Worldgroup 3 NT) from ../src/.

    python3 -I build.py            clean rebuild and comparison with the released DLL
    python3 -I build.py quick      the same, but keep the Wine prefix
    python3 -I build.py unit NAME  compile one unit only (e.g. ANXLOALK)

Environment variables:
    RETRO_WORKSPACE   workspace root containing toolchain and SDK paths (default: .)
    REF_DIR           directory containing reference ANXREG.DLL and ANXREG.MSG (default: ./ref)
    BC5               override Borland C++ 5.0 root
    WG3_NT_SDK        override Worldgroup NT import libs directory
    WG3_NT_INC        override Worldgroup NT headers directory
    FAKETIME_LIB      override path to libfaketime.so.1
"""
import datetime
import hashlib
import os
import re
import shutil
import subprocess
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parent
SRC = ROOT.parent / 'src'
OBJ = ROOT / 'obj'
OUT = ROOT / 'out'
PREFIX = ROOT / '.wine'

WS = Path(os.environ.get('RETRO_WORKSPACE') or ROOT.parents[3])
REF_DIR = Path(os.environ.get('REF_DIR', str(ROOT / 'ref')))
BC = Path(os.environ.get('BC5', str(WS / 'research/nt-gsbl/toolchain/BC5')))
SDK = Path(os.environ.get('WG3_NT_SDK', str(WS / 'research/elwynor-rebuilds/ezeglobs/build/nt-sdk')))
INC = Path(os.environ.get('WG3_NT_INC', str(WS / 'reconstructions/unified-mbbs-repos/global-chatter/nt/vendor/inc')))
FAKETIME = Path(os.environ.get('FAKETIME_LIB', str(WS / 'research/elwynor-rebuilds/ezedmpst/classic/EZEDMPST/libfaketime.so.1')))

REF_DLL = Path(os.environ.get('REF_DLL', str(REF_DIR / 'ANXREG.DLL')))
REF_MSG = REF_DIR / 'ANXREG.MSG'
REF_SHA = 'ce06f70553a596839c2c90f67f4ec3ca0ad15b7ce59dc88818a09709c5af5685'

# Compiled 1998-05-13 13:18:19 (from __DATE__ / __TIME__ in DATA)
COMPILED = datetime.datetime(1998, 5, 13, 13, 18, 19)
LINKED = datetime.datetime(1998, 5, 13, 13, 18, 22)

OBJECTS = ['ANXREG', 'ANXLOALK', 'ANXGLFIX', 'ANXACT', 'ANXFE2']
FLAGS = '-c -w- -3 -a4 -WM -D_RTLDLL -DGCWINNT -d -K -k-'.split()


def win(path):
    return 'Z:' + str(path).replace('/', '\\')


def environment():
    env = dict(os.environ, DISPLAY='', WINEDEBUG='-all', WINEPREFIX=str(PREFIX),
               WINEDLLOVERRIDES='winemenubuilder.exe=d', TZ='UTC')
    env.pop('WAYLAND_DISPLAY', None)
    return env


def faked(dt):
    return dict(environment(), LD_PRELOAD=str(FAKETIME), FAKETIME=dt.strftime('%Y-%m-%d %H:%M:%S'),
                FAKETIME_DONT_FAKE_MONOTONIC='1')


def run(command, log, env):
    with log.open('wb') as out:
        done = subprocess.run([str(c) for c in command], cwd=ROOT, env=env, stdin=subprocess.DEVNULL,
                              stdout=out, stderr=subprocess.STDOUT, timeout=300)
    text = log.read_bytes().decode('latin1')
    if done.returncode or re.search(r'^\s*(Error|Fatal)', text, re.M):
        raise SystemExit(f'{log.name}: exit {done.returncode}\n{text[-3000:]}')


def server(env, option):
    assert env['WINEPREFIX'] == str(PREFIX)
    if option == '-k':
        subprocess.run(['wineserver', '-k'], env=env, stderr=subprocess.DEVNULL)
        subprocess.run(['wineserver', '-w'], env=env, stderr=subprocess.DEVNULL, timeout=60)
        return
    subprocess.Popen(['wineserver', option], env=env, stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL,
                     stderr=subprocess.DEVNULL, start_new_session=True)
    time.sleep(1)


def msg_names(msg_bytes):
    text, out, pos = msg_bytes.decode('latin1'), [], 0
    while (start := text.find('{', pos)) >= 0:
        end = text.index('}', start)
        while text[end - 1] == '~':
            end = text.index('}', end + 1)
        m = re.search(r'(?m)^([A-Z][A-Z0-9_]*)[ \t]*$', text[pos:start])
        if m and m[1] != 'LANGUAGE':
            out.append(m[1])
        pos = end + 1
    return out


def write_msg_header():
    rows = [f'#define {n:<12} {i}' for i, n in enumerate(msg_names(REF_MSG.read_bytes()))]
    content = '\r\n'.join(['/* ANXREG.H - message numbers generated from ANXREG.MSG */'] + rows + [''])
    (OBJ / 'ANXREG.H').write_bytes(content.encode('ascii'))


def compile_unit(name, extra=()):
    run(['wine', BC / 'BIN/BCC32.EXE', *FLAGS, *extra, '-I' + win(SRC), '-I' + win(OBJ),
         '-I' + win(INC), '-I' + win(BC / 'INCLUDE'),
         '-o' + win(OBJ / f'{name}.OBJ'), win(SRC / f'{name}.C')], OBJ / f'{name}.LOG', faked(COMPILED))


def link():
    objects = [BC / 'LIB/C0D32.OBJ'] + [OBJ / f'{n}.OBJ' for n in OBJECTS]
    libraries = [BC / 'LIB/CW32MTI.LIB', BC / 'LIB/IMPORT32.LIB', SDK / 'wgserver.lib', SDK / 'galgsbl.lib']
    response = OUT / 'LINK.RSP'
    response.write_text(' '.join(['-Tpd -ap -c -m -V3.10', *map(win, objects)])
                        + f",{win(OUT / 'anxreg.DLL')},{win(OUT / 'ANXREG.MAP')},"
                        + ' '.join(map(win, libraries)) + '\n')
    run(['wine', BC / 'BIN/TLINK32.EXE', '@' + win(response)], OUT / 'LINK.LOG', faked(LINKED))
    shutil.copyfile(OUT / 'anxreg.DLL', OUT / 'ANXREG.DLL')


def main():
    mode = sys.argv[1] if len(sys.argv) > 1 else ''
    assert hashlib.sha256(REF_DLL.read_bytes()).hexdigest() == REF_SHA, 'reference ANXREG.DLL SHA mismatch'
    sys.path.insert(0, str(ROOT))
    import mkprivate

    server(environment(), '-k')
    for folder in (OBJ, OUT) if mode else (OBJ, OUT, PREFIX):
        shutil.rmtree(folder, ignore_errors=True)
        folder.mkdir()
    write_msg_header()
    mkprivate.extract_license(REF_DLL, OBJ / 'LICENSE.H')

    if not (PREFIX / 'system.reg').exists():
        PREFIX.mkdir(exist_ok=True)
        run(['wineboot', '-u'], OUT / 'WINEBOOT.LOG', environment())
        server(environment(), '-k')

    server(faked(COMPILED), '-p')
    try:
        if mode == 'unit':
            compile_unit(sys.argv[2], sys.argv[3:])
            print(f'Compiled {sys.argv[2]}.OBJ')
            return 0
        for name in OBJECTS:
            compile_unit(name)
        link()
    finally:
        server(faked(COMPILED), '-k')

    return subprocess.run([sys.executable, str(ROOT / 'compare.py')]).returncode


if __name__ == '__main__':
    sys.exit(main())
