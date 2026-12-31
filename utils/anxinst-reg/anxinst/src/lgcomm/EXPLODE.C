/* EXPLODE.C: Archive expansion helpers and installer input/output
 * adapters. */

#include <gcomm.h>
#include <dos.h>

int explodem=1;

#define XRATIO 2
#define YRATIO 1
#define SCNOFF(x,y) (((y)*80+(x))*2)

static void explodell(char *sptr,int fux,int fuy,int flx,int fly,int tux,
                      int tuy,int shd);

/* Extract entries from a compressed installer archive. */
void
explode(
char *sctptr,
int wulx,
int wuly,
int wlrx,
int wlry)
{
     explodell(sctptr,wulx,wuly,wlrx,wlry,wulx,wuly,1);
}

/* Extract the selected files to a destination path. */
void
explodeto(
char *sptr,
int fux,
int fuy,
int flx,
int fly,
int tux,
int tuy)
{
     explodell(sptr,fux,fuy,flx,fly,tux,tuy,1);
}

/* Expand an archive entry using the caller's destination. */
void
nsexploto(
char *sptr,
int fux,
int fuy,
int flx,
int fly,
int tux,
int tuy)
{
     explodell(sptr,fux,fuy,flx,fly,tux,tuy,0);
}

/* Drive archive expansion using the lower-level input and output
 * callbacks. */
static void
explodell(
char *sptr,
int fux,
int fuy,
int flx,
int fly,
int tux,
int tuy,
int shd)
{
     char *where,*ptr;
     int i;
     int xsize,ysize;
     int midx,midy;
     int xhsize,yhsize;
     int xcp1,ycp1;
     int tlx,tly;
     int mintl;

     proff(tux,tuy);
     where=frzseg();
     tlx=tux+(flx-fux);
     tly=tuy+(fly-fuy);
     xhsize=(flx-fux+2)/2;
     midx=tux+(tlx-tux+1)/2;
     xcp1=((tlx-tux+1)&1);
     yhsize=(fly-fuy+2)/2;
     midy=tuy+(tly-tuy+1)/2;
     ycp1=((tly-tuy+1)&1);
     xsize=explodem ? 0 : xhsize-1;
     ysize=explodem ? 0 : yhsize-1;
     while (xsize != xhsize || ysize != yhsize) {
          if ((xsize+=XRATIO) > xhsize) {
               xsize=xhsize;
          }
          if ((ysize+=YRATIO) > yhsize) {
               ysize=yhsize;
          }
          for (i=0 ; i < ysize ; i++) {
               movmem(sptr+SCNOFF(fux,fuy+i),
                      where+SCNOFF(midx-xsize+xcp1,midy-ysize+i+ycp1),xsize*2);
               movmem(sptr+SCNOFF(flx-xsize+1,fuy+i),
                      where+SCNOFF(midx,midy-ysize+i+ycp1),xsize*2);
               movmem(sptr+SCNOFF(fux,fly-ysize+i+1),
                      where+SCNOFF(midx-xsize+xcp1,midy+i),xsize*2);
               movmem(sptr+SCNOFF(flx-xsize+1,fly-ysize+i+1),
                      where+SCNOFF(midx,midy+i),xsize*2);
          }
          delay(10);
     }
     if (shd) {
          mintl=min(tlx,79);
          if (tly <= 23) {
               for (i=tux+2, ptr=where+SCNOFF(tux+2,tly+1) ; i <= mintl ; ptr+=2, i++) {
                    ptr[1]&=7;
               }
          }
          mintl=min(tly,23);
          if (tlx <= 78) {
               for (i=tuy, ptr=where+SCNOFF(tlx+1,tuy+1) ; i <= mintl ; ptr+=160, i++) {
                    ptr[1]&=7;
                    if (tlx <= 77) {
                         ptr[3]&=7;
                    }
               }
          }
     }
}
