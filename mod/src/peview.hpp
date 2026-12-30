// Finds which game function called us, and what that function is, from the member offsets its code touches.
// Offsets come from the game's own reflection data at runtime, so nothing here depends on a particular build's addresses.
#pragma once
#include <cstdint>
#include <cstring>
#include <vector>
#include <unordered_map>
namespace vr {
struct PEView{
  const uint8_t*base=nullptr;uint32_t size=0,textB=0,textE=0,pd=0,pdn=0;
  struct RF{uint32_t b,e,u;};
  static uint32_t u32(const uint8_t*p){uint32_t v;memcpy(&v,p,4);return v;}static uint16_t u16(const uint8_t*p){uint16_t v;memcpy(&v,p,2);return v;}
  bool init(const uint8_t*b){base=b;if(!b||u16(b)!=0x5A4D)return false;const uint8_t*nt=b+u32(b+0x3c);if(u32(nt)!=0x4550)return false;const uint8_t*opt=nt+24;size=u32(opt+56);
    pd=u32(opt+112+3*8);pdn=u32(opt+112+3*8+4)/12;const uint8_t*s=opt+u16(nt+20);for(int i=0;i<u16(nt+6);i++,s+=40)if(!memcmp(s,".text",6)){textB=u32(s+12);textE=textB+u32(s+8);}return textB&&pdn;}
  const RF* rf(uint32_t i)const{return (const RF*)(base+pd)+i;}
  int find(uint32_t rva)const{int lo=0,hi=(int)pdn-1;while(lo<=hi){int m=(lo+hi)/2;const RF*r=rf(m);if(rva<r->b)hi=m-1;else if(rva>=r->e)lo=m+1;else return m;}return -1;}
  bool inText(const void*p)const{uintptr_t a=(uintptr_t)p,b=(uintptr_t)base;return a>=b+textB&&a<b+textE;}
  // primary function start for a chained unwind entry
  uint32_t primary(int i)const{for(int g=0;g<16;g++){const RF*r=rf(i);const uint8_t*u=base+(r->u&~3u);uint8_t ver=u[0]&7,fl=u[0]>>3;if((ver!=1&&ver!=2)||!(fl&4))return r->b;int n=(u[2]+1)&~1;const RF*c=(const RF*)(u+4+n*2);int j=find(c->b);if(j<0)return c->b;i=j;}return rf(i)->b;}
  bool extent(const void*addr,uint32_t&b,uint32_t&e)const{if(!inText(addr))return false;int i=find((uint32_t)((uintptr_t)addr-(uintptr_t)base));if(i<0)return false;uint32_t p=primary(i);
    int k=find(p);if(k<0)return false;b=p;e=rf(k)->e;for(int j=k+1;j<(int)pdn&&j<k+200;j++){if(rf(j)->b!=e||primary(j)!=p)break;e=rf(j)->e;}return true;}
  bool touches(uint32_t b,uint32_t e,uint32_t disp)const{if(disp<0x100)return false;const uint8_t*p=base+b,*q=base+e-4;for(;p<q;p++)if(u32(p)==disp)return true;return false;}
};
enum class Caller:uint8_t{Unknown,Other,GrappleTarget,GrapplePull,Throw,AutoAim};
struct Offsets{uint32_t grapRadius=0,grapLen=0,grapDotKill=0,autoAimRadius=0,throwingClass=0,fpHands=0;};
struct CallerMap{const PEView*pe=nullptr;Offsets o;std::unordered_map<uintptr_t,Caller> m;
  Caller get(void*ret){auto k=(uintptr_t)ret;auto i=m.find(k);if(i!=m.end())return i->second;Caller c=Caller::Other;uint32_t b,e;
    if(pe&&pe->extent(ret,b,e)&&e-b<60000){auto t=[&](uint32_t d){return d&&pe->touches(b,e,d);};
      if(t(o.grapDotKill))c=Caller::GrapplePull;else if(t(o.grapRadius)&&t(o.grapLen))c=Caller::GrappleTarget;else if(t(o.throwingClass)&&t(o.fpHands))c=Caller::Throw;else if(t(o.autoAimRadius))c=Caller::AutoAim;}
    m[k]=c;return c;}};
}
