#pragma once
#include <functional>
#include <string>
#include <memory>
#include <new>
namespace Sports {
// Extract one object at a time from a named root array. Bounded RAM even for a
// full-season schedule. Strings, braces inside strings and escapes are honored.
class JsonObjects {
  std::string key, token;
  std::unique_ptr<char[]> object;
  size_t capacity,used=0;
  std::function<void(const char*)> emit;
  bool quoted=false,escape=false,armed=false,inArray=false,capturing=false;
  int nesting=0;
public:
  bool overflow=false,complete=false;
  explicit JsonObjects(const char* name,std::function<void(const char*)> callback,size_t limit=32768)
    :key(name),object(new(std::nothrow) char[limit+1]),capacity(limit),emit(callback) {
    if(!object)overflow=true;
  }
  void put(char c) {
    if(capturing) {
      if(object && used<capacity)object[used++]=c;else overflow=true;
      if(quoted) {if(escape)escape=false;else if(c=='\\')escape=true;else if(c=='"')quoted=false;}
      else if(c=='"')quoted=true;
      else if(c=='{' || c=='[')++nesting;
      else if(c=='}' || c==']') {
        if(--nesting==0) {if(!overflow){object[used]=0;emit(object.get());}used=0;capturing=false;}
      }
      return;
    }
    if(inArray) {
      if(c=='{'){used=0;if(object && capacity)object[used++]='{';else overflow=true;capturing=true;nesting=1;quoted=false;escape=false;}
      else if(c==']'){inArray=false;complete=true;}
      return;
    }
    if(quoted) {
      if(escape){escape=false;if(token.size()<64)token+=c;}
      else if(c=='\\')escape=true;
      else if(c=='"'){quoted=false;armed=token==key;}
      else if(token.size()<64)token+=c;
    } else if(c=='"'){quoted=true;token.clear();}
    else if(armed && c=='['){inArray=true;armed=false;}
    else if(c!=':' && c!=' ' && c!='\r' && c!='\n' && c!='\t')armed=false;
  }
};
inline std::string attr(const std::string& tag,const std::string& key) {
  size_t p=tag.find(key+"=");if(p==std::string::npos)return "";
  p+=key.size()+1;if(p>=tag.size() || (tag[p]!='\''&&tag[p]!='"'))return "";
  char q=tag[p++];size_t end=tag.find(q,p);return end==std::string::npos?"":tag.substr(p,end-p);
}
inline std::string tagName(const std::string& tag) {
  size_t p=tag.size()>1&&tag[1]=='/'?2:1;size_t end=tag.find_first_of(" \t\r\n/>",p);return tag.substr(p,end-p);
}
inline std::string stripHtml(const std::string& html) {
  std::string out;bool inside=false;
  for(char c:html){if(c=='<')inside=true;else if(c=='>')inside=false;else if(!inside)out+=c;}
  for(const std::string entity:{"&nbsp;","&#160;"}){size_t p;while((p=out.find(entity))!=std::string::npos)out.replace(p,entity.size()," ");}
  std::string clean;bool space=true;
  for(unsigned char c:out){if(c<=32){if(!space)clean+=' ';space=true;}else{clean+=char(c);space=false;}}
  if(!clean.empty()&&clean.back()==' ')clean.pop_back();return clean;
}
inline std::string classTag(const std::string& html,const std::string& name,size_t start=0) {
  size_t p=start;
  while((p=html.find('<',p))!=std::string::npos){auto end=html.find('>',p);if(end==std::string::npos)break;auto tag=html.substr(p,end-p+1);if(attr(tag,"class").find(name)!=std::string::npos)return tag;p=end+1;}return "";
}
inline std::string classText(const std::string& html,const std::string& name,size_t start=0) {
  std::string tag=classTag(html,name,start);if(tag.empty())return "";
  size_t begin=html.find(tag,start)+tag.size(),p=begin;int depth=1;
  std::string root=tagName(tag);
  while((p=html.find('<',p))!=std::string::npos){size_t e=html.find('>',p);if(e==std::string::npos)break;
    std::string next=html.substr(p,e-p+1);
    if(tagName(next)==root){depth+=next.size()>1&&next[1]=='/'?-1:1;if(!depth)return stripHtml(html.substr(begin,p-begin));}
    p=e+1;
  }return "";
}
class HtmlRecords {
  std::function<void(const std::string&,const std::string&)> emit;
  std::string tag,record,root,currentDate,recordDate;
  bool inside=false,collect=false;char quote=0;int depth=0;
public:
  bool overflow=false;
  explicit HtmlRecords(std::function<void(const std::string&,const std::string&)> fn):emit(fn){}
  void put(char c) {
    if(inside) {
      if(tag.size()<4096)tag+=c;else overflow=true;
      if(quote){if(c==quote)quote=0;}
      else if(c=='\''||c=='"')quote=c;
      else if(c=='>') {
        inside=false;
        auto date=attr(tag,"data-date");if(!date.empty())currentDate=date;
        auto name=tagName(tag);bool closing=tag.size()>1&&tag[1]=='/';
        if(collect) {
          if(record.size()+tag.size()<=16384)record+=tag;else overflow=true;
          if(name==root){depth+=closing?-1:1;if(!depth){emit(record,recordDate);collect=false;record.clear();}}
        } else if(!closing && ((name=="div" && (attr(tag,"class")+" ").find("games-row ")!=std::string::npos) || (name=="article" && (attr(tag,"class")+" ").find("match-list-item ")!=std::string::npos))) {
          collect=true;depth=1;root=name;record=tag;recordDate=currentDate;
        }
      }
    } else if(c=='<'){inside=true;tag="<";quote=0;}
    else if(collect){if(record.size()<16384)record+=c;else overflow=true;}
  }
};
}
