#include <string.h>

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
