#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <initializer_list>
namespace RomImage {
constexpr size_t MaxFile=1024*1024+16;
enum class Error{None,Empty,Encrypted,Archive,Disk,Size,Header,Checksum};
struct Result{Error error=Error::None;size_t size=0;uint32_t sum=0;bool swapped=false,trimmed=false;uint16_t major=0,minor=0;};
inline bool encoded(const uint8_t*p,size_t n){return p&&n>=11&&!memcmp(p,"AMIROMTYPE1",11);}
inline uint32_t checksum(const uint8_t*p,size_t n){uint32_t sum=0;for(size_t i=0;i<n;i+=4){uint32_t v=uint32_t(p[i])<<24|uint32_t(p[i+1])<<16|uint32_t(p[i+2])<<8|p[i+3];uint32_t t=sum+v;sum=t+(t<sum);}return sum;}
inline bool header(const uint8_t*p,size_t n){return n>=16&&p[0]==0x11&&(p[1]==0x11||p[1]==0x14);}
inline bool valid(const uint8_t*p,size_t n){return (n==256*1024||n==512*1024)&&header(p,n)&&checksum(p,n)==UINT32_MAX;}
inline bool blank(const uint8_t*p,size_t n){if(!n)return true;uint8_t v=p[0];if(v!=0&&v!=255)return false;for(size_t i=1;i<n;++i)if(p[i]!=v)return false;return true;}
inline Result normalize(uint8_t*p,size_t n){Result r;r.size=n;if(!p||!n){r.error=Error::Empty;return r;}if(encoded(p,n)){r.error=Error::Encrypted;return r;}if(n>=2&&p[0]=='P'&&p[1]=='K'){r.error=Error::Archive;return r;}if(n>=3&&!memcmp(p,"DOS",3)){r.error=Error::Disk;return r;}
 if(n!=256*1024&&n!=512*1024&&n!=1024*1024){r.error=Error::Size;return r;}
 if(n>=4&&p[1]==0x11&&(p[0]==0x11||p[0]==0x14)&&p[2]==0xf9&&p[3]==0x4e){for(size_t i=0;i<n;i+=2){auto b=p[i];p[i]=p[i+1];p[i+1]=b;}r.swapped=true;}
 while(n>256*1024&&!memcmp(p,p+n/2,n/2)){n/=2;r.trimmed=true;}
 for(size_t candidate:{size_t(256*1024),size_t(512*1024)})if(candidate<n&&valid(p,candidate)&&blank(p+candidate,n-candidate)){n=candidate;r.trimmed=true;break;}
 r.size=n;if(n!=256*1024&&n!=512*1024){r.error=Error::Size;return r;}if(!header(p,n)){r.error=Error::Header;return r;}r.sum=checksum(p,n);if(r.sum!=UINT32_MAX){r.error=Error::Checksum;return r;}r.major=uint16_t(p[12])<<8|p[13];r.minor=uint16_t(p[14])<<8|p[15];return r;
}
inline bool decrypt(uint8_t*p,size_t&n,const uint8_t*key,size_t keySize){if(!encoded(p,n)||!key||!keySize)return false;memmove(p,p+11,n-11);n-=11;for(size_t i=0;i<n;++i)p[i]^=key[i%keySize];return true;}
inline const char*message(Error e){switch(e){case Error::Empty:return "ROM-Datei leer / nicht lesbar";case Error::Encrypted:return "ROM verschluesselt: rom.key erforderlich";case Error::Archive:return "ZIP-Datei: ROM zuerst entpacken";case Error::Disk:return "ADF statt Kickstart-ROM ausgewaehlt";case Error::Size:return "ROM-Groesse unpassend: 256/512 KB benoetigt";case Error::Header:return "Kein lesbarer Kickstart-ROM-Header";case Error::Checksum:return "ROM-Pruefsumme falsch / Datei beschaedigt";default:return "ROM OK";}}
}
