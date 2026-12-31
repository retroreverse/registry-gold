"""Extract activation constants from the reference NT ANXREG.DLL into ../src/LICENSE.H.

Reads the reference DLL read-only and prints nothing of the extracted values.
"""
import os
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent
REF_DIR = Path(os.environ.get('REF_DIR', str(ROOT / 'ref')))
DLL = REF_DIR / 'ANXREG.DLL'


def section_data(raw, name):
    pe = struct.unpack_from('<I', raw, 0x3c)[0]
    n = struct.unpack_from('<H', raw, pe + 6)[0]
    opt = struct.unpack_from('<H', raw, pe + 20)[0]
    for i in range(n):
        off = pe + 24 + opt + 40 * i
        sname = raw[off:off + 8].rstrip(b'\0').decode('latin1')
        vsize, va, rsize, roff = struct.unpack_from('<4I', raw, off + 8)
        if sname == name:
            return raw[roff:roff + rsize], va
    raise KeyError(name)


def cstr(buf, off):
    return buf[off:buf.index(0, off)].decode('ascii')


def cquote(s):
    return '"' + s.replace('\\', '\\\\').replace('"', '\\"') + '"'


def extract_license(dll_path=DLL, out_path=ROOT.parent / 'src/LICENSE.H'):
    raw = Path(dll_path).read_bytes()
    code, code_va = section_data(raw, 'CODE')
    data, data_va = section_data(raw, 'DATA')

    def u32(va):
        return struct.unpack_from('<I', code, va - code_va)[0]

    def u16(va):
        return struct.unpack_from('<H', code, va - code_va)[0]

    def u8(va):
        return code[va - code_va]

    # Product ID and product code in DATA (+0xE0, +0xE4)
    prodid = struct.unpack_from('<I', data, 0xe0)[0]
    product = cstr(data, 0xe4)
    digits = cstr(data, 0xa50)

    # scramble() at RVA 0x115c: shl edx, 3; sub edx, ecx; inc edx -> *7 + 1
    act_step = 7
    act_plus = 1

    # decode() at RVA 0x67bb:
    # 0x684a: lea edx, [ebx+ebx*8] -> *9
    # 0x684d: add edx, imm32 (81 c2 <imm32>)
    # 0x6853: and edx, imm32 (81 e2 <imm32>)
    # 0x6893: imul edx, eax, imm32 (69 d0 <imm32>)
    act_times = 9
    act_add = u32(0x684f)
    act_mask = u32(0x6855)
    act_mul = u32(0x6895)

    # checkact() at RVA 0x68e8:
    # 0x6903: add bx, imm16 (66 81 c3 <imm16>) -> -ACTEPOCH mod 65536
    # 0x6974: mov word ptr [0x408a4a], imm16 (66 c7 05 <addr4> <imm16>) -> ACTFULL
    # 0x6987: xor dword ptr [ebp-4], imm32 (81 75 fc <imm32>) -> ACTKEY1
    # 0x698e: xor dword ptr [ebp-8], imm32 (81 75 f8 <imm32>) -> ACTKEY2
    # 0x699e: imul eax, edx, imm32 (69 c2 <imm32>) -> ACTKEY3
    # 0x69f9: add edx, imm32 (81 c2 <imm32>) -> ACTDEMO
    # 0x6a3e: add ecx, imm32 (81 c1 <imm32>) -> ACTNEWER
    act_epoch = (0x10000 - u16(0x6906)) & 0xffff
    act_full = u16(0x697b)
    act_key1 = u32(0x698a)
    act_key2 = u32(0x6991)
    act_key3 = u32(0x69a0)
    act_demo = u32(0x69fb)
    act_newer = u32(0x6a40)

    items = [
        ('ACTPRODID', f'{prodid}L', 'number of this product'),
        ('ACTPRODUCT', cquote(product), 'and its code'),
        ('ACTDIGITS', cquote(digits), 'the digits of a code'),
        ('ACTSTEP', f'{act_step}L', 'the generator, scramble()'),
        ('ACTPLUS', f'{act_plus}L', ''),
        ('ACTTIMES', f'{act_times}L', 'steps of the decoding'),
        ('ACTADD', f'{act_add}L', ''),
        ('ACTMASK', f'{act_mask}L', ''),
        ('ACTMUL', f'{act_mul}L', ''),
        ('ACTEPOCH', str(act_epoch), 'first day of the dates in a code'),
        ('ACTKEY1', f'{act_key1}L', ''),
        ('ACTKEY2', f'{act_key2}L', ''),
        ('ACTKEY3', f'{act_key3}L', ''),
        ('ACTDEMO', str(act_demo), 'longest demo'),
        ('ACTNEWER', str(act_newer), 'longest time that updates are free'),
        ('ACTFULL', str(act_full), 'value of activated'),
    ]

    lines = [
        '/***************************************************************************',
        ' *                                                                         *',
        ' *   LICENSE.H                                                             *',
        ' *                                                                         *',
        ' *   Constants of the activation check (ANXACT.C, ANXREG.C).               *',
        ' *   Generated from the reference DLL; do not publish or commit.           *',
        ' *                                                                         *',
        ' ***************************************************************************/',
        '',
        '#ifndef __LICENSE_H',
        '#define __LICENSE_H',
        '',
    ]
    for name, value, note in items:
        row = f'#define {name:<11}{value}'
        if note:
            row = row.ljust(35) + f'/* {note} */'
        lines.append(row)
    lines.extend(['', '#endif', ''])
    Path(out_path).write_text('\n'.join(lines), encoding='ascii')
    return len(items)


if __name__ == '__main__':
    n = extract_license()
    print(f'{n} constants written to src/LICENSE.H')
