/***************************************************************************
 *                                                                         *
 *   ANXACT.H                                                              *
 *                                                                         *
 *   Activation of the Annex modules (ANXACT.C).                           *
 *                                                                         *
 ***************************************************************************/

#ifndef __ANXACT_H
#define __ANXACT_H

extern short actchecked;           /* has the code been checked?           */
extern short activated;            /* may everybody use the module?        */

void scramble(unsigned long *number);
void checkact(char *actcode,char *product);
void showact(char *module,char *note);

#endif
