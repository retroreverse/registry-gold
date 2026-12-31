/***************************************************************************
 *                                                                         *
 *   ANXLOALK.C                                                            *
 *                                                                         *
 *   Link to the Annex Module Reloader (ANXLOADR.DLL).  Without it the     *
 *   functions of Worldgroup itself are used, and nothing can be undone.   *
 *                                                                         *
 ***************************************************************************/

#ifdef GCWINNT
#include <windows.h>
#endif
#include "gcomm.h"
#include "majorbbs.h"
#include "anxloalk.h"

#define OPTSIZ    61               /* longest text of anxstgopt()          */
#define ANYTIME   500              /* default place in the global commands */

int no_undo();
short plain_dclvda(int size);
int plain_registerglobal(globcmd rouptr);
int plain_registerglobalfix(globcmd rouptr,short place);
int plain_registertextvar(char *name,textvar varrou);
int plain_registermodule(struct module *mod);
short plain_dclmrq(int size);
short plain_registeragent(struct agent *agdptr);
short plain_hookannounce(voidrou annorou);
short plain_hookvoid(int handle,voidrou rouptr);

int (*anxunregistertextvar)(textvar varrou)=no_undo;
int (*anxunregisterglobal)(globcmd rouptr)=no_undo;
int (*anxunregistermodule)(struct module *mod)=no_undo;
int (*anxunregisteragent)(struct agent *agdptr)=no_undo;
int (*anxunhookvoid)(int handle,voidrou rouptr)=no_undo;
int (*anxunhookannounce)(voidrou annorou)=no_undo;
int (*anxregistertextvar)(char *name,textvar varrou)=plain_registertextvar;
int (*anxregisterglobal)(globcmd rouptr)=plain_registerglobal;
int (*anxregisterglobalfix)(globcmd rouptr,short place)=plain_registerglobalfix;
int (*anxregistermodule)(struct module *mod)=plain_registermodule;
short (*anxdclvda)(int size)=plain_dclvda;
short (*anxdclmrq)(int size)=plain_dclmrq;
short (*anxregisteragent)(struct agent *agdptr)=plain_registeragent;
short (*anxhookvoid)(int handle,voidrou rouptr)=plain_hookvoid;
short (*anxhookannounce)(voidrou annorou)=plain_hookannounce;
char anxcompatible[]="ANNEX RELOADER-COMPATIBLE DLL";
short anxreloader=0;               /* is the reloader there?               */

/* Look for the reloader and bind its registration entry points. */
short EXPORT
#ifdef GCWINNT
anxLoaderInit(void)
#else
anxloaderinit(void)
#endif
{
     HMODULE loader;
#ifdef GCWINNT
     short (*inform)(void);

     if (GetFileAttributes("anxloadr.mdf") == 0xFFFFFFFFUL) {
          return(0);
     }
     loader=LoadLibrary("anxloadr");
     if (!loader) {
          return(0);
     }
     inform=(short (*)(void))GetProcAddress(loader,"_anxInformInit");
     if (!inform || !(*inform)()) {
          return(0);
     }
     anxregistermodule=(int (*)(struct module *))GetProcAddress(loader,"_anxRegisterModule");
     anxunregistermodule=(int (*)(struct module *))GetProcAddress(loader,"_anxUnregisterModule");
     anxregisterglobal=(int (*)(globcmd))GetProcAddress(loader,"_anxRegisterGlobal");
     anxregisterglobalfix=(int (*)(globcmd,short))GetProcAddress(loader,"_anxRegisterGlobalFix");
     anxunregisterglobal=(int (*)(globcmd))GetProcAddress(loader,"_anxUnregisterGlobal");
     anxregistertextvar=(int (*)(char *,textvar))GetProcAddress(loader,"_anxRegisterTextvar");
     anxunregistertextvar=(int (*)(textvar))GetProcAddress(loader,"_anxUnregisterTextvar");
     anxregisteragent=(short (*)(struct agent *))GetProcAddress(loader,"_anxRegisterAgent");
     anxunregisteragent=(int (*)(struct agent *))GetProcAddress(loader,"_anxUnregisterAgent");
     anxdclvda=(short (*)(int))GetProcAddress(loader,"_anxDclvda");
     anxdclmrq=(short (*)(int))GetProcAddress(loader,"_anxDclmrq");
     anxhookvoid=(short (*)(int,voidrou))GetProcAddress(loader,"_anxHookVoid");
     anxunhookvoid=(int (*)(int,voidrou))GetProcAddress(loader,"_anxUnHookVoid");
     anxhookannounce=(short (*)(voidrou))GetProcAddress(loader,"_anxHookAnnounce");
     anxunhookannounce=(int (*)(voidrou))GetProcAddress(loader,"_anxUnHookAnnounce");
#else
     short (*inform)(void)=NULL;

     if (DosGetModHandle("ANXLOADR",&loader)) {
          loader=0;
          return(0);
     }
     if (DosGetProcAddr(loader,"_ANXINFORMINIT",(PFN *)&inform)) {
          return(0);
     }
     if (!(*inform)()) {
          return(0);
     }
     if (DosGetProcAddr(loader,"_ANXUNREGISTERTEXTVAR",(PFN *)&anxunregistertextvar)
      || DosGetProcAddr(loader,"_ANXUNREGISTERGLOBAL",(PFN *)&anxunregisterglobal)
      || DosGetProcAddr(loader,"_ANXUNREGISTERMODULE",(PFN *)&anxunregistermodule)
      || DosGetProcAddr(loader,"_ANXDCLVDA",(PFN *)&anxdclvda)
      || DosGetProcAddr(loader,"_ANXREGISTERTEXTVAR",(PFN *)&anxregistertextvar)
      || DosGetProcAddr(loader,"_ANXREGISTERGLOBAL",(PFN *)&anxregisterglobal)
      || DosGetProcAddr(loader,"_ANXREGISTERGLOBALFIX",(PFN *)&anxregisterglobalfix)
      || DosGetProcAddr(loader,"_ANXREGISTERMODULE",(PFN *)&anxregistermodule)
      || DosGetProcAddr(loader,"_ANXDCLMRQ",(PFN *)&anxdclmrq)
      || DosGetProcAddr(loader,"_ANXUNREGISTERAGENT",(PFN *)&anxunregisteragent)
      || DosGetProcAddr(loader,"_ANXREGISTERAGENT",(PFN *)&anxregisteragent)
      || DosGetProcAddr(loader,"_ANXHOOKVOID",(PFN *)&anxhookvoid)
      || DosGetProcAddr(loader,"_ANXUNHOOKVOID",(PFN *)&anxunhookvoid)
      || DosGetProcAddr(loader,"_ANXHOOKANNOUNCE",(PFN *)&anxhookannounce)
      || DosGetProcAddr(loader,"_ANXUNHOOKANNOUNCE",(PFN *)&anxunhookannounce)) {
          return(0);
     }
#endif
     anxreloader=1;
     return(1);
}

/* Read a string option into a static buffer and free the temporary copy. */
char *
anxstgopt(
int msgnum)
{
     static char option[OPTSIZ];
     char *cp;

     cp=stgopt(msgnum);
     stzcpy(option,cp,OPTSIZ);
     free(cp);
     return(option);
}

/* Fallback unregister stub when the reloader is not installed. */
int
no_undo()
{
     return(0);
}

/* Reserve per-user volatile data through the standard host API. */
short
plain_dclvda(
int size)
{
     dclvda(size);
     return(1);
}

/* Register a global command with the default priority. */
int
plain_registerglobal(
globcmd rouptr)
{
     return(anxglobalfix(rouptr,ANYTIME));
}

/* Register a global command with the supplied priority. */
int
plain_registerglobalfix(
globcmd rouptr,
short place)
{
     return(anxglobalfix(rouptr,place));
}

/* Register a text variable through the standard host API. */
int
plain_registertextvar(
char *name,
textvar varrou)
{
     return(register_textvar(name,varrou));
}

/* Register a module through the standard host API. */
int
plain_registermodule(
struct module *mod)
{
     return(register_module(mod));
}

/* Reserve storage for a module request through the host API. */
short
plain_dclmrq(
int size)
{
     dclmrq(size);
     return(1);
}

/* Register a client/server agent through the host API. */
short
plain_registeragent(
struct agent *agdptr)
{
     register_agent(agdptr);
     return(1);
}

/* Register a callback for system announcements. */
short
plain_hookannounce(
voidrou annorou)
{
     hook_announce(annorou);
     return(1);
}

/* Append a callback to the host hook array. */
short
plain_hookvoid(
int handle,
voidrou rouptr)
{
     add2arr(handle,&rouptr);
     return(1);
}

/* Mark the end of the loader compatibility routines. */
void EXPORT
anxloalk_end_funcs(void)
{
}
