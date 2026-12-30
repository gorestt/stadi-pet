#include <assert.h>
#include "Local.h"
int main(void){
 assert(FactCount==500);
 int order[FactCount],again[FactCount];
 for(int i=0;i<FactCount;i++)for(int j=0;j<i;j++)assert(strcmp(tidbits[i],tidbits[j]));
 for(int j=1;j<=1000;j++){
  int used[FactCount]={0};permute(order,j);permute(again,j);
  for(int i=0;i<FactCount;i++){assert(order[i]==again[i]);assert(!used[order[i]]++);}
 }
 char out[Tail+1];assert(deltaText("абв","абг",0,out)&&!strcmp(out,"г"));
 assert(deltaText("Симба","Симба дедлайн",0,out)&&!strcmp(out," дедлайн"));
 assert(!deltaText("text","text",0,out));
 assert(deltaText("hello","helo",0,out)&&!*out);
 assert(deltaText("12345678","34567890",2,out)&&!strcmp(out,"90"));
 assert(deltaText("план на день","план на хороший день",0,out)&&!strcmp(out,"хороший "));
 assert(validName("Енот 1.jpg")&&!validName("путь/текст")&&!validName(".скрыт")&&!validName("quote\"")&&!validName("test\nname"));
 char path[]="/tmp/stadi11testXXXXXX";int f=mkstemp(path);assert(f>=0);
 Mark m,n;assert(markFile(path,&m));assert(tailRead(path,m,out)&&!*out);
 for(int i=0;i<1400;i++)assert(write(f,"я!\n",4)==4);
 assert(markFile(path,&n)&&!sameVersion(n,m));assert(!tailRead(path,m,out));assert(tailRead(path,n,out)&&strlen(out)==Tail);
 assert(write(f,"_",1)==1);assert(markFile(path,&m));assert(tailRead(path,m,out)&&strlen(out)==Tail-1);
 close(f);assert(!unlink(path));assert(!markFile(path,&n));assert(!symlink("/dev/null",path));assert(!markFile(path,&n));assert(!tailRead(path,m,out));unlink(path);
 puts("OK: 500 facts, 1000 shuffled cycles, UTF-8 edits and sliding tail, symlinks, filename checks");
}
