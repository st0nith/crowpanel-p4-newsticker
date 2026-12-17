#pragma once
#include <algorithm>
namespace DiskDropdown {
inline int visible(int height){return height>800?6:5;}
struct State{
 int slot=-1,page=0;
 bool active()const{return slot>=0&&slot<5;}
 void close(){slot=-1;page=0;}
 void open(int drive,int selected,int height){slot=drive;page=std::max(0,selected+1)/visible(height);}
 int pages(int files,int height)const{return (std::max(0,files)+visible(height))/visible(height);}
 void move(int delta,int files,int height){page=std::max(0,std::min(pages(files,height)-1,page+delta));}
 int item(int row,int files,int height)const{int n=page*visible(height)+row;if(row<0||row>=visible(height)||n>files)return -2;return n-1;}
};
}
