/***************************************************************************
 *                                                                         *
 *   ANXFE2.C                                                              *
 *                                                                         *
 *   Link to FEdit II (ANXFED2.DLL), the full-screen editor.               *
 *                                                                         *
 ***************************************************************************/

#ifdef GCWINNT
#include <windows.h>
#endif
#include "gcomm.h"
#include "majorbbs.h"
#include "anxfe2.h"

void EXPORT fe2_funcs_begin(void);
void EXPORT anxdepend__anxfed2(short loaded);
void EXPORT fe2_funcs_end(void);
int no_editor();

int (*sessionshow)(struct fe2session *session,int option,int msgnum)=NULL;
int (*sessionhide)(void)=NULL;
int (*sessionexit)(void)=NULL;
int (*sessiondrawfield)(void)=NULL;
int (*sessionactivatefield)(void)=NULL;
int (*sessiondrawerror)(void)=NULL;
int (*sessionpadstring)(void)=NULL;
short fe2linked=0;                 /* is FEdit II there?                   */

/* Mark the start of the FEdit II link routines. */
void EXPORT
fe2_funcs_begin(void)
{
}

/* Load the FEdit II entry points and check compatibility. */
short
find_editor(void)
{
     int (*checkeditorversion)(int version);
     HMODULE editor;
     int rc;

#ifdef GCWINNT
     editor=LoadLibrary("ANXFED2.DLL");
     if (!editor) {
          return(2);
     }
     checkeditorversion=(int (*)(int))GetProcAddress(editor,"_CheckEditorVersion");
     if (!checkeditorversion) {
          return(1);
     }
     rc=(*checkeditorversion)(FE2VER);
     if (rc) {
          return(rc > 0 ? 4 : 3);
     }
     sessionshow=(int (*)(struct fe2session *,int,int))GetProcAddress(editor,"_SessionShow");
     sessionhide=(int (*)(void))GetProcAddress(editor,"_SessionHide");
     sessionexit=(int (*)(void))GetProcAddress(editor,"_SessionExit");
     sessiondrawfield=(int (*)(void))GetProcAddress(editor,"_SessionDrawField");
     sessiondrawerror=(int (*)(void))GetProcAddress(editor,"_SessionDrawError");
     sessionactivatefield=(int (*)(void))GetProcAddress(editor,"_SessionActivateField");
     sessionpadstring=(int (*)(void))GetProcAddress(editor,"_SessionPadString");
     if (!sessionshow || !sessionhide || !sessionexit || !sessiondrawfield
      || !sessiondrawerror || !sessionactivatefield || !sessionpadstring) {
          return(1);
     }
#else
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
#endif
     fe2linked=1;
     return(0);
}

/* Clear cached editor entry points when FEdit II unloads. */
void
forget_editor(void)
{
     fe2linked=0;
     sessionshow=sessionhide=sessionexit=sessiondrawfield=no_editor;
                                   /* (sic) sessiondrawerror assigned twice */
     sessiondrawerror=sessionactivatefield=sessiondrawerror=sessionpadstring=no_editor;
}

/* Return the unavailable result while the editor is unlinked. */
int
no_editor()
{
     return(1);
}

/* The reloader (un)loaded FEdit II. */
void EXPORT
anxdepend__anxfed2(
short loaded)
{
     if (!loaded || find_editor()) {
          forget_editor();
     }
}

/* Look for FEdit II. */
int
fe2link(void)
{
     int rc;

     rc=find_editor();
     if (rc) {
          forget_editor();
     }
     return(rc);
}

/* Mark the end of the FEdit II link routines. */
void EXPORT
fe2_funcs_end(void)
{
}
