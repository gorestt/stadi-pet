#if __has_include(<Cocoa/Cocoa.h>)
#import <Cocoa/Cocoa.h>
#else
#import "Mini.h"
#endif
#import "Flow.h"
#import "Motion.h"
#include <unistd.h>
#include <sys/file.h>
#include <fcntl.h>
#define R NSMakeRect
#define P NSMakePoint
#define str(s) [NSString stringWithUTF8String:(s)]
static double now(void){return [[NSProcessInfo processInfo] systemUptime];}
static double between(int a,int b){return a+arc4random_uniform(b-a+1);}
static int today(void){time_t t=time(NULL);struct tm x;localtime_r(&t,&x);return x.tm_year*1000+x.tm_yday;}
static NSColor *rgb(int h,double a){return [NSColor colorWithSRGBRed:((h>>16)&255)/255.0 green:((h>>8)&255)/255.0 blue:(h&255)/255.0 alpha:a];}
static NSFont *font(double pt,double weight){return [NSFont systemFontOfSize:pt weight:weight];}
static void pill(NSRect rect,double radius,int color,double a){
 [rgb(color,a) setFill];[[NSBezierPath bezierPathWithRoundedRect:rect xRadius:radius yRadius:radius] fill];
}
static void dot(NSRect r,int c,double a){[rgb(c,a) setFill];[[NSBezierPath bezierPathWithOvalInRect:r] fill];}
static void textAt(NSString *s,double x,double y,double size,int color,double opacity){
 NSDictionary *a=@{NSForegroundColorAttributeName:rgb(color,opacity),NSFontAttributeName:font(size,NSFontWeightBold)};
 NSSize extent=[s sizeWithAttributes:a];[s drawAtPoint:P(x-extent.width/2,y-extent.height/2) withAttributes:a];
}
static NSUserDefaults *prefs;
static NSImage *img[7];
static NSPanel *toy;
static double focusEnd;
static NSPanel *panel,*speech;
static NSWindow *settings;
static NSTextField *phrase,*answer;
static NSButton *checks[6];static NSPopUpButton *chooser;
static NSStatusItem *status;
static NSMenu *menu;
static NSString *keys[6]={@"comments",@"react",@"active",@"ad",@"breaks",@"clickthrough"};
static BOOL enabled[6];static int sizes[4]={66,90,114,142},sizeIndex;
static NSString *previousApp;
static double size=90,x,y,lastClock,stamp,until,wordsUntil,nextRun,nextHungry,nextThought,nextBreak,nextComment,nextBlink,blinkEnd,peekEnd,manualUntil,nearUntil,nextScan,lastSwitch;
static NSPoint grab,grabOrigin;
static NSRect screen;
static NSInteger action,afterRun,finalLine;
static int lastLine[groupCount],kind=0,frame=0,toggles;
static BOOL sleepingByHand,hidden,meeting,dragging,held,flip,reduce,below;
static double lastAnnouncement,movementStartX,movementStartY,destX,destY,trip,distanceTraveled,age,arrow;
static int pending=-1;
static double chaseUntil=0, chaseVX=0, chaseVY=0;
static NSTimer *timer;
static double cadence;
static NSString *pick(int group){
 const Group *g=groups+group;int n=0;while(n<10&&g->line[n])n++;
 int j=lastLine[group]<0?(int)arc4random_uniform(n):(lastLine[group]+1)%n;
 lastLine[group]=j;return str(g->line[j]);
}
static void visitSite(void){[[NSWorkspace sharedWorkspace] openURL:[NSURL URLWithString:@"https://studyhelper24.ru/"]];}
static NSRect workFor(NSPoint p){
 NSArray *all=[NSScreen screens];for(NSUInteger i=0;i<[all count];i++){
 NSScreen *s=[all objectAtIndex:i];NSRect r=[s frame];
 if(p.x>=r.origin.x&&p.x<r.origin.x+r.size.width&&p.y>=r.origin.y&&p.y<r.origin.y+r.size.height)return [s visibleFrame];}
 return [[NSScreen mainScreen] visibleFrame];
}
static double maxX(void){return screen.origin.x+screen.size.width-size;}
static double maxY(void){return screen.origin.y+screen.size.height-size;}
static void keep(void){x=limit(x,screen.origin.x,maxX());y=limit(y,screen.origin.y,maxY());}
static void remember(void){
 [prefs setDouble:x forKey:@"homeX"];[prefs setDouble:y forKey:@"homeY"];
}
static void bubblePosition(void){
 double left=limit(x+size*.5-140,screen.origin.x+1,maxX()+size-281);
 below=y+size+116>screen.origin.y+screen.size.height;
 double bottom=below?y-109:y+size*(action==Nap?.76:.96);
 arrow=limit(x+size/2-left,22,258);[speech setFrameOrigin:P(round(left),round(bottom))];
 [[speech contentView] setNeedsDisplay:YES];
}
static void hush(void){wordsUntil=0;kind=0;[speech orderOut:nil];}
static void speak(NSString *words,int type){
 hush();if(!enabled[0]||hidden||dragging)return;
 kind=type;[phrase setStringValue:words];
 [answer setStringValue:enabled[5]?@"Стади   •   меню 🐾 наверху":type==1?@"Открыть StudyHelper24  ↗":type==2?@"Дать печеньку":type==3?@"Вернуть папку  ↩":type==4?@"Разбудить":type==5?@"Еще один факт  →":type==6?@"Вернуть значок  ↩":@"Стади   •   скрыть"];
 lastAnnouncement=now();bubblePosition();wordsUntil=now()+(type==1?11:type==2?10:7.5);
 [speech setAlphaValue:reduce?1:.18];[speech orderFrontRegardless];
}
@class Buddy;
static Buddy *buddy;
static void schedule(double seconds);
static void makeMenu(void);
static void showPose(int a,double length){
 [toy orderOut:nil];[panel setIgnoresMouseEvents:enabled[5]];
 chaseUntil=0;action=a;stamp=now();age=0;until=stamp+length;flip=NO;distanceTraveled=0;
 if(a!=Nap&&sleepingByHand){sleepingByHand=NO;makeMenu();}
 frame=a==Run?12:actFrame(a,0,false);
 if(a!=Run){keep();[panel setFrameOrigin:P(round(x),round(y))];}
 schedule((a==Run||a==Leap||a==Drop||a==Perch)?1./60.:(a==Eat||a==Hello||a==Coffee||a==Music)?.04:.085);
 [[panel contentView] setNeedsDisplay:YES];
}
static void rest(void){showPose(Calm,0);}
static void play(int a,int group,double seconds,int button){
 hush();showPose(a,seconds);if(group>=0)speak(pick(group),button);
}
static void patrol(double tx,double ty,int end,int say){
 hush();movementStartX=x;movementStartY=y;destX=tx;destY=ty;
 trip=duration(hypot(tx-x,ty-y),size);afterRun=end;finalLine=say;
 showPose(Run,trip);flip=tx>x;
 if(reduce){until=stamp;trip=0;}
}
static void prank(void){
 double xx=(x<screen.origin.x+screen.size.width*.5)?maxX()-22:screen.origin.x+22;
 patrol(xx,screen.origin.y+5,Theft,Stolen);
}
static void stroll(void){
 double l=screen.origin.x+8,r=maxX()-8;
 double tx=l+(r-l)*(.12+.76*arc4random_uniform(1000)/1000.);
 if(fabs(tx-x)<size*2.2)tx=x>(r+l)/2?l:r;
 patrol(tx,limit(y,screen.origin.y+4,maxY()),Look,-1);
}
static void word(void){
 [prefs setInteger:today() forKey:@"lastPromo"];
 if(reduce){play(Ad,Promo,11,1);return;}
 double end=x<screen.origin.x+(screen.size.width-size)/2?screen.origin.x-size-5:maxX()+size+5;
 patrol(end,y,-2,-1);
}
static const int atlas[42][4]={
 {106,8,395,499},{586,8,395,499},{1067,8,395,499},{106,520,395,499},{586,520,395,499},{1067,520,395,499},
 {92,7,415,501},{561,0,403,505},{1046,9,439,496},{56,513,375,507},{525,505,398,514},{998,577,508,354},
 {56,22,452,426},{560,45,436,440},{1075,12,420,475},{40,525,478,432},{562,545,435,454},{1069,521,436,487},
 {109,120,360,377},{638,4,236,507},{1161,13,248,484},{139,523,332,492},{586,522,377,500},{1040,556,461,405},
 {96,2,402,504},{586,7,395,500},{1067,44,393,462},{106,521,395,496},{586,512,395,505},{1067,512,395,505},
 {67,32,448,463},{521,67,483,420},{1033,24,470,459},{65,541,436,447},{526,567,478,419},{1037,531,470,446},
 {120,2,402,505},{590,3,391,506},{1013,5,438,500},{29,590,532,411},{605,510,393,504},{1105,508,394,507}
};
#import "World.h"
#import "Features.h"
#import "Clothes.h"
static void arrived(void){
 x=destX;y=destY;
 if(afterRun==-2){patrol(x<screen.origin.x?screen.origin.x+size*.5:maxX()-size*.5,y,Ad,Promo);return;}
 keep();[panel setFrameOrigin:P(round(x),round(y))];
 if(afterRun==GrabIcon||afterRun==DropIcon){iconArrival();return;}
 if(afterRun==Ball){play(Ball,-1,4,0);speak(saying(7),0);return;}
 if(afterRun==Ad&&!enabled[3]){rest();return;}
 play((int)afterRun,(int)finalLine,afterRun==Ad?11:afterRun==Theft?8:2,afterRun==Ad?1:afterRun==Theft?3:0);
}
static void eat(void){treat(Eat);}
static void clickPet(BOOL inBubble){
 manualUntil=now()+10;pending=-1;
 if((inBubble&&kind==1)||(!inBubble&&action==Ad)){visitSite();hush();rest();return;}
 if(inBubble&&kind==6){undoIcon(YES);return;}
 if(inBubble&&kind==5){speakFact();return;}
 if(inBubble&&!kind){hush();return;}
 if(action==Perch){tumble(NO);return;}
 if(action==Phone){play(Caught,-1,2.4,0);speak(saying(1),0);return;}
 if(action==Ball){fetchBall();return;}
 if(action==Nap){play(Hello,Back,2.7,0);nextRun=now()+32;return;}
 if(action==Ask||action==Eat||kind==2){eat();return;}
 if(action==Theft||kind==3){play(Hello,-1,2.6,0);speak(@"Держи. Даже уголки не помял!",0);return;}
 petStroke();
}
@interface Floating:NSPanel @end
@implementation Floating
-(BOOL)canBecomeKeyWindow{return NO;}
-(BOOL)canBecomeMainWindow{return NO;}
-(NSRect)constrainFrameRect:(NSRect)frameRect toScreen:(NSScreen*)s{(void)s;return frameRect;}
@end
@interface WordBalloon:NSView @end
@implementation WordBalloon
-(BOOL)isOpaque{return NO;}
-(BOOL)acceptsFirstMouse:(NSEvent*)ev{return YES;}
-(NSView*)hitTest:(NSPoint)p{return self;}
-(void)drawRect:(NSRect)r{
 CGContextClearRect([[NSGraphicsContext currentContext] CGContext],[self bounds]);
 pill(R(1,8,278,100),17,0x3f2518,.10);
 pill(R(1,10,278,98),16,0xfffbf4,1);
 NSBezierPath *p=[NSBezierPath bezierPath];
 [p moveToPoint:P(arrow-9,below?106:12)];[p lineToPoint:P(arrow,below?115:2)];[p lineToPoint:P(arrow+9,below?106:12)];[p closePath];[rgb(0xfffbf4,1)setFill];[p fill];
 textAt(@"×",264,95,14,0x796452,1);
}
-(void)mouseDown:(NSEvent*)ev{
 NSPoint p=[ev locationInWindow];if(p.x>245&&p.y>76)hush();else clickPet(YES);
}
@end
// Pixel coordinates in the transparent texture atlases. Origin is upper-left.
@interface PetView:NSView @end
@implementation PetView
-(BOOL)isOpaque{return NO;}
-(BOOL)acceptsFirstMouse:(NSEvent*)ev{return YES;}
-(void)drawRect:(NSRect)unused{
 CGContextClearRect([[NSGraphicsContext currentContext] CGContext],[self bounds]);
 const int *z=atlas[frame];double w=[self bounds].size.width;
 double scale=w/525,dy=1.5;
 if(frame==11||frame==39)scale=w/545;
 if(isStride(frame)){
  scale=w/524;
  dy+=w*footLift(frame);
 }else if(frame==8)dy+=1;
 if(frame==21)dy+=w*.009;
 if(action==Hello&&!reduce&&age<.55)dy+=w*.045*sin(age*M_PI/.55);
 if(action==Music&&!reduce)dy+=w*.024*(.5+.5*sin(age*12.566));
 if(activeHat&&frame!=11&&frame!=39&&frame!=40)scale*=.807;
 double dw=z[2]*scale,dh=z[3]*scale,dx=(w-dw)*.5;
 if(frame==22)dx-=w*.015;
 if(frame!=19&&frame!=20&&frame!=23&&frame!=21&&frame!=22){
  double factor=isStride(frame)?1.-footLift(frame)*3:.97;
  for(int j=0;j<4;j++){double span=(.76-.12*j)*w*factor;
   dot(R((w-span)*.5,.4*j,span,w*.067),0x241201,.042*factor);
  }
 }
 [NSGraphicsContext saveGraphicsState];
 [[NSGraphicsContext currentContext]setImageInterpolation:3];
 if(flip){CGContextRef c=[[NSGraphicsContext currentContext] CGContext];CGContextTranslateCTM(c,w,0);CGContextScaleCTM(c,-1,1);}
 [img[frame/6] drawInRect:R(dx,dy,dw,dh) fromRect:R(z[0],1024-z[1]-z[3],z[2],z[3]) operation:NSCompositingOperationSourceOver fraction:1];
 wear(scale,dx,dy);
 [NSGraphicsContext restoreGraphicsState];
 if(action==Run&&afterRun==DropIcon&&loot){
  [loot drawInRect:R(w*(flip?.51:.09),w*.22,w*.40,w*.40) fromRect:NSZeroRect operation:NSCompositingOperationSourceOver fraction:1];
 }
 if(action==Run&&afterRun==Theft&&frame!=18){
  double tx=w*(flip?.67:.33),ty=w*.44;
  pill(R(tx-w*.16,ty-w*.11,w*.32,w*.22),w*.026,0x2968ac,1);
  pill(R(tx-w*.16,ty+w*.05,w*.15,w*.11),w*.023,0x388dd4,1);
  pill(R(tx-w*.137,ty-w*.094,w*.28,w*.19),w*.014,0xfffcf8,1);
  pill(R(tx-w*.16,ty-w*.128,w*.32,w*.19),w*.03,0x64caff,1);
 }
 if(frame==7){
   textAt(@"StudyHelper24",dx+180*scale,dy+193*scale,w*.076,0x3a1702,1);
   textAt(@"ОТКРЫТЬ  ↗",dx+180*scale,dy+153*scale,w*.046,0x532300,1);
 }
 if(frame==29&&!reduce){
  for(int i=0;i<5;i++){double q=fmod(age*.78+i*.2,1);dot(R(w*(.485+.04*sin(q*6.28)),w*(.44+q*.17),w*(.018+.032*q),w*.04),0xfff9ee,.7*(1-q));}
 }
 if(frame==27&&!reduce){
  double p=fmod(age*.87,1);
  dot(R(.415*w,.44*w,w*.045,w*.033),0x92d9ff,.5*sin(p*M_PI));
 }
 if(frame==40&&!reduce){
   double q=fmod(age*.7,1);textAt(@"♫",w*(.12+q*.1),w*(.59+.31*q),w*.138,0xfea557,sin(M_PI*q));
 }
 if(frame==11||frame==39){
   for(int i=0;i<3;i++){double p=fmod((reduce?0:age*.43)+i/3.,1);
    textAt(@"z",w*(.13+p*.30),w*(.66+.26*p),w*(.12+.045*p),0xffffff,reduce?.96:sin(p*M_PI));}
 }
 if(frame==4||frame==5){
   for(int i=0;i<5;i++){double t=fmod(age*2+.2*i,1);double a=(i%2?1:-1)*w*(.1+t*.14);
     dot(R(w*.425+a,w*(.52+.17*t-.52*t*t),2.7,2.7),0xe59037,1-t);}
 }
 if(frame==6&&!reduce&&age<1.3){
   for(int i=0;i<2;i++){double p=limit(age/1.2-i*.23,0,1);textAt(@"♥",w*(.16-.08*p+.08*i),w*(.62+.26*p),w*(.12+.045*p),0xff7450,sin(M_PI*p));}
 }
}
-(void)mouseDown:(NSEvent*)event{
 grab=[NSEvent mouseLocation];grabOrigin=P(x,y);held=YES;dragging=NO;
}
-(void)mouseDragged:(NSEvent*)event{
 NSPoint m=[NSEvent mouseLocation];if(!held||(!dragging&&hypot(m.x-grab.x,m.y-grab.y)<4))return;
 if(!dragging){dragging=YES;hush();showPose(Look,0);frame=20;[self setNeedsDisplay:YES];}
 screen=workFor(m);x=grabOrigin.x+m.x-grab.x;y=grabOrigin.y+m.y-grab.y;keep();[panel setFrameOrigin:P(round(x),round(y))];
}
-(void)mouseUp:(NSEvent*)event{
 if(!held)return;held=NO;manualUntil=now()+9;
 if(dragging){dragging=NO;nextRun=now()+40;
   if(windowEnabled&&enabled[2]){seatFraction=.72;if(edgeFor(0)&&fabs(edgeTY-y)<size*.48&&fabs(x-edgeTX)<size*1.35){jumpStart(YES);return;}}
   remember();play(Knees,-1,.21,0);speak(@"Устраиваюсь на новом месте.",0);
 }
 else if(action==Ad&&([event locationInWindow].y>size*.56||[event locationInWindow].y<size*.22||[event locationInWindow].x<size*.15||[event locationInWindow].x>size*.76)){rest();hush();}
 else clickPet(NO);
}
-(void)rightMouseDown:(NSEvent*)event{[menu popUpMenuPositioningItem:nil atLocation:[NSEvent mouseLocation] inView:nil];}
@end

static double fireAfter,expiresAt,autoWake;
static void noticeApp(double t){
 NSWorkspace *ws=[NSWorkspace sharedWorkspace];reduce=[ws accessibilityDisplayShouldReduceMotion];
 if(!enabled[1]){meeting=NO;pending=-1;return;}
 NSString *app=[[[ws frontmostApplication] bundleIdentifier] lowercaseString];
 if(![app length]||[app isEqualToString:@"ru.studyhelper24.stadi"]||[app isEqualToString:previousApp])return;
 previousApp=app;pending=-1;
 meeting=enabled[1]&&([app containsString:@"zoom.us"]||[app containsString:@"us.zoom."]||[app containsString:@"facetime"]||[app containsString:@"msteams"]||[app containsString:@"com.microsoft.teams"]||[app containsString:@"webex"]);
 if(meeting){if(!sleepingByHand){hush();rest();}return;}
 if(sleepingByHand)return;
 toggles=t-lastSwitch<3.6?toggles+1:1;lastSwitch=t;
 int g=classify([app UTF8String]);
 if(toggles>=5&&t>nextComment&&g!=0){g=Busy;toggles=0;}
 if(g<0)return;
 pending=g;fireAfter=t+1.55;expiresAt=t+((g==0)?23:12);
}
static void observe(double t){
 updateCare(t);focusUpdate(t);noticeApp(t);if(hidden||held||sleepingByHand||meeting||[settings isVisible]||calmSession()||[house isVisible])return;
 double idle=CGEventSourceSecondsSinceLastEventType(kCGEventSourceStateCombinedSessionState,kCGAnyInputEventType);
 if(!isfinite(idle)||idle<0||idle>31536000)idle=0;
 if(extras(t,idle))return;
 if(idle>100)nextBreak=t+2700;
 if(action==Phone){
  if(idle<1.6&&t>phoneCheck){play(Caught,-1,2.7,0);speak(saying(1),0);nextRun=t+26;manualUntil=t+8;phoneCheck=t+18;}
  else if(idle>137){play(Nap,-1,0,0);autoWake=0;}
  return;
 }
 if(action==Nap){
  if((autoWake>0&&t>=autoWake)||(autoWake==0&&idle<2.4)){play(Hello,Back,2.3,0);nextRun=t+30;nextComment=t+18;manualUntil=t+7;}
  return;
 }
 if(action!=Calm||t<manualUntil)return;
 if(enabled[2]&&idle>135){play(Nap,-1,0,0);autoWake=0;return;}
 if(enabled[2]&&idle>42&&t>phoneCheck){phoneOut();return;}
 if(pending>=0&&t>=fireAfter&&t>wordsUntil){
  int app=pending;
  BOOL promo=allowAd(enabled[3],enabled[0],app,today(),(int)[prefs integerForKey:@"lastPromo"]);
  if(t>=expiresAt||!enabled[1])pending=-1;
  else if(promo||t>=nextComment){
   pending=-1;nextComment=t+between(17,34);nextThought=t+between(155,300);
   if(promo)word();
   else if(app==17||app==18)play(Music,app,7,0);
   else if(app==0){time_t raw=time(NULL);int hour=localtime(&raw)->tm_hour;
    if(hour<6||hour>22){play(Coffee,-1,6,0);speak(@"Ночная смена? Я заварил чай. Ты только не до утра.",0);}
    else play(Adjust,app,2.4,0);}
   else play(app==Busy?Shy:Look,app,3.3,0);
   return;
  }
 }
 if(wordsUntil>t||pending>=0)return;
 if(enabled[4]&&t>=nextBreak){play(Coffee,Break,6.5,0);nextBreak=t+2700;return;}
 if(!enabled[2])return;
 if(t>=nextHungry){play(Ask,Hungry,11,2);nextHungry=t+between(1240,2240);return;}
 if(t>nextEdge&&windowEnabled&&enabled[1]&&!reduce){
   jumpWindow(NO);if(action==Leap)return;
 }
 if(t>=nextRun){
   int span=movementSpan(personality);nextRun=t+(pace==2?between(12,24):pace==1?between(span/2,span+14):between(75,125));
   int choice=(int)between(1,12);
   if(choice==10&&!reduce)fetchBall();
   else if(choice==9){play(Coffee,-1,4.5,0);speak(saying(4),0);}
   else if(choice<=(personality==1?3:1))prank();
   else if(choice==3||(personality==2&&choice<7)||energy<24){play(Nap,Sleepy,0,4);autoWake=t+between(25,48);}
   else if(reduce)play(Adjust,-1,1.3,0);
   else if(choice==4&&maxY()-y>size*.4)jumpStart(NO);
   else if(choice==5)play(Music,-1,5,0);
   else stroll();
   return;
 }
 if(t>=nextThought){play(Hello,-1,2.5,0);speak(arc4random_uniform(2)?comment():pick(Kind),0);nextThought=t+between(200,425);return;}
 if(t>nextGesture){nextGesture=t+between(13,25);int k=arc4random_uniform(5);play(k==0?Yawn:k<=2?Adjust:Look,-1,k==0?1.95:1.55,0);}
}
static void step(void){
 double t=now(),dt=t-lastClock;lastClock=t;if(iconBusy||choosing)return;
 if(restoreAt>0&&t>=restoreAt)undoIcon(NO);
 if(hidden){focusUpdate(t);return;}if(held)return;
 if(dt>8&&!sleepingByHand&&!meeting&&!calmSession()){hush();play(Hello,Back,3,0);nextRun=t+40;nextBreak=t+2700;nextThought=t+250;manualUntil=t+9;}
 if(wordsUntil>0){
   if(t>=wordsUntil)hush();
   else if(!reduce)[speech setAlphaValue:limit(fmin((t-lastAnnouncement)*6,(wordsUntil-t)*3),0,1)];
 }
 if(t>nextScan){nextScan=t+.74;if(style==7)activeHat=today()%6+1;
   NSRect r=workFor(P(x+size/2,y+size/2));
   if(action!=Run&&(r.origin.x!=screen.origin.x||r.origin.y!=screen.origin.y||r.size.width!=screen.size.width||r.size.height!=screen.size.height)){
     screen=r;keep();[panel setFrameOrigin:P(x,y)];if(wordsUntil)bubblePosition();
   }
   observe(t);
 }
 age=t-stamp;
 if(physics(t,dt))return;
 if(action==Run){
   if(afterRun==Ball&&chaseUntil==0)toss(t);
   if(chaseUntil>0){
     NSPoint m=[NSEvent mouseLocation];
     double dx=limit(m.x-size*.5,screen.origin.x,maxX())-x;
     double dy=limit(m.y-size*.5,screen.origin.y,maxY())-y;
     double d=hypot(dx,dy);
     if([NSEvent pressedMouseButtons]){rest();return;}
     if(t>chaseUntil||d<size*.83||reduce){
       chaseUntil=0;nextRun=t+22;play(Hello,Mouse,2.4,0);return;
     }
     double h=limit(dt,0,.04),k=1-exp(-h*12);
     double speed=fmin(size*4.2, d*5.);
     chaseVX+=(dx/d*speed-chaseVX)*k;chaseVY+=(dy/d*speed-chaseVY)*k;
     x+=chaseVX*h;y+=chaseVY*h;keep();
     if(fabs(chaseVX)>12)flip=chaseVX>0;
     distanceTraveled+=hypot(chaseVX,chaseVY)*h;frame=leg(distanceTraveled,size);
     [panel setFrameOrigin:P(round(x),round(y))];[[panel contentView]setNeedsDisplay:YES];return;
   }
   if(t>=until||trip<=0){arrived();return;}
   double p=travel(age/trip);x=movementStartX+(destX-movementStartX)*p;y=movementStartY+(destY-movementStartY)*ease(p);
   distanceTraveled=hypot(x-movementStartX,y-movementStartY);
   frame=leg(distanceTraveled,size);
   double bounce=size*.012*pow(sin(distanceTraveled/size*M_PI/.94),2);
   [panel setFrameOrigin:P(round(x),round(y+bounce))];[[panel contentView]setNeedsDisplay:YES];return;
 }
 if(until>stamp&&t>=until){if(action==Phone){play(Caught,-1,2.4,0);speak(saying(1),0);}else rest();age=0;}
 if(t>=nextBlink){blinkEnd=t+.15;nextBlink=t+between(3,7);}
 BOOL lookAtPointer=NO;
 if(action==Calm&&!meeting&&!calmSession()&&enabled[2]&&![settings isVisible]&&![house isVisible]){
   NSPoint m=[NSEvent mouseLocation];double d=hypot(m.x-(x+size*.5),m.y-(y+size*.57));
   if(d>size*.5&&d<size*2.2&&m.y>y+size*.62){peekEnd=t+.46;flip=m.x>x+size*.5;}
   lookAtPointer=t<peekEnd;
   if(!lookAtPointer)flip=NO;
   if(d<size*.46&&t>=nearUntil&&!wordsUntil&&t>=manualUntil&&pending<0&&enabled[5]){nearUntil=t+60;stroll();return;}
 }
 int nf=lookAtPointer?2:actFrame((int)action,age,t<blinkEnd);
 if(action==Nap)nf=age<.85?25:age<1.16?1:39;
 if(reduce&&action==Nap)nf=39;
 if(nf!=frame||(!reduce&&(action==Nap||action==Hello||action==Eat||action==Music||action==Coffee))||lookAtPointer){
  frame=nf;[[panel contentView] setNeedsDisplay:YES];
 }
}
static NSPanel *overlay(NSRect r,NSView *v){
 NSPanel *p=[[Floating alloc] initWithContentRect:r styleMask:NSWindowStyleMaskBorderless|NSWindowStyleMaskNonactivatingPanel backing:NSBackingStoreBuffered defer:NO];
 [p setOpaque:NO];[p setHasShadow:NO];[p setBackgroundColor:[NSColor clearColor]];
 [p setReleasedWhenClosed:NO];[p setHidesOnDeactivate:NO];[p setBecomesKeyOnlyIfNeeded:YES];
 [p setLevel:25];[p setAnimationBehavior:2];
 [p setCollectionBehavior:NSWindowCollectionBehaviorStationary|NSWindowCollectionBehaviorCanJoinAllSpaces|NSWindowCollectionBehaviorIgnoresCycle|NSWindowCollectionBehaviorFullScreenAuxiliary];
 [p setContentView:v];return p;
}
static NSTextField *label(NSView *v,NSString *s,NSRect rect,double pts,double weight,NSColor *color){
 NSTextField *l=[NSTextField wrappingLabelWithString:s];[l setFont:font(pts,weight)];[l setTextColor:color];[l setFrame:rect];[l setSelectable:NO];[l setEditable:NO];[v addSubview:l];return l;
}
static NSButton *control(NSView *v,NSString *s,NSRect r,SEL actionSel,BOOL check){
 NSButton *b=[[NSButton alloc]initWithFrame:r];
 if(check)[b setButtonType:NSButtonTypeSwitch];else [b setBezelStyle:NSBezelStyleRounded];
 [b setTitle:s];[b setTarget:buddy];[b setAction:actionSel];[v addSubview:b];return b;
}
static void editMenu(void){
 NSMenu *bar=[[NSMenu alloc]initWithTitle:@"Главное меню"];
 NSMenuItem *applicationItem=[[NSMenuItem alloc]initWithTitle:@"Стади" action:NULL keyEquivalent:@""];[bar addItem:applicationItem];[applicationItem setSubmenu:[[NSMenu alloc]initWithTitle:@"Стади"]];
 NSMenuItem *root=[[NSMenuItem alloc]initWithTitle:@"Правка" action:NULL keyEquivalent:@""];
 NSMenu *m=[[NSMenu alloc]initWithTitle:@"Правка"];[bar addItem:root];[root setSubmenu:m];
 NSString *names[]={@"Вырезать",@"Копировать",@"Вставить",@"Выбрать все"};NSString *hot[]={@"x",@"c",@"v",@"a"};
 SEL sel[]={@selector(cut:),@selector(copy:),@selector(paste:),@selector(selectAll:)};
 for(int i=0;i<4;i++)[m addItem:[[NSMenuItem alloc]initWithTitle:names[i] action:sel[i] keyEquivalent:hot[i]]];
 [[NSApplication sharedApplication]setMainMenu:bar];
}
static void menuEntry(NSString *title,SEL sel){
 NSMenuItem *it=[[NSMenuItem alloc]initWithTitle:title action:sel keyEquivalent:@""];[it setTarget:buddy];[menu addItem:it];
}
static void line(void){[menu addItem:[NSMenuItem separatorItem]];}
static void makeMenu(void);
@interface Card:NSView @end
@implementation Card
-(void)drawRect:(NSRect)b{
 pill([self bounds],0,0xf8f5f0,1);
 pill(R(16,497,448,112),20,0x2d2523,1);
 [img[0]drawInRect:R(340,502,85,103) fromRect:R(106,517,395,499) operation:NSCompositingOperationSourceOver fraction:1];
 pill(R(16,170,448,314),17,0xffffff,1);
 pill(R(16,59,448,99),17,0xffffff,1);
}
@end
#import "Studio.h"
static void prepareSettings(void);
static void reveal(void){
 BOOL oldHidden=hidden;hidden=NO;if(oldHidden)makeMenu();[panel orderFrontRegardless];schedule(.085);lastClock=now();manualUntil=lastClock+8;
}
#import "Controls.h"
@interface Buddy:NSObject<NSApplicationDelegate>
-(void)tick:(NSTimer*)sender;
@end
@implementation Buddy
-(void)extra:(NSMenuItem*)s{featureCommand((int)[s tag]);}
-(void)applicationWillTerminate:(NSNotification*)n{undoIcon(NO);persist();}
-(void)tick:(NSTimer*)sender{@autoreleasepool{step();}}
-(void)hello:(id)s{reveal();petStroke();}
-(void)jump:(id)s{reveal();jumpStart(NO);}
-(void)ledge:(id)s{reveal();if(action==Perch)tumble(NO);else jumpWindow(YES);}
-(void)apple:(id)s{reveal();treat(AppleBite);}
-(void)pizza:(id)s{reveal();treat(Pizza);}
-(void)greens:(id)s{reveal();treat(Greens);}
-(void)ball:(id)s{[house orderOut:nil];reveal();fetchBall();}
-(void)home:(id)s{reveal();if(action!=Nap){hush();rest();}denShow();}
-(void)music:(id)s{reveal();play(Music,-1,8,0);}
-(void)coffee:(id)s{reveal();play(Coffee,-1,7,0);speak(saying(4),0);}
-(void)phone:(id)s{[house orderOut:nil];reveal();phoneOut();until=stamp+5;phoneCheck=now()+2;}
-(void)focus:(id)s{
 reveal();hush();pending=-1;
 if(calmSession()){focusEnd=0;[[status button]setTitle:@"🐾"];rest();}
 else {focusEnd=now()+1500;play(Music,-1,5,0);speak(saying(6),0);focusUpdate(now());}
 makeMenu();
}
-(void)feed:(id)s{reveal();eat();}
-(void)ask:(id)s{reveal();play(Ask,Hungry,11,2);}
-(void)come:(id)s{
 reveal();NSPoint target=[NSEvent mouseLocation];screen=workFor(target);
 double xx=limit(target.x-size*.55,screen.origin.x+8,maxX()-8);
 if(x<screen.origin.x||x>maxX()||y<screen.origin.y||y>maxY()){x=xx;y=screen.origin.y+5;}
 patrol(xx,screen.origin.y+5,Hello,Pet);
}
-(void)go:(id)s{reveal();stroll();}
-(void)chase:(id)s{
 reveal();chaseMouse();
}
-(void)steal:(id)s{reveal();prank();}
-(void)nap:(id)s{
 reveal();if(sleepingByHand)play(Hello,Back,3,0);
 else {play(Nap,Sleepy,0,4);sleepingByHand=YES;autoWake=0;}
 makeMenu();
}
-(void)promoTest:(id)s{reveal();if(enabled[3]&&enabled[0])word();else play(Look,0,3,0);}
-(void)openSite:(id)s{visitSite();}
-(void)hideMe:(id)s{
 if(!hidden){[house orderOut:nil];hidden=YES;hush();rest();[panel orderOut:nil];schedule(1);}
 else {reveal();play(Hello,Back,2.5,0);}
 makeMenu();
}
-(void)quit:(id)sender{persist();[[NSApplication sharedApplication]terminate:nil];}
-(void)save:(id)sender{
 personality=(int)[nature indexOfSelectedItem];[prefs setInteger:personality forKey:@"character"];
 windowEnabled=[ledgeToggle state]==1;[prefs setBool:windowEnabled forKey:@"windows"];
 for(int i=0;i<6;i++){enabled[i]=[checks[i] state]==NSControlStateValueOn;[prefs setBool:enabled[i] forKey:keys[i]];}
 sizeIndex=(int)[chooser indexOfSelectedItem];[prefs setInteger:sizeIndex forKey:@"scale"];
 double old=size;size=sizes[sizeIndex];x+=(old-size)*.5;keep();
 [panel setFrame:R(round(x),round(y),size,size) display:YES];
 [[panel contentView] setFrame:R(0,0,size,size)];
 [panel setIgnoresMouseEvents:enabled[5]];[speech setIgnoresMouseEvents:enabled[5]];
 previousApp=nil;pending=-1;nextComment=now()+14;nextRun=now()+35;nextBreak=now()+2700;
 [settings orderOut:nil];hush();reveal();rest();remember();makeMenu();
}
-(void)options:(id)sender{
 [house orderOut:nil];if(!settings)prepareSettings();
 [nature selectItemAtIndex:personality];[ledgeToggle setState:windowEnabled];
 for(int i=0;i<6;i++)[checks[i] setState:enabled[i]?1:0];[chooser selectItemAtIndex:sizeIndex];
 [[NSApplication sharedApplication]activateIgnoringOtherApps:YES];[settings makeKeyAndOrderFront:nil];
}
-(BOOL)applicationShouldHandleReopen:(NSApplication*)app hasVisibleWindows:(BOOL)flag{[self options:nil];return YES;}
-(void)applicationDidFinishLaunching:(NSNotification*)n{
 prefs=[NSUserDefaults standardUserDefaults];
 for(int i=0;i<6;i++)enabled[i]=[prefs objectForKey:keys[i]]?[prefs boolForKey:keys[i]]:(i!=5);
 for(int i=0;i<groupCount;i++)lastLine[i]=-1;
 sizeIndex=[prefs objectForKey:@"scale"]?(int)limit([prefs integerForKey:@"scale"],0,3):1;size=sizes[sizeIndex];
 setupWorld();setupExtras();
 hoodie=(int)limit([prefs integerForKey:@"hoodie"],0,4);dress();
 editMenu();status=[[NSStatusBar systemStatusBar]statusItemWithLength:-1.0];[[status button]setTitle:@"🐾"];[[status button]setToolTip:@"Стади • Меню и настройки"];makeMenu();
 screen=workFor([NSEvent mouseLocation]);x=maxX()-66;y=screen.origin.y+5;
 if([prefs objectForKey:@"homeX"]){x=[prefs doubleForKey:@"homeX"];y=[prefs doubleForKey:@"homeY"];screen=workFor(P(x+size*.5,y+size*.5));}
 keep();
 panel=overlay(R(x,y,size,size),[[PetView alloc]initWithFrame:R(0,0,size,size)]);
 toy=overlay(R(0,0,22,22),[[BounceToy alloc]initWithFrame:R(0,0,22,22)]);[toy setIgnoresMouseEvents:YES];[toy setLevel:26];
 WordBalloon *v=[[WordBalloon alloc]initWithFrame:R(0,0,280,116)];
 speech=overlay(R(x,y,280,116),v);[speech setHasShadow:YES];[speech setLevel:26];
 phrase=label(v,@"",R(14,33,235,68),13,NSFontWeightMedium,rgb(0x32261e,1));
 answer=label(v,@"",R(14,16,250,18),11,NSFontWeightSemibold,rgb(0xb4480c,1));
 [panel setIgnoresMouseEvents:enabled[5]];[speech setIgnoresMouseEvents:enabled[5]];
 double t=now();lastClock=t;nextRun=t+12;nextBlink=t+4;nextHungry=t+between(230,480);
 if([prefs doubleForKey:@"lastCookie"]>time(NULL)-1200)nextHungry=t+1230;
 nextBreak=t+2700;nextThought=t+between(140,285);nextComment=t+7;nearUntil=t+12;
 [panel orderFrontRegardless];play(Hello,-1,3,0);manualUntil=t+7;
 speak([prefs boolForKey:@"met"]?@"Загляни в гардероб под лапкой 🐾. А мышку я уже заметил!":@"Я Стади! Перетащи меня мышкой. Мое меню за лапкой наверху.",0);
 [prefs setBool:YES forKey:@"met"];
}
@end


static void schedule(double seconds){
 if(timer&&cadence==seconds)return;
 [timer invalidate];cadence=seconds;
 timer=[NSTimer timerWithTimeInterval:seconds target:buddy selector:@selector(tick:) userInfo:nil repeats:YES];
 [timer setTolerance:seconds*.08];[[NSRunLoop mainRunLoop]addTimer:timer forMode:NSRunLoopCommonModes];
}
static void makeMenu(void){
 menu=[[NSMenu alloc]initWithTitle:@"Стади"];
 menuEntry(@"🏠  Домик Стади",@selector(home:));
 menuEntry(hidden?@"Показать Стади":@"Спрятать Стади",@selector(hideMe:));
 extraMenu();line();menuEntry(@"Позвать на этот экран",@selector(come:));
 menuEntry(@"Погладить",@selector(hello:));
 menuEntry(@"Угостить печенькой",@selector(feed:));
 menuEntry(sleepingByHand?@"Разбудить":@"Уложить спать",@selector(nap:));
 line();menuEntry(@"Бросить мяч",@selector(ball:));
 menuEntry(@"Запрыгнуть на окно / спрыгнуть",@selector(ledge:));menuEntry(@"Подпрыгнуть",@selector(jump:));
 menuEntry(@"Пробежаться",@selector(go:));menuEntry(@"Догнать курсор",@selector(chase:));menuEntry(@"Стащить игрушечную папку",@selector(steal:));menuEntry(@"Показать миску",@selector(ask:));
 menuEntry(@"Подсмотреть за Стади",@selector(phone:));
 menuEntry(@"Принести кофе",@selector(coffee:));menuEntry(@"Потанцевать",@selector(music:));
 line();menuEntry(calmSession()?@"Остановить таймер":@"Фокус на 25 минут",@selector(focus:));
 if(enabled[3]&&enabled[0])menuEntry(@"Разыграть сценку с Word",@selector(promoTest:));
 line();menuEntry(@"Настройки…",@selector(options:));
 menuEntry(@"StudyHelper24  ↗",@selector(openSite:));line();menuEntry(@"Завершить Стади",@selector(quit:));
 [status setMenu:menu];
}
static void prepareSettings(void){
 NSColor *dark=rgb(0x302826,1), *sub=rgb(0x796c65,1);
 settings=[[NSWindow alloc]initWithContentRect:R(0,0,480,625) styleMask:NSWindowStyleMaskTitled|NSWindowStyleMaskClosable backing:NSBackingStoreBuffered defer:NO];
 [settings setAppearance:[NSAppearance appearanceNamed:NSAppearanceNameAqua]];
 [settings setReleasedWhenClosed:NO];[settings setTitle:@"Настройки Стади"];[settings center];
 Card *v=[[Card alloc]initWithFrame:R(0,0,480,625)];[settings setContentView:v];
 label(v,@"Стади",R(37,545,246,47),31,NSFontWeightBold,rgb(0xffffff,1));
 label(v,@"Твой енот на рабочем столе",R(39,520,281,23),14,NSFontWeightMedium,rgb(0xffc185,1));
 label(v,@"Размер енота",R(34,443,175,24),15,NSFontWeightSemibold,dark);
 chooser=[[NSPopUpButton alloc]initWithFrame:R(246,441,201,29) pullsDown:NO];
 for(int i=0;i<4;i++)[chooser addItemWithTitle:[NSString stringWithFormat:@"%@  ·  %d пт",i==0?@"Мини":i==1?@"Маленький":i==2?@"Средний":@"Крупный",sizes[i]]];
 [v addSubview:chooser];
 label(v,@"Характер",R(34,412,175,24),15,NSFontWeightSemibold,dark);
 nature=[[NSPopUpButton alloc]initWithFrame:R(246,409,201,29) pullsDown:NO];
 for(int i=0;i<5;i++)[nature addItemWithTitle:str(moods[i])];[v addSubview:nature];
 ledgeToggle=control(v,@"Садиться на окна",R(33,205,413,25),NULL,YES);
 NSString *titles[]={@"Показывать реплики",@"Реагировать на активное приложение",@"Бегать, просить еду и засыпать самостоятельно",@"Упоминать StudyHelper24 в Word раз в день",@"Напоминать об отдыхе каждые 45 минут",@"Пропускать клики на окна под енотом"};
 for(int i=0;i<6;i++){
   checks[i]=control(v,titles[i],R(33,379-i*29,413,25),NULL,YES);
 }
 label(v,@"В режиме пропуска кликов используй меню 🐾 в строке Mac.",R(35,177,407,20),11,0,sub);
 label(v,@"Игры и реплики",R(33,124,385,25),15,NSFontWeightSemibold,dark);
 label(v,@"В меню 🐾 можно выбрать шапку, частоту игр и факты.",R(34,97,414,23),13,0,sub);
 label(v,@"Для игры со значками и чтения текста сначала выбери файлы.",R(34,73,420,22),12,0,sub);
 control(v,@"Сохранить",R(325,12,134,34),@selector(save:),NO);
}
int main(void){
 @autoreleasepool{
   NSApplication *app=[NSApplication sharedApplication];
   [app setActivationPolicy:NSApplicationActivationPolicyAccessory];
   buddy=[Buddy new];[app setDelegate:buddy];[app run];
 }
 return 0;
}
