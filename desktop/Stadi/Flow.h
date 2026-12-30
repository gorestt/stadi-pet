#pragma once
#include <math.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include <stdio.h>
#include <stdbool.h>
static double limit(double v,double lo,double hi){return fmax(lo,fmin(v,hi));}
static double ease(double p){p=limit(p,0,1);return p*p*(3-2*p);}
static double duration(double d,double size){return limit(fabs(d)/(size*3.8)+0.25,0.55,4.6);}
static double travel(double p){
 // 15 percent coasting ramps, constant speed between, continuous velocity
 double k=.15;p=limit(p,0,1);
 if(p<k)return p*p/(2*k*(1-k));
 if(p>1-k)return 1-(1-p)*(1-p)/(2*k*(1-k));
 return (p-k/2)/(1-k);
}
static int classify(const char *id);
#include "Lines.h"
static int classify(const char *id){
 if(!id||!*id)return -1;
 for(int i=0;i<groupCount;i++){
   const char *pat=groups[i].app;
   if(pat && strstr(id,pat))return i;
 }
 return -1;
}
enum Action {Calm,Hello,Look,Ask,Eat,Nap,Theft,Ad,Run};
static int poseFor(int action,double t,bool blink){
 if(action==Eat)return t<.52?3:t<1.01?4:t<1.42?5:t<1.82?4:t<2.18?5:t<2.7?10:0;
 if(action==Nap)return 11;
 if(action==Theft)return 8;
 if(action==Ad)return 7;
 if(action==Ask)return 9;
 if(action==Hello)return 6;
 if(action==Look)return 2;
 return blink?1:0;
}
static bool isStride(int f){return (f>=12&&f<18)||(f>=30&&f<36);}
static int leg(double distance,double size){
 const int gait[]={12,30,13,31,14,32,15,33,16,34,17,35};
 return gait[(int)floor(fabs(distance)/size*12/1.88)%12];
}
static double footLift(int f){
 switch(f){case 12:case 15:return .105;case 32:case 35:return .036;
 case 30:case 33:return .026;case 14:case 17:return .008;default:return 0;}
}
static bool allowAd(bool enabled,bool talk,int app,int day,int shown){return app==0&&enabled&&talk&&day!=shown;}
