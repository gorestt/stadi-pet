// Window geometry is read locally only when requested. No window titles or images are used.
static unsigned perchID;
static double nextEdge,edgeTX,edgeTY,edgeCheck,flight,airX,airY,seatFraction;
static BOOL windowEnabled,windowLost;
static double lastMeter=0,nextPersist,phoneCheck,nextGesture,ballStart,ballSource,ballTarget;
static int personality,friendDays,snacks,strokes,playCount,lastActivity[11],animationClicks;
static double fullness=80,energy=95,joy=86,bond=12,lastPat;
static NSPopUpButton *nature;
static NSButton *ledgeToggle;
static NSWindow *house;
static BOOL calmSession(void){return focusEnd>now();}
static NSString *saying(int group){
 int j=(lastActivity[group]+1+arc4random_uniform(3))%4;lastActivity[group]=j;
 return str(activities[group][j]);
}
static NSString *comment(void){
 static int previous=-1;int j=(previous+1+arc4random_uniform(5))%6;previous=j;
 return str(characterWords[personality][j]);
}
static void persist(void){
 [prefs setInteger:strokes forKey:@"pets"];[prefs setInteger:snacks forKey:@"meals"];[prefs setInteger:playCount forKey:@"games"];
 [prefs setDouble:fullness forKey:@"full"];[prefs setDouble:energy forKey:@"energy"];[prefs setDouble:joy forKey:@"joy"];[prefs setDouble:bond forKey:@"bond"];
}
static void setupWorld(void){
 personality=limit([prefs integerForKey:@"character"],0,4);
 windowEnabled=![prefs objectForKey:@"windows"]||[prefs boolForKey:@"windows"];
 int day=today();friendDays=[prefs integerForKey:@"days"];
 if(day!=[prefs integerForKey:@"day"]){friendDays++;[prefs setInteger:day forKey:@"day"];[prefs setInteger:friendDays forKey:@"days"];}
 strokes=[prefs integerForKey:@"pets"];snacks=[prefs integerForKey:@"meals"];playCount=[prefs integerForKey:@"games"];
 if([prefs objectForKey:@"full"]){
  fullness=limit([prefs doubleForKey:@"full"],38,100);energy=limit([prefs doubleForKey:@"energy"]+12,55,100);
  joy=limit([prefs doubleForKey:@"joy"],52,100);bond=limit([prefs doubleForKey:@"bond"],0,100);
 }
 lastMeter=now();nextEdge=lastMeter+24;nextGesture=lastMeter+9;phoneCheck=lastMeter+14;nextPersist=lastMeter+60;
}
static void updateCare(double t){
 double dt=limit(t-lastMeter,0,2);lastMeter=t;
 fullness=appetite(fullness,dt);energy=cappedEnergy(energy,dt,action==Nap);
 joy=limit(joy-dt*.003,28,100);
 if(t>nextPersist){nextPersist=t+60;persist();}
 if([house isVisible])[[house contentView]setNeedsDisplay:YES];
}
static void score(double fun,double plus){
 joy=limit(joy+fun,0,100);bond=limit(bond+plus,0,100);persist();
}
static BOOL edgeFor(unsigned match){
 if(!windowEnabled||!enabled[1])return NO;
 NSRunningApplication *app=[[NSWorkspace sharedWorkspace]frontmostApplication];
 int pid=[app processIdentifier];if(pid<=0||pid==getpid())return NO;
 NSArray *list=CFBridgingRelease(CGWindowListCopyWindowInfo(kCGWindowListOptionOnScreenOnly|kCGWindowListExcludeDesktopElements,kCGNullWindowID));
 NSArray *displays=[NSScreen screens];if(![displays count])return NO;
 double mainHeight=[(NSScreen*)[displays objectAtIndex:0]frame].size.height;
 for(NSUInteger i=0;i<[list count];i++){
  NSDictionary *info=[list objectAtIndex:i];
  if([[info objectForKey:(__bridge NSString*)kCGWindowOwnerPID]intValue]!=pid||
     [[info objectForKey:(__bridge NSString*)kCGWindowLayer]intValue]!=0)continue;
  unsigned wid=[[info objectForKey:(__bridge NSString*)kCGWindowNumber]unsignedIntValue];
  if(!wid||(match&&wid!=match))continue;
  NSRect rect;NSDictionary *bounds=[info objectForKey:(__bridge NSString*)kCGWindowBounds];
  if(!bounds||!CGRectMakeWithDictionaryRepresentation((__bridge CFDictionaryRef)bounds,&rect))continue;
  if(rect.size.width<240||rect.size.height<118)continue;
  double left=fmax(rect.origin.x,screen.origin.x),right=fmin(rect.origin.x+rect.size.width,maxX()+size);
  double seat=mainHeight-rect.origin.y-.31*size;
  if(right-left<size+85||seat>maxY()-1||seat<screen.origin.y+8)return NO;
  perchID=wid;
  edgeTX=limit(left+(right-left)*seatFraction-size/2,left+72,right-size-4);edgeTY=seat;
  return YES;
 }
 return NO;
}
static void movePet(void){
 [panel setFrameOrigin:P(round(x),round(y))];[[panel contentView]setNeedsDisplay:YES];
 if(wordsUntil>0)bubblePosition();
}
static void jumpStart(BOOL toWindow){
 windowLost=NO;edgeCheck=0;
 hush();airX=x;airY=y;
 if(!toWindow){perchID=0;edgeTX=x;edgeTY=y;}
 flight=limit(.38+hypot(edgeTX-x,edgeTY-y)/1180.,.42,1.3);
 if(reduce){x=edgeTX;y=edgeTY;play(toWindow?Perch:Hello,-1,toWindow?18:2,0);return;}
 showPose(Leap,flight+.16);frame=18;
}
static void jumpWindow(BOOL requested){
 nextEdge=now()+between(95,150);seatFraction=between(62,85)/100.;
 if(!edgeFor(0)){
  if(requested){
   play(Adjust,-1,1.6,0);
   speak(!enabled[1]?@"Включи реакции на приложения в настройках.":windowEnabled?@"Сдвинь окно чуть ниже. Мне нужен зазор над ним.":@"Включи «Садиться на окна» в настройках.",0);
  }
  return;
 }
 jumpStart(YES);
}
static void tumble(BOOL lost){
 hush();windowLost=lost;perchID=0;airX=x;airY=y;edgeTY=screen.origin.y+4;
 edgeTX=limit(x+(x>screen.origin.x+screen.size.width*.5?-1:1)*size*.75,screen.origin.x,maxX());
 flight=ballisticDrop(airY-edgeTY)/.72;
 if(reduce){x=edgeTX;y=edgeTY;rest();return;}
 showPose(Drop,flight);frame=23;
}
static void land(void){
 int dest=perchID?Perch:Knees;BOOL slipped=windowLost&&action==Drop;
 windowLost=NO;x=edgeTX;y=edgeTY;keep();edgeCheck=0;
 showPose(dest,perchID?between(14,32):.21);movePet();
 if(perchID)speak(saying(2),0);
 else if(slipped)speak(saying(3),0);
}
static BOOL physics(double t,double dt){
 if(action==Leap||action==Drop){
  if(t>=until){land();return YES;}
  if(action==Leap){
   double q=clamp01((age-.16)/flight);
   x=airX+(edgeTX-airX)*ease(q);
   y=perchID?jumpArc(airY,edgeTY,maxY(),q):airY+fmin(maxY()-airY,size*1.04)*4*q*(1-q);
   frame=age<.16?18:q<.64?19:perchID?20:23;
  }else{
   double q=clamp01(age/flight);y=airY+(edgeTY-airY)*landing(q);
   x=airX+(edgeTX-airX)*ease(q);frame=q<.72?23:18;
  }
  movePet();return YES;
 }
 if(action==Perch){
  if(t>=until){tumble(NO);return YES;}
  if(t>=edgeCheck){
   edgeCheck=t+.13;
   if(!edgeFor(perchID)){tumble(YES);return YES;}
  }
  double k=1-exp(-fmin(dt,.065)*32);
  double ox=x,oy=y;x+=(edgeTX-x)*k;y+=(edgeTY-y)*k;
  int f=reduce?21:actFrame(Perch,age,0);
  if(round(x)!=round(ox)||round(y)!=round(oy)||f!=frame){frame=f;movePet();}
  return YES;
 }
 return NO;
}
static void phoneOut(void){play(Phone,-1,0,0);phoneCheck=now()+.5;}
static void treat(int a){
 manualUntil=now()+12;snacks++;fullness=limit(fullness+(a==Greens?6:a==Pizza?38:22),0,100);
 nextHungry=now()+between(1300,2300);[prefs setDouble:time(NULL) forKey:@"lastCookie"];score(a==Greens?-2:8,1.3);
 if(a==Eat)play(Eat,Fed,2.8,0);
 else{play(a,-1,2.8,0);speak(saying(a-AppleBite+8),0);}
}
static void petStroke(void){
 double t=now();animationClicks=t-lastPat<.98?animationClicks+1:1;lastPat=t;strokes++;
 if(animationClicks>=4){play(Shy,-1,2.6,0);speak(saying(0),0);animationClicks=0;return;}
 score(5,.6);play(Hello,-1,2.6,0);speak(arc4random_uniform(2)?comment():pick(Pet),0);
}
static void fetchBall(void){
 playCount++;score(9,1.8);double target=x<screen.origin.x+screen.size.width*.5?maxX()-28:screen.origin.x+28;
 nextRun=now()+35;
 if(reduce){play(Ball,-1,5,0);speak(saying(7),0);return;}
 ballSource=x;ballTarget=target;ballStart=now();
 patrol(target,screen.origin.y+4,Ball,-1);
 trip=fmax(1.38,trip);until=stamp+trip;
 [toy setFrameOrigin:P(x+size*.5,y+size*.5)];[toy orderFrontRegardless];
}
static void toss(double t){
 double p=clamp01((t-ballStart)/1.20),roll=1-pow(1-p,2);
 double xx=ballSource+(ballTarget-ballSource)*roll+size*.5-11;
 double h=limit((movementStartY-screen.origin.y)*(1-roll)+size*throwHeight(p),0,screen.size.height-24);
 [toy setFrameOrigin:P(round(xx),round(screen.origin.y+3+h))];
}
static void focusUpdate(double t){
 if(!focusEnd)return;
 int remaining=(int)ceil(focusEnd-t);
 if(remaining<=0){focusEnd=0;nextBreak=t+2700;nextRun=t+30;[[status button]setTitle:@"🐾"];makeMenu();
  if(!meeting&&!sleepingByHand&&!hidden){play(Coffee,-1,7,0);speak(@"25 минут позади. Давай передохнем! Я принес кружку.",0);}
 }else [[status button]setTitle:[NSString stringWithFormat:@"🐾 %02d:%02d",remaining/60,remaining%60]];
}
