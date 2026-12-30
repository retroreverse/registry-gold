/***************************************************************************
 *                                                                         *
 *   ANXLOALK.H                                                            *
 *                                                                         *
 *   Link to the Annex Module Reloader: a module that can be unloaded      *
 *   registers itself through these pointers.                              *
 *                                                                         *
 ***************************************************************************/

#ifndef __ANXLOALK_H
#define __ANXLOALK_H

#include "phapi.h"
#include "gcspsrv.h"

typedef char *(*textvar)();
typedef int (*globcmd)();
typedef void (*voidrou)(void);

extern int (*anxunregistertextvar)(textvar varrou);
extern int (*anxunregisterglobal)(globcmd rouptr);
extern int (*anxunregistermodule)(struct module *mod);
extern int (*anxunregisteragent)(struct agent *agdptr);
extern int (*anxunhookvoid)(int handle,voidrou rouptr);
extern int (*anxunhookannounce)(voidrou annorou);
extern int (*anxregistertextvar)(char *name,textvar varrou);
extern int (*anxregisterglobal)(globcmd rouptr);
extern int (*anxregisterglobalfix)(globcmd rouptr,int place);
extern int (*anxregistermodule)(struct module *mod);
extern int (*anxdclvda)(int size);
extern int (*anxdclmrq)(int size);
extern int (*anxregisteragent)(struct agent *agdptr);
extern int (*anxhookvoid)(int handle,voidrou rouptr);
extern int (*anxhookannounce)(voidrou annorou);
extern int anxreloader;            /* is the reloader there?               */

int EXPORT anxloaderinit(void);
char *anxstgopt(int msgnum);
int anxglobalfix(globcmd rouptr,int place);

#endif
