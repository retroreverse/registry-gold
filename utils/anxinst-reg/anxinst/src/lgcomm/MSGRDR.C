/* MSGRDR.C: Compiled message reader, option lookup, and text-variable
 * expansion. */

#include <gcomm.h>
#include <ctype.h>

char *curfn="the .MSG file";

FILE *rdfp;

long cmtptr;
int cmtlen;
char msgnam[OPTLEN+1];
char *txtbuf=NULL;
char hlpbuf[HLPLEN+1];

struct altlng *altlnm=NULL;

int maxlnm=0;

unsigned bufsize=0;
int salingo;
int sachar;
int valsiz;
int sincebl;
int gvbust=0;
int tdremv=1;

char lobuf[LOBMAX+1];

/* Initialize the compiled-message reader. */
void
inimsgrdr(
unsigned siz)
{
     if (altlnm == NULL || nlingo > maxlnm) {
          maxlnm=max(1,nlingo);
          if (altlnm != NULL) {
               free(altlnm);
          }
          altlnm=(struct altlng *)alczer(maxlnm*sizeof(struct altlng));
     }
     if (txtbuf == NULL || siz > bufsize) {
          bufsize=siz;
          if (txtbuf != NULL) {
               free(txtbuf);
          }
          txtbuf=alcmem(bufsize);
     }
}

/* Read a message into the reader's active buffer. */
int
rdmsg(void)
{
     int c,lastc=' ';
     int bsince;
     int ni;
     long valoff;
     char mnmlcl[OPTLEN+1+1];

     if ((c=nxtink()) == EOF) {
          return(0);
     }
     setmem(hlpbuf,cmtlen=sincebl,' ');
     mnmlcl[ni=0]='\0';
     cmtptr=ftell(rdfp)-1-sincebl;
     do {
          hlpbuf[cmtlen++]=c;
          if (isalnum(c)) {
               if (ni < OPTLEN+1) {
                    mnmlcl[ni++]=c;
                    mnmlcl[ni]='\0';
               }
          }
          else {
               ni=0;
          }
          if (isspace(lastc) && !isspace(c)) {
               bsince=1;
          }
          else {
               bsince++;
          }
          lastc=c;
     } while ((c=getc(rdfp)) != EOF && c != OPNMSG);
     if (c == EOF) {
          return(0);
     }
     if (strlen(mnmlcl) > OPTLEN) {
          mnmlcl[OPTLEN]='\0';
          catastro("Option name \"%s...\" is too long in %s",mnmlcl,curfn);
     }
     strcpy(msgnam,mnmlcl);
     valoff=ftell(rdfp);
     cmtlen=min(HLPLEN,(int)valoff-1-bsince-2-(int)cmtptr);
     cmtlen=max(cmtlen,0);
     hlpbuf[cmtlen]='\0';
     altlnm[0].value=(char *)valoff;
     altlnm[0].altered=0;
     if (!getval(rdfp)) {
          catastro("After \"%s {\", we can't find a normal \"}\" in %s",
                   msgnam,curfn);
     }
     sachar='\0';
     return(1);
}

/* Scan the per-language alternatives of a message option. */
int
scanalt(void)
{
     int needcomma;

     salingo=0;
     needcomma=1;
     while (1) {
          switch (sachar=getc(rdfp)) {
          case ',':
               if (++salingo >= nlingo) {
                    catastro("There are more than %d languages defined for "
                             "option\n%s in %s.",nlingo,msgnam,curfn);
               }
               altlnm[salingo].value=NULL;
               needcomma=0;
               break;
          case OPNMSG:
               if (needcomma) {
                    catastro("The alternate language versions of %s in %s\n"
                             "need to be separated by commas",msgnam,curfn);
               }
               altlnm[salingo].value=(char *)ftell(rdfp);
               altlnm[salingo].altered=0;
               getvalbuf(rdfp,NULL);
               needcomma=1;
               break;
          default:
               salingo++;
               return(sachar);
          }
     }
}

/* Find the option definition for the given literal keyword. */
void
litopts(void)
{
     int ln;

     for (ln=0 ; sachar != EOF && sachar != '\n' && ln < LOBMAX ; ) {
          if (sachar != '\r' && sachar != '\0') {
               lobuf[ln++]=sachar;
          }
          sachar=getc(rdfp);
     }
     lobuf[ln]='\0';
}

/* Return the type of the selected option. */
char
lotype(void)
{
     char *cp,*ap;

     if (*(cp=skpwht(lobuf)) == OPNHNG) {
          if ((ap=strchr(cp,CLSHNG)) != NULL) {
               cp=skpwht(ap+1);
          }
     }
     return(*cp);
}

/* Load the table used to expand message text variables. */
void
loadtv(
FILE *msgfp,
struct altlng *alptr)
{
     if (alptr->altered) {
          strcpy(txtbuf,alptr->value);
     }
     else {
          fseek(msgfp,(long)alptr->value,0);
          getval(msgfp);
     }
}

/* Return the current option value from the compiled message file. */
int
getval(
FILE *msgfp)
{
     return(getvalbuf(msgfp,txtbuf));
}

/* Copy the current option value to the supplied buffer. */
int
getvalbuf(
FILE *msgfp,
char *buf)
{
     int c;
     int eschar;

     eschar=0;
     for (valsiz=0 ; (c=getc(msgfp)) != EOF && (eschar || c != CLSMSG) ; ) {
          if (eschar) {
               if ((c == '~' || c == '}' || c == '|' || c == ']') && tdremv) {
                    valsiz--;
               }
               eschar=0;
          }
          else if (c == '~') {
               eschar=1;
          }
          if (c != '\r') {
               if ((unsigned)valsiz < bufsize-1) {
                    if (buf != NULL) {
                         buf[valsiz]=c;
                    }
                    valsiz++;
               }
               else {
                    gvbust=1;
               }
          }
     }
     if (buf != NULL) {
          buf[valsiz]='\0';
     }
     return(c != EOF);
}

/* Store a new value for the selected option. */
void
putval(
FILE *msgfp)
{
     char c,*vp;

     for (vp=txtbuf ; (c=*vp) != '\0' ; vp++) {
          switch (c) {
          case '\n':
               if (putc('\r',msgfp) == EOF) {
                    catastro("Disk full!");
               }
               break;
          case '~':
          case '}':
               if (putc('~',msgfp) == EOF) {
                    catastro("Disk full!");
               }
               break;
          }
          if (putc(c,msgfp) == EOF) {
               catastro("Disk full!");
          }
     }
}

/* Read the next nonblank input character and track indentation. */
int
nxtink(void)
{
     int c;

     sincebl=0;
     while ((c=getc(rdfp)) != EOF && isspace(c)) {
          if (c == '\n') {
               sincebl=0;
          }
          else {
               sincebl++;
          }
     }
     return(c);
}

/* Close the active message reader and free its buffers. */
void
clsmsgrdr(void)
{
     if (altlnm != NULL) {
          free(altlnm);
          altlnm=NULL;
     }
     if (txtbuf != NULL) {
          free(txtbuf);
          txtbuf=NULL;
     }
}
