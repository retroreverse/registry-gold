/* CLOSE.C: DOS file-handle cleanup and run-time descriptor bookkeeping. */

#include <io.h>

extern unsigned _nfile;
extern unsigned _openfd[];
extern int fopavl;
extern int near pascal __IOerror(int dosErr);

/* Close a DOS handle and release its run-time descriptor. */
int close(int handle)
{
     if ((unsigned)handle >= _nfile) {
          return __IOerror(6);
     }
     if (_openfd[handle] != 0) {
          fopavl++;
     }
     _openfd[handle] = 0;
     return _close(handle);
}
