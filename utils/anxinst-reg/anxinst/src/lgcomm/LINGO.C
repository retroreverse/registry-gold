/* LINGO.C: Language selection and enumeration for the DOS installer. */

#include <gcomm.h>

#ifdef WG_CFG
#undef LINGOFILE
#define LINGOFILE "WGSERV.CFG"
#endif

#define DELIMS ", \t;"

int nlingo=0;
int clingo=0;
struct lingo **languages=NULL;
struct lingo *lnghead=NULL,*lngtail;
void (*msghdl)(char *msgnam)=NULL;

static int algstt;
static int alglgo;

/* Initialize the language tables and current language selections. */
void
inilingo(void)
{
     int ilingo=0;
     struct lingo *lngptr=NULL;

     if (languages != NULL) {
          return;
     }
     if (tfsopn(LINGOFILE) != 1) {
          catastro("CANNOT FIND "LINGOFILE);
     }
     while (tfsrdl() != TFSDUN) {
          if (tfstate == TFSLIN && tfspfx("NLingo=")) {
               nlingo=atoi(tfspst);
               alclng();
               break;
          }
     }
     if (languages == NULL) {
          catastro(LINGOFILE" IS MISSING THE \"NLingo=\" LINE");
     }
     while (tfsrdl() != TFSDUN) {
          if (tfstate == TFSLIN && tfspfx("LNG")) {
               tfsdpr();
               if (tfspfx("=")) {
                    if (ilingo >= nlingo) {
                         catastro("MORE THAN NLINGO \"LNG=\" LINES IN "LINGOFILE);
                    }
                    languages[ilingo]=lngptr=(struct lingo *)
                                             alczer(sizeof(struct lingo));
                    stzcpy(lngptr->name,tfspst,LNGSIZ);
                    ilingo++;
               }
               else if (lngptr == NULL) {
                    catastro("FIRST LNGXXX= OPTION IN "LINGOFILE
                             " MUST BE LNG=");
               }
               else if (tfspfx("DSC=")) {
                    stzcpy(lngptr->desc,tfspst,LNGDSC);
               }
               else if (tfspfx("EXT=")) {
                    stfext(lngptr,tfspst);
               }
               else if (tfspfx("EDT=")) {
                    stzcpy(lngptr->editor,tfspst,LNGEDT);
               }
               else if (tfspfx("YES=")) {
                    stzcpy(lngptr->yes,tfspst,LNGYN);
               }
               else if (tfspfx("NO=")) {
                    stzcpy(lngptr->no,tfspst,LNGYN);
               }
          }
     }
     if (ilingo != nlingo) {
          catastro("LESS THAN NLINGO \"LNG=\" LINES IN "LINGOFILE);
     }
}

/* Replace or append a DOS filename extension. */
void
stfext(
struct lingo *lp,
char *exts)
{
     char *extans,*extasc,*extibm;

     extans=strtok(exts,DELIMS);
     if (extans == NULL) {
          extans="";
     }
     extasc=strtok(NULL,DELIMS);
     extibm=strtok(NULL,DELIMS);
     stzcpy(lp->extans,extans,LNGEXT);
     stzcpy(lp->extasc,extasc == NULL ? extans : extasc,LNGEXT);
     stzcpy(lp->extibm,extibm == NULL ? extans : extibm,LNGEXT);
}

/* Allocate a language entry and link it into the language list. */
void
alclng(void)
{
     languages=(struct lingo **)alczer(nlingo*sizeof(struct lingo *));
}

/* Look up a language by its name. */
int
lngfnd(
char *lngnam)
{
     int i,ilingo,found;

     found=0;
     for (i=0 ; i < nlingo ; i++) {
          if (sameto(lngnam,languages[i]->name)) {
               if (sameas(lngnam,languages[i]->name)) {
                    return(i);
               }
               found++;
               ilingo=i;
          }
     }
     return(found == 1 ? ilingo : -1);
}

/* Select the language used to read user input. */
int
chgspk(
int lgo,
char *spoken)
{
     int pslash;
     char lngbuf[LNGSIZ+40];

     if ((pslash=findstg("/",languages[lgo]->name)) == 0) {
          return(-1);
     }
     strcpy(lngbuf,spoken);
     strcat(lngbuf,languages[lgo]->name+pslash-1);
     lngbuf[LNGSIZ]='\0';
     return(lngfnd(lngbuf));
}

/* Select the language used for printed messages. */
int
chgprt(
int lgo,
char *protoc)
{
     int pslash;
     char lngbuf[LNGSIZ+40];

     if ((pslash=findstg("/",languages[lgo]->name)) == 0) {
          return(-1);
     }
     stzcpy(lngbuf,languages[lgo]->name,pslash+1);
     strcat(lngbuf,protoc);
     return(lngfnd(lngbuf));
}

/* Return the first language entry for enumeration. */
void
alg1st(
int lgo)
{
     alglgo=lgo;
     algstt=0;
}

/* Continue enumeration at the next language entry. */
int
algnxt(void)
{
     int i;

     switch(algstt) {
     case 0:
          if ((i=chgprt(alglgo,DFTPRT)) != -1 && i != alglgo) {
               algstt=1;
               return(i);
          }
     case 1:
          if ((i=chgspk(alglgo,DFTSPK)) != -1 && i != alglgo) {
               algstt=2;
               return(i);
          }
     }
     return(0);
}
