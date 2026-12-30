#pragma once
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>
#include <string.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "Facts.h"
enum {FactCount=sizeof(tidbits)/sizeof(*tidbits),Tail=4096};
typedef struct {dev_t dev;ino_t ino;off_t size;time_t sec;long ns;} Mark;
static int markFile(const char *p,Mark *m){
 struct stat s;
 if(!p||lstat(p,&s)||!S_ISREG(s.st_mode))return 0;
#ifdef __APPLE__
 struct timespec when=s.st_mtimespec;
#else
 struct timespec when=s.st_mtim;
#endif
 *m=(Mark){s.st_dev,s.st_ino,s.st_size,when.tv_sec,when.tv_nsec};return 1;
}
static int sameVersion(Mark a,Mark b){
 return a.dev==b.dev&&a.ino==b.ino&&a.size==b.size&&a.sec==b.sec&&a.ns==b.ns;
}
static int tailRead(const char *path,Mark m,char *s){
 int f=open(path,O_RDONLY|O_NOFOLLOW|O_NONBLOCK);
 if(f<0)return 0;
 struct stat a;int ok=!fstat(f,&a)&&S_ISREG(a.st_mode)&&a.st_ino==m.ino&&a.st_dev==m.dev&&a.st_size==m.size;
 ssize_t n=m.size>Tail?Tail:m.size;
 if(!ok||pread(f,s,n,m.size-n)!=n){close(f);return 0;}
 close(f);s[n]=0;if(memchr(s,0,n))return 0;
 int i=0;while(i<n&&((unsigned char)s[i]&192)==128)i++;
 if(i)memmove(s,s+i,n+1-i);
 return 1;
}
// Isolate the edited area, even when the tail window slides after an append.
static int deltaText(const char *old,const char *fresh,off_t shift,char *out){
 int a=strlen(old),b=strlen(fresh),lo=0,hi=b;
 if(!strcmp(old,fresh)){out[0]=0;return 0;}
 if(shift>0&&shift<a&&a-shift<=b&&!memcmp(old+shift,fresh,a-shift))lo=a-shift;
 else {
  while(lo<a&&lo<b&&old[lo]==fresh[lo])lo++;
  while(hi>lo&&a>lo&&old[a-1]==fresh[hi-1])hi--,a--;
 }
 while(lo>0&&((unsigned char)fresh[lo]&192)==128)lo--;
 while(hi<b&&((unsigned char)fresh[hi]&192)==128)hi++;
 if(hi-lo>880){lo=hi-880;while(((unsigned char)fresh[lo]&192)==128)lo++;}
 memcpy(out,fresh+lo,hi-lo);out[hi-lo]=0;return 1;
}
static void permute(int *order,uint32_t seed){
 for(int i=0;i<FactCount;i++)order[i]=i;
 for(int i=FactCount-1;i>0;i--){
  seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;
  int k=seed%(i+1),t=order[i];order[i]=order[k];order[k]=t;
 }
}
static int validName(const char *s){
 if(!s||!*s||*s=='.')return 0;
 for(;*s;s++)if((unsigned char)*s<32||*s==':'||*s=='/'||*s=='\\'||*s=='"'||*s==127)return 0;
 return 1;
}
