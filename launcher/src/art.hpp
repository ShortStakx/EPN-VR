// The picture behind everything: Echo Point Nova's own key art and logo, read from the copy Steam keeps on this PC (Steam\appcache\librarycache).
// None of it is inside this program or sent anywhere. Without it, the launcher paints its own backdrop once and uses that.
// Everything slow happens once: the picture is scaled to the window and a frosted copy is made for the panels. A frame only copies rows of pixels.
#pragma once
#include "scene.hpp"
#include "core.hpp"
#include <set>
namespace art {
using namespace gfx;
struct Img{int w=0,h=0;std::vector<u32> px;bool ok()const{return w>0;}};
inline Img decode(const std::string&d,int maxSide=4096){Img m;int w,h,n;if(d.empty()||d.size()>40u<<20||!stbi_info_from_memory((const u8*)d.data(),(int)d.size(),&w,&h,&n)||w<16||h<16||w>maxSide||h>maxSide)return m;u8*p=stbi_load_from_memory((const u8*)d.data(),(int)d.size(),&w,&h,&n,4);if(!p)return m;m.w=w;m.h=h;m.px.resize((size_t)w*h);for(size_t i=0;i<m.px.size();i++)m.px[i]=(u32)p[i*4+3]<<24|(u32)p[i*4]<<16|(u32)p[i*4+1]<<8|p[i*4+2];stbi_image_free(p);return m;}
// smooth scaling, both directions, up or down. Colours are weighted by their opacity
inline Img scale(const Img&s,int W,int H){Img o;if(!s.ok()||W<1||H<1)return o;o.w=W;o.h=H;o.px.resize((size_t)W*H);auto cub=[](float x){x=std::fabs(x);return x<1?1.5f*x*x*x-2.5f*x*x+1:x<2?-.5f*x*x*x+2.5f*x*x-4*x+2:0.f;};
  struct Tap{int a;std::vector<float> w;};auto taps=[&](int n,int N){std::vector<Tap> v(N);float r=(float)n/N,f=std::max(1.f,r);for(int i=0;i<N;i++){float c=(i+.5f)*r-.5f;int a=(int)std::ceil(c-2*f),b=(int)std::floor(c+2*f);auto&t=v[i];t.a=a;float sum=0;for(int k=a;k<=b;k++){float q=cub((k-c)/f);t.w.push_back(q);sum+=q;}for(auto&q:t.w)q/=sum;}return v;};
  auto X=taps(s.w,W),Y=taps(s.h,H);std::vector<float> t((size_t)W*s.h*4);for(int y=0;y<s.h;y++)for(int x=0;x<W;x++){float r=0,g=0,b=0,a=0;auto&q=X[x];for(size_t k=0;k<q.w.size();k++){u32 c=s.px[(size_t)y*s.w+std::clamp(q.a+(int)k,0,s.w-1)];float A=q.w[k]*(c>>24)/255.f;a+=A;r+=A*(c>>16&255);g+=A*(c>>8&255);b+=A*(c&255);}float*d=&t[((size_t)y*W+x)*4];d[0]=r;d[1]=g;d[2]=b;d[3]=a;}
  for(int y=0;y<H;y++){auto&q=Y[y];for(int x=0;x<W;x++){float v[4]={0,0,0,0};for(size_t k=0;k<q.w.size();k++){const float*d=&t[((size_t)std::clamp(q.a+(int)k,0,s.h-1)*W+x)*4];for(int i=0;i<4;i++)v[i]+=q.w[k]*d[i];}float a=std::clamp(v[3],0.f,1.f);auto f=[&](float c){return (u32)std::clamp(a>1e-3f?c/a+.5f:0.f,0.f,255.f);};o.px[(size_t)y*W+x]=(u32)(a*255+.5f)<<24|f(v[0])<<16|f(v[1])<<8|f(v[2]);}}return o;}
inline Img trim(const Img&s){int x0=s.w,y0=s.h,x1=0,y1=0;for(int y=0;y<s.h;y++)for(int x=0;x<s.w;x++)if(s.px[(size_t)y*s.w+x]>>24>150){x0=std::min(x0,x);x1=std::max(x1,x+1);y0=std::min(y0,y);y1=std::max(y1,y+1);}Img o;if(x1<=x0)return o;o.w=x1-x0;o.h=y1-y0;for(int y=y0;y<y1;y++)o.px.insert(o.px.end(),s.px.begin()+(size_t)y*s.w+x0,s.px.begin()+(size_t)y*s.w+x1);return o;}
inline void blurBox(std::vector<u32>&p,int w,int h,int r){std::vector<u32> t(p.size());auto pass=[&](const u32*s,u32*d,int n,int st,int m,int sm){for(int j=0;j<m;j++){const u32*a=s+(size_t)j*sm;u32*b=d+(size_t)j*sm;int R=0,G=0,B=0,N=2*r+1;auto at=[&](int i){return a[(size_t)std::clamp(i,0,n-1)*st];};for(int i=-r;i<=r;i++){u32 c=at(i);R+=c>>16&255;G+=c>>8&255;B+=c&255;}for(int i=0;i<n;i++){b[(size_t)i*st]=0xff000000u|(u32)(R/N)<<16|(u32)(G/N)<<8|(u32)(B/N);u32 o=at(i-r),c=at(i+r+1);R+=(int)(c>>16&255)-(int)(o>>16&255);G+=(int)(c>>8&255)-(int)(o>>8&255);B+=(int)(c&255)-(int)(o&255);}}};
  for(int k=0;k<3;k++){pass(p.data(),t.data(),w,1,h,w);pass(t.data(),p.data(),h,w,w,1);}}
// ---- where Steam keeps it. Newer Steam: librarycache\<app>\<hash>\library_hero.jpg. Older: librarycache\<app>_library_hero.jpg
inline std::string steamArt(const std::wstring&steam,const std::vector<std::wstring>&names){if(steam.empty())return{};std::error_code e;core::fs::path r=core::fs::path(steam)/L"appcache"/L"librarycache",d=r/std::to_wstring(core::kApp);
  for(auto&n:names){auto f=r/(std::to_wstring(core::kApp)+L"_"+n);if(core::fs::is_regular_file(f,e))return core::slurp(f);}
  std::vector<core::fs::path> all;int seen=0;if(core::fs::is_directory(d,e))for(auto i=core::fs::recursive_directory_iterator(d,core::fs::directory_options::skip_permission_denied,e);!e&&i!=core::fs::recursive_directory_iterator()&&seen<400;i.increment(e),seen++)if(i->is_regular_file(e))all.push_back(i->path());
  for(auto&n:names)for(auto&p:all)if(!_wcsicmp(p.filename().c_str(),n.c_str()))return core::slurp(p);return{};}
struct Backdrop{
  bool game=false;int W=0,H=0,m=0;std::vector<u32> sharp,frost;Img logoBig,logoSmall;float K=1;float x=-1;   // x: how far the camera has panned, in window pixels
  static constexpr u32 kInk=0x070c11;
  void make(const std::wstring&steam,scene::Renderer&own,int w,int h,float k){K=k;Img a=decode(steamArt(steam,{L"library_hero.jpg",L"library_hero.png",L"library_hero_2x.jpg"}));if(a.ok()&&a.w>a.h*2){game=true;m=(int)(9*k);H=h+2*m;W=(int)((float)a.w*H/a.h+.5f);a=scale(a,W,H);sharp=std::move(a.px);Img l=trim(decode(steamArt(steam,{L"logo.png"})));if(l.ok()&&l.w>l.h){logoBig=scale(l,(int)(312*k),(int)(312*k*l.h/l.w+.5f));logoSmall=scale(l,(int)(104*k),(int)(104*k*l.h/l.w+.5f));}}
    else{Canvas c;c.size(w,h,k);own.draw(c,3.f,-1,1,0,0);sharp=c.px;W=w;H=h;m=0;game=false;}
    // frosted: a much smaller copy, blurred, brought back up, and taken most of the way to ink
    int q=4,fw=std::max(8,W/q),fh=std::max(8,H/q);std::vector<u32> s((size_t)fw*fh);for(int y=0;y<fh;y++)for(int i=0;i<fw;i++){int R=0,G=0,B=0;for(int v=0;v<q;v++)for(int u=0;u<q;u++){u32 c=sharp[(size_t)std::min(H-1,y*q+v)*W+std::min(W-1,i*q+u)];R+=c>>16&255;G+=c>>8&255;B+=c&255;}s[(size_t)y*fw+i]=(u32)(R/16)<<16|(u32)(G/16)<<8|(u32)(B/16);}blurBox(s,fw,fh,(int)std::max(3.f,6*k));
    frost.resize((size_t)W*H);unsigned sd=7;for(int y=0;y<H;y++)for(int i=0;i<W;i++){float u=std::clamp((i+.5f)/q-.5f,0.f,fw-1.001f),v=std::clamp((y+.5f)/q-.5f,0.f,fh-1.001f);int a=(int)u,b=(int)v;u-=a;v-=b;int a1=std::min(a+1,fw-1),b1=std::min(b+1,fh-1);u32 c0=s[(size_t)b*fw+a],c1=s[(size_t)b*fw+a1],c2=s[(size_t)b1*fw+a],c3=s[(size_t)b1*fw+a1];sd=sd*1664525u+1013904223u;float n=((sd>>16)&255)/255.f;auto ch=[&](int sh){float p=((c0>>sh&255)*(1-u)+(c1>>sh&255)*u)*(1-v)+((c2>>sh&255)*(1-u)+(c3>>sh&255)*u)*v;return (u32)std::clamp(p*.20f+(kInk>>sh&255)*.92f+n,0.f,255.f);};frost[(size_t)y*W+i]=0xff000000u|ch(16)<<16|ch(8)<<8|ch(0);}}
  // where the picture should stand: a point of the painting (0 to 1 across) at a place in the window
  float put(float u,float at,int w)const{return std::clamp(u*W-at*K,(float)m,std::max((float)m,(float)(W-w-m)));}
  int ox=0,oy=0;
  void draw(Canvas&c,float sx,float sy){ox=std::clamp((int)std::lround(x+sx*2*m*.9f),0,std::max(0,W-c.w));oy=std::clamp((int)std::lround(m+sy*2*m*.9f),0,std::max(0,H-c.h));for(int y=0;y<c.h;y++)memcpy(&c.px[(size_t)y*c.w],&sharp[(size_t)(y+oy)*W+ox],(size_t)c.w*4);}
  // a frosted panel with two corners cut
  void panel(Canvas&c,float X,float Y,float w,float h,float cut){int x0=(int)(X*c.s),y0=(int)(Y*c.s),x1=std::min(c.w,(int)((X+w)*c.s)),y1=std::min(c.h,(int)((Y+h)*c.s)),k=(int)(cut*c.s);for(int y=std::max(0,y0);y<y1;y++){int a=x0+std::max(0,k-(y-y0)),b=x1-std::max(0,k-(y1-1-y));if(b>a)memcpy(&c.px[(size_t)y*c.w+a],&frost[(size_t)(y+oy)*W+ox+a],(size_t)(b-a)*4);}}
  static void image(Canvas&c,const Img&i,float X,float Y,float a=1){int x0=(int)(X*c.s+.5f),y0=(int)(Y*c.s+.5f),A=(int)(a*256);for(int y=0;y<i.h;y++){int yy=y0+y;if(yy<0||yy>=c.h)continue;for(int x=0;x<i.w;x++){int xx=x0+x;if(xx<0||xx>=c.w)continue;u32 p=i.px[(size_t)y*i.w+x];int al=(int)(p>>24)*A>>8;if(al)c.blend((size_t)yy*c.w+xx,p>>16&255,p>>8&255,p&255,al);}}}
};
// darkens from the left so words stay readable. One number per column, so the compiler does eight pixels at a time
struct Shade{std::vector<uint16_t> k;int w=0;float W=0,a=0;
  void draw(Canvas&c,float width,float amount){if(amount<=.004f)return;if(w!=c.w||W!=width||a!=amount){w=c.w;W=width;a=amount;k.resize((size_t)c.w*4);for(int i=0;i<c.w;i++){float t=sat(1-(i/c.s)/width);t=t*t*(3-2*t);uint16_t v=(uint16_t)(256-(int)(256*t*amount));for(int q=0;q<4;q++)k[i*4+q]=v;}}
    int n=std::min(c.w,(int)(width*c.s))*4;const uint16_t*__restrict q=k.data();for(int y=0;y<c.h;y++){u8*__restrict p=(u8*)&c.px[(size_t)y*c.w];for(int i=0;i<n;i++)p[i]=(u8)((p[i]*q[i])>>8);}}};
// sparks off the board, and dust in the light. Small, few, and only where the painting already glows
struct Sparks{struct S{float x,y,vx,vy,t,l,s;bool red;};std::vector<S> v;unsigned sd=5;float due=0;float r(){sd=sd*1664525u+1013904223u;return((sd>>8)&0xffff)/65535.f;}
  void draw(Canvas&c,float dt,float ox,float heat,bool on){due+=dt*(on?5+22*heat:0);while(due>1){due-=1;if(v.size()>60)break;bool red=r()<.35f+.6f*heat;S s;if(red){bool a=r()<.55f;s={(a?752.f:872.f)+r()*46,(a?450.f:484.f)+r()*26,-26-r()*34,8+r()*26,0,.7f+r()*.9f,1.2f+r()*1.6f,true};}else s={420+r()*640,120+r()*330,-5-r()*7,-3+r()*5,0,4+r()*4,1+r()*1.1f,false};v.push_back(s);}
    for(size_t i=0;i<v.size();){auto&s=v[i];s.t+=dt;if(s.t>s.l){s=v.back();v.pop_back();continue;}s.x+=s.vx*dt;s.y+=s.vy*dt;s.vy+=(s.red?-22:0)*dt;float u=s.t/s.l,a=std::min(1.f,u*6)*(1-u);Col k=s.red?hex(0xff6a3c,a*.95f):hex(0xfff3cf,a*.55f);float q=s.s;c.poly({{s.x-ox,s.y-q},{s.x-ox+q,s.y},{s.x-ox,s.y+q},{s.x-ox-q,s.y}},k);i++;}}};
}
