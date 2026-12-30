/***************************************************************************
 *                                                                         *
 *   ANXACT.C                                                              *
 *                                                                         *
 *   Activation of the Annex modules.  Its constants are in LICENSE.H.     *
 *                                                                         *
 ***************************************************************************/

#include "gcomm.h"
#include "majorbbs.h"
#include "anxact.h"
#include "license.h"

#define ACTOK     1                /* values of actchecked                 */
#define ACTNONE   2                /*   no valid code                      */
#define ACTWRONG  3                /*   code of another product or BBS     */
#define ACTOVER   4                /*   the demo is over                   */
#define ACTOLD    5                /*   code of an older version           */

extern unsigned long anxproductid;

int actchecked=0;                  /* what checkact() found                */
int activated=0;                   /* may everybody use the module?        */
int demodays=0;                    /* days left of a demo                  */
int updatedays=0;                  /* days left before an update is needed */

int
digit(                             /* value of a digit of a code           */
char *digits,
char letter)
{
     int i;

     for (i=0 ; i < 32 ; i++) {
          if (toupper(letter) == digits[i]) {
               return(i);
          }
     }
     return(0);
}

int
decode(                            /* get the three numbers in a code      */
char *code,
unsigned long *first,
unsigned long *second,
unsigned long *third,
unsigned long number)
{
     unsigned long a=0L;
     unsigned long b=0L;
     unsigned long c=0L;
     unsigned long mask;
     char *cp;
     int i;

     cp=code+8;
     for (i=0 ; i < 3 ; i++) {
          c=(c<<5)+digit(ACTDIGITS,*cp--);
          b=(b<<5)+digit(ACTDIGITS,*cp--);
          a=(a<<5)+digit(ACTDIGITS,*cp--);
     }
     if (!(a|b|c)) {
          return(0);
     }
     a=(a*ACTTIMES+ACTADD)&ACTMASK;
     b=(b*ACTTIMES+ACTADD)&ACTMASK;
     c=(c*ACTTIMES+ACTADD)&ACTMASK;
     scramble(&number);
     mask=((number>>15)^number)&ACTMASK;
     mask=(mask*ACTMUL)&ACTMASK;
     a=a^mask;
     mask=(mask*ACTMUL)&ACTMASK;
     b=b^mask;
     mask=(mask*ACTMUL)&ACTMASK;
     c=c^mask;
     *second=a^c;
     *third=a^b;
     *first=*second^a^*third;
     return(1);
}

void
checkact(                          /* check the code of the sysop          */
char *actcode,
char *product)
{
     unsigned now;
     unsigned long id;
     unsigned long version;
     unsigned long day;
     unsigned long prodid;
     unsigned long prodver;
     unsigned long prodday;
     unsigned long last;
     unsigned long mask;

     now=cofdat(today())-ACTEPOCH;
     actchecked=activated=demodays=updatedays=0;
     if (!decode(actcode,&id,&version,&day,atol(bturno))) {
          actchecked=ACTNONE;
          return;
     }
     if (!decode(product,&prodid,&prodver,&prodday,anxproductid)) {
          activated=ACTFULL;
          actchecked=ACTOK;
          return;
     }
     id^=ACTKEY1;
     version^=ACTKEY2;
     mask=(((prodday&16)>>2)+1)*ACTKEY3;
     prodid^=mask;
     prodver^=mask*2;
     if (id != prodid || (version&7) != (prodver&7)) {
          actchecked=ACTWRONG;
          return;
     }
     last=((version>>3)<<2)+(day&3);
     if (last) {
          if (now > last) {
               actchecked=ACTOVER;
          }
          else if (now+ACTDEMO < last) {
               actchecked=ACTWRONG;
          }
          if (actchecked) {
               return;
          }
          demodays=last+1-now;
     }
     last=((prodver>>3)<<2)+(prodday&3);
     if (last > 0 && now > last) {
          actchecked=ACTOLD;
          return;
     }
     if (now+ACTNEWER < last) {
          activated=ACTFULL;
          actchecked=ACTOK;
          return;
     }
     updatedays=last+1-now;
     actchecked=ACTOK;
     activated=1;
}

void
showact(                           /* tell the sysop on the main console   */
char *module,
char *note)
{
     int channel;
     char title[40];

     channel=usrnum;
     switch (actchecked) {
     case 0:
          return;
     case ACTOK:
          if (demodays > 0 && demodays < 4) {
               sprintf(title,"%s DEMO ALMOST UP!",module);
               usrnum=-1;
               shocst(title,"(%d days left - call us at 1-800-GO-ANNEX to buy me!)",demodays);
               usrnum=channel;
          }
          else if (updatedays > 0 && updatedays < 30) {
               sprintf(title,"%s IS OUT OF DATE!",module);
               usrnum=-1;
               shocst(title,"(%d days left - please upgrade to a newer version!)",updatedays);
               usrnum=channel;
          }
          return;
     case ACTOLD:
          sprintf(title,"%s IS OUT OF DATE!",module);
          usrnum=-1;
          shocst(title,"(Call us at 1-800-GO-ANNEX for a newer version!)");
          usrnum=channel;
          return;
     case ACTNONE:
          sprintf(title,"%s UNREGISTERED!",module);
          break;
     case ACTOVER:
          sprintf(title,"%s DEMO EXPIRED!",module);
          break;
     case ACTWRONG:
          sprintf(title,"%s SERIAL INVALID!",module);
          break;
     }
     usrnum=-1;
     shocst(title,note);
     usrnum=channel;
     return;
}
