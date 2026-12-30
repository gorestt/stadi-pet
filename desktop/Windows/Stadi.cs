using System;
using System.IO;
using System.Text;
using System.Linq;
using System.Diagnostics;
using System.Text.RegularExpressions;
using System.Collections.Generic;
using System.Drawing;
using System.Drawing.Imaging;
using System.Drawing.Drawing2D;
using System.Windows.Forms;
using System.IO.Compression;
using System.Reflection;
using System.Runtime.InteropServices;
using Microsoft.Win32;

[assembly:AssemblyTitle("Стади")]
[assembly:AssemblyVersion("0.11.0.0")]
[assembly:AssemblyCompany("StudyHelper24")]

class Stadi : Form {
 const string URL="https://studyhelper24.ru/";
 const int Tail=4096;
 const string title="Стади";
 static Random rng=new Random();
 static int R(int a,int b){return rng.Next(a,b+1);}
 static double Clip(double v,double a,double b){return Math.Max(a,Math.Min(b,v));}
 static double Ease(double p){p=Clip(p,0,1);return p*p*(3-2*p);}
 static double Dist(double a,double b){return Math.Sqrt(a*a+b*b);}
 static int Round(double n){return (int)Math.Round(n);}
 static int Day(){return int.Parse(DateTime.Now.ToString("yyyyMMdd"));}
 static string Pick(params string[] a){return a[rng.Next(a.Length)];}
 static RegistryKey prefs=Registry.CurrentUser.CreateSubKey(@"Software\StudyHelper24\Stadi");
 static int Get(string k,int d){object v=prefs.GetValue(k,d);return v is int?(int)v:d;}
 static void Put(string k,object v){prefs.SetValue(k,v);}
 static string Read(string k){return prefs.GetValue(k,"") as string??"";}
 [DllImport("user32.dll")]static extern bool SetProcessDPIAware();
 [DllImport("user32.dll")]static extern IntPtr GetForegroundWindow();
 [DllImport("user32.dll")]static extern uint GetWindowThreadProcessId(IntPtr h,out uint id);
 [DllImport("user32.dll")]static extern bool IsIconic(IntPtr h);
 [DllImport("user32.dll")]static extern bool IsWindowVisible(IntPtr h);
 [StructLayout(LayoutKind.Sequential)]struct Bounds4{public int L,T,R,B;}
 [DllImport("user32.dll")]static extern bool GetWindowRect(IntPtr h,out Bounds4 b);
 [StructLayout(LayoutKind.Sequential)]struct InputAge{public uint cb,tick;}
 [DllImport("user32.dll")]static extern bool GetLastInputInfo(ref InputAge i);
 static double Idle(){InputAge i=new InputAge{cb=8};return GetLastInputInfo(ref i)?unchecked((uint)Environment.TickCount-i.tick)/1000.0:0;}
 [DllImport("user32.dll")]static extern int GetWindowLong(IntPtr h,int i);
 [DllImport("user32.dll")]static extern int SetWindowLong(IntPtr h,int i,int v);
 [StructLayout(LayoutKind.Sequential,Pack=1)]struct Blend{public byte op,flags,alpha,format;}
 [DllImport("user32.dll")]static extern IntPtr GetDC(IntPtr h);
 [DllImport("user32.dll")]static extern int ReleaseDC(IntPtr h,IntPtr dc);
 [DllImport("gdi32.dll")]static extern IntPtr CreateCompatibleDC(IntPtr dc);
 [DllImport("gdi32.dll")]static extern bool DeleteDC(IntPtr dc);
 [DllImport("gdi32.dll")]static extern IntPtr SelectObject(IntPtr dc,IntPtr obj);
 [DllImport("gdi32.dll")]static extern bool DeleteObject(IntPtr obj);
 [DllImport("user32.dll")]static extern bool UpdateLayeredWindow(IntPtr h,IntPtr dc,ref Point dst,ref Size sz,IntPtr src,ref Point zero,int key,ref Blend blend,int flags);
 protected override bool ShowWithoutActivation{get{return true;}}
 protected override CreateParams CreateParams{get{var p=base.CreateParams;p.ExStyle|=0x08080080;return p;}}
 static void PaintLayer(Form f,Bitmap bm,Point target){
  IntPtr dc=GetDC(IntPtr.Zero),mem=CreateCompatibleDC(dc),h=bm.GetHbitmap(Color.FromArgb(0)),prev=SelectObject(mem,h);
  try{var z=Point.Empty;var size=bm.Size;var blend=new Blend{alpha=255,format=1};
   if(!UpdateLayeredWindow(f.Handle,dc,ref target,ref size,mem,ref z,0,ref blend,2))throw new InvalidOperationException("Windows не удалось показать прозрачное окно.");
  }finally{SelectObject(mem,prev);DeleteObject(h);DeleteDC(mem);ReleaseDC(IntPtr.Zero,dc);}
 }
 static Rectangle[] Rects(string s,string label,int count,int width){
  int i=s.IndexOf(label,StringComparison.Ordinal);if(i<0)throw new Exception(label);
  int j=s.IndexOf("};",i,StringComparison.Ordinal);string part=s.Substring(i,j-i);
  var a=new List<Rectangle>();
  foreach(Match m in Regex.Matches(part,@"\{([0-9, ]+)\}")){
   var q=m.Groups[1].Value.Split(',').Select(v=>int.Parse(v.Trim())).ToList();
   while(q.Count<4)q.Add(0);a.Add(new Rectangle(q[0],q[1],q[2],q[3]));
  }
  if(a.Count!=count)throw new Exception("Ошибка координат "+label);return a.ToArray();
 }
 static string[] Quotes(string s){return Regex.Matches(s,"\"([^\"]*)\"").Cast<Match>().Select(m=>m.Groups[1].Value.Replace("⌘S","Ctrl+S")).ToArray();}
 static string TextOf(ZipArchive z,string name){
  using(var r=new StreamReader(z.GetEntry("Stadi/"+name).Open(),Encoding.UTF8))return r.ReadToEnd();
 }
 static Bitmap[] art=new Bitmap[8];
 static Rectangle[] poses,hats,anchors;
 static string[] facts;
 static List<string[]> topics=new List<string[]>(),words=new List<string[]>();
 static void Resources(){
  using(var s=Assembly.GetExecutingAssembly().GetManifestResourceStream("Stadi.zip"))
  using(var z=new ZipArchive(s,ZipArchiveMode.Read)){
   string src=TextOf(z,"Stadi.m"),more=TextOf(z,"Features.h");
   poses=Rects(src,"atlas[42][4]",42,4);hats=Rects(more,"hats[][4]",6,4);anchors=Rects(more,"anchors[][3]",42,3);
   facts=Quotes(TextOf(z,"Facts.h"));
   if(facts.Distinct().Count()!=500||facts.Length!=500)throw new Exception("Нужен архив 0.11 с 500 фактами.");
   foreach(var l in more.Split('\n'))if(l.Trim().StartsWith("{{\""))topics.Add(Quotes(l));
   foreach(var l in TextOf(z,"Lines.h").Split('\n')){
    string k=l.Trim();if(k.StartsWith("{\""))words.Add(Quotes(k).Skip(1).ToArray());
    if(k.StartsWith("{NULL,"))words.Add(Quotes(k));
   }
   if(words.Count<52||topics.Count<19)throw new Exception("Не найдены реплики 0.11.");
   int i=0;
   foreach(string n in "Idle Acts Run Leap Feeling Stride Home Hats".Split(' ')){
    var entry=z.GetEntry("Stadi/Art/"+n+".png");
    using(Stream f=entry==null?File.OpenRead(Path.Combine(AppDomain.CurrentDomain.BaseDirectory,"Art",n+".png")):entry.Open())
    using(var stream=new MemoryStream()){f.CopyTo(stream);stream.Position=0;using(var im=new Bitmap(stream))art[i++]=new Bitmap(im);}
   }
  }
 }
 static bool Running(int f){return (f>=12&&f<18)||(f>=30&&f<36);}
 Bitmap[] cache=new Bitmap[42];
 int size,hat,color,tempo,nature,cacheDay=Day();
 void Change(){
  for(int i=0;i<42;i++){if(cache[i]!=null)cache[i].Dispose();cache[i]=null;}
  Put("hat",hat);Put("color",color);Put("size",size);dirty=true;
 }
 Bitmap Sprite(int f){
  if(hat==7&&cacheDay!=Day()){cacheDay=Day();Change();}if(cache[f]!=null)return cache[f];
  cache[f]=Render(f,size,hat,color);return cache[f];
 }
 static Bitmap Render(int f,int size,int hat,int color){
  Rectangle z=poses[f],a=anchors[f];int h=hat==7?Day()%6:hat-1;
  bool dressed=h>=0&&a.Width>0;
  var result=new Bitmap(size,size,PixelFormat.Format32bppPArgb);
  using(Bitmap tile=art[f/6].Clone(z,PixelFormat.Format32bppArgb))
  using(Graphics g=Graphics.FromImage(result)){
   if(color>0&&f!=11&&f!=39){
    var r=new Rectangle(Point.Empty,tile.Size);
    var d=tile.LockBits(r,ImageLockMode.ReadWrite,PixelFormat.Format32bppArgb);
    byte[] b=new byte[d.Stride*d.Height];Marshal.Copy(d.Scan0,b,0,b.Length);
    double[,] tones={{1,1,1},{1.1,.73,2.91},{1.77,1.93,.55},{2.96,1.42,1.07},{2.76,1.25,2.22}};
    int top=Running(f)?41:f==19||f==20?32:46,bot=Running(f)?70:f==19||f==20?56:76;
    for(int v=top;v<bot;v++)for(int row=v*d.Height/100;row<(v+1)*d.Height/100;row++)
    for(int col=d.Width/15;col<d.Width*73/100;col++){
     int i=row*d.Stride+col*4,B=b[i],G=b[i+1],A=b[i+2];
     if(b[i+3]<100||G>99||A>123||A<9||B<5||A-B>25||G-B>11||B-G>13)continue;
     double t=Clip((G*.31+1.5-(A-B))/7.5+.86,0,1)*Clip((98-G)/21.0,0,1)*Clip((G+1-B)*-.115+1.18,0,1)*Clip(Math.Min(v-top,bot-v)/5.0,0,1);
     for(int k=0;k<3;k++)b[i+k]=(byte)Clip(b[i+k]*(1-t)+G*tones[color,k]*t,0,255);
    }
    Marshal.Copy(b,0,d.Scan0,b.Length);tile.UnlockBits(d);
   }
   g.InterpolationMode=InterpolationMode.HighQualityBicubic;g.SmoothingMode=SmoothingMode.AntiAlias;
   double scale=size/535.0*(dressed? 0.806:1),dx=(size-z.Width*scale)/2,dy=size-3-z.Height*scale;
   g.DrawImage(tile,(float)dx,(float)dy,(float)(z.Width*scale),(float)(z.Height*scale));
   if(dressed){
    Rectangle src=hats[h];double w=a.Width*scale*(h==3?1.32:h>=4?1.21:1.04),hh=w*src.Height/src.Width;
    double cx=dx+a.X*scale+w*(h>=4? 0.108:h==3?-.054:0);
    g.DrawImage(art[7],new RectangleF((float)(cx-w*.5),(float)(dy+a.Y*scale-hh),(float)w,(float)hh),src,GraphicsUnit.Pixel);
   }
  }
  return result;
 }

 class Popup:Form{
  protected override bool ShowWithoutActivation{get{return true;}}
  protected override CreateParams CreateParams{get{var p=base.CreateParams;p.ExStyle|=0x08080080;return p;}}
  public Popup(){ClientSize=new Size(294,121);TopMost=true;ShowInTaskbar=false;FormBorderStyle=FormBorderStyle.None;StartPosition=FormStartPosition.Manual;ClientSize=new Size(294,121);}
 }
 static void Pass(Form f,bool yes){
  int ex=GetWindowLong(f.Handle,-20);
  SetWindowLong(f.Handle,-20,yes?ex|32:ex&~32);
 }
 static GraphicsPath Box(int x,int y,int w,int h,int r){
  GraphicsPath p=new GraphicsPath();
  p.AddArc(x,y,r,r,180,90);p.AddArc(x+w-r,y,r,r,270,90);p.AddArc(x+w-r,y+h-r,r,r,0,90);p.AddArc(x,y+h-r,r,r,90,90);p.CloseFigure();return p;
 }
 readonly Popup bubble=new Popup();
 readonly Timer timer=new Timer();
 readonly Stopwatch clock=Stopwatch.StartNew();
 readonly NotifyIcon tray=new NotifyIcon();
 readonly ContextMenuStrip menu=new ContextMenuStrip();
 Rectangle desk; double x,y,sx,sy,ex,ey,start,end,wordEnd,next,nextGame,nextFact,nextFood,nextThink,nextScan,nextComment,nextText,nextIcon,returnAt,focus,restAt=2700,blink=4,lockUntil,travel,prevTick,lastCare;
 string action="idle",arrival="",button="",lastApp="",pending="",current="",reply="";
 bool drag,held,flip,dirty=true,hidden,asleep,meeting,dialog,iconPaused,shutdown;
 Point down,origin,oldPos,newPos;
 int lastFrame=-1,score=Get("score",0),played=Get("played",0),lastTopic=-1;
 double full=80,joy=86,power=95;
 string doc=Read("doc"),lastText="",iconPath=Read("icon"),undo=Read("undo");
 long lastSize,lastStamp;IntPtr window;
 Icon cargo;
 double Now{get{return clock.Elapsed.TotalSeconds;}}
 int L{get{return desk.Left;}}int T{get{return desk.Top;}}int B{get{return desk.Bottom-size-2;}}int RightEdge{get{return desk.Right-size;}}
 bool Flag(string key){return Get(key,key=="pass"?0:1)!=0;}
 bool Quiet{get{return hidden||asleep||meeting||focus>Now||dialog||held||menu.Visible;}}
 void HideSpeech(){wordEnd=0;button="";bubble.Hide();}
 void Say(string s,string btn=""){
  if(hidden||!Flag("talk")||String.IsNullOrEmpty(s))return;
  button=btn;wordEnd=Now+(btn=="Еще факт"?13:9);nextComment=Now+R(19,35);
  const int w=294,h=121;
  using(Bitmap bm=new Bitmap(w,h,PixelFormat.Format32bppPArgb))
  using(Graphics g=Graphics.FromImage(bm))
  using(var font=new Font("Segoe UI",15,FontStyle.Regular,GraphicsUnit.Pixel))
  using(var small=new Font("Segoe UI",12,FontStyle.Bold,GraphicsUnit.Pixel))
  using(var ink=new SolidBrush(Color.FromArgb(52,37,35)))
  using(var accent=new SolidBrush(Color.FromArgb(164,69,32)))
  using(var paper=new SolidBrush(Color.FromArgb(255,251,242)))
  using(var shadow=new SolidBrush(Color.FromArgb(55,40,22,10)))
  using(var path=Box(2,1,w-5,h-13,32)){
   g.SmoothingMode=SmoothingMode.AntiAlias;g.TextRenderingHint=System.Drawing.Text.TextRenderingHint.AntiAliasGridFit;
   g.TranslateTransform(0,3);g.FillPath(shadow,path);g.ResetTransform();g.FillPath(paper,path);
   g.DrawString(s,font,ink,new RectangleF(16,12,255,76));
   g.DrawString(Flag("pass")?"Стади":btn.Length==0?"Скрыть":btn,small,accent,16,85);
   g.DrawString("×",font,ink,w-24,8);
   Point pt=new Point((int)Clip(x+size/2-w/2,L,desk.Right-w),(int)(y-h<T?y+size:y-h+8));
   Pass(bubble,Flag("pass"));PaintLayer(bubble,bm,pt);if(!bubble.Visible)bubble.Show();
  }
 }
 void Fact(){
  if(!Flag("talk"))return;
  int i=Get("factAt",500),seed=Get("seed",1);if(i<0||i>=500){i=0;seed=rng.Next();Put("seed",seed);}
  var rr=new Random(seed);int[] deck=Enumerable.Range(0,500).ToArray();
  for(int j=499;j>0;j--){int k=rr.Next(j+1),t=deck[j];deck[j]=deck[k];deck[k]=t;}
  Play("glasses",2);Say(facts[deck[i]],"Еще факт");Put("factAt",i+1);nextFact=Now+R(450,940);
 }
 void Play(string state,double seconds){
  action=state;start=Now;end=seconds==0?0:start+seconds;flip=false;dirty=true;travel=0;
  if(state!="sleep")asleep=false;
  Pass(this,Flag("pass")||state=="chase"||state=="carry"||state=="steal");
 }
 void Walk(double tx,double ty,string done,string type="run"){
  HideSpeech();sx=x;sy=y;ex=Clip(tx,L,RightEdge);ey=Clip(ty,T,B);arrival=done;
  Play(type,Clip(Dist(ex-x,ey-y)/(size*4)+.32,type=="ball"?1.5:.6,4.6));flip=ex>x;
 }
 void Chase(){
  HideSpeech();Play("chase",7);played++;nextGame=Now+(tempo==2?R(55,105):tempo==1?R(120,200):R(220,380));
 }
 void Feed(string what){
  Put("score",score+1);full=Clip(full+27,0,100);joy=Clip(joy+9,0,100);score++;nextFood=Now+1300;
  Play(what,3);Say(what=="eat"?Pick(words[43]):what=="apple"?"Хрум! А из таких яблок пекут пирог?":what=="pizza"?"А корочку можно тоже мне?":"Крошечное дерево! Можно я его посажу?");
 }
 void Jump(bool onWindow){
  Bounds4 b;window=GetForegroundWindow();uint pid;GetWindowThreadProcessId(window,out pid);
  bool ok=onWindow&&window!=IntPtr.Zero&&pid!=(uint)Process.GetCurrentProcess().Id&&IsWindowVisible(window)&&!IsIconic(window)&&GetWindowRect(window,out b);
  sx=x;sy=y;ex=x;ey=y;
  if(ok&&GetWindowRect(window,out b)&&b.T>T+size+20&&b.T<B+size&&b.R-b.L>size*2&&b.L>=L-10&&b.R<=desk.Right+10){
   ex=Clip(b.L+(b.R-b.L)*.67-size/2,L,RightEdge);ey=b.T-size*.72;arrival="perch";
  }else arrival="idle";
  HideSpeech();Play("jump",.7+Math.Abs(ex-sx)/1800);
 }
 int Frame(double t){
  switch(action){
   case "run":case "ball":case "steal":case "carry":case "chase":
    return new[]{12,30,13,31,14,32,15,33,16,34,17,35}[(int)(travel*12/size/1.88)%12];
   case "jump":return t<.14?18:19;
   case "fall":return 23;
   case "perch":return t%2.4<.65?22:21;
   case "hello":return 6;
   case "sleep":return t<.82?25:39;
   case "ask":return 9;
   case "eat":return t<.45?3:t<.92?4:t<1.38?5:t<1.8?4:t<2.1?5:10;
   case "coffee":return 29;
   case "apple":return 36;
   case "pizza":return 37;
   case "green":return 38;
   case "music":return 40;
   case "phone":return 27;
   case "shy":return t<.6?28:t<1.9?26:24;
   case "glasses":return t<.12?1:t<1.2?24:0;
   case "look":return 2;
   case "bag":return 8;
   case "catch":return 41;
   case "site":return 7;
   default:return Now>blink-.15?1:0;
  }
 }
 void Draw(){
  if(hidden)return;
  double t=Now-start;int f=Frame(t);
  int dy=Running(f)?-Round(Math.Abs(Math.Sin(travel/size*3.35))*size*.046):action=="music"?-Round(3+3*Math.Sin(t*12)):0;
  Point at=new Point(Round(x),Round(y)+dy);
  if(!dirty&&lastFrame==f&&action!="sleep"&&action!="ball"&&action!="coffee"&&action!="carry"){if(Location!=at)Location=at;return;}
  lastFrame=f;dirty=false;
  using(Bitmap layer=new Bitmap(size,size,PixelFormat.Format32bppPArgb))
  using(Graphics g=Graphics.FromImage(layer)){
   g.SmoothingMode=SmoothingMode.AntiAlias;
   if(action!="jump"&&action!="fall"&&action!="perch")using(var br=new SolidBrush(Color.FromArgb(44,40,22,10)))g.FillEllipse(br,size*.19f,size*.927f,size*.62f,size*.065f);
   var state=g.Save();
   if(flip){g.TranslateTransform(size,0);g.ScaleTransform(-1,1);}
   g.DrawImageUnscaled(Sprite(f),0,0);g.Restore(state);
   if(action=="carry"&&cargo!=null)g.DrawIcon(cargo,new Rectangle(flip?size/2:size/8,size*46/100,size/3,size/3));
   if(action=="ball"){
    double p=Clip(t/(end-start),0,1);float d=size*.17f;
    g.FillEllipse(Brushes.Coral,flip?size-d:0,(float)(size-d-size*.46*Math.Abs(Math.Sin(3.14*3*p))*(1-p)),d,d);
   }
   if(action=="sleep")using(var font=new Font("Segoe UI",size*.13f,FontStyle.Bold,GraphicsUnit.Pixel))
    g.DrawString("z Z",font,Brushes.WhiteSmoke,size*.12f,(float)(size*(.15+.065*Math.Sin(3*t))));
   if(action=="coffee")g.DrawString("~",SystemFonts.DefaultFont,Brushes.WhiteSmoke,size*.39f,(float)(size*(.39+.03*Math.Cos(t*4))));
   if(action=="site")using(var font=new Font("Segoe UI",size*.074f,FontStyle.Bold,GraphicsUnit.Pixel))
    g.DrawString("StudyHelper24",font,Brushes.SaddleBrown,size*.15f,size*.54f);
   g.Flush();PaintLayer(this,layer,at);
  }
 }

 void CheckText(bool baseline){
  if(doc.Length==0||!Flag("talk"))return;
  try{
   var fi=new FileInfo(doc);if(!fi.Exists||(fi.Attributes&FileAttributes.ReparsePoint)!=0)return;
   long stamp=fi.LastWriteTimeUtc.Ticks,len=fi.Length;
   if(!baseline&&lastStamp==stamp&&lastSize==len)return;
   byte[] raw=new byte[(int)Math.Min(Tail,len)];
   using(var f=new FileStream(doc,FileMode.Open,FileAccess.Read,FileShare.ReadWrite|FileShare.Delete)){
    f.Seek(-raw.Length,SeekOrigin.End);if(f.Read(raw,0,raw.Length)!=raw.Length)return;
   }
   int skip=0;while(skip<raw.Length&&(raw[skip]&192)==128)skip++;
   string fresh=new UTF8Encoding(false,true).GetString(raw,skip,raw.Length-skip);
   if(fresh.IndexOf('\0')>=0)return;
   if(!baseline&&lastStamp!=0&&fresh!=lastText){
    int i=0,a=lastText.Length,b=fresh.Length;
    while(i<a&&i<b&&lastText[i]==fresh[i])i++;
    while(a>i&&b>i&&lastText[a-1]==fresh[b-1]){a--;b--;}
    string change=fresh.Substring(Math.Max(i,b-480),Math.Min(b-i,480)).ToLowerInvariant();
    int k=topics.FindIndex(row=>row.Take(row.Length-2).Any(token=>change.Contains(token)));
    if(k>=0&&k!=lastTopic){var row=topics[k];reply=row[row.Length-1-rng.Next(2)];}
    else if(k<0&&len>lastSize+450)reply="Сохранился целый кусочек текста! Хочешь, я засеку время для перерыва?";
    else if(k<0&&len<lastSize-180)reply="Сократить текст бывает труднее, чем написать. Я за тебя болею.";
    lastTopic=k;
   }
   lastStamp=stamp;lastSize=len;lastText=fresh;
  }catch(IOException){}catch(UnauthorizedAccessException){}catch(DecoderFallbackException){}
 }
 static bool DesktopFile(string p){
  try{
   var dir=Environment.GetFolderPath(Environment.SpecialFolder.DesktopDirectory);
   if(String.IsNullOrEmpty(p)||!File.Exists(p)||!String.Equals(Path.GetDirectoryName(Path.GetFullPath(p)),dir,StringComparison.OrdinalIgnoreCase))return false;
   return (File.GetAttributes(p)&(FileAttributes.ReparsePoint|FileAttributes.System|FileAttributes.Hidden|FileAttributes.Directory))==0;
  }catch{return false;}
 }
 [ComImport,Guid("85CB6900-4D95-11CF-960C-0080C7F4EE85"),InterfaceType(ComInterfaceType.InterfaceIsDual)]
 interface ShellWindows{
  void Count();void Item();void NewEnum();void Register();void RegisterPending();void Revoke();void OnNavigate();void OnActivated();
  [PreserveSig]int Find([In,MarshalAs(UnmanagedType.Struct)]ref object loc,[In,MarshalAs(UnmanagedType.Struct)]ref object root,int cls,out int hwnd,int flags,[MarshalAs(UnmanagedType.IDispatch)]out object obj);
 }
 [ComImport,Guid("6D5140C1-7436-11CE-8034-00AA006009FA"),InterfaceType(ComInterfaceType.InterfaceIsIUnknown)]
 interface Provider{[PreserveSig]int QueryService(ref Guid service,ref Guid iid,[MarshalAs(UnmanagedType.Interface)]out Browser browser);}
 [ComImport,Guid("000214E2-0000-0000-C000-000000000046"),InterfaceType(ComInterfaceType.InterfaceIsIUnknown)]
 interface Browser{
  void GetWindow();void Help();void Insert();void SetMenu();void Remove();void Status();void Modeless();void Translate();
  void Browse();void GetViewStream();void GetControl();void SendCtrl();
  [PreserveSig]int QueryActiveShellView([MarshalAs(UnmanagedType.IUnknown)]out object view);
 }
 [ComImport,Guid("CDE725B0-CCC9-4519-917E-325D72FAB4CE"),InterfaceType(ComInterfaceType.InterfaceIsIUnknown)]
 interface FolderView{
  void GetMode();void SetMode();void GetFolder();void Item();void ItemCount();void Items();void Selection();void Focused();
  [PreserveSig]int GetItemPosition(IntPtr child,out Point pos);
  void Spacing();void DefaultSpacing();
  [PreserveSig]int GetAutoArrange();
  void SelectItem();
  [PreserveSig]int SelectAndPositionItems(uint count,ref IntPtr child,ref Point pos,uint flags);
 }
 [DllImport("shell32.dll",CharSet=CharSet.Unicode)]static extern int SHParseDisplayName(string name,IntPtr ctx,out IntPtr pidl,uint attr,IntPtr outAttr);
 [DllImport("shell32.dll")]static extern IntPtr ILFindLastID(IntPtr pidl);
 static bool Position(string path,Point? expected,Point? dest,out Point pos){
  pos=Point.Empty;if(!DesktopFile(path))return false;
  IntPtr pidl=IntPtr.Zero;
  try{
   var wins=(ShellWindows)Activator.CreateInstance(Type.GetTypeFromCLSID(new Guid("9BA05972-F6A8-11CF-A442-00A0C90A8F39")));
   object loc=0,root=null,deskObj,view;int hw;
   if(wins.Find(ref loc,ref root,8,out hw,1,out deskObj)!=0||deskObj==null)return false;
   Guid topBrowser=new Guid("4C96BE40-915C-11CF-99D3-00AA004AE837"),id=typeof(Browser).GUID;
   Browser b;if(((Provider)deskObj).QueryService(ref topBrowser,ref id,out b)!=0||b.QueryActiveShellView(out view)!=0)return false;
   var folder=(FolderView)view;
   if(folder.GetAutoArrange()!=1||SHParseDisplayName(path,IntPtr.Zero,out pidl,0,IntPtr.Zero)!=0||pidl==IntPtr.Zero)return false;
   IntPtr item=ILFindLastID(pidl);
   if(item==IntPtr.Zero||folder.GetItemPosition(item,out pos)!=0)return false;
   if(!dest.HasValue)return true;
   if(!expected.HasValue||expected.Value!=pos)return false;
   Point target=dest.Value;
   return folder.SelectAndPositionItems(1,ref item,ref target,0x80)==0&&folder.GetItemPosition(item,out pos)==0;
  }catch{return false;}finally{if(pidl!=IntPtr.Zero)Marshal.FreeCoTaskMem(pidl);}
 }
 void ForgetUndo(){undo="";Put("undo","");returnAt=0;}
 void Restore(bool user){
  if(undo=="")return;
  Point p;returnAt=0;
  if(!Position(undo,null,null,out p)){iconPaused=true;if(user)Say("Не удалось проверить значок. Проверь сортировку и Проводник.");return;}
  if(p!=newPos){ForgetUndo();if(user)Say("Вижу, значок уже передвинули. Оставлю его здесь.");return;}
  if(Position(undo,newPos,oldPos,out p)&&p==oldPos){ForgetUndo();if(user)Say("Вернул! Даже уголки не помял.");}
  else {iconPaused=true;if(user)Say("Проводник не подтвердил возврат. Проверь значок на рабочем столе.");}
 }
 void Steal(){
  nextIcon=Now+R(300,520);
  if(undo!=""){Restore(true);return;}
  if(Screen.AllScreens.Length!=1||!Position(iconPath,null,null,out oldPos)){
   iconPaused=true;Say("Нужен один экран и значок на рабочем столе без автоупорядочивания.");return;
  }
  iconPaused=false;desk=Screen.PrimaryScreen.WorkingArea;
  newPos=new Point((int)Clip(oldPos.X+(oldPos.X>L+desk.Width/2?-220:220),L+12,desk.Right-106),(int)Clip(oldPos.Y+(oldPos.Y>T+desk.Height/2?-120:120),T+14,desk.Bottom-112));
  if(cargo!=null)cargo.Dispose();cargo=null;
  try{cargo=Icon.ExtractAssociatedIcon(iconPath);}catch{}
  Walk(oldPos.X+20-size/2,oldPos.Y+18-size/2,"take","steal");
 }
 void Drop(){
  Point readback;
  if(!DesktopFile(iconPath)||!Position(iconPath,null,null,out readback)||readback!=oldPos){Say("Оставил все как есть. Значок уже кто-то передвинул.");return;}
  Put("ox",oldPos.X);Put("oy",oldPos.Y);Put("nx",newPos.X);Put("ny",newPos.Y);undo=iconPath;Put("undo",undo);
  if(!Position(undo,oldPos,newPos,out readback)||readback==oldPos){
   iconPaused=true;returnAt=Now+20;Say("Проводник не подтвердил перенос. Проверь настройки расположения значков.");return;
  }
  newPos=readback;Put("nx",newPos.X);Put("ny",newPos.Y);returnAt=Now+25;
  Say("Я взял значок погулять. Верну через 25 секунд!","Вернуть значок");
 }
 void Choose(bool text){
  dialog=true;Play("idle",0);HideSpeech();
  try{
   using(var d=new OpenFileDialog()){
    d.DereferenceLinks=false;d.RestoreDirectory=true;d.CheckFileExists=true;d.Multiselect=false;
    d.InitialDirectory=Environment.GetFolderPath(Environment.SpecialFolder.DesktopDirectory);
    d.Title=text?"Один текст UTF-8. Стади будет читать последние 4 КБ после сохранения":"Разрешить перемещение одного значка на 25 секунд";
    d.Filter=text?"Текст UTF-8|*.txt;*.md;*.markdown":"Файлы на рабочем столе|*.*";
    if(d.ShowDialog()!=DialogResult.OK)return;
    if(text){
     if(!Regex.IsMatch(d.FileName,@"\.(txt|md|markdown)$",RegexOptions.IgnoreCase))return;
     doc=d.FileName;lastText="";lastStamp=0;reply="";lastTopic=-1;Put("talk",1);CheckText(true);
     if(lastStamp==0){doc="";Say("Не могу прочитать фрагмент. Нужен обычный файл UTF-8.");}
     else Say("Сохрани в конце текста фразу про дедлайн. Я на посту.");
     Put("doc",doc);nextComment=Now+5;
    }else if(DesktopFile(d.FileName)){
     Restore(true);if(undo!="")return;
     iconPath=d.FileName;iconPaused=false;Put("icon",iconPath);nextIcon=Now+20;Say("Готово! Когда увидишь рабочий стол, приглядывай за мной.");
    }else Say("Выбери обычный файл прямо на личном рабочем столе.");
   }
  }finally{dialog=false;}
 }

 static readonly string[] processes="winword excel powerpnt explorer opera browser chrome telegram unigram whatsapp discord chatgpt claude microsoft.notes hxoutlook outlook acrord32 wmplayer spotify photos calendar todo systemsettings soffice scalc simpress figma photoshop canva code devenv windowsterminal calculator notepad firefox msedge obsidian notion vlc calibre snippingtool".Split(' ');
 static string Active(){
  try{uint id;GetWindowThreadProcessId(GetForegroundWindow(),out id);using(Process p=Process.GetProcessById((int)id))return p.ProcessName.ToLowerInvariant();}
  catch{return "";}
 }
 void Arrive(){
  string done=arrival;Play("idle",0);
  switch(done){
   case "take":Walk(newPos.X+20-size/2,newPos.Y+18-size/2,"give","carry");break;
   case "give":Drop();break;
   case "toy":Play("catch",4);Say("Мячик пойман! Повторим?");break;
   case "perch":Play("perch",R(10,22));Say(Pick("Я тут с краешку.","Отсюда видно все вкладки!","А тут уютно."));break;
   case "bag":Play("bag",6);Say(Pick(words[44]));break;
   case "look":Play("look",2);break;
  }
 }
 void Fall(){sx=x;sy=y;ex=Clip(x+size*.7,L,RightEdge);ey=B;arrival="idle";Play("fall",Clip(Math.Sqrt(Math.Abs(ey-y)/1000),.28,1.3));}
 void Game(){
  played++;next=Now+R(22,36);Walk(x>L+desk.Width/2?L+18:RightEdge-18,B,"toy","ball");
 }
 void Chat(){
  int n=Array.IndexOf(processes,current);if(n<0||!Flag("talk"))return;
  if(n==0&&Flag("site")&&Flag("talk")&&Get("adDay",0)!=Day()){
   Put("adDay",Day());Play("site",9);Say("Word открыт! Если захочется помощи с работой, загляни на StudyHelper24. Я пока подержу курсор.","StudyHelper24");return;
  }
  Play(n==17||n==18?"music":n==0?"glasses":"look",n==17||n==18?6:2);
  Say(n==4?"Опера? Я уже распеваюсь!":Pick(words[n]));
 }
 void Observe(){
  double t=Now;nextScan=t+.65;
  if(t>lastCare+4){
   double dt=Clip(t-lastCare,0,10);lastCare=t;
   full=Clip(full-.022*dt,0,100);power=Clip(power+(action=="sleep"? 0.16:-.007)*dt,12,100);joy=Clip(joy-.005*dt,15,100);
  }
  if(focus>0&&t>=focus){focus=0;tray.Text="Стади";if(!Quiet){Play("coffee",6);Say("25 минут! Давай сделаем перерыв.");}return;}
  if(focus>t)tray.Text="Стади • фокус "+TimeSpan.FromSeconds(focus-t).ToString(@"mm\:ss");
  current=Flag("apps")||iconPath!=""?Active():"";
  bool call=Flag("apps")&&new[]{"teams","ms-teams","zoom","webex","zoomworkplace"}.Contains(current);
  if(call&&!meeting){HideSpeech();if(!asleep)Play("idle",0);}
  meeting=call;
  if(current!=lastApp){pending=Flag("apps")?current:"";lastApp=current;lockUntil=t+1.4;}
  if(Quiet)return;
  if(t>=nextText){nextText=t+2;CheckText(false);}
  double idle=Idle();
  if(action=="sleep"){if(idle<2&&t-start>4){Play("hello",2);Say(Pick(words[46]));next=t+28;}return;}
  if(action=="phone"&&idle<1.6&&t-start>1){Play("shy",2.4);Say("Я только время посмотрел!");next=t+20;return;}
  if(idle>135&&Flag("auto")){HideSpeech();Play("sleep",0);return;}
  if(action!="idle"||wordEnd>t)return;
  if(idle>43&&Flag("auto")){Play("phone",0);return;}
  
  if(reply.Length>0&&t>nextComment){Play("glasses",2);Say(reply);reply="";pending="";return;}
  if(pending!=""&&t>lockUntil&&t>nextComment){pending="";Chat();return;}
  if(t>restAt&&Flag("breaks")){restAt=t+2700;Play("coffee",6);Say("Пора размять лапки. Твои тоже.");return;}
  if(!Flag("auto"))return;
  if(iconPath!=""&&!iconPaused&&undo==""&&current=="explorer"&&t>=nextIcon&&Control.MouseButtons==MouseButtons.None){Steal();return;}
  if(Flag("facts")&&Flag("talk")&&t>nextFact){Fact();return;}
  if(t>nextFood){Play("ask",10);Say(Pick(words[42]),"Дать печенье");nextFood=t+R(1100,1900);return;}
  if(Flag("chase")&&t>nextGame&&desk.Contains(Cursor.Position)&&Control.MouseButtons==MouseButtons.None){Chase();return;}
  if(t>nextThink){
   nextThink=t+R(170,340);Play("hello",2);
   Say(Pick("Я проверил. Курсор на месте.","Мне сегодня приснился бесконечный пакет с печеньем.","Хорошо сидим. Особенно я.","Загляни в гардероб. Может, пора сменить шапку?",Pick(words[51])));return;
  }
  if(t<next)return;
  next=t+(tempo==0?R(70,120):tempo==1?R(32,60):R(12,24));
  int k=R(0,12);
  if(k==0||k==1&&nature==3){Game();return;}
  if(k==2&&Flag("perch")){Jump(true);return;}
  if(k==3||nature==1&&k==4){Walk(x>L+desk.Width/2?L+15:RightEdge-15,B,"bag");return;}
  if(k==5){Play("music",6);return;}
  if(k==6){Jump(false);return;}
  if(k==7){Play("coffee",5);Say("Твой чай. Я только понюхал.");return;}
  if(k==8||nature==0&&k==4){Play("hello",2);Say(nature==4?"Вижу, ты работаешь. Я уже устал.":Pick(words[41]));return;}
  if(nature==2&&k==9){Play("sleep",0);return;}
  Walk(R(L+6,RightEdge-6),B,"look");
 }
 void Tick(object sender,EventArgs args){
  if(shutdown||dialog||menu.Visible)return;
  double t=Now,dt=Clip(t-prevTick,0,.06);prevTick=t;
  if(returnAt>0&&t>=returnAt)Restore(false);
  if(hidden||held)return;
  if(t>=wordEnd&&wordEnd!=0)HideSpeech();
  if(t>blink){blink=t+R(3,6);dirty=true;}
  if(t>=nextScan){
   if(!Screen.AllScreens.Any(sc=>sc.WorkingArea==desk)){desk=Screen.FromPoint(Cursor.Position).WorkingArea;x=Clip(x,L,RightEdge);y=Clip(y,T,B);Play("idle",0);}
   Observe();
  }
  if(action=="chase"){
   var p=Cursor.Position;double a=p.X-x-size*.5,b=p.Y-y-size*.5,d=Dist(a,b);
   if(t>=end||d<size*.88||Control.MouseButtons!=MouseButtons.None||!desk.Contains(p)){
    bool heldButton=Control.MouseButtons!=MouseButtons.None;
    Play("hello",2);if(!heldButton)Say(Pick(words[48]));next=t+18;
   }else{double step=Math.Min(size*5.2*dt,d*.28);x=Clip(x+a/d*step,L,RightEdge);y=Clip(y+b/d*step,T,B);travel+=step;flip=a>0;dirty=true;}
  }else if(action=="run"||action=="ball"||action=="steal"||action=="carry"||action=="jump"||action=="fall"){
   double q=Clip((t-start)/(end-start),0,1),p=Ease(q);x=sx+(ex-sx)*p;y=sy+(ey-sy)*(action=="fall"?q*q:p);
   if(action=="jump")y=Math.Max(T,y-Math.Sin(q*Math.PI)*size*1.35);
   travel=Dist(x-sx,y-sy);if(q>=1)Arrive();
  }else if(action=="perch"){
   Bounds4 b;
   if(t>end||IsIconic(window)||!IsWindowVisible(window)||!GetWindowRect(window,out b)||b.T<T+size*.8||b.T>B+size)Fall();
   else{x=Clip(b.L+(b.R-b.L)*.67-size/2,L,RightEdge);y=b.T-size*.72;}
  }else if(end>0&&t>=end)Play("idle",0);
  int interval=action=="idle"||action=="sleep"?90:action=="run"||action=="ball"||action=="steal"||action=="carry"||action=="chase"||action=="jump"||action=="fall"?16:44;
  if(timer.Interval!=interval)timer.Interval=interval;
  Draw();
 }

 void ShowPet(){
  hidden=false;dirty=true;Show();TopMost=true;Draw();
 }
 void OpenSite(){Process.Start(new ProcessStartInfo(URL){UseShellExecute=true});}
 void PetClick(){
  HideSpeech();next=Now+16;
  if(action=="site"){OpenSite();return;}
  if(action=="ask"){Feed("eat");return;}
  if(action=="catch"){Game();return;}
  if(action=="phone"){Play("shy",2.4);Say("Я только на минутку заглянул!");return;}
  if(action=="sleep"){Play("hello",2);Say(Pick(words[46]));return;}
  if(action=="perch"){Fall();return;}
  score++;joy=Clip(joy+6,0,100);Play("hello",2);Say(Pick(words[41]));
 }
 void BubbleClick(object o,MouseEventArgs e){
  string b=button;HideSpeech();
  if(e.X>255||e.Button!=MouseButtons.Left)return;
  if(b=="Еще факт")Fact();if(b=="Дать печенье")Feed("eat");if(b=="Вернуть значок")Restore(true);if(b=="StudyHelper24")OpenSite();
 }
 ToolStripMenuItem Item(ToolStripItemCollection parent,string label,Action fn,bool check=false){
  var m=new ToolStripMenuItem(label);parent.Add(m);m.Checked=check;
  if(fn!=null)m.Click+=delegate{menu.Close();ShowPet();HideSpeech();next=Now+14;fn();dirty=true;};
  return m;
 }
 void Toggle(ToolStripItemCollection parent,string label,string key){
  Item(parent,label,delegate{
   Put(key,Flag(key)?0:1);Pass(this,Flag("pass"));
   if(key=="talk"&&!Flag(key))reply="";
   if(key=="auto"||key=="chase")Play("idle",0);
  },Flag(key));
 }
 void Home(){
  dialog=true;
  try{
   string info=String.Format("Сытость  {0:0}%     •     Энергия  {1:0}%     •     Радость  {2:0}%\r\n\r\nИгр с мышкой и мячом всего     {3}\r\nЛаски и угощений за все время     {4}\r\nФактов в этой подборке     {5} / 500\r\n\r\nПеретащи меня мышкой. Меню открывается правым щелчком по мне или по значку у часов.",full,power,joy,played,score,Get("factAt",0));
   MessageBox.Show(info,"Домик Стади",MessageBoxButtons.OK,MessageBoxIcon.Information);
  }finally{dialog=false;}
 }
 void MenuAt(){
  if(menu.Visible||dialog)return;
  var root=menu.Items;while(root.Count>0){var old=root[0];root.RemoveAt(0);old.Dispose();}
  Item(root,"Домик Стади",Home);
  Item(root,hidden?"Показать Стади":"Спрятать Стади",delegate{if(wasVisible){hidden=true;HideSpeech();Hide();Restore(false);}});
  Item(root,"Позвать на этот экран",delegate{desk=Screen.FromPoint(Cursor.Position).WorkingArea;Play("hello",2);x=Clip(Cursor.Position.X-size/2,L,RightEdge);y=B;});
  var food=Item(root,"Угостить",null).DropDownItems;
  string[] names={"Печенье","Яблоко","Пицца","Брокколи"};
  for(int j=0;j<4;j++){int k=j;Item(food,names[k],()=>Feed(new[]{"eat","apple","pizza","green"}[k]));}
  var wear=Item(root,"Гардероб",null).DropDownItems;
  string[] hatsMenu={"Без шапки","Мандариновая шапка","Вишневый берет","Корона","Выпускник","Звездный колпак","Новый год","Менять каждый день"};
  for(int j=0;j<8;j++){int k=j;Item(wear,hatsMenu[k],delegate{hat=k;Change();Play("hello",2);},hat==k);}
  wear.Add(new ToolStripSeparator());
  for(int j=0;j<5;j++){int k=j;Item(wear,"Худи • "+new[]{"графит","вишня","изумруд","индиго","сирень"}[k],delegate{color=k;Change();Play("hello",2);},color==k);}
  var games=Item(root,"Игры и прогулки",null).DropDownItems;
  Item(games,"Поймать курсор",Chase);Item(games,"Поиграть с мячом",Game);
  Item(games,"Запрыгнуть на окно",delegate{Jump(true);});Item(games,"Подпрыгнуть",delegate{Jump(false);});
  Item(games,"Взять игрушечную папку",delegate{Walk(x>L+desk.Width/2?L+10:RightEdge-10,B,"bag");});
  Item(games,"Потанцевать",delegate{Play("music",8);});Item(games,"Принести чай",delegate{Play("coffee",7);Say("Я с кружкой. Где у нас уютно?");});
  Item(games,"Достать телефон",delegate{Play("phone",0);});
  Item(root,asleep?"Разбудить":"Уложить спать",delegate{if(asleep)Play("hello",2);else{Play("sleep",0);asleep=true;}});
  Item(root,"Рассказать факт",delegate{Put("talk",1);Fact();});
  Item(root,focus>Now?"Закончить фокус":"Фокус на 25 минут",delegate{
   focus=focus>Now?0:Now+1500;tray.Text=title;Play("glasses",2);Say(focus>0?"Я рядом. Следующие 25 минут тихонько посижу.":"Можно снова играть!");
  });
  root.Add(new ToolStripSeparator());
  var icons=Item(root,"Значок на рабочем столе",null).DropDownItems;
  Item(icons,iconPath==""?"Выбрать файл…":"Заменить выбор…",()=>Choose(false));
  if(iconPath!=""){
   Item(icons,"Утащить сейчас",Steal);Item(icons,"Вернуть на место",delegate{Play("idle",0);Restore(true);});
   Item(icons,"Отключить и забыть",delegate{Play("idle",0);Restore(false);if(undo!="")Say("Проверь положение значка вручную.");ForgetUndo();iconPath="";Put("icon","");});
  }
  var files=Item(root,"Комментарии к тексту",null).DropDownItems;
  Item(files,"Выбрать TXT или MD…",()=>Choose(true));
  if(doc!="")Item(files,"Забыть "+Path.GetFileName(doc),delegate{doc=lastText=reply="";Put("doc","");lastStamp=0;});
  var settings=Item(root,"Настройки",null).DropDownItems;
  var sizes=Item(settings,"Размер",null).DropDownItems;
  foreach(int s in new[]{72,96,124,158}){
   int v=s;Item(sizes,v+" пикс.",delegate{Play("idle",0);y+=size-v;size=v;x=Clip(x,L,RightEdge);y=Clip(y,T,B);Change();},size==v);
  }
  var speed=Item(settings,"Частота игр",null).DropDownItems;
  for(int j=0;j<3;j++){int k=j;Item(speed,new[]{"Спокойно","Обычно","Непоседа"}[k],delegate{tempo=k;Put("tempo",k);nextGame=Now+R(20,50);},tempo==k);}
  var mood=Item(settings,"Характер",null).DropDownItems;
  for(int j=0;j<5;j++){int k=j;Item(mood,new[]{"Ласковый","Вредина","Соня","Непоседа","Ироничный"}[k],delegate{nature=k;Put("nature",k);},nature==k);}
  Toggle(settings,"Показывать реплики","talk");Toggle(settings,"Реагировать на приложения","apps");Toggle(settings,"Самостоятельные игры","auto");
  Toggle(settings,"Гоняться за курсором","chase");Toggle(settings,"Садиться на окна","perch");Toggle(settings,"Рассказывать факты","facts");
  Toggle(settings,"Напоминать об отдыхе","breaks");Toggle(settings,"Упоминать StudyHelper24 в Word","site");Toggle(settings,"Пропускать щелчки сквозь енота","pass");
  Item(root,"StudyHelper24",OpenSite);
  Item(root,"Завершить Стади",Close);
  wasVisible=!hidden;menu.Show(Cursor.Position);
 }
 bool wasVisible;
 Stadi(){
  ShowInTaskbar=false;TopMost=true;FormBorderStyle=FormBorderStyle.None;StartPosition=FormStartPosition.Manual;Text=title;
  size=Get("size",96);if(!new[]{72,96,124,158}.Contains(size))size=96;
  hat=(int)Clip(Get("hat",0),0,7);color=(int)Clip(Get("color",0),0,4);nature=(int)Clip(Get("nature",0),0,4);tempo=(int)Clip(Get("tempo",2),0,2);
  desk=Screen.FromPoint(Cursor.Position).WorkingArea;
  Point home=new Point(Get("x",RightEdge-58),Get("y",B));desk=Screen.FromPoint(home).WorkingArea;
  x=Clip(home.X,L,RightEdge);y=Clip(home.Y,T,B);Location=new Point((int)x,(int)y);ClientSize=new Size(size,size);
  if(undo!=""&&!String.Equals(iconPath,undo,StringComparison.OrdinalIgnoreCase))ForgetUndo();
  if(undo!=""){oldPos=new Point(Get("ox",0),Get("oy",0));newPos=new Point(Get("nx",0),Get("ny",0));returnAt=4;}
  menu.Font=new Font("Segoe UI",10);menu.ShowImageMargin=true;
  using(Bitmap picture=Sprite(0).Clone(new Rectangle(0,0,size,size),PixelFormat.Format32bppArgb)){
   IntPtr h=picture.GetHicon();using(Icon ic=Icon.FromHandle(h))tray.Icon=(Icon)ic.Clone();DestroyIcon(h);
  }
  tray.Text=title;tray.Visible=true;tray.MouseClick+=delegate(object o,MouseEventArgs e){MenuAt();};
  bubble.MouseDown+=BubbleClick;
  MouseDown+=delegate(object o,MouseEventArgs e){
   if(e.Button==MouseButtons.Right){MenuAt();return;}
   if(e.Button!=MouseButtons.Left)return;held=true;drag=false;Capture=true;down=Cursor.Position;origin=Location;
  };
  MouseMove+=delegate{
   if(!held)return;Point p=Cursor.Position;
   if(!drag&&Dist(p.X-down.X,p.Y-down.Y)<5)return;
   if(!drag){drag=true;Play("look",0);HideSpeech();}
   desk=Screen.FromPoint(p).WorkingArea;x=Clip(origin.X+p.X-down.X,L,RightEdge);y=Clip(origin.Y+p.Y-down.Y,T,B);Draw();
  };
  MouseUp+=delegate{
   if(!held)return;held=false;Capture=false;
   if(drag){Put("x",(int)x);Put("y",(int)y);drag=false;Play("look",1);next=Now+20;}else PetClick();
  };
  MouseCaptureChanged+=delegate{if(!Capture&&Control.MouseButtons!=MouseButtons.None)held=false;};
  Shown+=delegate{
   next=12;nextFood=R(240,480);nextThink=R(110,220);nextFact=R(95,180);nextGame=R(22,42);nextIcon=45;
   CheckText(true);Play("hello",3);Draw();Say("Я Стади! Можешь перетащить меня мышкой. Правый щелчок откроет гардероб и игры.");
   timer.Interval=40;timer.Tick+=Tick;timer.Start();
  };
  FormClosing+=delegate{
   shutdown=true;timer.Stop();Restore(false);Put("score",score);Put("played",played);
   tray.Visible=false;tray.Dispose();bubble.Close();if(cargo!=null)cargo.Dispose();
  };
 }
 [DllImport("user32.dll")]static extern bool DestroyIcon(IntPtr h);
 [STAThread]static int Main(string[] args){
  try{

   if(args.Length==1&&args[0]=="--check"){
    Resources();
    if(art.Any(a=>a.Width!=1536||a.Height!=1024)||words.Any(w=>w.Length==0))throw new Exception("Проверка ресурсов не пройдена.");
    foreach(Rectangle r in poses.Concat(hats))if(r.Width<=0||r.Height<=0||r.Right>1536||r.Bottom>1024)throw new Exception("Не совпадают размеры атласа.");
    for(int f=0;f<42;f++)using(var test=Render(f,96,1+f%6,f%5)){
     int visible=0;for(int u=0;u<96;u+=4)for(int v=0;v<96;v+=4)if(test.GetPixel(u,v).A>128)visible++;
     if(visible<25||visible>560)throw new Exception("Проверка позы "+f);
    }
    return 0;
   }
   if(args.Length==1&&args[0]=="--smoke")Application.SetUnhandledExceptionMode(UnhandledExceptionMode.ThrowException,true);
   SetProcessDPIAware();Application.EnableVisualStyles();Application.SetCompatibleTextRenderingDefault(false);
   bool first;using(var mutex=new System.Threading.Mutex(true,@"Local\StudyHelper24.Stadi.011",out first)){
    if(!first){MessageBox.Show("Стади уже запущен. Нажми значок енота возле часов.",title);return 0;}
    Resources();
    using(var form=new Stadi()){
     if(args.Length==1&&args[0]=="--smoke"){
      form.Shown+=delegate{form.BeginInvoke((Action)delegate{
       form.Play("coffee",1);form.Draw();form.Say("Стади");
       form.HideSpeech();form.Play("music",1);form.Draw();form.Close();
      });};
     }
     Application.Run(form);
    }
    GC.KeepAlive(mutex);return 0;
   }
  }catch(Exception e){if(args.Length==1){Console.Error.WriteLine(e);return 1;}MessageBox.Show(e.Message,title,MessageBoxButtons.OK,MessageBoxIcon.Error);return 1;}
 }
}
