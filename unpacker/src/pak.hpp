// Reads the game's own .pak file on this PC (UE 4.26/4.27, pak version 8 to 11, zlib or uncompressed). Nothing is changed in it.
#pragma once
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include <unordered_map>
#include <algorithm>
#ifdef _WIN32
#include <windows.h>
#define FSEEK64 _fseeki64
#define FTELL64 _ftelli64
#else
#define FSEEK64 fseeko
#define FTELL64 ftello
#endif
extern "C" int oodle_unpack(const uint8_t*,size_t,uint8_t*,size_t);   // third_party/oodledec, 1 when the block came out whole
namespace pak {
using Bytes=std::vector<uint8_t>;
// ---- zlib
struct Huff{uint16_t cnt[16]{},sym[288]{},fast[512]{};void build(const uint8_t*l,int n){memset(cnt,0,32);memset(fast,0,sizeof fast);for(int i=0;i<n;i++)cnt[l[i]]++;cnt[0]=0;uint16_t of[16]{},nx[16]{};int c=0;for(int i=1;i<16;i++){of[i]=of[i-1]+cnt[i-1];c=(c+(i>1?cnt[i-1]:0))<<1;nx[i]=(uint16_t)c;}
  for(int i=0;i<n;i++)if(l[i]){sym[of[l[i]]++]=(uint16_t)i;int code=nx[l[i]]++;if(l[i]<=9){int r=0;for(int b=0;b<l[i];b++)r|=((code>>b)&1)<<(l[i]-1-b);for(;r<512;r+=1<<l[i])fast[r]=(uint16_t)(l[i]<<9|i);}}}};
struct Inflate{const uint8_t*p,*e;uint64_t b=0;int n=0;int over=0;
  void fill(){while(n<=56){if(p<e)b|=(uint64_t)*p++<<n;else over++;n+=8;}}uint32_t bits(int k){if(n<k)fill();uint32_t v=(uint32_t)(b&((1ull<<k)-1));b>>=k;n-=k;return v;}
  int dec(const Huff&h){if(n<16)fill();uint16_t f=h.fast[b&511];if(f){b>>=f>>9;n-=f>>9;return f&511;}int code=0,first=0,idx=0;for(int l=1;l<16;l++){code|=(int)(b&1);b>>=1;n--;int c=h.cnt[l];if(code-c<first)return h.sym[idx+(code-first)];idx+=c;first+=c;first<<=1;code<<=1;}return -1;}
  bool run(uint8_t*o,size_t cap,size_t&out){size_t w=0;static const uint16_t LB[]={3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258},LE[]={0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,4,4,4,5,5,5,5,0},DB[]={1,2,3,4,5,7,9,13,17,25,33,49,65,97,129,193,257,385,513,769,1025,1537,2049,3073,4097,6145,8193,12289,16385,24577},DE[]={0,0,0,0,1,1,2,2,3,3,4,4,5,5,6,6,7,7,8,8,9,9,10,10,11,11,12,12,13,13};
    Huff L,D;for(;;){int last=bits(1),ty=bits(2);if(ty==0){bits(n&7);uint32_t a=bits(16),c=bits(16);if((a^c)!=0xffff)return false;while(a--){if(w>=cap)return false;o[w++]=(uint8_t)bits(8);}}else if(ty==3)return false;else{uint8_t l[320]{};if(ty==1){int i=0;for(;i<144;i++)l[i]=8;for(;i<256;i++)l[i]=9;for(;i<280;i++)l[i]=7;for(;i<288;i++)l[i]=8;L.build(l,288);for(i=0;i<30;i++)l[i]=5;D.build(l,30);}
      else{int nl=bits(5)+257,nd=bits(5)+1,nc=bits(4)+4;static const uint8_t O[]={16,17,18,0,8,7,9,6,10,5,11,4,12,3,13,2,14,1,15};for(int i=0;i<nc;i++)l[O[i]]=(uint8_t)bits(3);Huff C;C.build(l,19);memset(l,0,sizeof l);int i=0;while(i<nl+nd){int s=dec(C);if(s<0)return false;if(s<16)l[i++]=(uint8_t)s;else{int v=0,r;if(s==16){if(!i)return false;v=l[i-1];r=3+bits(2);}else r=s==17?3+bits(3):11+bits(7);if(i+r>nl+nd)return false;while(r--)l[i++]=(uint8_t)v;}}L.build(l,nl);D.build(l+nl,nd);}
      for(;;){if(over>16)return false;int s=dec(L);if(s<0)return false;if(s<256){if(w>=cap)return false;o[w++]=(uint8_t)s;}else if(s==256)break;else{s-=257;if(s>28)return false;size_t len=LB[s]+bits(LE[s]);int d=dec(D);if(d<0||d>29)return false;size_t ds=DB[d]+bits(DE[d]);if(ds>w||w+len>cap)return false;while(len--){o[w]=o[w-ds];w++;}}}}
      if(last)break;}out=w;return true;}};
inline bool unzlib(const uint8_t*p,size_t n,uint8_t*o,size_t cap,size_t&out){if(n<6)return false;Inflate i{p+2,p+n};return i.run(o,cap,out);}
// ---- reading
struct Rd{const uint8_t*p,*b,*e;bool ok=true;Rd(const uint8_t*q,size_t n):p(q),b(q),e(q+n){}bool has(size_t n){if(!ok||(size_t)(e-p)<n){ok=false;return false;}return true;}
  template<class A>A g(){A v{};if(has(sizeof v)){memcpy(&v,p,sizeof v);p+=sizeof v;}return v;}uint8_t u8(){return g<uint8_t>();}uint16_t u16(){return g<uint16_t>();}int i32(){return g<int32_t>();}uint32_t u32(){return g<uint32_t>();}int64_t i64(){return g<int64_t>();}float f(){return g<float>();}
  void skip(int64_t n){if(n<0||!has((size_t)n)){ok=false;return;}p+=n;}size_t at()const{return p-b;}void seek(size_t a){if(a>(size_t)(e-b)){ok=false;return;}p=b+a;}
  std::string str(){int n=i32();if(!n||!ok)return{};if(n>0){if(n>65536||!has(n)){ok=false;return{};}std::string s((const char*)p,n-1);p+=n;return s;}n=-n;if(n>65536||!has((size_t)n*2)){ok=false;return{};}std::string s;for(int i=0;i<n-1;i++){uint16_t c;memcpy(&c,p+i*2,2);if(c<128)s+=(char)c;else if(c<2048){s+=(char)(192|c>>6);s+=(char)(128|(c&63));}else{s+=(char)(224|c>>12);s+=(char)(128|((c>>6)&63));s+=(char)(128|(c&63));}}p+=n*2;return s;}};
struct Entry{std::string path;int64_t off=0,size=0,raw=0;int method=0;bool enc=false;uint32_t block=0;std::vector<uint32_t> bl;std::vector<std::pair<int64_t,int64_t>> abs;};
inline std::string low(std::string s){for(char&c:s)if(c>='A'&&c<='Z')c+=32;return s;}
struct File{FILE*f=nullptr;int ver=0;std::string mount,err;std::vector<std::string> meth;std::vector<Entry> all;std::unordered_map<std::string,int> by;
  ~File(){if(f)fclose(f);}
  bool rd(int64_t o,void*d,size_t n){return !FSEEK64(f,o,SEEK_SET)&&fread(d,1,n,f)==n;}bool rd(int64_t o,Bytes&d,int64_t n){if(n<0||n>(1ll<<30))return false;d.resize((size_t)n);return !n||rd(o,d.data(),(size_t)n);}
  static Entry enc(Rd r){Entry e;uint32_t v=r.u32();uint32_t bs=v&0x3f;e.block=bs==0x3f?r.u32():bs<<11;e.method=(v>>23)&0x3f;e.enc=v>>22&1;uint32_t nb=v>>6&0xffff;e.off=v>>31&1?r.u32():r.i64();e.raw=v>>30&1?r.u32():r.i64();e.size=e.method?(v>>29&1?r.u32():r.i64()):e.raw;if(nb==1)e.block=(uint32_t)e.raw;if(nb==1&&!e.enc)e.bl={(uint32_t)e.size};else for(uint32_t i=0;i<nb&&r.ok;i++)e.bl.push_back(r.u32());if(!r.ok)e.raw=-1;return e;}
  static Entry plain(Rd&r){Entry e;e.off=r.i64();e.size=r.i64();e.raw=r.i64();e.method=r.i32();r.skip(20);if(e.method){int n=r.i32();if(n<0||n>1000000){r.ok=false;return e;}for(int i=0;i<n;i++){int64_t a=r.i64(),b=r.i64();e.abs.push_back({a,b});}}e.enc=r.u8()&1;e.block=r.u32();return e;}
  bool open(FILE*h){f=h;if(!f){err="The game's pak file could not be opened.";return false;}FSEEK64(f,0,SEEK_END);int64_t end=FTELL64(f);uint8_t t[512];size_t n=(size_t)std::min<int64_t>(end,512);if(!rd(end-n,t,n)){err="The pak file could not be read.";return false;}
    int at=-1;for(int i=(int)n-4;i>=17;i--){uint32_t m;memcpy(&m,t+i,4);if(m==0x5A6F12E1){at=i;break;}}if(at<0){err="This is not a pak file this tool knows.";return false;}
    bool ei=t[at-1]&1;Rd r(t+at+4,n-at-4);ver=r.i32();int64_t io=r.i64(),is=r.i64();r.skip(20);if(ver==9)r.skip(1);meth={""};while((size_t)(r.e-r.p)>=32){char m[33]{};memcpy(m,r.p,32);r.p+=32;if(m[0])meth.push_back(m);}
    if(ver<8||ver>11){err="Pak version "+std::to_string(ver)+" is not supported.";return false;}if(ei){err="The pak file's index is encrypted, so it can't be read.";return false;}
    Bytes ix;if(!rd(io,ix,is)){err="The pak index could not be read.";return false;}Rd q(ix.data(),ix.size());mount=q.str();int cnt=q.i32();if(!q.ok){err="The pak index is damaged.";return false;}
    if(ver<10){for(int i=0;i<cnt&&q.ok;i++){std::string s=q.str();Entry e=plain(q);e.path=s;all.push_back(std::move(e));}}
    else{q.i64();if(q.i32()){q.skip(8+8+20);}if(!q.i32()){err="The pak has no file names.";return false;}int64_t fo=q.i64(),fs=q.i64();q.skip(20);int en=q.i32();const uint8_t*ed=q.p;q.skip(en);int nn=q.i32();std::vector<Entry> pl;for(int i=0;i<nn&&q.ok;i++)pl.push_back(plain(q));Bytes dx;if(!q.ok||!rd(fo,dx,fs)){err="The pak's file list could not be read.";return false;}
      Rd d(dx.data(),dx.size());int nd=d.i32();all.reserve(cnt);for(int i=0;i<nd&&d.ok;i++){std::string dir=d.str();int nf=d.i32();for(int j=0;j<nf&&d.ok;j++){std::string fn=d.str();int o=d.i32();if(!d.ok)break;Entry e;if(o>=0&&o<en)e=enc(Rd(ed+o,en-o));else if(o<0&&-(int64_t)o-1<(int64_t)pl.size())e=pl[-o-1];else continue;e.path=(dir=="/"?"":dir)+fn;all.push_back(std::move(e));}}if(!d.ok){err="The pak's file list is damaged.";return false;}}
    // paths like Greylock/Content/...
    std::string m=mount;while(m.compare(0,3,"../")==0)m=m.substr(3);if(!m.empty()&&m!="/")for(auto&e:all)e.path=m+e.path;for(size_t i=0;i<all.size();i++)by[low(all[i].path)]=(int)i;return true;}
  int find(const std::string&p)const{auto i=by.find(low(p));return i==by.end()?-1:i->second;}
  bool get(const Entry&e,Bytes&o,std::string*why=nullptr){auto no=[&](const char*s){if(why)*why=s;return false;};if(e.enc)return no("encrypted");if(e.raw<0||e.raw>(1ll<<30))return no("bad size");o.resize((size_t)e.raw);int64_t base=e.off+53;if(!e.method)return rd(base,o.data(),o.size())||no("read error");
    std::string mn=e.method<(int)meth.size()?low(meth[e.method]):"";bool ood=mn=="oodle";if(mn!="zlib"&&!ood){if(why)*why="packed with "+(e.method<(int)meth.size()?meth[e.method]:std::string("something unknown"));return false;}
    Bytes in;size_t w=0;int64_t pos=base+4+16*(int64_t)e.bl.size();size_t k=e.abs.empty()?e.bl.size():e.abs.size();for(size_t i=0;i<k;i++){int64_t a=pos,n;if(e.abs.empty()){n=e.bl[i];pos+=n;}else{a=e.off+e.abs[i].first;n=e.abs[i].second-e.abs[i].first;}size_t got=0;size_t want=std::min<size_t>(e.block&&k>1?e.block:o.size(),o.size()-w);if(!rd(a,in,n))return no("read error");if(ood?!oodle_unpack(in.data(),in.size(),o.data()+w,want):!unzlib(in.data(),in.size(),o.data()+w,want,got)||got!=want)return no("damaged block");w+=want;}return w==o.size()||no("short file");}
};
}
