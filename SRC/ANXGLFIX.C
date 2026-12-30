/***************************************************************************
 *                                                                         *
 *   ANXGLFIX.C                                                            *
 *                                                                         *
 *   Register a global command at a given place among the others, if the   *
 *   Annex global command fix (ANXGLFIX.DLL) is there.                     *
 *                                                                         *
 ***************************************************************************/

#include "gcomm.h"
#include "majorbbs.h"
#include "anxloalk.h"

int
anxglobalfix(                      /* register a global command            */
globcmd rouptr,
int place)
{
     HMODULE fixer;
     int (*globalfixcmd)(globcmd rouptr,int place);

     if (DosGetModHandle("ANXGLFIX",&fixer)
      || DosGetProcAddr(fixer,"_GLOBALFIXCMD",(PFN *)&globalfixcmd)) {
          globalcmd(rouptr);
          return(1);
     }
     return((*globalfixcmd)(rouptr,place));
}
