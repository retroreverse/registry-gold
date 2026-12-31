/* OPEN.C: DOS file creation, truncation, and run-time open-mode
 * bookkeeping. */

#pragma inline
#define open _io_open_decl
#include <io.h>
#undef open
#include <fcntl.h>
#include <sys\stat.h>
#include <dos.h>
#include <errno.h>

extern unsigned _openfd[];
extern int _fmode;
extern unsigned _notUmask;
extern int _doserrno;
extern int near pascal __IOerror(int dosErr);

int fopavl = 254;

/* Create a DOS file with the supplied attributes and return its handle. */
static int near pascal _Create(const char *pathP, int attrib)
{
     asm push ds
     _CX = attrib;
     _AH = 60;
     asm lds dx, pathP
     asm int 21h
     asm pop ds
     asm jc crerr
     return _AX;
crerr:
     return __IOerror(_AX);
}

/* Set the file length to the DOS handle's current position. */
static void near pascal _Truncate(int handle)
{
     _BX = handle;
     asm sub cx, cx
     asm sub dx, dx
     _AH = 64;
     asm int 21h
}

/* Open or create a DOS file and record the handle's access mode. */
int open(const char *pathP, int access, int handle)
{
     int attrib;
     int dev;

     if ((access & (O_TEXT | O_BINARY)) == 0) {
          access |= (_fmode & (O_TEXT | O_BINARY));
     }

     attrib = _chmod(pathP, 0);

     if (access & O_CREAT) {
          if (((handle &= _notUmask) & (S_IREAD | S_IWRITE)) == 0) {
               __IOerror(1);
          }
          if (attrib == -1) {
               if (_doserrno != 2) {
                    return __IOerror(_doserrno);
               }
               attrib = (handle & S_IWRITE) ? 0 : FA_RDONLY;
          }
          else if (access & O_EXCL) {
               return __IOerror(80);
          }
          else {
               goto open_existing;
          }
          if (access & 0xF0) {
               if ((handle = _Create(pathP, 0)) < 0) {
                    return handle;
               }
               _close(handle);
          }
          else {
               if ((handle = _Create(pathP, attrib)) >= 0) {
                    goto opened;
               }
               return handle;
          }
     }

open_existing:
     if ((handle = _open(pathP, access)) >= 0) {
          if ((dev = ioctl(handle, 0)) & 0x80) {
               access |= 0x2000;
               if (access & O_BINARY) {
                    ioctl(handle, 1, (void *)(unsigned long)(unsigned)((dev & 0xFF) | 0x20));
               }
          }
          else if (access & O_TRUNC) {
               _Truncate(handle);
          }
          if ((attrib & FA_RDONLY) && (access & O_CREAT) && (access & 0xF0)) {
               _chmod(pathP, 1, FA_RDONLY);
          }
     }

opened:
     if (handle >= 0) {
          _openfd[handle] = (access & ~(O_CREAT | O_TRUNC | O_EXCL))
                          | ((access & (O_CREAT | O_TRUNC)) ? 0x1000 : 0)
                          | ((attrib & FA_RDONLY) ? 0 : 0x0100);
          fopavl--;
     }
     return handle;
}
