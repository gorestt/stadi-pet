static NSMenu *section(NSString *title){
 NSMenu *sub=[[NSMenu alloc]initWithTitle:title];NSMenuItem *root=[[NSMenuItem alloc]initWithTitle:title action:NULL keyEquivalent:@""];[menu addItem:root];[root setSubmenu:sub];return sub;
}
static void item(NSMenu *sub,NSString *name,int tag,BOOL selected){
 NSMenuItem *i=[[NSMenuItem alloc]initWithTitle:name action:@selector(extra:) keyEquivalent:@""];[i setTarget:buddy];[i setTag:tag];[i setState:selected];[sub addItem:i];
}
static void extraMenu(void){
 NSMenu *a=section(@"Гардероб");NSString *names[]={@"Без шапки",@"Мандариновая шапка",@"Вишневый берет",@"Корона",@"Шапочка выпускника",@"Звездный колпак",@"Новогодний колпак",@"Менять каждый день"};
 for(int i=0;i<8;i++)item(a,names[i],i,style==i);
 [a addItem:[NSMenuItem separatorItem]];
 NSString *colors[]={@"Худи • графит",@"Худи • вишня",@"Худи • изумруд",@"Худи • индиго",@"Худи • сирень"};
 for(int i=0;i<5;i++)item(a,colors[i],30+i,hoodie==i);
 a=section(@"Самостоятельные игры");
 for(int i=0;i<3;i++)item(a,i==0?@"Спокойно":i==1?@"Обычно":@"Непоседа",10+i,pace==i);
 [a addItem:[NSMenuItem separatorItem]];item(a,@"Ловить курсор",13,!noChase);item(a,@"Рассказывать факты",14,!noFacts);item(a,@"Факт сейчас",15,NO);
 a=section(@"Значки на рабочем столе");
 item(a,iconCount()?[NSString stringWithFormat:@"Изменить выбор (%d)…",iconCount()]:@"Выбрать файлы…",20,NO);
 if(iconCount()){item(a,@"Утащить значок сейчас",21,NO);item(a,@"Вернуть значок",22,NO);item(a,@"Забыть все значки",23,NO);}
 a=section(@"Комментарии к тексту");
 item(a,docPath?@"Выбрать другой текст…":@"Выбрать TXT или MD…",24,NO);
 if(docPath)item(a,[NSString stringWithFormat:@"Отключить и забыть «%@»",[docPath lastPathComponent]],25,NO);
}
static void featureCommand(int tag){
 if(choosing||iconBusy)return;
 reveal();
 if(tag>=30&&tag<=34){hoodie=tag-30;[prefs setInteger:hoodie forKey:@"hoodie"];dress();play(Hello,-1,2.4,0);}
 else if(tag<8){
  style=tag;[prefs setInteger:style forKey:@"hat"];activeHat=style==7?today()%6+1:style;
  play(Hello,-1,2.1,0);if(activeHat==4)speak(@"Вот и диплом. Специальность «Прикладное печенье».",0);
 }else if(tag<=12){pace=tag-10;[prefs setInteger:pace forKey:@"pace"];nextRun=now()+10;nextGame=now()+(pace==2?22:pace==1?100:230);}
 else if(tag==13){noChase=!noChase;[prefs setBool:noChase forKey:@"noChase"];if(noChase&&chaseUntil>0)rest();}
 else if(tag==14){noFacts=!noFacts;[prefs setBool:noFacts forKey:@"noFacts"];}
 else if(tag==15)speakFact();
 else if(tag==20||tag==24){hush();rest();chooseFile(tag==20);}
 else if(tag==21){autoOff=NO;beginIcon(YES);}
 else if(tag==22){if(action==Run&&(afterRun==GrabIcon||afterRun==DropIcon))rest();undoIcon(YES);}
 else if(tag==23){forgetIcons();hush();}
 else if(tag==25){forgetDoc();hush();}
 makeMenu();
}
