@interface BounceToy:NSView @end
@implementation BounceToy
-(BOOL)isOpaque{return NO;}
-(void)drawRect:(NSRect)r{
 dot(R(1,1,20,20),0xb74712,1);dot(R(2,3,18,18),0xff8a19,1);dot(R(5,13,6,5),0xffdd85,1);
 NSBezierPath *a=[NSBezierPath bezierPathWithOvalInRect:R(3,5,16,12)];[rgb(0xffefd0,.8)setStroke];[a setLineWidth:1.3];[a stroke];
}
@end
static void wordsLeft(NSString *s,double x0,double y0,double sz,int color,double wt){
 [s drawAtPoint:P(x0,y0) withAttributes:@{NSForegroundColorAttributeName:rgb(color,1),NSFontAttributeName:font(sz,wt)}];
}
@interface Den:NSView @end
@implementation Den
-(void)drawRect:(NSRect)r{
 pill([self bounds],0,0xf8f4ec,1);
 pill(R(16,310,458,198),21,0x332a28,1);
 wordsLeft(@"Домик Стади",35,450,27,0xfffcf4,.35);
 wordsLeft([NSString stringWithFormat:@"Дней вместе  ·  %d",friendDays],37,419,14,0xffc080,.24);
 wordsLeft([NSString stringWithFormat:@"Характер  ·  %@",str(moods[personality])],37,396,14,0xffc080,.24);
 wordsLeft([NSString stringWithFormat:@"Игр  %d    •    Угощений  %d",playCount,snacks],37,348,13,0xffeee0,.23);
 wordsLeft([NSString stringWithFormat:@"Поглаживаний  %d",strokes],37,328,13,0xffeee0,.23);
 pill(R(292,374,143,116),12,0x745144,1);
 pill(R(297,379,133,106),8,0x263957,1);
 dot(R(378,441,30,30),0xffd798,1);
 dot(R(388,446,26,26),0x263957,1);
 for(int j=0;j<13;j++)dot(R(306+(j*19)%110,389+(j*17)%84,2,2),0xffdda8,.85);
 pill(R(358,374,5,113),1,0x725244,1);pill(R(292,426,141,5),1,0x725244,1);
 pill(R(278,326,170,41),17,0xb45631,1);pill(R(265,318,195,26),13,0xff9a54,1);
 int f=frame>=0&&frame<42?frame:0;
 const int *z=atlas[f];double h=134*z[3]/525.,w=134*z[2]/525.;
 [img[f/6]drawInRect:R(360-w*.5,333,w,h) fromRect:R(z[0],1024-z[1]-z[3],z[2],z[3]) operation:NSCompositingOperationSourceOver fraction:1];
 NSString *titles[]={@"Сытость",@"Энергия",@"Настроение",@"Привязанность"};
 int colors[]={0xe88e36,0x5eaa85,0x9875c1,0xe27573};double vals[]={fullness,energy,joy,bond};
 for(int i=0;i<4;i++){double a=16+234*(i%2),b=230-75*(i/2);
  pill(R(a,b,224,67),13,0xffffff,1);wordsLeft(titles[i],a+14,b+33,14,0x352926,.27);
  wordsLeft([NSString stringWithFormat:@"%d%%",(int)round(vals[i])],a+166,b+33,13,0x695447,.22);
  pill(R(a+15,b+15,194,8),4,0xf2eae4,1);pill(R(a+15,b+15,1.94*vals[i],8),4,colors[i],1);
 }
 wordsLeft(@"Угости енота",23,117,16,0x352926,.31);
 wordsLeft(@"Угощения и игры бесплатны",23,17,12,0x806958,.2);
}
@end
static void denShow(void){
 if(!house){
  house=[[NSWindow alloc]initWithContentRect:R(0,0,490,524) styleMask:NSWindowStyleMaskTitled|NSWindowStyleMaskClosable backing:NSBackingStoreBuffered defer:NO];
  [house setAppearance:[NSAppearance appearanceNamed:NSAppearanceNameAqua]];[house setReleasedWhenClosed:NO];[house setTitle:@"Стади  •  Домик"];[house center];
  Den *v=[[Den alloc]initWithFrame:R(0,0,490,524)];[house setContentView:v];
  NSString *food[]={@"🍪 Печенье",@"🍎 Яблоко",@"🍕 Пицца",@"🥦 Брокколи"};
  SEL selectors[]={@selector(feed:),@selector(apple:),@selector(pizza:),@selector(greens:)};
  for(int i=0;i<4;i++)control(v,food[i],R(14+115*i,76,116,34),selectors[i],NO);
  control(v,@"Погладить",R(14,41,138,33),@selector(hello:),NO);
  control(v,@"Бросить мяч",R(153,41,150,33),@selector(ball:),NO);
  control(v,@"Настройки",R(321,41,154,33),@selector(options:),NO);
 }
 [[NSApplication sharedApplication]activateIgnoringOtherApps:YES];[house makeKeyAndOrderFront:nil];
}
