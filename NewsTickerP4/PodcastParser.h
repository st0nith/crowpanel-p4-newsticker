#pragma once
#include "PodcastModel.h"
#include "FeedParser.h"
// Bounded RSS parser: only direct item fields and audio enclosures are accepted.
// DTDs/entities are never fetched; descriptions and nested markup are ignored.
class PodcastParser {
 Podcasts::Catalog& out;Podcasts::Episode item{};std::string token,text,tail;int mode=0,depth=0,itemDepth=-1,fieldDepth=-1,field=0;char quote=0;bool overflow=false,preferredImage=false,fieldOverflow=false;int channelImageDepth=-1;
 static std::string local(std::string n){auto p=n.find(':');return p==std::string::npos?n:n.substr(p+1);}
 static std::string attr(const std::string& tag,const char* key){
  size_t i=tag.find_first_of(" \t\r\n");while(i!=std::string::npos&&i<tag.size()){
   while(i<tag.size()&&isspace((unsigned char)tag[i]))++i;size_t a=i;
   while(i<tag.size()&&!isspace((unsigned char)tag[i])&&tag[i]!='='&&tag[i]!='/')++i;
   std::string name=tag.substr(a,i-a);while(i<tag.size()&&isspace((unsigned char)tag[i]))++i;
   if(i>=tag.size()||tag[i]!='='){if(i==a)++i;continue;}++i;while(i<tag.size()&&isspace((unsigned char)tag[i]))++i;
   if(i>=tag.size()||(tag[i]!='\''&&tag[i]!='"'))return {};char q=tag[i++];size_t b=i,e=tag.find(q,b);if(e==std::string::npos)return {};
   if(name==key)return FeedParser::decode(tag.substr(b,e-b));i=e+1;
  }return {};
 }
 void finishField(){auto v=FeedParser::decode(text);if(field==1)snprintf(item.title,sizeof(item.title),"%s",v.c_str());if(field==2)snprintf(item.date,sizeof(item.date),"%s",v.c_str());if(field==3)item.duration=Podcasts::seconds(v.c_str());if(field==4&&!fieldOverflow&&!preferredImage&&Podcasts::httpUrl(v.c_str()))snprintf(out.image,sizeof(out.image),"%s",v.c_str());field=0;fieldDepth=-1;text.clear();}
 void tag(){
  if(overflow||token.empty()||token[0]=='?'||token[0]=='!')return;
  bool closing=token[0]=='/',empty=token.back()=='/';size_t start=closing?1:0;
  auto n=local(token.substr(start,token.find_first_of(" \t\r\n/",start)-start));
  if(closing){if(depth==fieldDepth)finishField();if(depth==channelImageDepth)channelImageDepth=-1;if(depth==itemDepth&&n=="item"){
    if(out.count<Podcasts::Limit&&item.title[0]&&Podcasts::httpUrl(item.url))out.episodes[out.count++]=item;
    itemDepth=-1;fieldDepth=-1;field=0;
   }if(depth>0)--depth;return;}
  ++depth;
  if(itemDepth<0&&depth==3&&n=="image"){auto url=attr(token,"href");if(Podcasts::httpUrl(url.c_str())){snprintf(out.image,sizeof(out.image),"%s",url.c_str());preferredImage=true;}else if(!empty)channelImageDepth=depth;}
  if(itemDepth<0&&channelImageDepth>=0&&depth==channelImageDepth+1&&n=="url"){field=4;fieldDepth=depth;text.clear();fieldOverflow=false;}
  if(n=="item"&&itemDepth<0){item=Podcasts::Episode{};itemDepth=depth;}
  else if(itemDepth>=0&&depth==itemDepth+1){
   if(n=="title"||n=="pubDate"||n=="duration"){field=n=="title"?1:n=="pubDate"?2:3;fieldDepth=depth;text.clear();fieldOverflow=false;}
   if(n=="image"||n=="thumbnail"){auto url=attr(token,n=="image"?"href":"url");if(Podcasts::httpUrl(url.c_str()))snprintf(item.image,sizeof(item.image),"%s",url.c_str());}
   if(n=="enclosure"){auto url=attr(token,"url"),type=attr(token,"type");if(Podcasts::httpUrl(url.c_str())&&(type.empty()||type.compare(0,6,"audio/")==0||type=="application/octet-stream"))snprintf(item.url,sizeof(item.url),"%s",url.c_str());}
  }
  if(empty){if(depth==fieldDepth)finishField();--depth;}
 }
 void append(char c){if(fieldDepth>=0){size_t limit=field==4?Podcasts::UrlSize-1:1024;if(text.size()<limit)text+=c;else fieldOverflow=true;}}
public:
 explicit PodcastParser(Podcasts::Catalog& c):out(c){}
 bool full()const{return out.count>=Podcasts::Limit;}
 void put(char c){
  if(mode==0){if(c=='<'){mode=1;token.clear();quote=0;overflow=false;}else append(c);}
  else if(mode==1){
   if(token=="![CDATA"&&c=='['){mode=2;tail.clear();return;}if(token=="!--"){mode=3;tail.clear();put(c);return;}
   if(quote){if(c==quote)quote=0;}else if(c=='\''||c=='"')quote=c;else if(c=='>'){tag();mode=0;return;}
   if(token.size()<4096)token+=c;else overflow=true;
  }else{tail+=c;const char* end=mode==2?"]]>":"-->";if(tail==end){mode=0;tail.clear();return;}if(tail.size()>=3){if(mode==2)append(tail[0]);tail.erase(0,1);}}
 }
};
