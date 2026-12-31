/***************************************************************************
 *                                                                         *
 *   ANXFE2.H                                                              *
 *                                                                         *
 *   Interface of FEdit II (ANXFED2.DLL), the full-screen editor.          *
 *                                                                         *
 ***************************************************************************/

#ifndef __ANXFE2_H
#define __ANXFE2_H

#define FE2VER    0x100            /* version of the interface             */

struct fe2field {                  /* one field on the screen              */
     int locx;                     /*   column                             */
     int locy;                     /*   line                               */
     int width;                    /*   columns                            */
     int height;                   /*   lines                              */
     int color;                    /*   screen attribute                   */
     int type;                     /*   one of the types below             */
     int flags; /* Editing and display flags for this field. */
     void *data;                   /*   text, or number of the choice      */
     char *tip;                    /*   help line                          */
     int spare[2];
     long nchoices;                /*   list boxes: number of lines        */
     char **choices;               /*   list boxes: the lines              */
};

#define FE2LABEL  1                /* types: text only                     */
#define FE2HELP   2                /*   help line                          */
#define FE2ERROR  4                /*   line for error messages            */
#define FE2LIST   34               /*   list box                           */
#define FE2MENU   36               /*   command field                      */
#define FE2TEXT   97               /*   line of text                       */

#define FE2FIXED  1                /* flags: not to be changed             */
#define FE2TIP    8                /*   show the help line                 */

struct fe2session {                /* one screen                           */
     struct fe2field *fields; /* Array of fields supplied by the calling module. */
     int nfields; /* Number of fields in the session. */
     int color;
     HMCVFILE *mcvfile;            /*   where the messages are             */
     int backgnd;                  /*   message with the background        */
     int option;
     int (*callback)(int event,int field);
     int spare[10];
};

#define FE2SAVE   103              /* events: saved                        */
#define FE2QUIT   104              /*   not saved                          */
#define FE2INFO   201              /*   help                               */
#define FE2FINFO  300              /*   help for a field                   */

extern int (*sessionshow)(struct fe2session *session,int option,int msgnum);
extern int (*sessionhide)(void);
extern int (*sessionexit)(void);
extern int (*sessiondrawfield)(void);
extern int (*sessionactivatefield)(void);
extern int (*sessiondrawerror)(void);
extern int (*sessionpadstring)(void);
extern int fe2linked;              /* is FEdit II there?                   */

int fe2link(void);

#endif
