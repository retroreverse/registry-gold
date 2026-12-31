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

#ifndef GCWINNT
#include "phapi.h"
#endif
#include "gcspsrv.h"

typedef char *(*textvar)(void);
typedef int (*globcmd)(void);
typedef void (*voidrou)(void);

extern int (*anxunregistertextvar)(textvar varrou);
extern int (*anxunregisterglobal)(globcmd rouptr);
extern int (*anxunregistermodule)(struct module *mod);
extern int (*anxunregisteragent)(struct agent *agdptr);
extern int (*anxunhookvoid)(int handle,voidrou rouptr);
extern int (*anxunhookannounce)(voidrou annorou);
extern int (*anxregistertextvar)(char *name,textvar varrou);
extern int (*anxregisterglobal)(globcmd rouptr);
extern int (*anxregisterglobalfix)(globcmd rouptr,short place);
extern int (*anxregistermodule)(struct module *mod);
extern short (*anxdclvda)(int size);
extern short (*anxdclmrq)(int size);
extern short (*anxregisteragent)(struct agent *agdptr);
extern short (*anxhookvoid)(int handle,voidrou rouptr);
extern short (*anxhookannounce)(voidrou annorou);
extern short anxreloader;          /* is the reloader there?               */

#ifdef GCWINNT
short EXPORT anxLoaderInit(void);
#else
short EXPORT anxloaderinit(void);
#endif
char *anxstgopt(int msgnum);
int anxglobalfix(globcmd rouptr,short place);
#ifdef GCWINNT
int anxglobalfixcyc(void *rouptr,short place);
char *anxevaltvar(char *name);
#endif

#endif
