/* SETCNF.C: Apply installed configuration values to the compiled
 * message catalog. */

#include <gcomm.h>
#include <dir.h>

#define MAXCHG 100

static int nchgs=0;
static char *onams[MAXCHG];
static char *ovals[MAXCHG];
static FILE *wtfp;

static int applied;

static int ck4mat(void);

/* Apply site configuration to the module's message options. */
void
setcnf(
char *optnam,
char *optval)
{
     int i;

     if (applied) {
          applied=0;
          for (i=0 ; i < nchgs ; i++) {
               free(onams[i]);
               free(ovals[i]);
          }
          nchgs=0;
     }
     onams[nchgs]=alcdup(optnam);
     ovals[nchgs]=alcdup(optval);
     if (++nchgs > MAXCHG) {
          catastro("SETCNF: TOO MANY CHANGES");
     }
}

/* Apply the saved option values to the compiled message file. */
void
applyem(
char *filnam)
{
     int i;
     char drv[MAXDRIVE],fnm[MAXFILE],ext[MAXEXT];
     int idex,lingo;
     long fpos;
     char otyp;
     char tmpspec[MAXPATH],jnkspec[MAXPATH],dir[MAXDIR];
     struct fndblk fb;

     inilingo();
     inimsgrdr(OPTSIZE);
     if ((rdfp=fopen(filnam,"rb")) != NULL) {
          fnsplit(filnam,drv,dir,fnm,ext);
          for (i=0 ; i < 100 ; i++) {
               fnmerge(tmpspec,drv,dir,spr("TEMP%04d",i),".$$$");
               if (!fnd1st(&fb,tmpspec,0)) {
                    break;
               }
          }
          if (i == 100) {
               catastro("APPLYEM: CAN'T OPEN TEMP FILE");
          }
          if ((wtfp=fopen(tmpspec,"wb")) == NULL) {
               catastro("APPLYEM: CAN'T WRITE \"%s\"",tmpspec);
          }
          while (rdmsg()) {
               scanalt();
               litopts();
               fpos=ftell(rdfp);
               fprintf(wtfp,"%s\r\n%s {",hlpbuf,msgnam);
               if ((idex=ck4mat()) != -1) {
                    if ((otyp=lotype()) == 'T' || otyp == 'S') {
                         strcpy(txtbuf,ovals[idex]);
                    }
                    else {
                         strcpy(lastwd(txtbuf),ovals[idex]);
                    }
               }
               putval(wtfp);
               putc('}',wtfp);
               for (lingo=1 ; lingo < salingo ; lingo++) {
                    putc(',',wtfp);
                    if (altlnm[lingo].value != NULL) {
                         loadtv(rdfp,&altlnm[lingo]);
                         putc('{',wtfp);
                         putval(wtfp);
                         putc('}',wtfp);
                    }
               }
               fseek(rdfp,fpos,0);
               fprintf(wtfp,"%s\r\n\r\n",lobuf);
          }
          fclose(wtfp);
          fclose(rdfp);
          fnmerge(jnkspec,drv,dir,"junk$$$$",".jnk");
          unlink(jnkspec);
          rename(filnam,jnkspec);
          rename(tmpspec,filnam);
          unlink(jnkspec);
     }
     applied=1;
}

/* Check the format markers in a proposed message override. */
static int
ck4mat(void)
{
     int i;

     for (i=0 ; i < nchgs ; i++) {
          if (sameas(onams[i],msgnam)) {
               return(i);
          }
     }
     return(-1);
}
