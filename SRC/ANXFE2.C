/***************************************************************************
 *                                                                         *
 *   ANXFE2.C                                                              *
 *                                                                         *
 *   Link to FEdit II (ANXFED2.DLL), the full-screen editor.               *
 *                                                                         *
 ***************************************************************************/

#include "gcomm.h"
#include "majorbbs.h"
#include "anxfe2.h"

void EXPORT fe2_funcs_begin(void);
void EXPORT anxdepend__anxfed2(int loaded);
void EXPORT fe2_funcs_end(void);
int no_editor();

int (*sessionshow)(struct fe2session *session,int option,int msgnum)=NULL;
int (*sessionhide)(void)=NULL;
int (*sessionexit)(void)=NULL;
int (*sessiondrawfield)(void)=NULL;
int (*sessionactivatefield)(void)=NULL;
int (*sessiondrawerror)(void)=NULL;
int (*sessionpadstring)(void)=NULL;
int fe2linked=0;                   /* is FEdit II there?                   */

void EXPORT
fe2_funcs_begin(void)
{
}

int
find_editor(void)                  /* 0=ok, 1 to 4=reason of the failure   */
{
     int (*checkeditorversion)(int version);
     HMODULE editor;
     int rc;

     if (DosGetModHandle("ANXFED2",&editor)) {
          return(2);
     }
     if (DosGetProcAddr(editor,"_CHECKEDITORVERSION",(PFN *)&checkeditorversion)) {
          return(1);
     }
     rc=(*checkeditorversion)(FE2VER);
     if (rc) {
          return(rc > 0 ? 4 : 3);
     }
     if (DosGetProcAddr(editor,"_SESSIONSHOW",(PFN *)&sessionshow)
      || DosGetProcAddr(editor,"_SESSIONHIDE",(PFN *)&sessionhide)
      || DosGetProcAddr(editor,"_SESSIONEXIT",(PFN *)&sessionexit)
      || DosGetProcAddr(editor,"_SESSIONDRAWFIELD",(PFN *)&sessiondrawfield)
      || DosGetProcAddr(editor,"_SESSIONDRAWERROR",(PFN *)&sessiondrawerror)
      || DosGetProcAddr(editor,"_SESSIONACTIVATEFIELD",(PFN *)&sessionactivatefield)
      || DosGetProcAddr(editor,"_SESSIONPADSTRING",(PFN *)&sessionpadstring)) {
          return(1);
     }
     fe2linked=1;
     return(0);
}

void
forget_editor(void)
{
     fe2linked=0;
     sessionshow=sessionhide=sessionexit=sessiondrawfield=no_editor;
                                   /* Original: one of these twice         */
     sessiondrawerror=sessionactivatefield=sessiondrawerror=sessionpadstring=no_editor;
}

int
no_editor()
{
     return(1);
}

void EXPORT
anxdepend__anxfed2(                /* the reloader (un)loaded FEdit II     */
int loaded)
{
     if (!loaded || find_editor()) {
          forget_editor();
     }
}

int
fe2link(void)                      /* look for FEdit II                    */
{
     int rc;

     rc=find_editor();
     if (rc) {
          forget_editor();
     }
     return(rc);
}

void EXPORT
fe2_funcs_end(void)
{
}
