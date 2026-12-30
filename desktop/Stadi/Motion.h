#pragma once
// Shared by the native view and motion preview. All distance values use macOS points.
enum { Leap=Run+1, Perch, Drop, Knees, Adjust, Yawn, Shy, Phone, Caught, Coffee,
       AppleBite, Pizza, Greens, UnderBlanket, Music, Ball, Carry, Sneak };
static double clamp01(double p){return limit(p,0,1);}
static double jumpArc(double from,double to,double maxHeight,double phase){
 double apex=fmin(maxHeight,fmax(from,to)+fabs(to-from)*.10+14);
 apex=fmax(apex,fmax(from,to));double a=sqrt(fmax(0,apex-from)),b=sqrt(fmax(0,apex-to));
 double d=a-(a+b)*clamp01(phase);return apex-d*d;
}
static double ballisticDrop(double height){return limit(sqrt(2*fabs(height)/1980.),.23,1.3);}
static double landing(double p){
 double f=clamp01(p);
 return f<.72?f*f/(.72*.72):1-.039*sin(M_PI*(f-.72)/.28);
}
static double throwHeight(double p){
 p=clamp01(p);
 if(p<.62)return (.5+p*3.85)*(1-p/.62);
 if(p<.88)return .29*4*(p-.62)*(.88-p)/(.26*.26);
 return .067*4*(p-.88)*(1-p)/(.12*.12);
}
static int actFrame(int a,double t,bool blink){
 switch(a){
 case Leap:return t<.16?18:19;
 case Perch:return fmod(t,2.4)<.62?22:21;
 case Drop:return 23;
 case Knees:return 18;
 case Adjust:return t<.09?1:t<.92?24:t<1.08?1:0;
 case Yawn:return t<.32?1:t<1.5?25:1;
 case Shy:return t<1.55?26:t<2?2:24;
 case Phone:return 27;
 case Caught:return t<.87?28:t<1.54?26:24;
 case Coffee:return 29;
 case AppleBite:return t<.18?2:t<1.9?36:1;
 case Pizza:return t<.24?0:t<2.1?37:1;
 case Greens:return t<1.6?38:t<2.2?26:2;
 case UnderBlanket:return 39;
 case Music:return 40;
 case Ball:return 41;
 case Carry:return 8;
 case Sneak:return 2;
 default:return poseFor(a,t,blink);
 }
}
static double cappedEnergy(double v,double elapsed,bool asleep){
 return limit(v+elapsed*(asleep?.16:-.007),12,100);
}
static double appetite(double v,double elapsed){return limit(v-elapsed*.022,10,100);}
static int movementSpan(int personality){return (int[]){46,35,78,24,55}[personality];}
static const char *moods[]={"Ласковый","Вредина","Соня","Непоседа","Ироничный"};
static const char *characterWords[5][6]={
 {"Прислоняйся. Я мягкий.","Я тут на случай, если захочется обнять кого-нибудь.","Я оставил тебе теплое местечко.","Можно сегодня просто побыть рядом?","Есть одна свободная лапка. Тебе.","Носом в ладошку. Вот так."},
 {"Еще одно нажатие, и я переставлю усы.","Я занят. Проверяю, что в твоей миске.","Удобно тебе тут без моего разрешения?","В обмен на печеньку скажу, где папка.","Ладно, можно погладить. Один раз.","Ты меня не видел. Договорились?"},
 {"Мне приснился выходной. И еще один.","План на утро? Доспать до обеда.","Я только одним глазком отдохну.","Обниму, если не придется вставать.","Хочу под плед. Крошки не считаются.","Можно потише нажимать? У меня тут сон."},
 {"На старт! А куда бежим?","Лови хвост! Поздно.","Чур я первый до края экрана.","Пожалуйста, скажи, что мы идем играть!","Вот бы сейчас с разбега на подушку.","А можно еще круг? Маленький."},
 {"Кажется, из нас двоих отдыхать умею только я.","Я занимаюсь очень важным сидением.","Мне бы твою зарплату. Хотя бы печеньками.","Чем дольше смотрю, тем больше уважаю твой кофе.","Хорошо стоим. Почти продуктивно.","Сегодня я работаю украшением."}
};
static const char *activities[][4]={
 {"Не подглядывай!","Усы помялись от смущения.","Я спрятался. Попробуй найти.","За очками меня не видно."},
 {"Я только время посмотрел!","Это не мое. Нашел тут.","Ой! Мы уже работаем?","Мне просто прислали смешную выдру."},
 {"Ух, тут высоко!","Видно весь рабочий стол.","Не закрывай, у меня места в первом ряду!","Я с краешку. Ножки не мешают?"},
 {"Я так и планировал.","Ой! Куда делся мой балкон?","Посадка на все четыре лапы.","Никто не видел, да?"},
 {"Кофе тебе. Я только пенку попробовал.","Сделаем перерыв на один глоток?","Я с кружкой. Где у нас уютно?","Тут твой чай. Осторожно, горячий."},
 {"Очки на нос, усы по ветру.","Так, кто тут у нас?","Вижу. Все еще красавчик.","Протер очки. Все стало чуточку яснее."},
 {"Отвлекаться буду я. Ты пока занимайся.","Двадцать пять минут тишины. Засекаю.","Поработаем вместе. Я тут на подхвате.","Я пока послушаю музыку, а ты сосредоточься."},
 {"Лучший бросок! Еще раз?","Принес. Только не забудь похвалить.","Мячик пойман. Добыча моя!","В следующий раз кидай подальше."},
 {"Пахнет осенью. Хрум!","Вкусное! А червячка ты проверил?","Яблочко себе, хвостик тебе.","А пирог из таких делают?"},
 {"А корочку можно тоже мне?","Сыр тянется до соседнего экрана.","Один треугольник счастья.","Пахнет пятницей!"},
 {"Это маленькое дерево?","Давай посадим его в горшок?","Печенье теперь зеленое?","У нас с брокколи сложные отношения."}
};
