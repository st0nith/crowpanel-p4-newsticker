#pragma once
#include "HudTheme.h"
#include "BoingBallAsset.h"
#include "AmigaTileFont.h"
#include "DiskDropdown.h"
#include <algorithm>
#include <cstring>
#include <cctype>
#include <cstdio>
namespace AmigaView {
struct Rect{int x,y,w,h;bool hit(int a,int b)const{return a>=x&&b>=y&&a<x+w&&b<y+h;}};
enum Action{Start,Resume,Reset,Swap,Pair,Forget,Rescan,Home,Rom,ActionCount};
inline Rect viewport(int width,int height,bool keyboard){return {0,0,width,height-(keyboard?190:0)};}
inline bool edge(int y){return y>=0&&y<28;}
inline bool portrait(int w,int h){return h>w;}
inline Rect diskRow(int w,int h,int i){if(portrait(w,h))return {24,164+i*76,w-48,68};return {24,140+i*68,(w*3/5)-24,60};}
inline Rect action(int w,int h,int i){if(i==Rom){if(portrait(w,h))return {24,72,w-48,72};return {24,68,w*3/5-24,58};}if(portrait(w,h)){int cw=(w-60)/2;return {24+(i%2)*(cw+12),568+(i/2)*94,cw,82};}int left=w*3/5+16,cw=(w-left-36)/2;return {left+(i%2)*(cw+12),68+(i/2)*110,cw,98};}
inline Rect toolbar(int width,int index){int cell=(width-32)/9;return {16+index*cell,34,cell-6,62};}
inline uint16_t mix(uint16_t a,uint16_t b,int alpha){int inv=255-alpha;return uint16_t(((((a>>11)*alpha+(b>>11)*inv)/255)<<11)|(((((a>>5)&63)*alpha+((b>>5)&63)*inv)/255)<<5)|(((a&31)*alpha+(b&31)*inv)/255));}
template<class S>void panel(S&d,Rect r){uint16_t line[1024];for(int y=0;y<r.h;++y){for(int x=0;x<r.w;++x)line[x]=mix(Hud::PANEL,d.getPixel(r.x+x,r.y+y),175);d.drawRGBBitmap(r.x,r.y+y,line,r.w,1);}d.drawFastHLine(r.x,r.y,r.w,Hud::LINE);d.drawFastHLine(r.x,r.y+r.h-1,r.w,Hud::LINE);d.drawFastVLine(r.x,r.y,r.h,Hud::LINE);d.drawFastVLine(r.x+r.w-1,r.y,r.h,Hud::LINE);}
template<class S>void button(S&d,Rect r,const char*label){d.fillRect(r.x,r.y,r.w,r.h,Hud::PANEL);Hud::frame(d,r.x,r.y,r.w,r.h);Hud::fitText(d,r.x+4,r.y+(r.h-20)/2,r.w-8,label,Hud::TEXT);}
template<class S>void background(S&d){d.fillScreen(0x10c4);int size=std::min(d.width(),d.height())-10,x=(d.width()-size)/2+(portrait(d.width(),d.height())?0:100),top=portrait(d.width(),d.height())?130:6;uint16_t line[1024];for(int y=0;y<size;++y){int sy=y*640/size,first=-1,last=-1;for(int a=0;a<size;++a){uint16_t c=BoingBallAsset::Pixels[sy*640+a*640/size];line[a]=c;if(c){if(first<0)first=a;last=a;}}if(first>=0)d.drawRGBBitmap(x+first,top+y,line+first,last-first+1,1);}}
template<class S>void chrome(S&d){background(d);Hud::fitText(d,24,14,d.width()-48,"AMIGA 500",Hud::TEXT,2);}
inline int tileLines(const char*text,int width,int font){int cols=std::max(1,width/AmigaTileFont::fonts[font].advance);int lines=0;size_t pos=0,n=strlen(text);while(pos<n&&lines<2){size_t end=std::min(n,pos+size_t(cols));if(end<n){size_t split=end;while(split>pos&&text[split]!=' ')--split;if(split>pos)end=split;}pos=end;while(pos<n&&text[pos]==' ')++pos;++lines;}return lines;}
template<class S>void tileText(S&d,int x,int y,int width,const char*text,uint16_t color,int font){const auto&f=AmigaTileFont::fonts[font];int cols=std::max(1,width/f.advance);size_t pos=0,n=strlen(text);for(int row=0;pos<n&&row<2;++row){size_t end=std::min(n,pos+size_t(cols));if(end<n){size_t split=end;while(split>pos&&text[split]!=' ')--split;if(split>pos)end=split;}for(size_t at=pos;at<end;++at){unsigned c=uint8_t(text[at]);if(c<32||c>126)c='?';const auto*data=f.data+(c-32)*f.stride;int dx=x+int(at-pos)*f.advance;for(int gy=0;gy<f.height;++gy)for(int gx=0;gx<f.advance;++gx){unsigned k=gy*f.advance+gx,a=(data[k/2]>>((k&1)?0:4))&15;if(a)d.drawPixel(dx+gx,y+row*f.height+gy,a==15?color:SmoothText::blend(d.getPixel(dx+gx,y+row*f.height+gy),color,a));}}pos=end;while(pos<n&&text[pos]==' ')++pos;}}
template<class S>void menu(S&d,const char*rom,const char*const*slots,const char*message,const char*status,bool running=false){
 chrome(d);auto rr=action(d.width(),d.height(),Rom);panel(d,rr);Hud::fitText(d,rr.x+12,rr.y+5,rr.w-24,"KICKSTART / ANTIPPEN ZUM WECHSELN",Hud::MUTED);Hud::fitText(d,rr.x+12,rr.y+29,rr.w-24,rom,Hud::TEXT);
 for(int i=0;i<5;++i){auto r=diskRow(d.width(),d.height(),i);panel(d,r);const char*names[]={"DF0","DF1","DF2","DF3","RESERVE"};Hud::fitText(d,r.x+12,r.y+4,r.w-24,names[i],Hud::ORANGE);const char*value=strchr(slots[i],':');value=value?value+1:slots[i];while(*value==' ')++value;Hud::fitText(d,r.x+12,r.y+27,r.w-52,value,Hud::TEXT);for(int a=0;a<7;++a)d.drawFastHLine(r.x+r.w-28+a,r.y+29+a,13-2*a,Hud::ORANGE);}
 const char*titles[]={"STARTEN","FORTSETZEN","RESET","DISK WECHSELN","MAUS VERBINDEN","MAUS LOESCHEN","SD EINLESEN","HAUPTSEITE"};const char*details[]={"ROM neu booten","Sitzung fortsetzen","Amiga neu starten","Reserve <-> DF0","Pebble / Bluetooth","Kopplung entfernen","Dateiliste erneuern","Zum Ticker"};
 for(int i=0;i<8;++i){auto r=action(d.width(),d.height(),i);panel(d,r);bool enabled=running||(i!=Resume&&i!=Reset);d.fillRect(r.x+10,r.y+12,5,r.h-24,enabled?Hud::ORANGE:Hud::MUTED);tileText(d,r.x+24,r.y+10,r.w-34,titles[i],enabled?Hud::TEXT:Hud::MUTED,0);int lines=tileLines(details[i],r.w-34,1);tileText(d,r.x+24,r.y+r.h-10-lines*AmigaTileFont::fonts[1].height,r.w-34,details[i],Hud::MUTED,1);}
 Hud::fitText(d,24,d.height()-66,d.width()-48,message,Hud::TEXT);Hud::fitText(d,24,d.height()-34,d.width()-48,status,Hud::MUTED);
}
inline Rect dropdownBox(int w,int h,int drive){auto row=diskRow(w,h,drive);int ph=48+DiskDropdown::visible(h)*56+58;int y=row.y+row.h+6;if(y+ph>h-16){if(row.y-6-ph>=16)y=row.y-6-ph;else y=h-16-ph;}return {row.x,std::max(16,y),row.w,ph};}
inline Rect dropdownItem(int w,int h,int drive,int i){auto b=dropdownBox(w,h,drive);return {b.x+6,b.y+48+i*56,b.w-12,54};}
inline Rect dropdownControl(int w,int h,int drive,int i){auto b=dropdownBox(w,h,drive);if(i==2)return {b.x+b.w-50,b.y+2,46,44};int cw=(b.w-100)/2;return {i==0?b.x+8:b.x+b.w-cw-8,b.y+b.h-52,cw,44};}
template<class S>void dropdown(S&d,const DiskDropdown::State&state,const char*const*files,int count,const int*selected){auto b=dropdownBox(d.width(),d.height(),state.slot);d.fillRect(b.x,b.y,b.w,b.h,Hud::BACKGROUND);d.drawFastHLine(b.x,b.y,b.w,Hud::ORANGE);d.drawFastHLine(b.x,b.y+b.h-1,b.w,Hud::ORANGE);d.drawFastVLine(b.x,b.y,b.h,Hud::ORANGE);d.drawFastVLine(b.x+b.w-1,b.y,b.h,Hud::ORANGE);const char*names[]={"DF0 // DISK WAEHLEN","DF1 // DISK WAEHLEN","DF2 // DISK WAEHLEN","DF3 // DISK WAEHLEN","RESERVE // DISK WAEHLEN"};tileText(d,b.x+12,b.y+9,b.w-70,names[state.slot],Hud::ORANGE,0);button(d,dropdownControl(d.width(),d.height(),state.slot,2),"X");
 for(int row=0;row<DiskDropdown::visible(d.height());++row){int file=state.item(row,count,d.height());if(file< -1)continue;auto r=dropdownItem(d.width(),d.height(),state.slot,row);bool used=false;for(int i=0;i<5;++i)if(i!=state.slot&&file>=0&&selected[i]==file)used=true;bool chosen=selected[state.slot]==file;d.fillRect(r.x,r.y,r.w,r.h,chosen?SmoothText::blend(Hud::PANEL,Hud::ORANGE,3):Hud::PANEL);if(chosen)d.fillRect(r.x,r.y,4,r.h,Hud::ORANGE);char label[128];snprintf(label,sizeof(label),"%s%s",file<0?"LEER / AUSWERFEN":files[file],used?" (belegt)":"");int font=int(strlen(label))*AmigaTileFont::fonts[0].advance>2*(r.w-24)?1:0;tileText(d,r.x+12,r.y+5,r.w-24,label,used?Hud::MUTED:Hud::TEXT,font);}
 auto prev=dropdownControl(d.width(),d.height(),state.slot,0),next=dropdownControl(d.width(),d.height(),state.slot,1);button(d,prev,"ZURUECK");button(d,next,"WEITER");char page[16];snprintf(page,sizeof(page),"%d/%d",state.page+1,state.pages(count,d.height()));tileText(d,prev.x+prev.w+8,prev.y+12,68,page,Hud::MUTED,1);
}
static const char*const keyRows[]={"1234567890","qwertyuiop","asdfghjkl","zxcvbnm"};
template<class S>void keyboard(S&d,bool shift){int top=d.height()-184,cell=(d.width()-32)/10;for(int row=0;row<4;++row)for(int col=0;keyRows[row][col];++col){char c[2]={char(shift?toupper(keyRows[row][col]):keyRows[row][col]),0};button(d,{16+col*cell,top+row*34,cell-3,32},c);}const char*labels[]={"SHIFT","LEER","ENTER","ESC","<-"};int w=(d.width()-32)/5;for(int col=0;col<5;++col)button(d,{16+col*w,top+136,w-3,40},labels[col]);}
}
