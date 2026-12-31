/* SPR.C: Shared formatting buffer for DOS installer messages. */

#include <gcomm.h>

/* Format text into the shared print buffer and return it. */
char *
spr(
char *ctlstg,
long arg1,
long arg2,
long arg3)
{
     static int cycle=0;
     static char result[4][120];

     cycle=(cycle+1)&3;
     sprintf(result[cycle],ctlstg,arg1,arg2,arg3);
     if (strlen(result[cycle]) >= sizeof(result[0])) {
          catastro("OVERSIZED SPR() CALL FROM %04X:%04X\n\"%s\"",
                   ((unsigned short *)(&ctlstg))[-1],
                   ((unsigned short *)(&ctlstg))[-2],result[cycle]);
     }
     return(result[cycle]);
}
