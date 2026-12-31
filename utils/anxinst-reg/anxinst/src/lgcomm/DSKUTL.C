/* DSKUTL.C: DOS path, directory, free-space, and file timestamp
 * helpers. */

#include <gcomm.h>
#include <ctype.h>
#include <dos.h>
#include <utime.h>

long ztzone=0;
long numfils,
     numbyts,
     numbytp,
     numdirs;

/* Build the DOS file specification used for enumeration. */
static int
fllspc(
struct fllblk *flp)
{
     char *fp,*tp;
     static char buff[73];

     strcpy(buff,flp->pathpf);
     fp=flp->list;
     tp=buff+strlen(buff);
     while (*fp != '\0' && *fp != ' ' && tp < buff+sizeof(buff)-1) {
          *tp++=*fp++;
     }
     *tp='\0';
     return(fnd1st(&flp->fb,buff,0));
}

/* Begin enumeration of files matching the supplied specification. */
int
fll1st(
struct fllblk *flp,
char *prefix,
char *list)
{
     char *np;

     stzcpy(flp->list,skpwht(list),sizeof(flp->list));
     stzcpy(flp->pathpf,prefix,sizeof(flp->pathpf));
     for (;;) {
          if (flp->list[0] == '\0') {
               return(0);
          }
          if (fllspc(flp)) {
               return(1);
          }
          np=skpwht(skpwrd(flp->list));
          movmem(np,flp->list,strlen(np)+1);
     }
}

/* Return the next file in the current enumeration. */
int
fllnxt(
struct fllblk *flp)
{
     char *np;

     if (fndnxt(&flp->fb)) {
          return(1);
     }
     for (;;) {
          np=skpwht(skpwrd(flp->list));
          movmem(np,flp->list,strlen(np)+1);
          if (flp->list[0] == '\0') {
               return(0);
          }
          if (fllspc(flp)) {
               return(1);
          }
     }
}

/* Report the free space available on the selected drive. */
long
dskfre(
int drive)
{
     long avail;
     union REGS regs;

     regs.h.ah=0x36;
     regs.h.dl=drive;
     intdos(&regs,&regs);
     avail=regs.x.bx;
     avail*=regs.x.ax;
     avail*=regs.x.cx;
     return(avail);
}

/* Round a file size to the disk allocation unit. */
long
clfit(
long size,
unsigned clsiz)
{
     return((clsiz == 0 || size == 0) ? 0L : (((size-1)/clsiz)+1)*clsiz);
}

/* Return the allocation unit size for the specified drive. */
unsigned
clsize(
int drive)
{
     union REGS regs;

     regs.h.ah=0x1c;
     regs.h.dl=drive;
     intdos(&regs,&regs);
     return(regs.h.al*regs.x.cx);
}

/* Convert a DOS drive specification to its drive number. */
int
drvnum(
char *fpath)
{
     int c;

     if (isalpha(c=fpath[0]) && fpath[1] == ':') {
          return(toupper(c)-'@');
     }
     return(0);
}

/* Count the files and directories in the selected path. */
void
cntdir(
char *path)
{
     unsigned clsiz;
     struct fndblk fb;

     clsiz=clsize(drvnum(path));
     numfils=0;
     numbyts=0;
     numbytp=0;
     if (fnd1st(&fb,path,0)) {
          do {
               ++numfils;
               numbyts+=fb.size;
               numbytp+=clfit(fb.size,clsiz);
          } while (fndnxt(&fb));
     }
}

/* Add the component directories needed for a DOS path. */
static void
adddirs(
unsigned clsiz,
char *path)
{
     struct fndblk fb;
     char subpath[80];
     int rootln;

     if (fnd1st(&fb,path,0x16)) {
          do {
               if (fb.attr&0x10) {
                    if (!sameas(fb.name,".") && !sameas(fb.name,"..")) {
                         rootln=fnwext(path)-path;
                         if (rootln+strlen(fb.name)+5 <= sizeof(subpath)) {
                              sprintf(subpath,"%-0.*s%s\\*.*",rootln,path,
                                      fb.name);
                              adddirs(clsiz,subpath);
                         }
                         ++numdirs;
                    }
               }
               else {
                    ++numfils;
                    numbyts+=fb.size;
                    numbytp+=clfit(fb.size,clsiz);
               }
          } while (fndnxt(&fb));
     }
}

/* Count the directories along the given DOS path. */
void
cntdirs(
char *path)
{
     numfils=0;
     numbyts=0;
     numbytp=0;
     numdirs=0;
     adddirs(clsize(drvnum(path)),path);
}

/* Set the time and date stamps for an open file. */
int
settnd(
char *fname,
long gmt70)
{
     unsigned day,hour,minsec;

     gmt70=gmt70-315532800L-ztzone;
     if (gmt70 < 0) {
          gmt70=0;
     }
     day=gmt70/86400L;
     hour=gmt70/3600L%24;
     minsec=gmt70%3600L;
     return(setdtd(fname,(hour<<11)+((minsec/60U)<<5)+(minsec%60U>>1),
                   datofc(day)));
}

/* Set a named file's timestamp from packed DOS time and date. */
int
setdtd(
char *fname,
int dtim,
int ddat)
{
     struct time t;
     struct date d;
     struct utimbuf utb;

     d.da_year=((ddat>>9)&0x7f)+1980;
     d.da_day=ddat&0x1f;
     d.da_mon=(ddat>>5)&0x0f;
     t.ti_min=(dtim>>5)&0x3f;
     t.ti_hour=(dtim>>11)&0x1f;
     t.ti_hund=0;
     t.ti_sec=(dtim<<1)&0x3e;
     utb.modtime=dostounix(&d,&t);
     return(utime(fname,&utb) == 0 ? 1 : 0);
}

/* Convert the open file's packed DOS timestamp to epoch seconds. */
long
gettnd(
int fhdl)
{
     long dattim;
     unsigned dat,tim;
     long mtime;

     dattim=getdtd(fhdl);
     dat=dattim>>16;
     tim=dattim;
     mtime=cofdat(dat)*86400L+((tim>>11)&31)*3600L+315532800L+((tim>>5)&63)*60L
           +((tim<<1)&62)+ztzone;
     return(mtime);
}

/* Read the packed DOS time and date for an open file handle. */
long
getdtd(
int fhdl)
{
     union REGS regs;

     regs.x.ax=0x5700;
     regs.x.bx=fhdl;
     intdos(&regs,&regs);
     return(((long)regs.x.dx<<16)|regs.x.cx);
}
