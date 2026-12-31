"""Extract activation constants from ref/ANXREG.DLL into LICENSE.H.  Prints nothing of them."""
import re, sys
from pathlib import Path
sys.dont_write_bytecode = True
HERE = Path(__file__).resolve().parent
sys.path[:0] = [str(HERE), str(HERE.parent)]
import nedis
from ne import NE


def extract_license(dll_path=HERE.parent / 'ref/ANXREG.DLL', out_path=HERE.parent / 'src/LICENSE.H'):
    dll = Path(dll_path)
    n = NE(dll); d4, d7 = n.segs[3]['data'], n.segs[6]['data']
    rows = {r[0]: r[2] for s in (3,) for r in nedis.listing(dll, s)}
    low = {r[0]: r[2] for r in nedis.listing(dll, 2) if r[0] < 0x34}
    imm = lambda a: int(re.search(r', ?(?:0x)?([0-9a-f]+)$', rows[a])[1], 16)
    cstr = lambda d, o: d[o:d.index(0, o)].decode('ascii')
    text = lambda s: '"' + s.replace('\\', '\\\\').replace('"', '\\"') + '"'
    at = lambda pat: [int(m[1], 16) for t in low.values() for m in [re.match(pat, t)] if m and int(m[1], 16)]
    factor, plus = at(r'mov ax, ?0x([0-9a-f]+)$'), at(r'add ax, ?0x([0-9a-f]+)$')
    assert len(factor) == len(plus) == 1, (len(factor), len(plus))
    items = [
        ('ACTPRODID', f"{int.from_bytes(d4[0x16:0x1a], 'little')}L", 'number of this product'),
        ('ACTPRODUCT', text(cstr(d4, 0x1a)), 'and its code'),
        ('ACTDIGITS', text(cstr(d7, 8)), 'the digits of a code'),
        ('ACTSTEP', f'{factor[0]}L', 'the generator, scramble()'),
        ('ACTPLUS', f'{plus[0]}L', ''),
        ('ACTTIMES', f'{imm(0x4b7)}L', 'steps of the decoding'),
        ('ACTADD', f'{imm(0x4bf)}L', ''),
        ('ACTMASK', f'{imm(0x4c5)}L', ''),
        ('ACTMUL', f'{imm(0x549)}L', ''),
        ('ACTEPOCH', imm(0x63b), 'first day of the dates in a code'),
        ('ACTKEY1', f'{imm(0x6ba)}L', ''),
        ('ACTKEY2', f'{imm(0x6bf)}L', ''),
        ('ACTKEY3', f'{imm(0x6e1)}L', ''),
        ('ACTDEMO', imm(0x794), 'longest demo'),
        ('ACTNEWER', imm(0x813), 'longest time that updates are free'),
        ('ACTFULL', imm(0x824), 'value of activated'),
    ]
    out = f'''/***************************************************************************
 *                                                                         *
 *   LICENSE.H                                                             *
 *                                                                         *
 *   Constants of the activation check (ANXACT.C, ANXREG.C).               *
 *   They stand in a file of their own so that they can be left out of a   *
 *   published copy.  Do not publish or commit this file.                  *
 *                                                                         *
 ***************************************************************************/

#ifndef __LICENSE_H
#define __LICENSE_H

'''
    for name, value, note in items:
        out += f'#define {name:<11}{value}'.ljust(35) + (f'/* {note} */' if note else '') + '\n'
    out += '\n#endif\n'
    Path(out_path).write_bytes(out.replace('\n', '\r\n').encode('ascii'))
    return len(items)


if __name__ == '__main__':
    print(extract_license(), 'constants written')
