#import "Local.h"
static int style,pace,activeHat;
static BOOL noChase,noFacts,choosing;
static NSImage *hatSheet,*loot;
static double nextFact,nextGame,nextIcon,nextDoc,nextCommentDoc;
static NSString *docPath,*reaction;
static Mark saved;
static char lastTail[Tail+1];
static int lastTopic=-1;
static void speakFact(void){
 if(!enabled[0])return;
 int order[FactCount],pos=(int)[prefs integerForKey:@"storyIndex"];
 uint32_t seed=(uint32_t)[prefs integerForKey:@"storySeed"];
 if(!seed||pos<0||pos>=FactCount){
   do{seed=arc4random_uniform(0x7ffffffe)+1;permute(order,seed);}while(order[0]+1==[prefs integerForKey:@"storyLast"]);
   [prefs setInteger:seed forKey:@"storySeed"];pos=0;
 }else permute(order,seed);
 int idx=order[pos];[prefs setInteger:idx+1 forKey:@"storyLast"];[prefs setInteger:pos+1 forKey:@"storyIndex"];
 play(Adjust,-1,2.1,0);speak(str(tidbits[idx]),5);wordsUntil=now()+12;nextFact=now()+between(450,940);
}
typedef struct {const char *tokens[6],*one,*two;} Topic;
static const Topic topics[]={
 {{"симб","джек-рассел"},"Симба в тексте? Так, у кого из нас главная роль?","Передай Симбе, что за клавиатурой дежурю я."},
 {{"дедлайн","срочно","не успе","завтра сда","до утра"},"Давай сначала то, без чего нельзя сдать. Красоту потом.","Включим мои 25 минут? Обещаю даже мышку не трогать."},
 {{"устал","нет сил","тяжело","выгор","не могу"},"Я тут. Можно оставить одну строчку на завтра.","Дай глазам паузу. Я пока посторожу последнюю точку."},
 {{"гипотез","выборк","респондент","опрос","анкет"},"В анкете случайно нет двух вопросов в одном? Я так про еду хитрю.","Кого опрашиваем и сколько ответов собрали? Читатель спросит."},
 {{"список лит","источник","doi.org","библиограф","цитир"},"Я бы сверил ссылки в тексте со списком. Там любят прятаться лишние.","Сохрани страницу с цитатой. Потом искать ее дольше, чем печеньку."},
 {{"введен","актуальн","цель работ","предмет исслед"},"А получится в одной фразе объяснить, что ты хочешь выяснить?","Я бы начал с вопроса, на который работа даст ответ."},
 {{"вывод","заключен","подводя итог","результаты показ"},"А какой результат тебя саму удивил? Я бы про него прочитал.","Загляни в начало. На главный вопрос уже есть ответ?"},
 {{"рисунок ","таблица ","диаграмм","график "},"Что заметить на графике в первую очередь? Подскажи читателю.","Я первым делом ищу единицы измерения. В печеньках можно?"},
 {{"презентац","слайд","доклад","защит"},"Давай репетицию вслух. Я сяду в первый ряд.","Если на слайде мелко, я даже в очках не разберу."},
 {{"клиент","заказчик","правки","заказ "},"Я бы выписал, что уже готово и что осталось согласовать.","Сохрани вариант до правок. Пригодится, если попросят вернуть."},
 {{"стади","studyhelper","енот"},"Там про меня? Напиши, что я очень скромный. Крупно.","Надеюсь, по сюжету меня покормят."},
 {{"рецепт","сахар","шоколад","печень","завтрак"},"На дегустацию очередь живая? Я первый.","Что-то вкусное пишешь. У меня аж усы затряслись."},
 {{"поездк","отпуск","билет","чемодан"},"В чемодане осталось место для одного очень компактного енота?","Зарядку в список! У меня есть опыт поездок без нее."},
 {{"бюджет","расход","стоимость","выручк","рубл"},"Разовые и ежемесячные траты лучше держать отдельно. Печенье ежемесячно.","Я бы подписал период рядом с суммой. Через месяц пригодится."},
 {{"задач","список дел","план на","сделать","todo"},"А какое дело можно закрыть за пять минут? С него и начнем.","Какой пункт сегодня самый главный? Я его охраняю."},
 {{"пост ","подписчик","ролик","сценар","реклам"},"С чего начнется ролик? Я могу эффектно упасть в кадр.","Прочитай первую строчку отдельно. Хочется узнать, что дальше?"},
 {{"ошибк","баг ","исправ","error","function "},"Попробуй повторить ошибку на самом маленьком примере.","Когда заработает, запиши, что помогло. Я сам забываю через минуту."},
 {{"поздрав","подарок","праздник","новый год"},"Можно добавить одну шутку, которую поймет только адресат.","Если нужна лента для подарка, я верну. Почти целую."},
 {{"почему","зачем","как же","?"},"Отличный повод записать две версии ответа и проверить обе.","А как бы ты ответила на это подруге за чашкой чая?"}
};
static NSString *respond(NSString *part,int change){
 NSString *low=[part lowercaseString];
 for(int i=0;i<sizeof(topics)/sizeof(*topics);i++)for(int k=0;k<6&&topics[i].tokens[k];k++){
  if([low containsString:str(topics[i].tokens[k])]){
   if(i==lastTopic)return nil;
   lastTopic=i;return str(arc4random_uniform(2)?topics[i].one:topics[i].two);
  }
 }
 lastTopic=-1;
 if(change>400)return @"Вот это рывок! Сохранилась целая порция текста. Я бы перечитал начало.";
 if(change< -150)return @"Стало короче. Самое трудное иногда как раз вычеркнуть лишнее.";
 if([part containsString:@"\n"]&&[part length]>55)return @"Новый абзац уже на месте. Я держу паузу, пока ты думаешь дальше.";
 return nil;
}
static void forgetDoc(void){
 memset(lastTail,0,sizeof lastTail);saved=(Mark){0};reaction=nil;docPath=nil;lastTopic=-1;[prefs removeObjectForKey:@"docPath"];
}
static BOOL watch(NSString *path){
 NSString *suffix=[[path pathExtension] lowercaseString];
 if(!([suffix isEqualToString:@"txt"]||[suffix isEqualToString:@"md"]||[suffix isEqualToString:@"markdown"]))return NO;
 Mark m;char buf[Tail+1];const char *p=[path fileSystemRepresentation];
 if(!markFile(p,&m)||!tailRead(p,m,buf)||!str(buf))return NO;
 forgetDoc();docPath=path;saved=m;strcpy(lastTail,buf);[prefs setObject:path forKey:@"docPath"];nextCommentDoc=now()+2;return YES;
}
static void checkDoc(double t){
 if(!docPath||!enabled[0]||t<nextDoc)return;
 nextDoc=t+2;Mark m;const char *p=[docPath fileSystemRepresentation];
 if(!markFile(p,&m)||sameVersion(saved,m))return;
 char fresh[Tail+1],diff[Tail+1];if(!tailRead(p,m,fresh)||!str(fresh))return;
 off_t shift=(m.size>Tail?m.size-Tail:0)-(saved.size>Tail?saved.size-Tail:0);
 if(deltaText(lastTail,fresh,shift,diff)){
  NSString *reply=respond(str(diff),(int)limit(m.size-saved.size,-999,999));
  if(reply)reaction=reply;
 }
 saved=m;strcpy(lastTail,fresh);
}
// Finder is the sole writer of icon coordinates. There is no file move operation.
enum {GrabIcon=100,DropIcon=101};
static NSString *picked;
static NSPoint homeIcon,newIcon;
static double restoreAt;
static BOOL iconBusy,autoOff;
static NSString *desktop(void){return [NSHomeDirectory() stringByAppendingPathComponent:@"Desktop"];}
static NSString *slot(int n,NSString *tag){return [NSString stringWithFormat:@"icon%d%@",n,tag];}
static BOOL desktopFile(NSString *p,Mark *m){
 return [[p stringByDeletingLastPathComponent] isEqualToString:desktop()]&&validName([[p lastPathComponent] UTF8String])&&markFile([p fileSystemRepresentation],m);
}
static int iconCount(void){return (int)limit([prefs integerForKey:@"icons"],0,8);}
static BOOL allowed(NSString *p){
 Mark m;if(!desktopFile(p,&m))return NO;
 for(int i=0;i<iconCount();i++)if([p isEqualToString:[prefs stringForKey:slot(i,@"Path")]]&&
  m.ino==(ino_t)[prefs integerForKey:slot(i,@"Inode")]&&m.dev==(dev_t)[prefs integerForKey:slot(i,@"Device")])return YES;
 return NO;
}
static BOOL samePt(NSPoint a,NSPoint b){return fabs(a.x-b.x)<=1&&fabs(a.y-b.y)<=1;}
static BOOL finder(NSString *p,NSPoint *point,NSPoint *wanted){
 if(iconBusy||!allowed(p))return NO;
 NSString *cmd=wanted?[NSString stringWithFormat:@"set desktop position of targetIcon to {%d, %d}\n",(int)wanted->x,(int)wanted->y]:@"";
 NSString *source=[NSString stringWithFormat:@"with timeout of 4 seconds\ntell application \"Finder\"\nset targetIcon to item \"%@\" of desktop\n%@set {posX, posY} to desktop position of targetIcon\nreturn {posX as integer, posY as integer}\nend tell\nend timeout",[p lastPathComponent],cmd];
 iconBusy=YES;
 NSAppleScript *script=[[NSAppleScript alloc]initWithSource:source];
 NSAppleEventDescriptor *res=[script executeAndReturnError:NULL];iconBusy=NO;
 if([res numberOfItems]!=2)return NO;
 *point=P([[res descriptorAtIndex:1]int32Value],[[res descriptorAtIndex:2]int32Value]);return YES;
}
static void clearUndo(void){[prefs removeObjectForKey:@"undoPath"];restoreAt=0;}
static void undoIcon(BOOL manual){
 NSString *p=[prefs stringForKey:@"undoPath"];restoreAt=0;
 if(!p)return;
 NSPoint home=P([prefs doubleForKey:@"ix"],[prefs doubleForKey:@"iy"]),last=P([prefs doubleForKey:@"jx"],[prefs doubleForKey:@"jy"]),cur;
 NSString *msg;
 if(!finder(p,&cur,NULL)){msg=@"Не вижу значок. Проверь доступ к Finder и попробуй вернуть его еще раз.";autoOff=YES;}
 else if(!samePt(last,cur)){clearUndo();msg=@"Значок уже сдвинули. Оставлю его там, где он сейчас.";}
 else if(finder(p,&cur,&home)&&samePt(cur,home)){clearUndo();msg=@"Все на месте. Следов лап почти не видно.";}
 else {autoOff=YES;msg=@"Finder не вернул значок. Проверь стопки и сортировку рабочего стола.";}
 if(manual||([prefs stringForKey:@"undoPath"]&&!hidden&&!meeting&&!calmSession()&&!sleepingByHand))speak(msg,0);
}
static double mainH(void){return [[[NSScreen screens]objectAtIndex:0]frame].size.height;}
static void beginIcon(BOOL manual){
 nextIcon=now()+between(280,510);
 if([prefs stringForKey:@"undoPath"]){undoIcon(manual);return;}
 int n=iconCount(),start=n?arc4random_uniform(n):0;picked=nil;
 for(int i=0;i<n;i++){NSString *candidate=[prefs stringForKey:slot((start+i)%n,@"Path")];if(allowed(candidate)){picked=candidate;break;}}
 if(!picked||!finder(picked,&homeIcon,NULL)){
  autoOff=YES;speak(@"Проверь выбранный файл на столе и доступ к Finder в разделе «Автоматизация».",0);return;
 }
 NSRect r=[[[NSScreen screens]objectAtIndex:0]visibleFrame];
 double h=mainH(),left=r.origin.x+70,right=r.origin.x+r.size.width-70,top=h-r.origin.y-r.size.height+65,bottom=h-r.origin.y-82;
 if(homeIcon.x<0||homeIcon.x>r.origin.x+r.size.width+10||homeIcon.y<0||homeIcon.y>h||right-left<260||bottom-top<130){
  autoOff=YES;speak(@"Для игры нужен видимый значок на основном рабочем столе.",0);return;}
 screen=r;keep();newIcon=P(round(limit(homeIcon.x+(homeIcon.x>(left+right)*.5?-220:220),left,right)),round(limit(homeIcon.y+(homeIcon.y>(top+bottom)*.5?-115:115),top,bottom)));
 loot=[[NSWorkspace sharedWorkspace]iconForFile:picked];
 patrol(limit(homeIcon.x-size*.5,r.origin.x,maxX()),limit(h-homeIcon.y-size*.5,r.origin.y,maxY()),GrabIcon,-1);
}
static void iconArrival(void){
 if(afterRun==GrabIcon){
  patrol(limit(newIcon.x-size*.5,screen.origin.x,maxX()),limit(mainH()-newIcon.y-size*.5,screen.origin.y,maxY()),DropIcon,-1);return;
 }
 NSPoint current;rest();loot=nil;
 if(!finder(picked,&current,NULL)||!samePt(current,homeIcon)){speak(@"Значок куда-то делся. Я его не трогал.",0);return;}
 [prefs setDouble:homeIcon.x forKey:@"ix"];[prefs setDouble:homeIcon.y forKey:@"iy"];
 [prefs setDouble:newIcon.x forKey:@"jx"];[prefs setDouble:newIcon.y forKey:@"jy"];[prefs setObject:picked forKey:@"undoPath"];
 BOOL ok=finder(picked,&current,&newIcon);
 if(!ok||samePt(current,homeIcon)){
  if(ok)clearUndo();else restoreAt=now()+10;
  autoOff=YES;speak(@"Finder не подтвердил перенос. Отключи стопки и автосортировку, проверь доступ.",0);return;
 }
 [prefs setDouble:current.x forKey:@"jx"];[prefs setDouble:current.y forKey:@"jy"];
 autoOff=NO;restoreAt=now()+25;play(Shy,-1,2.2,0);speak(@"Я взял значок погулять. Верну через 25 секунд. Честное енотово!",6);
}
static void forgetIcons(void){
 if(action==Run&&(afterRun==GrabIcon||afterRun==DropIcon))rest();
 undoIcon(YES);
 for(int i=0;i<8;i++){[prefs removeObjectForKey:slot(i,@"Path")];[prefs removeObjectForKey:slot(i,@"Inode")];[prefs removeObjectForKey:slot(i,@"Device")];}
 [prefs setInteger:0 forKey:@"icons"];clearUndo();picked=nil;loot=nil;autoOff=NO;
}
static void chooseFile(BOOL icon){
 NSOpenPanel *p=[NSOpenPanel openPanel];[p setCanChooseFiles:YES];[p setCanChooseDirectories:NO];[p setResolvesAliases:NO];[p setAllowsMultipleSelection:icon];
 if(icon)[p setDirectoryURL:[NSURL fileURLWithPath:desktop()]];
 [p setMessage:icon?@"Выбери до 8 обычных файлов прямо на рабочем столе. Стади сможет менять позиции их значков на 25 секунд. Список заменит предыдущий.":@"Один TXT или MD в UTF-8. Стади сравнивает последние 4 КБ после сохранения только на этом Mac. Выбор запомнится."];
 [p setPrompt:@"Разрешить"];choosing=YES;[[NSApplication sharedApplication]activateIgnoringOtherApps:YES];NSInteger ok=[p runModal];choosing=NO;
 if(ok!=1)return;
 NSArray *urls=[p URLs];int n=(int)[urls count];if(!n)return;
 if(icon){
  Mark m[8];if(n>8){speak(@"Выбери не больше восьми значков.",0);return;}
  for(int i=0;i<n;i++)if(!desktopFile([[urls objectAtIndex:i] path],&m[i])){speak(@"Нужны обычные файлы прямо на столе. Без кавычек, двоеточий и ссылок.",0);return;}
  forgetIcons();
  for(int i=0;i<n;i++){
   [prefs setObject:[[urls objectAtIndex:i]path] forKey:slot(i,@"Path")];[prefs setInteger:m[i].ino forKey:slot(i,@"Inode")];[prefs setInteger:m[i].dev forKey:slot(i,@"Device")];}
  [prefs setInteger:n forKey:@"icons"];nextIcon=now()+16;
  speak(@"Загляни на рабочий стол. Когда Finder активен, я могу утащить значок.",0);
 }else{
  BOOL good=watch([[urls objectAtIndex:0]path]);speak(good?@"Готово. Напиши что-нибудь про дедлайн и сохрани текст.":@"Выбери TXT или MD в UTF-8. Предыдущий выбор не изменился.",0);
 }
 makeMenu();
}

static void chaseMouse(void){
 hush();pending=-1;nextRun=now()+23;afterRun=Calm;showPose(Run,9);chaseVX=0;chaseVY=0;chaseUntil=now()+7;
 [panel setIgnoresMouseEvents:YES];nextGame=now()+(pace==0?between(200,340):pace==1?between(105,185):between(48,100));
}
static BOOL extras(double t,double idle){
 checkDoc(t);
 if(action!=Calm||t<manualUntil||wordsUntil>t||idle>40)return NO;
 if(reaction&&enabled[0]&&t>=nextCommentDoc){pending=-1;play(Adjust,-1,2.4,0);speak(reaction,0);reaction=nil;nextCommentDoc=t+38;return YES;}
 if(!enabled[2])return NO;
 if(!autoOff&&iconCount()&&t>=nextIcon&&!reduce&&[[[[NSWorkspace sharedWorkspace]frontmostApplication]bundleIdentifier]isEqualToString:@"com.apple.finder"]){
  pending=-1;beginIcon(NO);return YES;}
 if(!noFacts&&enabled[0]&&t>=nextFact&&pending<0){speakFact();return YES;}
 if(!noChase&&!reduce&&t>nextGame&&pending<0&&![NSEvent pressedMouseButtons]){
  NSPoint m=[NSEvent mouseLocation];
  if(m.x>=screen.origin.x&&m.x<maxX()+size&&m.y>screen.origin.y&&m.y<maxY()+size&&hypot(m.x-x,m.y-y)>size*1.6){
    chaseMouse();return YES;}
  nextGame=t+7;
 }
 return NO;
}
static void setupExtras(void){
 style=(int)limit([prefs integerForKey:@"hat"],0,7);activeHat=style==7?today()%6+1:style;
 hatSheet=[[NSImage alloc]initWithContentsOfFile:[[NSBundle mainBundle]pathForResource:@"Hats" ofType:@"png"]];[hatSheet setSize:NSMakeSize(1536,1024)];
 noChase=[prefs boolForKey:@"noChase"];noFacts=[prefs boolForKey:@"noFacts"];
 pace=[prefs objectForKey:@"pace"]?(int)limit([prefs integerForKey:@"pace"],0,2):2;
 double t=now();nextGame=t+between(23,39);nextFact=t+between(95,180);nextIcon=t+45;
 NSString *path=[prefs stringForKey:@"docPath"];if(path&&!watch(path))forgetDoc();
 if([prefs stringForKey:@"undoPath"])restoreAt=t+3;
}
static void wear(double scale,double dx,double dy){
 static const int hats[][4]={{29,65,457,374},{524,107,487,321},{1039,108,488,326},{14,620,502,296},{529,597,486,338},{1041,590,489,331}};
 // Head centre and lower rim, relative to each trimmed sprite, from its top left.
 static const int anchors[][3]={
 {148,82,210},{148,82,210},{148,83,205},{148,82,210},{148,82,210},{148,82,210},
 {177,87,213},{179,75,211},{151,85,200},{180,87,201},{191,85,210},{0},
 {153,78,185},{121,77,188},{111,78,187},{169,78,186},{126,83,190},{113,82,190},
 {159,80,196},{137,97,145},{91,94,145},{124,82,196},{166,81,191},{200,86,192},
 {148,90,201},{149,88,207},{149,91,209},{148,87,207},{148,94,202},{148,85,207},
 {135,81,185},{119,83,190},{120,80,188},{136,80,186},{122,84,188},{130,84,188},
 {148,91,202},{150,92,198},{188,92,200},{0},{0},{148,86,206}};
 if(!activeHat||!anchors[frame][2])return;
 int h=activeHat-1;const int *src=hats[h],*a=anchors[frame];double width=a[2]*scale*(h==3?1.32:h>=4?1.21:1.04);
 double height=width*src[3]/src[2],cx=dx+a[0]*scale+width*(h>=4?.108:h==3?-.054:0);
 double by=dy+(atlas[frame][3]-a[1])*scale;
 [hatSheet drawInRect:R(cx-width*.5,by,width,height) fromRect:R(src[0],1024-src[1]-src[3],src[2],src[3]) operation:NSCompositingOperationSourceOver fraction:1];
}
