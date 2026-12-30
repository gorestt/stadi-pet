#include "Flow.h"
#include "Motion.h"
#include <assert.h>
int main(void){
 for(int i=0;i<5;i++){assert(moods[i]&&*moods[i]);for(int j=0;j<6;j++)assert(characterWords[i][j]&&*characterWords[i][j]);}
 for(int i=0;i<11;i++)for(int j=0;j<4;j++)assert(activities[i][j]&&*activities[i][j]);
 int n=0;for(int i=0;i<groupCount;i++){
  if(groups[i].app){assert(classify(groups[i].app)==i);}
  for(int j=0;j<10&&groups[i].line[j];j++){assert(strlen(groups[i].line[j])>3);n++;}
 }
 assert(classify("com.microsoft.word")==0);assert(classify("org.unknown.x")==-1);
 assert(classify("com.apple.finder")==3);assert(classify("com.apple.safari")==4);
 assert(classify("com.tdesktop.telegram")==7);
 assert(classify("com.google.chrome")==6);assert(classify("com.openai.chat")>=0);
 assert(classify("com.apple.notes")>=0);assert(classify("com.yandex.browser")>=0);
 for(int i=0;i<16;i++)assert(allowAd(i&1,i&2,i&4,31,(i&8)?31:30)==(i==3));
 for(int w=66;w<150;w+=2) for(int d=-4100;d<4100;d+=50){
  double last=0,total=duration(d,w);assert(total>.5&&total<5);
  for(int j=0;j<=500;j++){
    double p=travel(j/500.);assert(p>=last&&p<=1&&p>=0);assert(ease(j/500.)>=0&&ease(j/500.)<=1);last=p;
    assert(isStride(leg(p*d,w)));
  }
  assert(last==1);
 }
 for(int i=0;i<100;i++){for(int a=0;a<=8;a++){
  int fr=poseFor(a,i*.04,false);assert(fr>=0&&fr<12);
 }}
 assert(poseFor(Eat,.4,false)==3);assert(poseFor(Eat,.7,false)==4);assert(poseFor(Eat,1.2,false)==5);
 assert(poseFor(Ad,0,false)==7);assert(poseFor(Nap,0,false)==11);assert(poseFor(Calm,0,true)==1);
 for(int i=0;i<1000;i++){
   double p=i/999.; assert(landing(p)>=0&&landing(p)<=1);assert(throwHeight(p)>=0&&throwHeight(p)<1.1);
   for(int a=0;a<8;a++)for(int b=0;b<8;b++){
      double h=jumpArc(a*112,b*112,820,p);assert(h>=-1e-8&&h<=820.01);
      if(!i)assert(fabs(h-a*112)<1e-6);
      if(i==999)assert(fabs(h-b*112)<1e-6);
   }
   for(int a=Calm;a<=Ball;a++){int f=actFrame(a,i*.01,false);assert(f>=0&&f<42);}
 }
 assert(fabs(landing(1)-1)<1e-10);assert(fabs(throwHeight(1))<1e-10);
 assert(footLift(12)>footLift(13));
 int seen[42]={0};for(int i=0;i<1200;i++)seen[leg(i/1200.*1.88*90,90)]=1;
 int count=0;for(int i=0;i<42;i++)count+=seen[i];assert(count==12);
 assert(movementSpan(3)<movementSpan(2)&&appetite(100,300)<100&&cappedEnergy(45,600,1)==100);
 assert(cappedEnergy(54,400,0)<54&&ballisticDrop(800)>.5);
 printf("OK: %d lines, %d app rules, 12 run poses, 64,000 arcs, tracking and care formulas, 3.45M gait samples\n",n+5*6+11*4,Pet);
}
