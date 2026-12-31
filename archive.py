"""The release archive of Registry Gold 1.03 for Worldgroup 3 DOS.  Read-only: members are unpacked in memory.
The files inside the zip are stored with compress(1) (.DL_, .MS_ ...), which gzip reads."""
import os, subprocess, zipfile
from pathlib import Path

ZIP = Path(os.environ.get('REF_ARCHIVE', str(Path.home().joinpath(
           'Claude/ibw/bbs/software/MAJORBBS-WORLDGROUP/2 Modules/Fun & Information/Registry Gold/'
           'Registry Gold 1.03 [W3REGIST].zip'))))


def read(*names):
    """The unpacked contents of 'ANXREG.DLL', 'ANXREG.MSG' ..."""
    out = []
    with zipfile.ZipFile(ZIP) as z:
        for name in names:
            out.append(subprocess.run(['gzip', '-dc'], input=z.read(name[:-1] + '_'), capture_output=True, check=True).stdout)
    return out
