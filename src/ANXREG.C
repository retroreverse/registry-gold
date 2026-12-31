/***************************************************************************
 *                                                                         *
 *   ANXREG.C                                                              *
 *                                                                         *
 *   Registry Gold 1.03 (Worldgroup 3 DOS) / 1.03a (Worldgroup 3 NT),      *
 *   by annex.com, Inc. (Randall R. Spangler and Eric Grahn).              *
 *                                                                         *
 *   A directory of the users: the sysop defines up to 32 fields, users    *
 *   fill them in, a prompt at a time or with the FEdit II full-screen     *
 *   editor, and list and search each other's entries.  The first part     *
 *   serves the Windows client.                                            *
 *                                                                         *
 ***************************************************************************/

#include "gcomm.h"
#include "majorbbs.h"
#include "gcsp.h"
#include "gcspsrv.h"
#include "anxreg.h"
#include "registry.h"
#include "license.h"
#include <errno.h>

void EXPORT init__anxreg(void);
void EXPORT client_funcs(void);
short EXPORT anxversion__me(struct version *answer);
int EXPORT anxrequest__me(int what,void *answer);
void EXPORT reload__anxreg(void);
short EXPORT anxreload__me(short again);
short EXPORT anxunload__me(short forgood);
void EXPORT text_vars(void);
void EXPORT dbase_funcs(void);
void EXPORT lookup_funcs(void);
void EXPORT global_funcs(void);
void EXPORT input_funcs(void);
void EXPORT edit_funcs(void);
void EXPORT fse_funcs(void);
void EXPORT export_funcs(void);
void EXPORT end_funcs(void);

void agent_read(int direction,struct saunam *dpknam);
void agent_write(struct saunam *dpknam,USHORT length,void *value);
void file_received(void);
void file_aborted(void);
void find_entry(void);
GBOOL registry_logon(void);
GBOOL registry_input(void);
void registry_status(void);
void registry_hangup(void);
void registry_delete(char *userid);
void registry_finish(void);
char *command_text(void);
char *gender_text(void);
char *field_text(int field);
void read_field(struct field *fld,int number);
void date_pictures(void);
void name_pictures(void);
GBOOL get_entry(char *userid,int direction);
GBOOL look_up(char *userid);
void put_entry(struct record *entry);
GBOOL delete_entry(char *userid);
void start_listing(char *userid);
GBOOL list_entry(void);
GBOOL ask_search(void);
GBOOL is_match(struct record *entry,struct search *wanted);
GBOOL search_entry(void);
GBOOL show_entry(char *userid);
GBOOL ask_look(char *userid);
GBOOL ask_delete(char *userid);
int show_command(void);
int registry_command(void);
GBOOL show_menu(void);
GBOOL menu_choice(int choice);
GBOOL show_fields(short full);
GBOOL show_question(void);
GBOOL edit_entry(char *userid);
GBOOL ask_edit(char *userid);
GBOOL pick_field(void);
GBOOL change_field(void);
GBOOL create_field(void);
GBOOL full_screen(GBOOL isnew);
void end_full_screen(GBOOL save);
int editor_event(int event,int field);
GBOOL ask_abort(char *text);
GBOOL ask_export(char *name);
GBOOL export_entry(void);
GBOOL ask_import(char *name);
GBOOL import_entry(void);

int registry_state;                /* our module number                    */
char *use_key;                     /* key for the registry                 */
char *command;                     /* global command                       */
char *module_page;                 /* where the registry is                */
char *male_text; /* Display text for male users. */
char *female_text; /* Display text for female users. */
char *unknown_text; /* Display text when gender is unknown. */
int summary_field;                 /* field shown in listings              */
GBOOL use_editor;                  /* offer the full-screen editor?        */
char *client_colors; /* Configured color settings sent to the Windows client. */
GBOOL show_gender;                 /* tell the genders?                    */
HMCVFILE registry_mb;              /* messages                             */
DFAFILE *registry_file;            /* the entries                          */
struct field *fields;              /* the fields the sysop defined         */
int nfields; /* Number of Registry fields configured by the operator. */
char *in_editor;                   /* by channel: in the full-screen editor*/
struct search **searches;          /* by channel: search of a client       */
GBOOL use_record;                  /* text variables show vdatmp           */
char **tips;                       /* help line of each field              */

#ifdef GCWINNT
char dllversion[]="[[[DLLVERSION=1.03a]]]"; /* Embedded DLL version marker. */
#else
char dllversion[]="[[[DLLVERSION=1.03]]]"; /* Embedded DLL version marker. */
#endif
unsigned long anxproductid=ACTPRODID;   /* what the activation is for      */
char anxproduct[]=ACTPRODUCT; /* Product name supplied to the loader. */

struct agent registry_agent={      /* serves the Windows client            */
     "ANXREG",
     agent_read,
     agent_write,
     file_received,
     file_aborted
};

struct module registry_module={    /* module interface block               */
     "",                           /*   name used to refer to this module  */
     registry_logon,               /*   user logon supplemental routine    */
     registry_input,               /*   input routine if selected          */
     registry_status,              /*   status-input routine if selected   */
     NULL,                         /*   "injoth" routine for this module   */
     NULL,                         /*   user logoff supplemental routine   */
     registry_hangup,              /*   hangup (lost carrier) routine      */
     NULL,                         /*   midnight cleanup routine           */
     registry_delete,              /*   delete-account routine             */
     registry_finish               /*   finish-up (sys shutdown) routine   */
};

short blocked=0;                   /* the reloader wants nobody in here    */
char nothing[]=""; /* Shared empty string for text substitution. */
char picture_file[PICSIZ]="ANXREG\\PICS\\00000000.JPG"; /* Path template for the entry's full-size picture. */
char thumb_file[PICSIZ]="ANXREG\\PICT\\00000000.JPG"; /* Path template for the entry's thumbnail picture. */
char sound_file[PICSIZ]="ANXREG\\WAVS\\00000000.WAV"; /* Path template for the entry's sound attachment. */

struct fe2field editor_fields[]={  /* follow those of the registry         */
     {28,1,29,1,94,FE2LABEL},      /*   User-ID                            */
     {6,22,70,1,63,FE2HELP},       /*   help line                          */
     {3,24,76,1,140,FE2ERROR},     /*   error messages                     */
     {69,23,4,1,10,FE2MENU,0,NULL,
      "Choose SAVE, QUIT (no save), or EDIT, then press Enter to confirm."}
};

struct fe2session editor_session={ /* the full-screen editor               */
     NULL,0,15,&registry_mb,FSEBACKG,1,editor_event
};

struct flddef fldinfo_fda[]={      /* struct fldinfo for the client        */
     {CVTFLD_SHORT,1,fldoff(fldinfo,nchoices),NULL},
     {CVTFLD_SHORT,1,fldoff(fldinfo,locx),NULL},
     {CVTFLD_SHORT,1,fldoff(fldinfo,locy),NULL},
     {CVTFLD_SHORT,1,fldoff(fldinfo,lblx),NULL},
     {CVTFLD_SHORT,1,fldoff(fldinfo,lbly),NULL},
     {CVTFLD_SHORT,1,fldoff(fldinfo,length),NULL},
     {CVTFLD_SHORT,1,fldoff(fldinfo,canedit),NULL},
     {CVTFLD_CHAR,0,fldoff(fldinfo,text),NULL},
     {CVTFLD_END,0,0,NULL}
};

struct flddef allinfo_fda[]={      /* struct allinfo for the client        */
     {CVTFLD_SHORT,1,fldoff(allinfo,nfields),NULL},
     {CVTFLD_SHORT,MAXFLD+1,fldoff(allinfo,locx),NULL},
     {CVTFLD_SHORT,MAXFLD+1,fldoff(allinfo,locy),NULL},
     {CVTFLD_SHORT,MAXFLD+1,fldoff(allinfo,lblx),NULL},
     {CVTFLD_SHORT,MAXFLD+1,fldoff(allinfo,lbly),NULL},
     {CVTFLD_SHORT,MAXFLD+1,fldoff(allinfo,length),NULL},
     {CVTFLD_SHORT,MAXFLD+1,fldoff(allinfo,flags),NULL},
     {CVTFLD_CHAR,0,fldoff(allinfo,text),NULL},
     {CVTFLD_END,0,0,NULL}
};

struct flddef flags_fda[]={        /* what the user may do                 */
     {CVTFLD_SHORT,1,0,NULL},
     {CVTFLD_END,0,0,NULL}
};

/* Used by ANXACT.C. */
void
scramble(
unsigned long *number)
{
     *number=*number*ACTSTEP+ACTPLUS;
}

/***************************************************************************
 *   For the Windows client: reading dynapaks                              *
 ***************************************************************************/

void EXPORT
client_funcs(void)
{
}

/* Sa:fields: names of the fields. */
void
send_names(void)
{
     char *cp;
     int i;

     cp=rsptmp;
     strcpy(cp,l2as(nfields));
     cp+=strlen(cp);
     *cp++='\t';
     for (i=0 ; i < nfields ; i++) {
          strcpy(cp,fields[i].name);
          cp+=strlen(cp);
          *cp++='\t';
     }
     cp--;
     *cp='\0';
     rsp2read(NULL,-1,rsptmp,NULL);
}

/* Sa:fldinfo: all about one field. */
void
send_field(
int direction,
char *name)
{
     struct field *fld;
     struct fldinfo *info;
     char *cp;
     int i;

     info=(struct fldinfo *)rsptmp;
     cp=info->text;
     i=atol(name);
     if (direction < 0) {
          i--;
     }
     else if (direction > 0) {
          i++;
     }
     if (i < 0 || i >= nfields) {
          rejectreq();
          return;
     }
     fld=&fields[i];
     memset(info,0,sizeof(struct fldinfo));
     if (fld->multi) {
          info->nchoices=fld->nchoices;
     }
     info->locx=fld->locx;
     info->locy=fld->locy;
     info->lblx=fld->lblx;
     info->lbly=fld->lbly;
     info->length=fld->size-1;
     info->canedit=haskey(fld->key);
     strcpy(cp,fld->name);
     cp+=strlen(cp);
     *cp++='\t';
     strcpy(cp,tips[i]);
     cp+=strlen(cp);
     *cp++='\t';
     if (fld->multi) {
          for (i=0 ; i < fld->nchoices ; i++) {
               strcpy(cp,fld->choices[i]);
               cp+=strlen(cp);
               *cp++='\t';
          }
     }
     cp--;
     *cp='\0';
     rsp2read(NULL,fldoff(fldinfo,text)+strlen(info->text)+1,rsptmp,fldinfo_fda);
}

/* Sau:allfields: all about all fields. */
void
send_fields(void)
{
     struct field *fld;
     struct allinfo *info;
     char *cp;
     int i;

     info=(struct allinfo *)rsptmp;
     cp=info->text;
     memset(info,0,sizeof(struct allinfo));
     info->nfields=nfields;
     for (i=0,fld=fields ; i < nfields ; i++,fld++) {
          info->locx[i]=fld->locx;
          info->locy[i]=fld->locy;
          info->lblx[i]=fld->lblx;
          info->lbly[i]=fld->lbly;
          info->length[i]=fld->size-1;
          if (fld->multi) {
               info->flags[i]|=FLDMULTI;
          }
          if (haskey(fld->key)) {
               info->flags[i]|=FLDEDIT;
          }
          strcpy(cp,fld->name);
          cp+=strlen(cp);
          *cp++='\t';
          strcpy(cp,tips[i]);
          cp+=strlen(cp);
          *cp++='\t';
     }
     cp--;
     *cp='\0';
     rsp2read(NULL,fldoff(allinfo,text)+strlen(info->text)+1,rsptmp,allinfo_fda);
}

/* Sa:choices: of one field. */
void
send_choices(
int direction,
char *name)
{
     struct field *fld;
     char *cp;
     int i;

     cp=rsptmp;
     i=atol(name);
     if (direction < 0) {
          i--;
     }
     else if (direction > 0) {
          i++;
     }
     if (i < 0 || i >= nfields) {
          rejectreq();
          return;
     }
     fld=&fields[i];
     if (!fld->multi) {
          rejectreq();
          return;
     }
     for (i=0 ; i < fld->nchoices ; i++) {
          strcpy(cp,fld->choices[i]);
          cp+=strlen(cp);
          *cp++='\t';
     }
     cp--;
     *cp='\0';
     rsp2read(NULL,-1,rsptmp,NULL);
}

/* Sau:flags: what the user may do. */
void
send_flags(void)
{
     unsigned short *flags;

     flags=(unsigned short *)rsptmp;
     *flags=0;
     if (hasmkey(KEYREAD)) {
          *flags|=CANLOOK;
     }
     if (hasmkey(KEYWRITE)) {
          *flags|=CANWRITE;
     }
     if (hasmkey(KEYSTAFF)) {
          *flags|=ISSTAFF;
     }
     if (get_entry(usaptr->userid,0)) {
          *flags|=HASENTRY;
     }
     if (!show_gender) {
          *flags|=NOGENDER;
     }
     rsp2read(NULL,sizeof(short),rsptmp,flags_fda);
}

/* Sau:entry: a complete entry. */
void
send_entry(
int direction,
char *userid)
{
     char *cp;
     char *text; /* Text for the current field of the outgoing entry. */
     int i;

     cp=rsptmp;
     if (!hasmkey(KEYREAD)) {
          rejectreq();
          return;
     }
     depad(userid);
     if (!get_entry(userid,direction)) {
          rsp2read(NULL,0,"",NULL);
          return;
     }
     sprintf(rsptmp,"sau:entry %s",regrec->userid);
     cnvd2s(rsptmp,namtmp);
     use_record=1;
     strcpy(cp,gender_text());
     cp+=strlen(cp);
     *cp++='\t';
     use_record=0;
     strcpy(cp,ncdate(regrec->date));
     cp+=strlen(cp);
     *cp++='\t';
     for (i=0 ; i < nfields ; i++) {
          text=fldtxt(regrec,i);
          stp4cs(text);
          strcpy(cp,text);
          cp+=strlen(cp);
          *cp++='\t';
     }
     strcpy(cp,regrec->userid);
     cp+=strlen(cp);
     *cp++='\t';
     cp--;
     *cp='\0';
     rsp2read(namtmp,-1,rsptmp,NULL);
}

/* Sau:dir: one line of the directory. */
void
send_summary(
int direction,
char *userid)
{
     char *cp;
     char *text;

     cp=rsptmp;
     if (!hasmkey(KEYREAD)) {
          rejectreq();
          return;
     }
     if (!get_entry(userid,direction)) {
          rsp2read(NULL,0,"",NULL);
          return;
     }
     sprintf(rsptmp,"sau:dir %s",regrec->userid);
     cnvd2s(rsptmp,namtmp);
     use_record=1;
     strcpy(cp,gender_text());
     cp+=strlen(cp);
     *cp++='\t';
     use_record=0;
     strcpy(cp,ncdate(regrec->date));
     cp+=strlen(cp);
     *cp++='\t';
     text=fldtxt(regrec,summary_field);
     stp4cs(text);
     strcpy(cp,text);
     cp+=strlen(cp);
     *cp++='\t';
     if (!(regrec->flags&HASPIC)) {
          strcpy(cp,"N");
          cp+=strlen(cp);
          *cp++='\t';
     }
     else if (!(regrec->flags&PICOK)) {
          strcpy(cp,"U");
          cp+=strlen(cp);
          *cp++='\t';
     }
     else {
          strcpy(cp,"Y");
          cp+=strlen(cp);
          *cp++='\t';
     }
     if (!(regrec->flags&HASTHM)) {
          strcpy(cp,"N");
          cp+=strlen(cp);
          *cp++='\t';
     }
     else if (!(regrec->flags&THMOK)) {
          strcpy(cp,"U");
          cp+=strlen(cp);
          *cp++='\t';
     }
     else {
          strcpy(cp,"Y");
          cp+=strlen(cp);
          *cp++='\t';
     }
     if (!(regrec->flags&HASWAV)) {
          strcpy(cp,"N");
          cp+=strlen(cp);
          *cp++='\t';
     }
     else if (!(regrec->flags&WAVOK)) {
          strcpy(cp,"U");
          cp+=strlen(cp);
          *cp++='\t';
     }
     else {
          strcpy(cp,"Y");
          cp+=strlen(cp);
          *cp++='\t';
     }
     cp--;
     *cp='\0';
     rsp2read(namtmp,-1,rsptmp,NULL);
}

/* The next one that matches, in cycles. */
void
find_entry(void)
{
     char *cp;
     char *text;

     cp=rsptmp;
     if (!get_entry(request->userid,request->option)) {
          rsp2read(NULL,0,"",NULL);
          return;
     }
     stzcpy(request->userid,regrec->userid,UIDSIZ);
     if (!is_match(regrec,searches[usrnum])) {
          if (request->option) {
               cycleme(find_entry);
          }
          else {
               rsp2read(NULL,0,"",NULL);
          }
          return;
     }
     sprintf(rsptmp,"sau:search %s",regrec->userid);
     cnvd2s(rsptmp,namtmp);
     use_record=1;
     strcpy(cp,gender_text());
     cp+=strlen(cp);
     *cp++='\t';
     use_record=0;
     strcpy(cp,ncdate(regrec->date));
     cp+=strlen(cp);
     *cp++='\t';
     text=fldtxt(regrec,summary_field);
     stp4cs(text);
     strcpy(cp,text);
     cp+=strlen(cp);
     *cp++='\t';
     if (!(regrec->flags&HASPIC)) {
          strcpy(cp,"N");
          cp+=strlen(cp);
          *cp++='\t';
     }
     else if (!(regrec->flags&PICOK)) {
          strcpy(cp,"U");
          cp+=strlen(cp);
          *cp++='\t';
     }
     else {
          strcpy(cp,"Y");
          cp+=strlen(cp);
          *cp++='\t';
     }
     if (!(regrec->flags&HASTHM)) {
          strcpy(cp,"N");
          cp+=strlen(cp);
          *cp++='\t';
     }
     else if (!(regrec->flags&THMOK)) {
          strcpy(cp,"U");
          cp+=strlen(cp);
          *cp++='\t';
     }
     else {
          strcpy(cp,"Y");
          cp+=strlen(cp);
          *cp++='\t';
     }
     if (!(regrec->flags&HASWAV)) {
          strcpy(cp,"N");
          cp+=strlen(cp);
          *cp++='\t';
     }
     else if (!(regrec->flags&WAVOK)) {
          strcpy(cp,"U");
          cp+=strlen(cp);
          *cp++='\t';
     }
     else {
          strcpy(cp,"Y");
          cp+=strlen(cp);
          *cp++='\t';
     }
     cp--;
     *cp='\0';
     rsp2read(namtmp,-1,rsptmp,NULL);
}

/* Sau:search: the next one that matches. */
void
send_match(
int direction,
char *userid)
{
     if (!hasmkey(KEYREAD)) {
          rejectreq();
          return;
     }
     if (searches[usrnum] == NULL) {
          rejectreq();
          return;
     }
     request->kind=REQFIND;
     stzcpy(request->userid,userid,UIDSIZ);
     request->option=direction;
     find_entry();
}

/* Sauf:pic. */
void
send_picture(
int direction,
char *userid)
{
     struct ffblk fb;

     if (direction) {
          rejectreq();
          return;
     }
     if (!hasmkey(KEYREAD)) {
          rejectreq();
          return;
     }
     if (!get_entry(userid,direction)) {
          rejectreq();
          return;
     }
     if (!(regrec->flags&HASPIC)) {
          rejectreq();
          return;
     }
     if (!(regrec->flags&PICOK) && !hasmkey(KEYSTAFF)
      && !sameas(userid,usaptr->userid)) {
          rejectreq();
          return;
     }
     sprintf(rsptmp,"%s",picture_file);
     if (!fnd1st(&fb,rsptmp,0)) {
          rejectreq();
          return;
     }
     rsp2read(NULL,-1,rsptmp,NULL);
}

/* Sauf:thumb. */
void
send_thumb(
int direction,
char *userid)
{
     struct ffblk fb;

     if (direction) {
          rejectreq();
          return;
     }
     if (!hasmkey(KEYREAD)) {
          rejectreq();
          return;
     }
     if (!get_entry(userid,direction)) {
          rejectreq();
          return;
     }
     if (!(regrec->flags&HASTHM)) {
          rejectreq();
          return;
     }
     if (!(regrec->flags&PICOK) && !hasmkey(KEYSTAFF)    /* Original: PICOK */
      && !sameas(userid,usaptr->userid)) {
          rejectreq();
          return;
     }
     sprintf(rsptmp,"%s",thumb_file);
     if (!fnd1st(&fb,rsptmp,0)) {
          rejectreq();
          return;
     }
     rsp2read(NULL,-1,rsptmp,NULL);
}

/* Sauf:wav. */
void
send_sound(
int direction,
char *userid)
{
     struct ffblk fb;

     if (direction) {
          rejectreq();
          return;
     }
     if (!hasmkey(KEYREAD)) {
          rejectreq();
          return;
     }
     if (!get_entry(userid,direction)) {
          rejectreq();
          return;
     }
     if (!(regrec->flags&HASWAV)) {
          rejectreq();
          return;
     }
     if (!(regrec->flags&WAVOK) && !hasmkey(KEYSTAFF)
      && !sameas(userid,usaptr->userid)) {
          rejectreq();
          return;
     }
     sprintf(rsptmp,"%s",sound_file);
     if (!fnd1st(&fb,rsptmp,0)) {
          rejectreq();
          return;
     }
     rsp2read(NULL,-1,rsptmp,NULL);
}

/* Saf:logo. */
void
send_logo(void)
{
     struct ffblk fb;

     if (!fnd1st(&fb,"ANXREG\\MAIN\\LOGO.BMP",0)) {
          rejectreq();
          return;
     }
     sprintf(rsptmp,"%s;%s\\ANXREGLO.BMP","ANXREG\\MAIN\\LOGO.BMP",bturno);
     rsp2read(NULL,-1,rsptmp,NULL);
}

/* Saf:background. */
void
send_backgnd(void)
{
     struct ffblk fb;

     if (!fnd1st(&fb,"ANXREG\\MAIN\\BACKGND.BMP",0)) {
          rejectreq();
          return;
     }
     sprintf(rsptmp,"%s;%s\\ANXREGBK.BMP","ANXREG\\MAIN\\BACKGND.BMP",bturno);
     rsp2read(NULL,-1,rsptmp,NULL);
}

/* Sa:colors. */
void
send_colors(void)
{
     strcpy(rsptmp,client_colors);
     rsp2read(NULL,-1,rsptmp,NULL);
}

/* Read vector of the agent. */
void
agent_read(
int direction,
struct saunam *dpknam)
{
     char *name;

     setmbk(registry_mb);
     if (!stdmchk(CSKEYACC) || !haskey(use_key)) {
          rejectreq();
          return;
     }
     if (!activated && !(usrptr->flags&MASTER)) {
          rejectreq();
          return;
     }
     name=cnvs2d(dpknam);
     if (sameto("sa:fldinfo ",name)) {
          send_field(direction,skpwrd(name)+1);
     }
     else if (sameto("sa:choices ",name)) {
          send_choices(direction,skpwrd(name)+1);
     }
     else if (sameto("sau:entry ",name)) {
          send_entry(direction,skpwrd(name)+1);
     }
     else if (sameto("sau:dir ",name)) {
          send_summary(direction,skpwrd(name)+1);
     }
     else if (sameto("sau:search ",name)) {
          send_match(direction,skpwrd(name)+1);
     }
     else if (sameto("sauf:pic ",name)) {
          send_picture(direction,skpwrd(name)+1);
     }
     else if (sameto("sauf:thumb ",name)) {
          send_thumb(direction,skpwrd(name)+1);
     }
     else if (sameto("sauf:wav ",name)) {
          send_sound(direction,skpwrd(name)+1);
     }
     else if (sameas("sa:fields",name)) {
          send_names();
     }
     else if (sameas("sau:allfields",name)) {
          send_fields();
     }
     else if (sameas("sau:flags",name)) {
          send_flags();
     }
     else if (sameas("saf:logo",name)) {
          send_logo();
     }
     else if (sameas("saf:background",name)) {
          send_backgnd();
     }
     else if (sameas("sa:colors",name)) {
          send_colors();
     }
     else {
          rejectreq();
     }
}

/***************************************************************************
 *   For the Windows client: writing dynapaks                              *
 ***************************************************************************/

void
write_entry(                       /* sau:entry: a new or changed entry    */
char *userid,
char *value)
{
     int i;

     if (sameas(userid,usaptr->userid)) {
          if (!hasmkey(KEYWRITE)) {
               rejectreq();
               return;
          }
     }
     else if (!hasmkey(KEYSTAFF)) {
          rejectreq();
          return;
     }
     memset(regrec,0,HDRSIZ);
     stzcpy(regrec->userid,userid,UIDSIZ);
     for (i=0 ; i < nfields ; i++) {
          regrec->offset[i]=fields[i].offset;
          stzcpy(vdatmp+fields[i].offset,itemidx(value,i),fields[i].size);
     }
     put_entry(regrec);
     rsp2write(TRUE,0,"",NULL);
}

/* Sau:delete. */
void
write_delete(
char *userid,
char *value)
{
     if (!hasmkey(KEYSTAFF)) {
          rejectreq();
          return;
     }
     delete_entry(userid);
     rsp2write(TRUE,0,"",NULL);
}

/* Sau:searchparams: what to look for. */
void
write_search(
char *value)
{
     struct search *wanted; /* Parsed search criteria for the current client. */
     int i;
     int length;

     if (!hasmkey(KEYREAD)) {
          rejectreq();
          return;
     }
     if (searches[usrnum] == NULL) {
          searches[usrnum]=(struct search *)alcmem(sizeof(struct search));
     }
     wanted=searches[usrnum];
     memset(wanted,0,sizeof(struct search));
     if (show_gender) {
          wanted->gender=toupper(*itemidx(value,0));
     }
     i=atol(itemidx(value,1));
     wanted->since=(i ? cofdat(today())-i+1 : 0);
     wanted->nwords=itemcnt(value)-2;
     for (i=0,length=0 ; i < wanted->nwords && length < SWDSIZ ; i++) {
          stzcpy(wanted->text+length,itemidx(value,i+2),SWDSIZ-length);
          wanted->word[i]=wanted->text+length;
          length+=strlen(wanted->text+length)+1;
     }
     rsp2write(TRUE,0,"",NULL);
}

/* A file comes in, as a temporary one. */
void
write_file(
char *userid,
char *name,
int kind)
{
     char temp[TMPSIZ];

     if (sameas(userid,usaptr->userid)) {
          if (!hasmkey(KEYWRITE)) {
               rejectreq();
               return;
          }
     }
     else if (!hasmkey(KEYSTAFF)) {
          rejectreq();
          return;
     }
     if (!get_entry(userid,0)) {
          rejectreq();
          return;
     }
     request->kind=kind;
     stzcpy(request->userid,userid,UIDSIZ);
     request->option=hasmkey(KEYSTAFF);
     strcpy(temp,name);
     strcpy(temp+strlen(temp)-3,"TMP");
     shocst("KLUDGE - WRITING PIC","(%s)",temp);
     ok2write(temp);
}

/* Sauf:pic. */
void
write_picture(
char *userid,
char *value)
{
     write_file(userid,picture_file,REQPIC);
}

/* Sauf:thumb. */
void
write_thumb(
char *userid,
char *value)
{
     write_file(userid,thumb_file,REQTHM);
}

/* Sauf:wav. */
void
write_sound(
char *userid,
char *value)
{
     write_file(userid,sound_file,REQWAV);
}

/* Sau:approve: staff passes the files. */
void
write_approve(
char *userid,
char *value)
{
     char *cp;

     if (sameas(userid,usaptr->userid)) {
          if (!hasmkey(KEYWRITE)) {
               rejectreq();
               return;
          }
     }
     else if (!hasmkey(KEYSTAFF)) {
          rejectreq();
          return;
     }
     if (!get_entry(userid,0)) {
          rejectreq();
          return;
     }
     for (cp=value ; *cp ; cp++) {
          switch (*cp) {
          case 'P':
               if (regrec->flags&HASPIC) {
                    regrec->flags|=PICOK;
               }
               break;
          case 'T':
               if (regrec->flags&HASTHM) {
                    regrec->flags|=THMOK;
               }
               break;
          case 'W':
               if (regrec->flags&HASWAV) {
                    regrec->flags|=WAVOK;
               }
               break;
          case 'p':
               regrec->flags&=~PICOK;
               break;
          case 't':
               regrec->flags&=~THMOK;
               break;
          case 'w':
               regrec->flags&=~WAVOK;
               break;
          }
     }
     put_entry(regrec);           /* Original: the client gets no answer  */
}

/* Write vector of the agent. */
void
agent_write(
struct saunam *dpknam,
USHORT length,
void *value)
{
     char *name;

     setmbk(registry_mb);
     if (!stdmchk(CSKEYACC) || !haskey(use_key)) {
          rejectreq();
          return;
     }
     if (!activated && !(usrptr->flags&MASTER)) {
          rejectreq();
          return;
     }
     name=cnvs2d(dpknam);
     if (sameto("sau:entry ",name)) {
          write_entry(skpwrd(name)+1,value);
          return;
     }
     if (sameto("sau:delete ",name)) {
          write_delete(skpwrd(name)+1,value);
          return;
     }
     if (sameto("sauf:pic ",name)) {
          write_picture(skpwrd(name)+1,value);
          return;
     }
     if (sameto("sauf:thumb ",name)) {
          write_thumb(skpwrd(name)+1,value);
          return;
     }
     if (sameto("sauf:wav ",name)) {
          write_sound(skpwrd(name)+1,value);
          return;
     }
     if (sameto("sau:approve ",name)) {
          write_approve(skpwrd(name)+1,value);
          return;
     }
     if (sameas("sau:searchparams",name)) {
          write_search(value);
          return;
     }
     rejectreq();
}

/* A file has come in: use it. */
void
keep_file(
char *name,
int has,
int approved)
{
     char temp[TMPSIZ];

     if (!get_entry(request->userid,0)) {
          rejectreq();
          return;
     }
     strcpy(temp,name);
     strcpy(temp+strlen(temp)-3,"TMP");
     if (unlink(name) && errno == EACCES) {  /* in use: try again           */
          cycleme(file_received);
          return;
     }
     if (rename(temp,name)) {
          rejectreq();
          return;
     }
     regrec->flags|=has;
     if (request->option) {
          regrec->flags|=approved;
     }
     put_entry(regrec);
     rsp2write(TRUE,0,"",NULL);
}

/* Transfer-done vector of the agent. */
void
file_received(void)
{
     switch (request->kind) {
     case REQPIC:
          keep_file(picture_file,HASPIC,PICOK);
          break;
     case REQTHM:
          keep_file(thumb_file,HASTHM,THMOK);
          break;
     case REQWAV:
          keep_file(sound_file,HASWAV,WAVOK);
          break;
     }
}

/* Remove the temporary file. */
void
drop_file(
char *name)
{
     char temp[TMPSIZ];

     strcpy(temp,name);
     strcpy(temp+strlen(temp)-3,"TMP");
     unlink(temp);
}

/* Abort vector of the agent. */
void
file_aborted(void)
{
     switch (request->kind) {
     case REQPIC:
          drop_file(picture_file);
          break;
     case REQTHM:
          drop_file(thumb_file);
          break;
     case REQWAV:
          drop_file(sound_file);
          break;
     }
}

/***************************************************************************
 *   Start, finish and the reloader                                        *
 ***************************************************************************/

char *field1_text(void) { return(field_text(0)); }
/* Return the registry text variable for field 2. */
char *field2_text(void) { return(field_text(1)); }
/* Return the registry text variable for field 3. */
char *field3_text(void) { return(field_text(2)); }
/* Return the registry text variable for field 4. */
char *field4_text(void) { return(field_text(3)); }
/* Return the registry text variable for field 5. */
char *field5_text(void) { return(field_text(4)); }
/* Return the registry text variable for field 6. */
char *field6_text(void) { return(field_text(5)); }
/* Return the registry text variable for field 7. */
char *field7_text(void) { return(field_text(6)); }
/* Return the registry text variable for field 8. */
char *field8_text(void) { return(field_text(7)); }
/* Return the registry text variable for field 9. */
char *field9_text(void) { return(field_text(8)); }
/* Return the registry text variable for field 10. */
char *field10_text(void) { return(field_text(9)); }
/* Return the registry text variable for field 11. */
char *field11_text(void) { return(field_text(10)); }
/* Return the registry text variable for field 12. */
char *field12_text(void) { return(field_text(11)); }
/* Return the registry text variable for field 13. */
char *field13_text(void) { return(field_text(12)); }
/* Return the registry text variable for field 14. */
char *field14_text(void) { return(field_text(13)); }
/* Return the registry text variable for field 15. */
char *field15_text(void) { return(field_text(14)); }
/* Return the registry text variable for field 16. */
char *field16_text(void) { return(field_text(15)); }
/* Return the registry text variable for field 17. */
char *field17_text(void) { return(field_text(16)); }
/* Return the registry text variable for field 18. */
char *field18_text(void) { return(field_text(17)); }
/* Return the registry text variable for field 19. */
char *field19_text(void) { return(field_text(18)); }
/* Return the registry text variable for field 20. */
char *field20_text(void) { return(field_text(19)); }
/* Return the registry text variable for field 21. */
char *field21_text(void) { return(field_text(20)); }
/* Return the registry text variable for field 22. */
char *field22_text(void) { return(field_text(21)); }
/* Return the registry text variable for field 23. */
char *field23_text(void) { return(field_text(22)); }
/* Return the registry text variable for field 24. */
char *field24_text(void) { return(field_text(23)); }
/* Return the registry text variable for field 25. */
char *field25_text(void) { return(field_text(24)); }
/* Return the registry text variable for field 26. */
char *field26_text(void) { return(field_text(25)); }
/* Return the registry text variable for field 27. */
char *field27_text(void) { return(field_text(26)); }
/* Return the registry text variable for field 28. */
char *field28_text(void) { return(field_text(27)); }
/* Return the registry text variable for field 29. */
char *field29_text(void) { return(field_text(28)); }
/* Return the registry text variable for field 30. */
char *field30_text(void) { return(field_text(29)); }
/* Return the registry text variable for field 31. */
char *field31_text(void) { return(field_text(30)); }
/* Return the registry text variable for field 32. */
char *field32_text(void) { return(field_text(31)); }

/* Tell another module our version. */
short EXPORT
anxversion__me(
struct version *answer)
{
     if (answer == NULL) {
          return(0);
     }
     stzcpy(answer->name,REGNAME,32);
     stzcpy(answer->version,REGVER,8);
     if (actchecked) {
          answer->registered=(activated ? 'Y' : 'N');
     }
     else {
          answer->registered=0;
     }
     stzcpy(answer->date,REGDATE,12);
     stzcpy(answer->time,REGTIME,9);
     answer->bbs=768;
     answer->compiler=__BORLANDC__;
     return(1);
}

/* Another module wants something. */
int EXPORT
anxrequest__me(
int what,
void *answer)
{
     int i;

     switch (what) {
     case ASKUSERS:
          memset(answer,0,nterms*sizeof(short));
          for (i=0 ; i < nterms ; i++) {
               if (usroff(i)->usrcls < SUPLON) {
                    continue;
               }
               if (usroff(i)->state == registry_state) {
                    ((short *)answer)[i]=1;
               }
               else if (in_editor[i]) {
                    ((short *)answer)[i]=3;
               }
          }
          return(ASKOK);
     case ASKBUSY:
          if (!anxreloader) {
               return(ASKNO);
          }
          for (i=0 ; i < nterms ; i++) {
               if (usroff(i)->usrcls < SUPLON) {
                    continue;
               }
               if (in_editor[i]) {
                    return(ASKNO);
               }
          }
          return(ASKOK);
     case ASKSTOP:
          blocked=1;
          return(ASKOK);
     case ASKGO:
          blocked=0;
          return(ASKOK);
     case ASKNOP:
          return(ASKOK);
     case ASKVERS:
          i=anxversion__me(answer);
          return(i ? ASKOK : ASKFAIL);
     default:
          return(ASKWHAT);
     }
}

/* Release the options allocated from the module's message catalog. */
void
free_options(void)
{
     free(use_key);
     free(command);
     free(module_page);
     free(male_text);
     free(female_text);
     free(unknown_text);
     free(client_colors);
}

/* Read the options, at any time. */
void EXPORT
reload__anxreg(void)
{
     static short loaded=0;
     char colors[128]="";
     char *cp;

     setmbk(registry_mb);
     if (loaded) {
          free_options();
     }
     else {
          loaded=1;
     }
     use_key=stgopt(KEYUSE);
     command=stgopt(COMMAND);
     if (isspace(*command)) {
          *command='\0';
     }
     module_page=stgopt(MODPAGE);
     summary_field=numopt(SUMMFLDN,1,MAXFLD)-1;
     use_editor=ynopt(USEFEDIT);
     male_text=stgopt(GENDERM);
     female_text=stgopt(GENDERF);
     unknown_text=stgopt(GENDERO);
     show_gender=ynopt(USEGEND);
     cp=lastwd(rawmsg(CSDATFG));
     if (sameas(cp,"OTHER")) {
          cp=lastwd(rawmsg(CSDATFGO));
     }
     strcpy(colors,cp);
     strcat(colors,"\t");
     cp=lastwd(rawmsg(CSDATBG));
     if (sameas(cp,"OTHER")) {
          cp=lastwd(rawmsg(CSDATBGO));
     }
     strcat(colors,cp);
     strcat(colors,"\t");
     cp=lastwd(rawmsg(CSCAPFG));
     if (sameas(cp,"OTHER")) {
          cp=lastwd(rawmsg(CSCAPFGO));
     }
     strcat(colors,cp);
     strcat(colors,"\t");
     cp=lastwd(rawmsg(CSCAPBG));
     if (sameas(cp,"OTHER")) {
          cp=lastwd(rawmsg(CSCAPBGO));
     }
     strcat(colors,cp);
     strcat(colors,"\t");
     if (ynopt(CSBGBMP)) {
          strcat(colors,"BITMAP");
     }
     else {
          strcat(colors,lastwd(rawmsg(CSBGCOL)));
     }
     strcat(colors,"\t");
     cp=lastwd(rawmsg(CSNAMFG));
     if (sameas(cp,"OTHER")) {
          cp=lastwd(rawmsg(CSNAMFGO));
     }
     strcat(colors,cp);
     strcat(colors,"\t");
     cp=lastwd(rawmsg(CSNAMBG));
     if (sameas(cp,"OTHER")) {
          cp=lastwd(rawmsg(CSNAMBGO));
     }
     strcat(colors,cp);
     client_colors=strdup(colors);
     rstmbk();
}

/* Start, also when loaded again. */
short EXPORT
anxreload__me(
short again)
{
     int i;

#ifdef GCWINNT
     if (!anxLoaderInit() && again) {
#else
     if (!anxloaderinit() && again) {
#endif
          return(0);
     }
     if (!(*anxdclvda)(sizeof(struct regvda))) {
          shocst("ANXREG RELOAD ERROR","(existing VDA is too small)");
          return(0);
     }
     stzcpy(registry_module.descrp,gmdnam("ANXREG.MDF"),MNMSIZ);
     registry_state=(*anxregistermodule)(&registry_module);
     registry_mb=opnmsg("ANXREG.MCV");
     registry_file=dfaOpen("ANXREG.DAT",sizeof(struct record),NULL);
     reload__anxreg();
     checkact(anxstgopt(SERIAL),anxproduct);
     showact(REGNAME,"(only works for MASTER keyholders)");
     (*anxdclmrq)(sizeof(struct regreq));
     (*anxdclmrq)(sizeof(struct regreq));
     (*anxregisteragent)(&registry_agent);
     (*anxhookvoid)(dschdl,registry_hangup);
     if (*command) {
          (*anxregisterglobal)(registry_command);
     }
     (*anxregistertextvar)(anxstgopt(TVARCMD),command_text);
     (*anxregistertextvar)(anxstgopt(TVARGNDR),gender_text);
     in_editor=alczer(nterms);
     searches=(struct search **)alczer(nterms*sizeof(struct search *));
     setmbk(registry_mb);
     for (nfields=0 ; nfields < MAXFLD ; nfields++) {
          i=tokopt(TYPE1+nfields*MSGPERF,"NONE","STRING","MULTI");
          if (i <= 1) {
               break;
          }
     }
     fields=(struct field *)alczer(nfields*sizeof(struct field));
     tips=(char **)alczer(nfields*sizeof(char *));
     for (i=0 ; i < nfields ; i++) {
          read_field(&fields[i],i);
          if (i) {
               fields[i].offset=fields[i-1].offset+fields[i-1].size+1;
          }
          else {
               fields[i].offset=HDRSIZ;
          }
     }
     if (fe2link()) {
          shocst("WARNING: Registry Gold",
                 "ANXFED2 missing or wrong version - see release notes");
     }
     mkdir("ANXREG");
     mkdir("ANXREG\\PICS");
     mkdir("ANXREG\\PICT");
     mkdir("ANXREG\\WAVS");
     shocst(REGNAME " " REGVER,"(global command %s)",(*command ? command : "disabled"));
     return(1);
}

/* Start, when the system starts. */
void EXPORT
init__anxreg(void)
{
     usrnum=-1;
     anxreload__me(0);
}

/* Finish. */
short EXPORT
anxunload__me(
short forgood)
{
     int i;

     for (i=0 ; i < nfields ; i++) {
          if (fields[i].multi) {
               free(fields[i].choices[0]);
               free(fields[i].choices);
               if (tips[i] != NULL) {        /* Original: only for these   */
                    free(tips[i]);
               }
          }
     }
     free(in_editor);
     free(fields);
     free(tips);
     free_options();
     clsmsg(registry_mb);
     dfaClose(registry_file);
     (*anxunregistertextvar)(command_text);
     (*anxunregistertextvar)(gender_text);
     (*anxunregisterglobal)(registry_command);
     (*anxunregistertextvar)(field1_text);
     (*anxunregistertextvar)(field2_text);
     (*anxunregistertextvar)(field3_text);
     (*anxunregistertextvar)(field4_text);
     (*anxunregistertextvar)(field5_text);
     (*anxunregistertextvar)(field6_text);
     (*anxunregistertextvar)(field7_text);
     (*anxunregistertextvar)(field8_text);
     (*anxunregistertextvar)(field9_text);
     (*anxunregistertextvar)(field10_text);
     (*anxunregistertextvar)(field11_text);
     (*anxunregistertextvar)(field12_text);
     (*anxunregistertextvar)(field13_text);
     (*anxunregistertextvar)(field14_text);
     (*anxunregistertextvar)(field15_text);
     (*anxunregistertextvar)(field16_text);
     (*anxunregistertextvar)(field17_text);
     (*anxunregistertextvar)(field18_text);
     (*anxunregistertextvar)(field19_text);
     (*anxunregistertextvar)(field20_text);
     (*anxunregistertextvar)(field21_text);
     (*anxunregistertextvar)(field22_text);
     (*anxunregistertextvar)(field23_text);
     (*anxunregistertextvar)(field24_text);
     (*anxunregistertextvar)(field25_text);
     (*anxunregistertextvar)(field26_text);
     (*anxunregistertextvar)(field27_text);
     (*anxunregistertextvar)(field28_text);
     (*anxunregistertextvar)(field29_text);
     (*anxunregistertextvar)(field30_text);
     (*anxunregistertextvar)(field31_text);
     (*anxunregistertextvar)(field32_text);
     (*anxunregistermodule)(&registry_module);
     (*anxunregisteragent)(&registry_agent);
     (*anxunhookvoid)(dschdl,registry_hangup);
     return(1);
}

/* The system shuts down. */
void
registry_finish(void)
{
     anxunload__me(0);
}

/* A user logs on. */
GBOOL
registry_logon(void)
{
     setmbk(registry_mb);
     if (!activated && !(usrptr->flags&MASTER)) {
          return(0);
     }
     if (!haskey(use_key)) {
          return(0);
     }
     if (*command && hasmkey(KEYREAD)) {
          prfmsg(HELLO,REGVER,module_page);
          outprf(usrnum);
     }
     if (hasmkey(KEYWRITE) && (!hasmkey(KEYABUSE) || (usrptr->flags&MASTER))
      && !get_entry(usaptr->userid,0)) {
          prfmsg(NOREGLON,module_page);
          outprf(usrnum);
     }
     return(0);
}

/* A user leaves. */
void
registry_hangup(void)
{
     in_editor[usrnum]=0;
     if (searches[usrnum] != NULL) {
          free(searches[usrnum]);
          searches[usrnum]=NULL;
     }
}

/* An account is deleted. */
void
registry_delete(
char *userid)
{
     delete_entry(userid);
}

/* The next part of something long. */
void
registry_status(void)
{
     int more;

     if (status == CYCLE) {
          if (btuoba(usrnum) < CHUNK) {
               btuinj(usrnum,CYCLE);
               return;
          }
          setmbk(registry_mb);
          switch (usrptr->substt) {
          case LISTING:
               more=list_entry();
               break;
          case FINDING:
               more=search_entry();
               break;
          case EXPORTG:
               more=export_entry();
               break;
          case IMPORTG:
               more=import_entry();
               break;
          default:
               more=0;
          }
          rstmbk();
          if (more) {
               btuinj(usrnum,CYCLE);
          }
     }
     else {
          dfsthn();
     }
}

/***************************************************************************
 *   Text variables                                                        *
 ***************************************************************************/

void EXPORT
text_vars(void)
{
}

/* The global command. */
char *
command_text(void)
{
     return(command);
}

/* Gender of the other user. */
char *
gender_text(void)
{
     static char none[]="";
     int sex;

     sex=0;
     if (!show_gender) {
          return(none);
     }
     if (use_record) {
          dfaSetBlk(accbb);
          if (dfaAcqEQ(NULL,regrec->userid,0)) {
               sex=((struct usracc *)accbb->data)->sex;
          }
          dfaRstBlk();
     }
     else if (othusn >= 0 && othusn < nterms) {
          sex=uacoff(othusn)->sex;
     }
     switch (toupper(sex)) {
     case 'M':
          return(male_text);
     case 'F':
          return(female_text);
     default:
          return(unknown_text);
     }
}

/* A field of the other user. */
char *
field_text(
int field)
{
#ifdef GCWINNT
     static char text[4][80];
#else
     static char text[4][80]={""};
#endif
     static int next=0;
     struct record *entry;
     char *cp;

     if (othusn < 0 || othusn >= nterms || usroff(othusn)->usrcls < SUPLON) {
          return(nothing);
     }
     dfaSetBlk(registry_file);
     if (!dfaAcqEQ(NULL,uacoff(othusn)->userid,0)) {
          dfaRstBlk();
          return(nothing);
     }
     cp=text[next];
     next=(next+1)%4;
     entry=(use_record ? regrec : (struct record *)registry_file->data);
     stzcpy(cp,fldtxt(entry,field),fields[field].size);
     dfaRstBlk();
     return(cp);
}

/***************************************************************************
 *   Fields and entries                                                    *
 ***************************************************************************/

void EXPORT
dbase_funcs(void)
{
}

/* The options of one field. */
void
read_field(
struct field *fld,
int number)
{
     int msg; /* Offset of this field's option group in the catalog. */
     int nchoices; /* Number of configured choices found so far. */
     char *cp;
     int i;
     char *choice[MAXCHC]; /* Temporary choices copied into the field definition. */

     msg=number*MSGPERF;
     nchoices=0;
     memset(fld,0,sizeof(struct field));
     stzcpy(fld->name,anxstgopt(NAME1+msg),FLDNSZ);
     if (tokopt(TYPE1+msg,"NONE","STRING","MULTI") == 3) {
          fld->multi=1;
     }
     fld->locx=numopt(LOCX1+msg,1,79);
     fld->locy=numopt(LOCY1+msg,1,24);
     fld->lblx=numopt(LBLOCX1+msg,0,79);
     fld->lbly=numopt(LBLOCY1+msg,1,24);
     stzcpy(fld->key,anxstgopt(KEY1+msg),FKYSIZ);
     cp=getasc(TIP1+msg);
     stpans(cp);
     strtok(cp,"\r\n");
     tips[number]=alcdup(cp);
     fld->size=numopt(LENGTH1+msg,1,79)+1;
     cp=anxstgopt(TVAR1+msg);
     if (*cp && !isspace(*cp)) {
          switch (number) {
          case 0:
               (*anxregistertextvar)(cp,field1_text);
               break;
          case 1:
               (*anxregistertextvar)(cp,field2_text);
               break;
          case 2:
               (*anxregistertextvar)(cp,field3_text);
               break;
          case 3:
               (*anxregistertextvar)(cp,field4_text);
               break;
          case 4:
               (*anxregistertextvar)(cp,field5_text);
               break;
          case 5:
               (*anxregistertextvar)(cp,field6_text);
               break;
          case 6:
               (*anxregistertextvar)(cp,field7_text);
               break;
          case 7:
               (*anxregistertextvar)(cp,field8_text);
               break;
          case 8:
               (*anxregistertextvar)(cp,field9_text);
               break;
          case 9:
               (*anxregistertextvar)(cp,field10_text);
               break;
          case 10:
               (*anxregistertextvar)(cp,field11_text);
               break;
          case 11:
               (*anxregistertextvar)(cp,field12_text);
               break;
          case 12:
               (*anxregistertextvar)(cp,field13_text);
               break;
          case 13:
               (*anxregistertextvar)(cp,field14_text);
               break;
          case 14:
               (*anxregistertextvar)(cp,field15_text);
               break;
          case 15:
               (*anxregistertextvar)(cp,field16_text);
               break;
          case 16:
               (*anxregistertextvar)(cp,field17_text);
               break;
          case 17:
               (*anxregistertextvar)(cp,field18_text);
               break;
          case 18:
               (*anxregistertextvar)(cp,field19_text);
               break;
          case 19:
               (*anxregistertextvar)(cp,field20_text);
               break;
          case 20:
               (*anxregistertextvar)(cp,field21_text);
               break;
          case 21:
               (*anxregistertextvar)(cp,field22_text);
               break;
          case 22:
               (*anxregistertextvar)(cp,field23_text);
               break;
          case 23:
               (*anxregistertextvar)(cp,field24_text);
               break;
          case 24:
               (*anxregistertextvar)(cp,field25_text);
               break;
          case 25:
               (*anxregistertextvar)(cp,field26_text);
               break;
          case 26:
               (*anxregistertextvar)(cp,field27_text);
               break;
          case 27:
               (*anxregistertextvar)(cp,field28_text);
               break;
          case 28:
               (*anxregistertextvar)(cp,field29_text);
               break;
          case 29:
               (*anxregistertextvar)(cp,field30_text);
               break;
          case 30:
               (*anxregistertextvar)(cp,field31_text);
               break;
          case 31:
               (*anxregistertextvar)(cp,field32_text);
               break;
          }
     }
     if (fld->multi) {
          cp=getasc(CHOICE1+msg);
          stpans(cp);
          for (cp=strtok(cp,"\r\n") ; cp != NULL && nchoices < MAXCHC ;
               cp=strtok(NULL,"\r\n"), nchoices++) {
               while (*cp && isspace(*cp)) {
                    cp++;
               }
               if (!*cp) {
                    break;
               }
               choice[nchoices]=cp;
          }
          if (!nchoices) {
               catastro("Registry: no choices for multiple-choice field %d!",number+1);
          }
          fld->choices=(char **)alczer(nchoices*sizeof(char *));
          cp=alczer(nchoices*fld->size);
          for (i=0 ; i < nchoices ; i++) {
               stzcpy(cp,choice[i],fld->size);
               fld->choices[i]=cp;
               cp+=fld->size;
          }
          fld->nchoices=nchoices;
     }
}

/* Bring an old entry up to date. */
void
date_pictures(void)
{
     int i;
     int shift;
     FILE *fp;
     char line[40];

     if (regrec->offset[0] != HDRSIZ) {
          shift=HDRSIZ-regrec->offset[0];
          movmem(fldtxt(regrec,0),regrec->text,TXTSIZ);
          for (i=0 ; i < MAXFLD ; i++) {
               regrec->offset[i]+=shift;
          }
          regrec->flags=0;
          regrec->picture=1L;
          fp=fopen("ANXREG\\PICS\\INDEX.DAT",FOPRA);
          if (fp != NULL) {
               fgets(line,40,fp);
               regrec->picture=atol(line)+1;
               fclose(fp);
          }
          fp=fopen("ANXREG\\PICS\\INDEX.DAT",FOPWA);
          if (fp != NULL) {
               fprintf(fp,"%ld\n",regrec->picture);
               fprintf(fp,"DO NOT DELETE THIS FILE!\n");
               fclose(fp);
          }
          regrec->numbered=regrec->picture;
          put_entry(regrec);
     }
}

/* Names of the files of an entry. */
void
name_pictures(void)
{
     sprintf(picture_file,"ANXREG\\PICS\\%08ld.JPG",regrec->picture);
     sprintf(thumb_file,"ANXREG\\PICT\\%08ld.JPG",regrec->picture);
     sprintf(sound_file,"ANXREG\\WAVS\\%08ld.JPG",regrec->picture);
}

/* Read an entry into vdatmp. */
GBOOL
get_entry(
char *userid,
int direction)
{
     GBOOL found;

     dfaSetBlk(registry_file);
     if (direction == 0) {
          found=dfaAcqEQ(vdatmp,userid,0);
     }
     else if (direction > 0) {
          found=dfaAcqGT(vdatmp,userid,0);
     }
     else {
          found=dfaAcqLT(vdatmp,userid,0);
     }
     dfaRstBlk();
     if (found) {
          date_pictures();
          name_pictures();
     }
     return(found);
}

/* The same from the start of a User-ID. */
GBOOL
look_up(
char *userid)
{
     GBOOL found;

     found=0;
     dfaSetBlk(registry_file);
     if (dfaAcqEQ(vdatmp,userid,0)) {
          found=1;
     }
     else if (!dfaAcqGT(vdatmp,userid,0) || !sameto(userid,registry_file->key)) {
          prfmsg(LOOKNONE,userid);
          outprf(usrnum);
          clrprf();
     }
     else if (dfaQueryNX() && sameto(userid,registry_file->key)) {
          prfmsg(LOOKMANY,userid,vdatmp,registry_file->key);
          outprf(usrnum);
          clrprf();
     }
     else {
          found=1;
     }
     dfaRstBlk();
     if (found) {
          date_pictures();
          name_pictures();
     }
     return(found);
}

/* Write an entry. */
void
put_entry(
struct record *entry)
{
     entry->date=today();
     dfaSetBlk(registry_file);
     if (dfaAcqEQ(NULL,entry->userid,0)) {
          dfaUpdate(entry);
     }
     else {
          dfaInsert(entry);
     }
     dfaRstBlk();
}

/* Delete an entry and its files. */
GBOOL
delete_entry(
char *userid)
{
     if (!get_entry(userid,0)) {
          return(0);
     }
     if (picture_file != NULL) {
          unlink(picture_file);
     }
     if (thumb_file != NULL) {
          unlink(thumb_file);
     }
     if (sound_file != NULL) {
          unlink(sound_file);
     }
     dfaSetBlk(registry_file);
     dfaGetEQ(NULL,userid,0);
     dfaDelete();
     dfaRstBlk();
     return(1);
}

/***************************************************************************
 *   Listing and searching                                                 *
 ***************************************************************************/

void EXPORT
lookup_funcs(void)
{
}

/* The directory, from this User-ID on. */
void
start_listing(
char *userid)
{
     if (usrptr->flags&INJOIP) {
          prfmsg(DIRSTLTR);
          outprf(usrnum);
          return;
     }
     if (sameas(userid,"X")) {
          show_menu();
          return;
     }
     stzcpy(vda->userid,userid,UIDSIZ);
     if (get_entry(vda->userid,0)) {
          vda->userid[strlen(vda->userid)-1]--;
     }
     prfmsg(DIRHEAD);
     outprf(usrnum);
     usrptr->substt=LISTING;
     btuinj(usrnum,CYCLE);
}

/* One line of the directory. */
GBOOL
list_entry(void)
{
     if (!get_entry(vda->userid,1)) {
          prfmsg(DIRTAIL);
          outprf(usrnum);
          usrptr->substt=MENU;
          return(0);
     }
     stzcpy(vda->userid,regrec->userid,UIDSIZ);
     use_record=1;
     prfmsg(DIRENTRY,regrec->userid,fldtxt(regrec,summary_field),ncdate(regrec->date));
     outprf(usrnum);
     use_record=0;
     return(1);
}

/* What to look for, step by step. */
GBOOL
ask_search(void)
{
     int question[4]={SRCHSEX,SRCHDAYS,SRCHWORD,SRCHFULL};
#ifdef GCWINNT
     int i;
     char *cp;
#else
     char *cp;
     int i;
#endif

     if (usrptr->substt < FINDSEX || usrptr->substt >= FINDING) {
          usrptr->substt=FINDSEX;
          if (!morcnc()) {
               usrptr->flags|=INJOIP;
          }
          if (!show_gender) {
               vda->find.gender=0;
               usrptr->substt=FINDDAY;
          }
     }
     if (usrptr->flags&INJOIP) {
          prfmsg(question[usrptr->substt-FINDSEX]);
          outprf(usrnum);
          return(1);
     }
     endcnc();
     if (margc == 1 && sameas(margv[0],"X")) {
          return(show_menu());
     }
     bgncnc();
     switch (usrptr->substt) {
     case FINDSEX:
          i=toupper(cncchr());
          if (i == 'M' || i == 'F') {
               vda->find.gender=i;
          }
          else {
               vda->find.gender=0;
          }
          break;
     case FINDDAY:
          i=cncint();
          vda->find.since=(i ? cofdat(today())-i+1 : 0);
          break;
     case FINDWRD:
          stzcpy(vda->find.text,cncall(),SWDSIZ);
          for (i=0,cp=strtok(vda->find.text," \t\r\n") ; i < MAXSWD && cp != NULL ;
               i++,cp=strtok(NULL," \t\r\n")) {
               vda->find.word[i]=cp;
          }
          vda->find.nwords=i;
          break;
     case FINDFUL:
          vda->find.full=(cncyesno() == 'Y' ? 1 : 0);
          break;
     }
     if (++usrptr->substt == FINDING) {
          vda->userid[0]='\0';
          prfmsg(SRCHHEAD);
          outprf(usrnum);
          btuinj(usrnum,CYCLE);
          return(1);
     }
     if (!morcnc()) {
          usrptr->flags|=INJOIP;
     }
     return(ask_search());
}

/* Is this entry wanted? */
GBOOL
is_match(
struct record *entry,
struct search *wanted)
{
     int i;
     int j;

     if (entry == NULL || wanted == NULL) {
          return(0);
     }
     if (show_gender && (wanted->gender == 'M' || wanted->gender == 'F')) {
          dfaSetBlk(accbb);
          i=0;
          if (dfaAcqEQ(NULL,entry->userid,0)) {
               i=((struct usracc *)accbb->data)->sex;
          }
          dfaRstBlk();
          if (i > 0 && wanted->gender != i) {
               return(0);
          }
     }
     if (wanted->since > 0) {
          if (!entry->date) {
               return(0);
          }
          if (cofdat(entry->date) < wanted->since) {
               return(0);
          }
     }
     for (i=0 ; i < wanted->nwords ; i++) {
          for (j=0 ; j < nfields ; j++) {
               if (samein(wanted->word[i],vdatmp+entry->offset[j])) {
                    break;
               }
          }
          if (j >= nfields) {
               return(0);
          }
     }
     return(1);
}

/* Look at the next entry. */
GBOOL
search_entry(void)
{
     if (vda->find.full && btuoba(usrnum) < CHUNKF) {
          return(1);
     }
     if (!get_entry(vda->userid,1)) {
          prfmsg(SRCHTAIL);
          outprf(usrnum);
          usrptr->substt=MENU;
          return(0);
     }
     stzcpy(vda->userid,regrec->userid,UIDSIZ);
     if (!is_match(regrec,&vda->find)) {
          return(1);
     }
     if (vda->find.full) {
          prfmsg(SRCHFSEP);
          show_entry(regrec->userid);
     }
     else {
          use_record=1;
          prfmsg(SRCHITEM,regrec->userid,fldtxt(regrec,summary_field),ncdate(regrec->date));
          outprf(usrnum);
          use_record=0;
     }
     return(1);
}

/* Show a complete entry. */
GBOOL
show_entry(
char *userid)
{
     struct texts text;
     int i;

     if (look_up(userid)) {
          prfmsg(LOOKHEAD,regrec->userid,ncdate(regrec->date));
          for (i=0 ; i < nfields ; i++) {
               text.field[i]=fldtxt(regrec,i);
          }
          use_record=1;
          prfmsg(LOOKDATA,text);
          outprf(usrnum);
          use_record=0;
          return(1);
     }
     return(0);
}

/* Whose entry to show. */
GBOOL
ask_look(
char *userid)
{
     usrptr->substt=LOOKUSR;
     if ((usrptr->flags&INJOIP) || !*userid) {
          prfmsg(LOOKPRMT);
          outprf(usrnum);
          return(1);
     }
     if (sameas(userid,"X")) {
          return(show_menu());
     }
     show_entry(userid);
     prfmsg(LOOKPRMT);
     outprf(usrnum);
     return(1);
}

/* Whose entry to delete. */
GBOOL
ask_delete(
char *userid)
{
     usrptr->substt=DELUSR;
     if ((usrptr->flags&INJOIP) || !*userid) {
          prfmsg(NUKEPRMT);
          outprf(usrnum);
          return(1);
     }
     if (sameas(userid,"X")) {
          return(show_menu());
     }
     dfaSetBlk(registry_file);
     if (delete_entry(userid)) {
          prfmsg(NUKEDUSR,regrec->userid);
          usrptr->substt=MENU;
     }
     else {
          prfmsg(NUKEBADU,userid);
     }
     dfaRstBlk();
     outprf(usrnum);
     return(1);
}

#ifdef GCWINNT
/* Diagnostic command: print serial, activation state, and evaluate a textvar. */
void
debug_command(void)
{
     if (margc != 2) {
          return;
     }
     if (!sameas(margv[0],"%s\\r")) {
          return;
     }
     prf("%s\r",bturno);
     outprf(usrnum);
     prf("%s ","ANXREG");
     prf("%s\r",l2as(activated));
     outprf(usrnum);
     prf("%s\r",anxevaltvar(margv[1]));
     outprf(usrnum);
}
#endif

/***************************************************************************
 *   Global command                                                        *
 ***************************************************************************/

void EXPORT
global_funcs(void)
{
}

/* Check read access, then show an entry or help for the global command. */
int
show_command(void)
{
     char *userid;

     if (!hasmkey(KEYREAD)) {
          return(0);
     }
     if (margc < 2 || sameas(margv[1],"?") || sameas(margv[1],"HELP")) {
          prfmsg(HELPGLOB,module_page);
          outprf(usrnum);
          return(1);
     }
     userid=margv[1];
     rstrin();
     show_entry(userid);
     return(1);
}

/* Handle the Registry global command after checking access. */
int
registry_command(void)
{
     int done;

#ifdef GCWINNT
     debug_command();
#endif
     if (!activated && !(usrptr->flags&MASTER)) {
          return(0);
     }
     if (!haskey(use_key)) {
          return(0);
     }
     if (!margc || !sameas(margv[0],command)) {
          return(0);
     }
     setmbk(registry_mb);
     done=show_command();
     rstmbk();
     return(done);
}

/***************************************************************************
 *   Menu                                                                  *
 ***************************************************************************/

void EXPORT
input_funcs(void)
{
}

/* Display the Registry Gold menu, including allowed edit actions. */
GBOOL
show_menu(void)
{
     usrptr->substt=MENU;
     prfmsg(MENUTOP);
     if (hasmkey(KEYWRITE) && (!hasmkey(KEYABUSE) || (usrptr->flags&MASTER))) {
          if (get_entry(usaptr->userid,0)) {
               prfmsg(MENUEDIT);
          }
          else {
               prfmsg(MENUCREA);
          }
     }
     if (hasmkey(KEYREAD)) {
          prfmsg(MENULOOK);
     }
     if (hasmkey(KEYSTAFF)) {
          prfmsg(MENUEDOU);
     }
     if (hasmkey(KEYEXIM)) {
          prfmsg(MENUEXIM);
     }
     prfmsg(MENUBOT);
     prfmsg(MENUPMT);
     outprf(usrnum);
     clrprf();
     return(1);
}

/* Dispatch a Registry Gold terminal menu choice. */
GBOOL
menu_choice(
int choice)
{
     switch (choice) {
     case 0:
          if (usrptr->flags&INJOIP) {
               prfmsg(MENUPMT);
               outprf(usrnum);
          }
          else {
               show_menu();
          }
          return(1);
     case 'C':
     case 'E':
          if (!hasmkey(KEYWRITE) || (hasmkey(KEYABUSE) && !(usrptr->flags&MASTER))) {
               break;
          }
          edit_entry(usaptr->userid);
          return(1);
     case 'O':
          if (!hasmkey(KEYSTAFF)) {
               break;
          }
          ask_edit(cncall());
          return(1);
     case 'N':
          if (!hasmkey(KEYSTAFF)) {
               break;
          }
          ask_delete(cncall());
          return(1);
     case 'L':
          if (!hasmkey(KEYREAD)) {
               break;
          }
          ask_look(cncall());
          return(1);
     case 'D':
          if (!hasmkey(KEYREAD)) {
               break;
          }
          usrptr->substt=DIRUSR;
          if (!morcnc()) {
               prfmsg(DIRSTLTR);
               outprf(usrnum);
          }
          return(1);
     case 'S':
          if (!hasmkey(KEYREAD)) {
               break;
          }
          ask_search();
          return(1);
     case 'I':
          if (!hasmkey(KEYEXIM)) {
               break;
          }
          ask_import(cncall());
          return(1);
     case 'P':
          if (!hasmkey(KEYEXIM)) {
               break;
          }
          ask_export(cncall());
          return(1);
     case '?':
          prfmsg(HELPMAIN);
          if (hasmkey(KEYSTAFF)) {
               prfmsg(HELPSTAF);
          }
          prfmsg(HELPTAIL);
          outprf(usrnum);
          return(1);
     case 'X':
          return(0);
     }
     cncall();
     prfmsg(REPROMPT);
     outprf(usrnum);
     return(1);
}

/* A line from a user in the registry. */
GBOOL
registry_input(void)
{
     setmbk(registry_mb);
     if (!haskey(use_key)) {
          prfmsg(NOENTRY);
          outprf(usrnum);
          return(0);
     }
     if (!activated && !(usrptr->flags&MASTER)) {
          prfmsg(NOTREGIS);
          outprf(usrnum);
          return(0);
     }
     bgncnc();
     switch (usrptr->substt) {
     case INTRO:
          if (blocked) {
               prfmsg(BLOCKED);
               outprf(usrnum);
               return(0);
          }
          usrptr->substt=MENU;
          cncchr();
          if (morcnc()) {
               break;
          }
          return(show_menu());
     case MENU:
          if (!menu_choice(cncchr())) {
               return(0);
          }
          break;
     case PICKFLD:
          return(pick_field());
     case EDITFLD:
          return(change_field());
     case CREATE:
          return(create_field());
     case EDITUSR:
          return(ask_edit(cncall()));
     case DELUSR:
          return(ask_delete(cncall()));
     case LOOKUSR:
          return(ask_look(cncall()));
     case FINDSEX:
     case FINDDAY:
     case FINDWRD:
     case FINDFUL:
          return(ask_search());
     case FINDING:
          if ((usrptr->flags&ABOIP) || sameas(cncall(),"X")) {
               btuclo(usrnum);
               prfmsg(SRCHABRT);
               outprf(usrnum);
               usrptr->substt=MENU;
          }
          else if (!(usrptr->flags&INJOIP)) {
               prfmsg(SRCHSTIL,vda->userid);
               outprf(usrnum);
          }
          return(1);
     case DIRUSR:
          start_listing(cncall());
          break;
     case LISTING:
          if ((usrptr->flags&ABOIP) || !(usrptr->flags&INJOIP)) {
               btuclo(usrnum);
               prfmsg(DIRABORT);
               outprf(usrnum);
               usrptr->substt=MENU;
          }
          return(1);
     case EXPORTG:
     case IMPORTG:
          return(ask_abort(cncall()));
     default:
          return(0);
     }
     endcnc();
     if (margc) {
          return(registry_input());
     }
     return(1);
}

/***************************************************************************
 *   Editing, a prompt at a time                                           *
 ***************************************************************************/

void EXPORT
edit_funcs(void)
{
}

/* Ask for the field to edit. */
GBOOL
show_fields(
short full)
{
     usrptr->substt=PICKFLD;
     btumil(usrnum,127);
     if (full) {
          prfmsg(PICKHEAD,vda->rec.userid);
          prfmsg(PICKLIST,vda->text);
     }
     prfmsg(PICKPRMT);
     outprf(usrnum);
     clrprf();
     return(1);
}

/* Ask for the text of a field. */
GBOOL
show_question(void)
{
     btumil(usrnum,fields[vda->field].size-1);
     prfmsg(QUEST1+vda->field*MSGPERF);
     outprf(usrnum);
     clrprf();
     return(1);
}

/* Edit or create an entry. */
GBOOL
edit_entry(
char *userid)
{
     GBOOL isnew;
     char *cp;
     int i;

     isnew=0;
     if (get_entry(userid,0)) {
          memcpy(vda,vdatmp,HDRSIZ);
          for (i=0 ; i < nfields ; i++) {
               cp=fldtxt(regrec,i);
               stpans(cp);
               stzcpy(((char *)vda)+fields[i].offset,cp,fields[i].size);
          }
     }
     else {
          memset(vda,0,HDRSIZ);
          stzcpy(vda->rec.userid,userid,UIDSIZ);
          usrptr->substt=CREATE;
          isnew=1;
     }
     for (i=0 ; i < nfields ; i++) {
          vda->rec.offset[i]=fields[i].offset;
          vda->text.field[i]=((char *)vda)+fields[i].offset;
     }
     if (full_screen(isnew)) {
          return(1);
     }
     vda->field=0;
     if (isnew) {
          prfmsg(CREATEHD);
          show_question();
     }
     else {
          show_fields(1);
     }
     return(1);
}

/* Whose entry to edit. */
GBOOL
ask_edit(
char *userid)
{
     usrptr->substt=EDITUSR;
     if ((usrptr->flags&INJOIP) || !*userid) {
          prfmsg(EDITOTHP);
          outprf(usrnum);
          return(1);
     }
     if (sameas(userid,"X")) {
          return(show_menu());
     }
     if (!look_up(userid)) {
          prfmsg(EDITOTHP);
          outprf(usrnum);
          return(1);
     }
     edit_entry(regrec->userid);
     return(1);
}

/* Which field to edit. */
GBOOL
pick_field(void)
{
     int number;

     if (usrptr->flags&INJOIP) {
          return(show_fields(0));
     }
     if (morcnc() == 'X') {
          return(show_menu());
     }
     if (!morcnc() || morcnc() == '?') {
          return(show_fields(1));
     }
     number=cncint()-1;
     if (number < 0 || number >= nfields) {
          prfmsg(PICKBADN);
          return(show_fields(0));
     }
     if (!haskey(fields[number].key)) {
          prfmsg(PICKNKEY);
          return(show_fields(0));
     }
     vda->field=number;
     usrptr->substt=EDITFLD;
     show_question();
     return(1);
}

/* New text of one field. */
GBOOL
change_field(void)
{
     struct field *fld;
     char *cp;
     char letter;
     int i;

     fld=&fields[vda->field];
     cp=cncall();
     if (usrptr->flags&INJOIP) {
          return(show_question());
     }
     if (sameas(cp,"X")) {
          prfmsg(FILLABRT);
          return(show_fields(0));
     }
     if (!*cp) {
          return(show_fields(0));
     }
     if (fld->multi) {
          letter=toupper(*cp);
          for (i=0 ; i < fld->nchoices ; i++) {
               if (toupper(*fld->choices[i]) == letter) {
                    cp=fld->choices[i];
                    break;
               }
          }
          if (i >= fld->nchoices) {
               prfmsg(FILLNMLT);
               return(show_question());
          }
     }
     stpans(cp);
     stzcpy(vda->text.field[vda->field],cp,fld->size);
     put_entry(&vda->rec);
     prfmsg(FILLCHGD);
     return(show_fields(0));
}

/* Text of the next field. */
GBOOL
create_field(void)
{
     struct field *fld;
     char *cp;
     char letter;
     int i;

     fld=&fields[vda->field];
     cp=cncall();
     if ((usrptr->flags&INJOIP) || !*cp) {
          return(show_question());
     }
     if (sameas(cp,"X")) {
          prfmsg(CREATEAB);
          outprf(usrnum);
          usrptr->substt=MENU;
          btumil(usrnum,127);
          return(1);
     }
     if (fld->multi) {
          letter=toupper(*cp);
          for (i=0 ; i < fld->nchoices ; i++) {
               if (toupper(*fld->choices[i]) == letter) {
                    cp=fld->choices[i];
                    break;
               }
          }
          if (i >= fld->nchoices) {
               prfmsg(FILLNMLT);
               return(show_question());
          }
     }
     stpans(cp);
     stzcpy(vda->text.field[vda->field],cp,fld->size);
     if (++vda->field < nfields) {
          return(show_question());
     }
     put_entry(&vda->rec);
     prfmsg(CREATEDN);
     outprf(usrnum);
     usrptr->substt=MENU;
     btumil(usrnum,127);
     return(1);
}

/***************************************************************************
 *   Editing with FEdit II                                                 *
 ***************************************************************************/

void EXPORT
fse_funcs(void)
{
}

/* Start the full-screen editor. */
GBOOL
full_screen(
GBOOL isnew)
{
     struct fe2field *screen;
     struct fe2session *session;
     int i;
     int j;
     int letter;

     screen=vda->screen;
     session=&vda->session;
     if (!fe2linked || !use_editor) {
          return(0);
     }
     memset(screen,0,nfields*sizeof(struct fe2field));
     memcpy(screen+nfields,editor_fields,sizeof(editor_fields));
     memcpy(session,&editor_session,sizeof(struct fe2session));
     session->fields=screen;
     session->nfields=nfields+4;
     screen[nfields].data=vda->rec.userid;
     screen[nfields+3].tip=editor_fields[3].tip;
     for (i=0 ; i < nfields ; i++) {
          screen[i].locx=fields[i].locx;
          screen[i].locy=fields[i].locy;
          screen[i].width=fields[i].size-1;
          screen[i].height=1;
          screen[i].color=3;
          screen[i].tip=tips[i];
          if (fields[i].multi) {
               screen[i].type=FE2LIST;
               screen[i].data=&vda->choice[i];
               screen[i].choices=fields[i].choices;
               screen[i].nchoices=fields[i].nchoices;
               vda->choice[i]=0;
               letter=toupper(*vda->text.field[i]);
               for (j=0 ; j < fields[i].nchoices ; j++) {
                    if (toupper(*fields[i].choices[j]) == letter) {
                         vda->choice[i]=j;
                         break;
                    }
               }
          }
          else {
               screen[i].type=FE2TEXT;
               screen[i].data=vda->text.field[i];
          }
          screen[i].flags=FE2TIP;
          if (!isnew && !haskey(fields[i].key)) {
               screen[i].flags|=FE2FIXED;
          }
     }
     i=(*sessionshow)(session,0,FSEBEGIN);
     switch (i) {
     case 0:
          in_editor[usrnum]=1;
          return(1);
     case 3:
          return(0);
     default:
          prf("Can't start Registry Editor! (reason=%d)\r",i);
          outprf(usrnum);
     }
     return(0);
}

/* The user leaves the editor. */
void
end_full_screen(
GBOOL save)
{
     int i;

     in_editor[usrnum]=0;
     usrptr->state=registry_state;
     usrptr->substt=MENU;
     if (save) {
          for (i=0 ; i < nfields ; i++) {
               if (fields[i].multi && vda->choice[i] >= 0) {
                    stzcpy(vda->text.field[i],fields[i].choices[vda->choice[i]],fields[i].size);
               }
          }
          put_entry(&vda->rec);
     }
     setmbk(registry_mb);
     prfmsg(save ? FSESAVE : FSEABORT);
     outprf(usrnum);
     rstmbk();
}

/* Called by FEdit II. */
int
editor_event(
int event,
int field)
{
     switch (event) {
     case FE2INFO:
          setmbk(registry_mb);
          prfmsg(FSEHELP);
          outprf(usrnum);
          rstmbk();
          return(0);
     case FE2FINFO:
          setmbk(registry_mb);
          if (field < nfields) {
               prfmsg(QUEST1+field*MSGPERF);
          }
          prf("\r");
          outprf(usrnum);
          rstmbk();
          return(0);
     case FE2SAVE:
          end_full_screen(1);
          return(0);
     case FE2QUIT:
          end_full_screen(0);
          return(0);
     }
     return(1);
}

/***************************************************************************
 *   Export and import                                                     *
 ***************************************************************************/

void EXPORT
export_funcs(void)
{
}

/* A line while one is in progress. */
GBOOL
ask_abort(
char *text)
{
     if (usrptr->flags&INJOIP) {
          return(1);
     }
     if (sameas(text,"X")) {
          prfmsg(EXIMABRT);
          outprf(usrnum);
          usrptr->substt=MENU;
          return(1);
     }
     prfmsg(EXIMWARN);
     outprf(usrnum);
     return(1);
}

/* Start an export. */
GBOOL
ask_export(
char *name)
{
     rmvwht(name);
     if (!*name) {
          prfmsg(EXPTWHAT);
          outprf(usrnum);
          return(1);
     }
     stzcpy(vda->file,name,EXPSIZ);
     unlink(name);
     stzcpy(vda->userid," ",UIDSIZ);
     prfmsg(EXPTHEAD,name);
     outprf(usrnum);
     usrptr->substt=EXPORTG;
     btuinj(usrnum,CYCLE);
     return(1);
}

/* Write the next entry. */
GBOOL
export_entry(void)
{
     FILE *fp;
     int i;

     if (!get_entry(vda->userid,1)) {
          prfmsg(EXPTTAIL);
          outprf(usrnum);
          usrptr->substt=MENU;
          return(0);
     }
     stzcpy(vda->userid,regrec->userid,UIDSIZ);
     fp=fopen(vda->file,FOPAA);
     if (fp == NULL) {
          prfmsg(EXPTERR,vda->file);
          outprf(usrnum);
          usrptr->substt=MENU;
          return(0);
     }
     fprintf(fp,"\n[[[USER-ID]]] %s\n",regrec->userid);
     for (i=0 ; i < nfields ; i++) {
          fprintf(fp,"[%s] %s\n",fields[i].name,fldtxt(regrec,i));
     }
     fprintf(fp,"[[[END]]]\n");
     prfmsg(EXPTITEM,regrec->userid);
     outprf(usrnum);
     fclose(fp);
     return(1);
}

/* Start an import. */
GBOOL
ask_import(
char *name)
{
     rmvwht(name);
     if (!*name) {
          prfmsg(IMPTWHAT);
          outprf(usrnum);
          return(1);
     }
     stzcpy(vda->file,name,EXPSIZ);
     memset(&vda->rec,0,sizeof(struct record));
     vda->position=0L;
     prfmsg(IMPTHEAD,vda->file);
     outprf(usrnum);
     usrptr->substt=IMPORTG;
     btuinj(usrnum,CYCLE);
     return(1);
}

/* Read the next line. */
GBOOL
import_entry(void)
{
     FILE *fp;
     char *cp;
     char *text;
     int i;

     fp=fopen(vda->file,FOPRA);
     if (fp == NULL) {
          prfmsg(IMPTERR,vda->file);
          outprf(usrnum);
          usrptr->substt=MENU;
          return(0);
     }
     fseek(fp,vda->position,SEEK_SET);
     cp=fgets(vdatmp,LINSIZ,fp);
     vda->position=ftell(fp);
     fclose(fp);
     if (cp == NULL) {
          prfmsg(IMPTTAIL);
          outprf(usrnum);
          usrptr->substt=MENU;
          return(0);
     }
     if (vdatmp[0] != '[') {
          return(1);
     }
     if (sameto("[[[USER-ID]]]",vdatmp)) {
          memset(&vda->rec,0,sizeof(struct record));
          strtok(vdatmp," \r\n");
          cp=strtok(NULL,"\r\n");
          if (cp != NULL) {
               stzcpy(vda->rec.userid,cp,UIDSIZ);
          }
          for (i=0 ; i < nfields ; i++) {
               vda->rec.offset[i]=fields[i].offset;
               vda->text.field[i]=((char *)vda)+fields[i].offset;
          }
          return(1);
     }
     if (sameto("[[[END]]]",vdatmp)) {
          if (!vda->rec.userid[0]) {
               return(1);
          }
          put_entry(&vda->rec);
          prfmsg(IMPTITEM,vda->rec.userid);
          vda->rec.userid[0]='\0';
          outprf(usrnum);
          return(1);
     }
     if (!vda->rec.userid[0]) {
          return(1);
     }
     cp=strtok(vdatmp+1,"]");
     text=strtok(NULL,"\r\n");
     if (text == NULL || !*text) {
          return(1);
     }
     text++;
     for (i=0 ; i < nfields ; i++) {
          if (sameas(fields[i].name,cp)) {
               break;
          }
     }
     if (i >= nfields) {
          return(1);
     }
     stzcpy(vda->text.field[i],text,fields[i].size);
     return(1);
}

/* Mark the end of the module routines. */
void EXPORT
end_funcs(void)
{
}
