/* STZCPY.C: Bounded copying and concatenation for zero-terminated DOS
 * strings. */

#include <string.h>

/* Copy at most the destination capacity and leave a terminating zero. */
char *
stzcpy(
char *dst,
char *src,
unsigned len)
{
     char *orig=dst;
     unsigned i;

     for (i=0 ; len-1 > i && *src != '\0' ; i++) {
          *dst++=*src++;
     }
     for ( ; i < len ; i++) {
          *dst++='\0';
     }
     return(orig);
}

/* Append text without exceeding the destination size, keeping its
 * terminator. */
char *
stzcat(
char *dst,
char *src,
unsigned len)
{
     int curlen;

     curlen=strlen(dst);
     stzcpy(dst+curlen,src,len-curlen);
     return(dst);
}
