#pragma once
// Local sprite shader: separate the low-chroma fabric from orange laces and warm fur.
static void fabric(unsigned char *p,int frameID,int u,int v,int tone){
 if(!tone||frameID==11||frameID==39||p[3]<100)return;
 int left=5,right=71,top=46,bottom=76;
 if(frameID==6){left=24;right=69;}
 if(frameID==7){left=15;right=72;top=39;}
 if(frameID==8){left=20;right=60;top=40;bottom=68;}
 if(frameID==9){left=16;right=85;top=48;}
 if(frameID==10){left=19;right=78;top=48;}
 if(frameID==18){top=55;bottom=83;}
 if(frameID==19||frameID==20){left=13;right=82;top=32;bottom=56;}
 if(frameID==21||frameID==22){left=9;right=70;top=43;bottom=66;}
 if(frameID==23){left=28;right=79;top=45;bottom=71;}
 if(frameID==38){left=20;right=72;}
 if(frameID==40){left=13;right=84;}
 if(isStride(frameID)){left=12;right=67;top=41;bottom=70;}
 if(u<left||u>right||v<top||v>bottom)return;
 int r=p[0],g=p[1],b=p[2];
 if(g>99||r>123||r<9||b<5||r-b>25||g-b>11||b-g>13)return;
 const double tones[][3]={{1,1,1},{2.91,.73,1.10},{.55,1.93,1.77},{1.07,1.42,2.96},{2.22,1.25,2.76}};
 double sat=limit((g*.31+1.5-(r-b))/7.5+.86,0,1)*limit((98-g)/21.,0,1)*limit((g+1-b)*-.115+1.18,0,1);
 double rim=limit(fmin(fmin(u-left,right-u),fmin(v-top,bottom-v))/5.,0,1);
 double mix=sat*rim;
 for(int k=0;k<3;k++)p[k]=(unsigned char)limit(p[k]*(1-mix)+g*tones[tone][k]*mix,0,255);
}
