"""Compare out/ANXREG.DLL with the reference NT ANXREG.DLL.

    python3 -I compare.py
"""
import os
import struct
import subprocess
import sys
from hashlib import sha256
from pathlib import Path

ROOT = Path(__file__).resolve().parent
REF_DIR = Path(os.environ.get('REF_DIR', str(ROOT / 'ref')))
REF = Path(os.environ.get('REF_DLL', str(REF_DIR / 'ANXREG.DLL')))
BUILT = ROOT / 'out/ANXREG.DLL'


def sections(d):
    pe = struct.unpack_from('<I', d, 0x3c)[0]
    n, opt = struct.unpack_from('<H', d, pe + 6)[0], struct.unpack_from('<H', d, pe + 20)[0]
    return [(d[s:s + 8].rstrip(b'\0').decode('latin1'), *struct.unpack_from('<4I', d, s + 8))
            for s in range(pe + 24 + opt, pe + 24 + opt + 40 * n, 40)]


def differing(a, b):
    return sum(x != y for x, y in zip(a, b)) + abs(len(a) - len(b))


def main():
    status = subprocess.run(['cmp', '-s', str(REF), str(BUILT)]).returncode
    a, b = REF.read_bytes(), BUILT.read_bytes()
    print(f'target    {len(a):7} bytes  sha256 {sha256(a).hexdigest()}')
    print(f'candidate {len(b):7} bytes  sha256 {sha256(b).hexdigest()}')
    print(f'cmp -s exit {status}')
    stamp = [struct.unpack_from('<I', d, struct.unpack_from('<I', d, 0x3c)[0] + 8)[0] for d in (a, b)]
    print(f'PE timestamp {stamp[0]:#010x}/{stamp[1]:#010x}')
    left, right = sections(a), sections(b)
    head = min(s[4] for s in left)
    print(f'section  raw size(t/c)      raw offset(t/c)    differing bytes\n'
          f'headers  {head:#7x}/{min(s[4] for s in right):<#9x}  {0:#7x}/{0:<#9x}  {differing(a[:head], b[:head])}')
    for s, t in zip(left, right):
        n = differing(a[s[4]:s[4] + s[3]], b[t[4]:t[4] + t[3]])
        print(f'{s[0]:8} {s[3]:#7x}/{t[3]:<#9x}  {s[4]:#7x}/{t[4]:<#9x}  {n}' + ('' if s == t else '  table entry differs'))
    return status


if __name__ == '__main__':
    sys.exit(main())
