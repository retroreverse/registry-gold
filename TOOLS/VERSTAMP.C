/***************************************************************************
 *                                                                         *
 *   VERSTAMP.C                                                            *
 *                                                                         *
 *   VERSTAMP file.DLL                                                     *
 *                                                                         *
 *   Stand-in for the tool with which annex.com stamped its DLLs after     *
 *   the link.  It looks for the version string that the program holds,    *
 *   "[[[DLLVERSION=n.nn]]]", and appends it to the file, followed by the  *
 *   version as numbers.  Every DLL that Annex released ends this way.     *
 *                                                                         *
 ***************************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MARK      "[[[DLLVERSION="
#define MARKLEN   14

struct stamp {                     /* what is appended                     */
     char text[22];                /*   the version string, with its zero  */
     char blank;
     unsigned char minor;          /*   digits after the point             */
     unsigned char major;          /*   digits before it                   */
};

/* Find the embedded version stamp and update the linked binary. */
int
main(int argc,char *argv[])
{
     FILE *fp;
     struct stamp stamp;
     int matched=0;
     int c;

     if (argc != 2 || (fp=fopen(argv[1],"r+b")) == NULL) {
          printf("VERSTAMP: can't open the file\n");
          return(1);
     }
     while (matched < MARKLEN && (c=getc(fp)) != EOF) {
          if (c == MARK[matched]) {
               matched++;
          }
          else if (c != '[') {
               matched=0;
          }
          else if (matched != 3) { /* a fourth '[' leaves three matched    */
               matched=1;
          }
     }
     memset(&stamp,0,sizeof(stamp));
     strcpy(stamp.text,MARK);
     if (matched < MARKLEN
      || fread(stamp.text+MARKLEN,sizeof(stamp.text)-MARKLEN,1,fp) != 1
      || strcmp(stamp.text+MARKLEN+4,"]]]") != 0) {
          printf("VERSTAMP: no version string\n");
          return(1);
     }
     stamp.blank=' ';
     stamp.minor=atoi(stamp.text+MARKLEN+2);
     stamp.major=atoi(stamp.text+MARKLEN);
     fseek(fp,0L,SEEK_END);
     if (fwrite(&stamp,sizeof(stamp),1,fp) != 1 || fclose(fp) != 0) {
          printf("VERSTAMP: can't write\n");
          return(1);
     }
     printf("VERSTAMP: %s, version %d.%02d\n",argv[1],stamp.major,stamp.minor);
     return(0);
}
