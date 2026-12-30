/***************************************************************************
 *                                                                         *
 *   REGISTRY.H                                                            *
 *                                                                         *
 *   Records and constants of Registry Gold 1.03 (ANXREG.C).               *
 *                                                                         *
 ***************************************************************************/

#ifndef __REGISTRY_H
#define __REGISTRY_H

#include "anxloalk.h"
#include "anxact.h"
#include "anxfe2.h"

#define REGNAME   "Annex Registry Gold"
#define REGVER    "1.03"
#define REGDATE   "Apr  9 1997"         /* when the released DLL was compiled */
#define REGTIME   "16:05:03"

#define MAXFLD    32               /* most fields a sysop can define       */
#define MAXCHC    25               /* most choices of one field            */
#define MSGPERF   12               /* messages per field in ANXREG.MSG     */
#define FLDNSZ    32               /* size of a field name                 */
#define FKYSIZ    16               /* size of the key of a field           */
#define PICSIZ    25               /* size of the name of a picture file   */
#define TMPSIZ    40               /* size of the name of a temporary file */
#define EXPSIZ    32               /* size of the name of an export file   */
#define TXTSIZ    1934             /* room for the fields of a record      */
#define SWDSIZ    80               /* size of the words to look for        */
#define MAXSWD    5                /* most words to look for               */
#define LINSIZ    512              /* longest line of an import file       */
#define CHUNK     2000             /* output space that a cycle waits for  */
#define CHUNKF    3000             /* the same, for complete entries       */

struct field {                     /* one field of the registry            */
     char name[FLDNSZ];            /*   what the import and export call it */
     char multi;                   /*   is it multiple choice?             */
     char locx;                    /*   where it is on the edit screen     */
     char locy;
     char lblx;                    /*   where its label is                 */
     char lbly;
     char key[FKYSIZ];             /*   key needed to change it            */
     char **choices;               /*   the choices, for multiple choice   */
     int nchoices;                 /*   number of choices                  */
     int size;                     /*   size, with the closing zero        */
     int offset;                   /*   where its text is in a record      */
};

struct record {                    /* one user in ANXREG.DAT               */
     char userid[UIDSIZ];          /*   User-ID (the key)                  */
     int date;                     /*   date of the last change            */
     int offset[MAXFLD];           /*   where the text of each field is    */
     int flags;                    /*   which files there are              */
     long picture;                 /*   number in the names of the files   */
     long numbered;                /*   the number as it was given out     */
     char text[TXTSIZ];            /*   text of the fields                 */
};

#define HDRSIZ    (sizeof(struct record)-TXTSIZ) /* offset of the text     */
#define fldtxt(r,i) (((char *)(r))+(r)->offset[i]) /* text of a field      */

                                   /* flags of a record                    */
#define HASPIC    0x01             /*   has a picture                      */
#define HASTHM    0x02             /*   has a thumbnail                    */
#define HASWAV    0x04             /*   has a sound                        */
#define PICOK     0x10             /*   the staff approved the picture     */
#define THMOK     0x20             /*   the staff approved the thumbnail   */
#define WAVOK     0x40             /*   the staff approved the sound       */

struct search {                    /* what a user is looking for           */
     char gender;                  /*   'M', 'F' or 0 for both             */
     int since;                    /*   changed on or after this day       */
     char text[SWDSIZ];            /*   the words                          */
     char *word[MAXSWD];           /*   each of them                       */
     int nwords;                   /*   number of words                    */
     char full;                    /*   show complete entries?             */
};

struct texts {                     /* the text of each field, for prfmsg() */
     char *field[MAXFLD];
};

struct regvda {                       /* volatile data of a user              */
     struct record rec;            /*   the record being edited            */
     char spare[106];
     struct texts text;            /*   where the fields are in rec        */
     char userid[UIDSIZ];          /*   where a listing is                 */
     int field;                    /*   the field being edited             */
     char file[EXPSIZ];            /*   export or import file              */
     long position;                /*   where the import is in that file   */
     struct search find;           /*   the search being entered           */
     struct fe2session session;    /*   the full-screen editor             */
     struct fe2field screen[MAXFLD+3]; /* Original: one less than are used */
     int choice[MAXFLD];           /*   selected line of the list boxes    */
};

#define vda       ((struct regvda *)vdaptr)
#define regrec    ((struct record *)vdatmp)

struct regreq {                   /* a client request in progress         */
     int kind;                     /*   one of the numbers below           */
     char userid[UIDSIZ];          /*   whose entry                        */
     int option;                   /*   direction, or "is staff"           */
};

#define request   ((struct regreq *)mrqptr)

#define REQFIND   1                /* searching                            */
#define REQPIC    2                /* receiving a picture                  */
#define REQTHM    3                /* receiving a thumbnail                */
#define REQWAV    4                /* receiving a sound                    */

struct fldinfo {                   /* dynapak "sa:fldinfo"                 */
     int nchoices;
     int locx;
     int locy;
     int lblx;
     int lbly;
     int length;
     int canedit;
     char text[1024];              /*   name, help and choices             */
};

struct allinfo {                   /* dynapak "sau:allfields"              */
     int nfields;
     int locx[MAXFLD+1];
     int locy[MAXFLD+1];
     int lblx[MAXFLD+1];
     int lbly[MAXFLD+1];
     int length[MAXFLD+1];
     int flags[MAXFLD+1];
     char text[2048];              /*   names and help                     */
};

#define FLDMULTI  1                /* flags in allinfo: multiple choice    */
#define FLDEDIT   2                /*   the user may change it             */

                                   /* dynapak "sau:flags"                  */
#define CANLOOK   0x01             /*   may read entries                   */
#define CANWRITE  0x02             /*   may have an entry                  */
#define ISSTAFF   0x04             /*   may change others                  */
#define HASENTRY  0x08             /*   has an entry                       */
#define NOGENDER  0x10             /*   genders are not shown              */

                                   /* substates                            */
#define INTRO     0                /*   entering the module                */
#define MENU      1                /*   main menu                          */
#define PICKFLD   2                /*   which field to edit                */
#define EDITFLD   3                /*   new text of a field                */
#define CREATE    4                /*   all fields of a new entry          */
#define EDITUSR   5                /*   whose entry to edit                */
#define DELUSR    6                /*   whose entry to delete              */
#define LOOKUSR   7                /*   whose entry to show                */
#define FINDSEX   8                /*   search: gender                     */
#define FINDDAY   9                /*   search: days                       */
#define FINDWRD   10               /*   search: words                      */
#define FINDFUL   11               /*   search: complete entries?          */
#define FINDING   12               /*   search in progress                 */
#define DIRUSR    13               /*   directory: where to start          */
#define LISTING   14               /*   directory in progress              */
#define EXPORTG   15               /*   export in progress                 */
#define IMPORTG   16               /*   import in progress                 */

                                   /* what other modules can ask for       */
#define ASKUSERS  1                /*   who is in this module?             */
#define ASKBUSY   2                /*   can it be unloaded?                */
#define ASKSTOP   3                /*   let nobody in                      */
#define ASKGO     4                /*   let users in again                 */
#define ASKVERS   5                /*   version                            */
#define ASKNOP    6

#define ASKOK     -4               /* the answers                          */
#define ASKNO     -3
#define ASKFAIL   -2
#define ASKWHAT   -1

struct version {                   /* answer to ASKVERS                    */
     int spare;
     char name[32];
     char version[8];
     char registered;
     char date[12];
     char time[9];
     int bbs;                      /*   Worldgroup version                 */
     int compiler;                 /*   Borland C++ version                */
};

#endif
