/***************************************************************************
 *                                                                         *
 *   ANXGLFIX.C                                                            *
 *                                                                         *
 *   Helpers that forward to ANXGLFIX.DLL when loaded, or fall back to     *
 *   standard Worldgroup host APIs.                                        *
 *                                                                         *
 ***************************************************************************/

#ifdef GCWINNT
#include <windows.h>
#endif
#include "gcomm.h"
#include "majorbbs.h"
#include "anxloalk.h"

#ifdef GCWINNT
/* Look up an exported procedure in ANXGLFIX.DLL if loaded. */
static FARPROC
get_glfix_proc(
char *name)
{
     HMODULE fixer;

     fixer=GetModuleHandle("ANXGLFIX");
     if (!fixer) {
          return(NULL);
     }
     return(GetProcAddress(fixer,name));
}
#endif

/* Register a global command at a given priority. */
int
anxglobalfix(
globcmd rouptr,
short place)
{
#ifdef GCWINNT
     int (*globalfixcmd)(globcmd rouptr,short place);

     globalfixcmd=(int (*)(globcmd,short))get_glfix_proc("_GlobalFixCmd");
     if (!globalfixcmd) {
          globalcmd(rouptr);
          return(1);
     }
     return((*globalfixcmd)(rouptr,place));
#else
     HMODULE fixer;
     int (*globalfixcmd)(globcmd rouptr,short place);

     if (DosGetModHandle("ANXGLFIX",&fixer)
      || DosGetProcAddr(fixer,"_GLOBALFIXCMD",(PFN *)&globalfixcmd)) {
          globalcmd(rouptr);
          return(1);
     }
     return((*globalfixcmd)(rouptr,place));
#endif
}

#ifdef GCWINNT
/* Register a cycle function at a given priority via ANXGLFIX.DLL. */
int
anxglobalfixcyc(
void *rouptr,
short place)
{
     int (*globalfixcyc)(void *rouptr,short place);

     globalfixcyc=(int (*)(void *,short))get_glfix_proc("_GlobalFixCycfunc");
     if (!globalfixcyc) {
          return(2);
     }
     return((*globalfixcyc)(rouptr,place));
}

/* Evaluate a registered text variable by name. */
char *
anxevaltvar(
char *name)
{
     char *(*evaltvar)(char *name);
     int i;

     evaltvar=(char *(*)(char *))get_glfix_proc("_evaltvar");
     if (!evaltvar) {
          i=findtvar(name);
          if (i < 0) {
               return("");
          }
          return((*txtvars[i].varrou)());
     }
     return((*evaltvar)(name));
}
#endif
