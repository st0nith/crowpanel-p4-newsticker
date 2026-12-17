#pragma once
#include <stdint.h>
// Resolution-native procedural artwork: no downloaded assets or image buffers.
namespace CyberGraphics {
template<class S>void slash(S&d,int x,int y,int w,int h,uint16_t c){for(int i=0;i<h;++i){int left=i*5/h;if(w>left)d.drawFastHLine(x+left,y+i,w-left,c);}}
template<class S>void border(S&d,int x,int y,int w,int h,uint16_t primary,uint16_t secondary){
 int cut=8;if(w<24||h<24)return;
 d.drawFastHLine(x+cut,y,w-cut,primary);d.drawFastVLine(x,y+cut,h-cut,primary);
 d.drawFastHLine(x,y+h-1,w-cut,primary);d.drawFastVLine(x+w-1,y,h-cut,primary);
 for(int i=0;i<cut;++i){d.drawPixel(x+cut-i-1,y+i,primary);d.drawPixel(x+w-cut+i,y+h-i-1,secondary);}
 d.drawFastHLine(x+w-30,y+h-3,18,secondary);
}
template<class S>void barcode(S&d,int x,int y,int w,int h,uint16_t c){for(int i=0;i<w;++i)if(((i*17+i/3)^0x5a)&4)d.drawFastVLine(x+i,y,h,c);}
template<class S>void chip(S&d,int x,int y,uint16_t yellow,uint16_t red,uint16_t bg){
 // Broken angular neural circuit emblem, 56 x 56.
 for(int i=0;i<4;++i){d.fillRect(x+4+i*12,y,7,9,yellow);d.fillRect(x+4+i*12,y+47,7,9,yellow);}
 d.fillRect(x,y+12,56,32,yellow);d.fillRect(x+7,y+18,42,20,bg);
 for(int i=0;i<4;++i)d.fillRect(x+10+i*10,y+22+(i%2)*4,5,8,red);
}
template<class S>void circuit(S&d,int w,int h,uint16_t c){
 for(int row=0;row<5;++row){int y=148+row*(h-240)/5;d.drawFastVLine(8,y,28,c);for(int i=0;i<8;++i)d.drawPixel(8+i,y+28+i,c);d.drawFastVLine(w-9,y,28,c);for(int i=0;i<8;++i)d.drawPixel(w-9-i,y+28+i,c);}
}
template<class S>void icon(S&d,int kind,int x,int y,int size,uint16_t a,uint16_t b){
 // Custom broadcast / arena / waveform glyphs for the launcher.
 if(kind==10){int r=size/2;for(int yy=0;yy<size;++yy)for(int xx=0;xx<size;++xx)if((xx-r)*(xx-r)+(yy-r)*(yy-r)<=r*r)d.drawPixel(x+xx,y+yy,((xx/6+yy/6)&1)?DisplayTheme::rgb(235,62,69):DisplayTheme::rgb(244,244,232));return;}
 if(kind==8){for(int i=0;i<9;++i){int h=6+((i*13)%31);d.fillRect(x+i*5,y+(size-h)/2,3,h,i%3? a:b);}return;}
 if(kind<2){for(int i=0;i<4;++i){d.fillRect(x,y+i*9,8,5,b);d.fillRect(x+13,y+i*9,26-i*4,5,a);}return;}
 int mid=size/2;for(int i=0;i<size;++i){int v=i<mid?i:size-i-1;d.drawPixel(x+i,y+mid-v/2,a);d.drawPixel(x+i,y+mid+v/2,a);}d.fillRect(x+mid-2,y+mid-10,4,20,b);d.fillRect(x+mid-10,y+mid-2,20,4,b);
}
}
