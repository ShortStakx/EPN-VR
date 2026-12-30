// Small software renderer: anti-aliased 2D canvas plus text. Pixels are 0xAARRGGBB.
#pragma once
#include <cstdint>
#include <cstring>
#include <cmath>
#include <vector>
#include <string>
#include <algorithm>
#include <unordered_map>
#include "../assets/stb_truetype.h"
namespace gfx {
using u8=uint8_t;using u32=uint32_t;
struct Col{float r,g,b,a=1;};
inline Col hex(u32 h,float a=1){return{((h>>16)&255)/255.f,((h>>8)&255)/255.f,(h&255)/255.f,a};}
inline Col mix(Col a,Col b,float t){return{a.r+(b.r-a.r)*t,a.g+(b.g-a.g)*t,a.b+(b.b-a.b)*t,a.a+(b.a-a.a)*t};}
inline Col fade(Col c,float a){c.a*=a;return c;}
inline float sat(float x){return x<0?0:x>1?1:x;}
inline float ease(float t){t=sat(t);return t*t*(3-2*t);}
inline u32 pack(Col c){auto f=[](float x){return (u32)(sat(x)*255+.5f);};return 0xff000000u|f(c.r)<<16|f(c.g)<<8|f(c.b);}
struct P{float x,y;};
struct Font{stbtt_fontinfo f;int asc,desc,gap;std::vector<u8> d;void load(const u8*p,size_t n){d.assign(p,p+n);stbtt_InitFont(&f,d.data(),0);stbtt_GetFontVMetrics(&f,&asc,&desc,&gap);}
  struct G{int w,h,ox,oy;std::vector<u8> a;};std::unordered_map<uint64_t,G> cache;
  // advance of c after prev, in font units: asking the font each time was a good part of every frame
  std::unordered_map<uint32_t,int> advs;int adv(int prev,int c){uint32_t k=(uint32_t)prev<<16|(uint32_t)(c&0xffff);auto i=advs.find(k);if(i!=advs.end())return i->second;int a,l;stbtt_GetCodepointHMetrics(&f,c,&a,&l);if(prev)a+=stbtt_GetCodepointKernAdvance(&f,prev,c);return advs[k]=a;}
  float unit()const{int h=asc-desc;return 1.f/(h?h:1);}
  const G& glyph(int c,float px,int sub){uint64_t k=(uint64_t)c<<32|(u32)(px*8)<<4|sub;auto i=cache.find(k);if(i!=cache.end())return i->second;G g{};float s=stbtt_ScaleForPixelHeight(&f,px);u8*b=stbtt_GetCodepointBitmapSubpixel(&f,s,s,sub/4.f,0,c,&g.w,&g.h,&g.ox,&g.oy);if(b){g.a.assign(b,b+g.w*g.h);stbtt_FreeBitmap(b,0);}return cache[k]=std::move(g);}};
inline int utf8(const char*&s){unsigned char c=*s++;if(c<0x80)return c;int n=c>=0xf0?3:c>=0xe0?2:1;int v=c&(0x3f>>n);while(n--&&*s)v=v<<6|(*s++&0x3f);return v;}
struct Canvas{
  int w=0,h=0;std::vector<u32> px;float s=1;                       // s: UI scale, all drawing calls are in unscaled units
  int cx0=0,cy0=0,cx1=0,cy1=0;
  void size(int W,int H,float S){w=W;h=H;s=S;px.resize((size_t)W*H);noclip();}
  void noclip(){cx0=cy0=0;cx1=w;cy1=h;}
  void clip(float x,float y,float W,float H){cx0=std::max(0,(int)(x*s));cy0=std::max(0,(int)(y*s));cx1=std::min(w,(int)((x+W)*s+.5f));cy1=std::min(h,(int)((y+H)*s+.5f));}
  inline void blend(int i,int r,int g,int b,int a){u32 d=px[i];int ia=255-a;int R=((d>>16&255)*ia+r*a+127)/255,G=((d>>8&255)*ia+g*a+127)/255,B=((d&255)*ia+b*a+127)/255;px[i]=0xff000000u|R<<16|G<<8|B;}
  // non-zero polygon fill, 4 vertical samples with exact horizontal coverage; optional second colour for a vertical gradient
  void poly(const std::vector<P>&p,Col c,const Col*c2=nullptr){
    if(p.size()<3||c.a<=0&&!c2)return;float y0=1e9,y1=-1e9;for(auto&q:p){y0=std::min(y0,q.y*s);y1=std::max(y1,q.y*s);}int a=std::max(cy0,(int)std::floor(y0)),b=std::min(cy1,(int)std::ceil(y1));
    static thread_local std::vector<float> cov;cov.assign(w+2,0);struct X{float x;int d;};static thread_local std::vector<X> xs;
    for(int y=a;y<b;y++){int lo=w,hi=0;for(int k=0;k<4;k++){float sy=y+(k+.5f)/4;xs.clear();for(size_t i=0;i<p.size();i++){P u=p[i],v=p[(i+1)%p.size()];u.x*=s;u.y*=s;v.x*=s;v.y*=s;if((u.y<=sy)==(v.y<=sy))continue;xs.push_back({u.x+(sy-u.y)/(v.y-u.y)*(v.x-u.x),v.y>u.y?1:-1});}
        std::sort(xs.begin(),xs.end(),[](X m,X n){return m.x<n.x;});int wn=0;for(size_t i=0;i+1<xs.size();i++){wn+=xs[i].d;if(!wn)continue;float l=std::max((float)cx0,xs[i].x),r=std::min((float)cx1,xs[i+1].x);if(r<=l)continue;int il=(int)l,ir=(int)r;lo=std::min(lo,il);hi=std::max(hi,ir+1);
          if(il==ir)cov[il]+=(r-l)*.25f;else{cov[il]+=(il+1-l)*.25f;for(int x=il+1;x<ir;x++)cov[x]+=.25f;if(ir<w)cov[ir]+=(r-ir)*.25f;}}}
      Col q=c;if(c2)q=mix(c,*c2,sat((y-y0)/std::max(1.f,y1-y0)));int R=q.r*255+.5f,G=q.g*255+.5f,B=q.b*255+.5f;
      for(int x=lo;x<std::min(hi,cx1);x++){int A=(int)(std::min(1.f,cov[x])*q.a*255+.5f);cov[x]=0;if(A>0)blend((size_t)y*w+x,R,G,B,A);}if(hi<=w)cov[std::min(hi,w)]=0;}
  }
  void rect(float x,float y,float W,float H,Col c){poly({{x,y},{x+W,y},{x+W,y+H},{x,y+H}},c);}
  static std::vector<P> cut(float x,float y,float W,float H,float c){return{{x+c,y},{x+W,y},{x+W,y+H-c},{x+W-c,y+H},{x,y+H},{x,y+c}};}   // two opposite corners cut, the launcher's one shape
  void slab(float x,float y,float W,float H,float c,Col k){poly(cut(x,y,W,H,c),k);}
  void line(P a,P b,float t,Col c){float dx=b.x-a.x,dy=b.y-a.y,l=std::sqrt(dx*dx+dy*dy);if(l<1e-4f)return;float nx=-dy/l*t/2,ny=dx/l*t/2;poly({{a.x+nx,a.y+ny},{b.x+nx,b.y+ny},{b.x-nx,b.y-ny},{a.x-nx,a.y-ny}},c);}
  void outline(const std::vector<P>&p,float t,Col c){for(size_t i=0;i<p.size();i++)line(p[i],p[(i+1)%p.size()],t,c);}
  // horizontal fade from c at x to transparent at x+W
  void wash(float x,float y,float W,float H,Col c){int x0=std::max(cx0,(int)(x*s)),x1=std::min(cx1,(int)((x+W)*s)),y0=std::max(cy0,(int)(y*s)),y1=std::min(cy1,(int)((y+H)*s));int R=c.r*255,G=c.g*255,B=c.b*255;for(int i=x0;i<x1;i++){float t=1-(i/s-x)/W;t=t*t*(3-2*t);float A=t*c.a*255;for(int j=y0;j<y1;j++){int a=(int)(A+((i*7+j*13)&15)/16.f);if(a>0)blend((size_t)j*w+i,R,G,B,a);}}}
  float width(Font&f,const std::string&t,float px,float track=0){float x=0,k=px*f.unit();const char*p=t.c_str();int prev=0;while(*p){int c=utf8(p);x+=f.adv(prev,c)*k+track;prev=c;}return x;}
  // y is the baseline
  float text(Font&f,float x,float y,const std::string&t,float px,Col c,float track=0){float P_=px*s,k=P_*f.unit();float X=x*s;int Y=(int)std::floor(y*s+.5f);const char*p=t.c_str();int prev=0;int R=c.r*255,G=c.g*255,B=c.b*255;
    while(*p){int ch=utf8(p);{int own=f.adv(0,ch);if(prev)X+=(f.adv(prev,ch)-own)*k;}int ix=(int)std::floor(X),sub=(int)((X-ix)*4);auto&g=f.glyph(ch,P_,sub);for(int j=0;j<g.h;j++){int yy=Y+g.oy+j;if(yy<cy0||yy>=cy1)continue;for(int i=0;i<g.w;i++){int xx=ix+g.ox+i;if(xx<cx0||xx>=cx1)continue;int a=(int)(g.a[j*g.w+i]*c.a);if(a)blend((size_t)yy*w+xx,R,G,B,a);}}
      X+=f.adv(0,ch)*k+track*s;prev=ch;}return X/s-x;}
  float wrap(Font&f,float x,float y,float W,const std::string&t,float px,float lead,Col c){std::string line,word;size_t i=0;auto flush=[&]{text(f,x,y,line,px,c);y+=lead;line.clear();};while(i<=t.size()){char ch=i<t.size()?t[i]:' ';if(ch==' '||ch=='\n'){std::string tr=line.empty()?word:line+" "+word;if(!line.empty()&&width(f,tr,px)>W){flush();line=word;}else line=tr;word.clear();if(ch=='\n')flush();}else word+=ch;i++;}if(!line.empty())flush();return y;}
  std::string fit(Font&f,std::string t,float px,float W){if(width(f,t,px)<=W)return t;while(t.size()>4&&width(f,t+"…",px)>W){size_t m=t.size()/2;t.erase(m,1);}size_t m=t.size()/2;return t.substr(0,m)+"…"+t.substr(m);}
};
}
