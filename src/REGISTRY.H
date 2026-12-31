/***************************************************************************
 *                                                                         *
 *   REGISTRY.H                                                            *
 *                                                                         *
 *   Records and constants of Registry Gold 1.03 / 1.03a (ANXREG.C).       *
 *                                                                         *
 ***************************************************************************/

#ifndef __REGISTRY_H
#define __REGISTRY_H

#include "anxloalk.h"
#include "anxact.h"
#include "anxfe2.h"

#define REGNAME   "Annex Registry Gold"
#ifdef GCWINNT
#define REGVER    "1.03a"
#define REGDATE   __DATE__
#define REGTIME   __TIME__
#else
#define REGVER    "1.03"
#define REGDATE   "Apr  9 1997"         /* when the released DLL was compiled */
#define REGTIME   "16:05:03"
#endif

#define MAXFLD    32               /* most fields a sysop can define       */
#define MAXCHC    25               /* most choices of one field            */
#define MSGPERF   12               /* messages per field in ANXREG.MSG     */
#define FLDNSZ    32               /* size of a field name                 */
#define FKYSIZ    16               /* size of the key of a field           */
#define PICSIZ    25               /* size of the name of a picture file   */
#define TMPSIZ    40               /* size of the name of a temporary file */
#define EXPSIZ    32               /* size of the name of an export file   */
#ifdef GCWINNT
#define TXTSIZ    1932             /* room for the fields of a record      */
#else
#define TXTSIZ    1934             /* room for the fields of a record      */
#endif
#define SWDSIZ    80               /* size of the words to look for        */
#define MAXSWD    5                /* most words to look for               */
#define LINSIZ    512              /* longest line of an import file       */
#define CHUNK     2000             /* output space that a cycle waits for  */
#define CHUNKF    3000             /* the same, for complete entries       */

struct field {                     /* one field of the registry            */
     char name[FLDNSZ];            /*   what the import and export call it */
     char multi;                   /*   is it multiple choice?             */
     char locx;                    /*   where it is on the edit screen     */
     char locy;                    /*   field row in the editor            */
     char lblx;                    /*   where its label is                 */
     char lbly;                    /*   label row in the editor            */
     char key[FKYSIZ];             /*   key needed to change it            */
     char **choices;               /*   the choices, for multiple choice   */
     short nchoices;               /*   number of choices                  */
     short size;                   /*   size, with the closing zero        */
     short offset;                 /*   where its text is in a record      */
};

struct record {                    /* one user in ANXREG.DAT               */
     char userid[UIDSIZ];          /* +0x00 Account ID and lookup key.     */
     short date;                   /* +0x1E Date of the last change.       */
     short offset[MAXFLD];         /* +0x20 Offsets of field text.         */
     short flags;                  /* +0x60 Attached file/approval flags.  */
     long picture;                 /* +0x62 DOS / +0x64 NT attachment num. */
     long numbered;                /* +0x66 DOS / +0x68 NT entry number.   */
     char text[TXTSIZ];            /* +0x6A DOS / +0x6C NT field strings.  */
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
     short since;                  /*   changed on or after this day       */
     char text[SWDSIZ];            /*   the words                          */
     char *word[MAXSWD];           /*   each of them                       */
     short nwords;                 /*   number of words                    */
     char full;                    /*   show complete entries?             */
};

struct texts {                     /* the text of each field, for prfmsg() */
     char *field[MAXFLD]; /* Pointers to field strings in the active entry. */
};

struct regvda {                       /* volatile data of a user              */
     struct record rec;            /*   the record being edited            */
     char spare[106]; /* Unused space in the per-user area. */
     struct texts text;            /*   where the fields are in rec        */
     char userid[UIDSIZ];          /*   where a listing is                 */
     int field;                    /*   the field being edited             */
     char file[EXPSIZ];            /*   export or import file              */
     long position;                /*   where the import is in that file   */
     struct search find;           /*   the search being entered           */
     struct fe2session session;    /*   the full-screen editor             */
     struct fe2field screen[MAXFLD+3]; /* Original: one less than are used */
     short choice[MAXFLD];         /*   selected line of the list boxes    */
};

#define vda       ((struct regvda *)vdaptr)
#define regrec    ((struct record *)vdatmp)

struct regreq {                   /* a client request in progress         */
     short kind;                   /*   one of the numbers below           */
     char userid[UIDSIZ];          /*   whose entry                        */
     int option;                   /*   direction, or "is staff"           */
};

#define request   ((struct regreq *)mrqptr)

#define REQFIND   1                /* searching                            */
#define REQPIC    2                /* receiving a picture                  */
#define REQTHM    3                /* receiving a thumbnail                */
#define REQWAV    4                /* receiving a sound                    */

struct fldinfo {                   /* dynapak "sa:fldinfo"                 */
     short nchoices;               /* +0x00 Number of allowed choices.     */
     short locx;                   /* +0x02 Value column.                  */
     short locy;                   /* +0x04 Value row.                     */
     short lblx;                   /* +0x06 Label column.                  */
     short lbly;                   /* +0x08 Label row.                     */
     short length;                 /* +0x0A Configured field length.       */
     short canedit;                /* +0x0C Whether user may edit field.   */
     char text[1024];              /* +0x0E Field name, help, and choices. */
};

struct allinfo {                   /* dynapak "sau:allfields"              */
     short nfields;                /* +0x00 Number of configured fields.   */
     short locx[MAXFLD+1];         /* +0x02 Value columns by field.        */
     short locy[MAXFLD+1];         /* +0x44 Value rows by field.           */
     short lblx[MAXFLD+1];         /* +0x86 Label columns by field.        */
     short lbly[MAXFLD+1];         /* +0xC8 Label rows by field.           */
     short length[MAXFLD+1];       /* +0x10A Field lengths.                */
     short flags[MAXFLD+1];        /* +0x14C Choice and editability flags. */
     char text[2048];              /* +0x18E Field names and help.         */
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
     short spare;
     char name[32];
     char version[8];
     char registered;
     char date[12];
     char time[9];
     short bbs;                    /*   Worldgroup version                 */
     short compiler;               /*   Borland C++ version                */
};

#endif
