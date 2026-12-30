// The launcher's world: flat-shaded floating islands, ruins, poppies and wind, with ink edges. All geometry is generated here.
#pragma once
#include "gfx.hpp"
#include <thread>
#include <functional>
#include <random>
namespace scene {
using namespace gfx;
struct V{float x=0,y=0,z=0;};
inline V operator+(V a,V b){return{a.x+b.x,a.y+b.y,a.z+b.z};}inline V operator-(V a,V b){return{a.x-b.x,a.y-b.y,a.z-b.z};}inline V operator*(V a,float s){return{a.x*s,a.y*s,a.z*s};}
inline float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}inline V cross(V a,V b){return{a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}inline V unit(V a){float l=std::sqrt(dot(a,a));return l>1e-9f?a*(1/l):V{0,1,0};}
struct M{V x{1,0,0},y{0,1,0},z{0,0,1},t;V p(V v)const{return x*v.x+y*v.y+z*v.z+t;}V d(V v)const{return x*v.x+y*v.y+z*v.z;}};
inline M mul(const M&a,const M&b){return{a.d(b.x),a.d(b.y),a.d(b.z),a.p(b.t)};}
inline M rotY(float a){float c=std::cos(a),s=std::sin(a);return{{c,0,-s},{0,1,0},{s,0,c},{}};}inline M rotX(float a){float c=std::cos(a),s=std::sin(a);return{{1,0,0},{0,c,s},{0,-s,c},{}};}inline M rotZ(float a){float c=std::cos(a),s=std::sin(a);return{{c,s,0},{-s,c,0},{0,0,1},{}};}
inline M at(V t){M m;m.t=t;return m;}
struct Tri{V a,b,c;u32 col;float glow;};
using Mesh=std::vector<Tri>;
inline void quad(Mesh&m,V a,V b,V c,V d,u32 k,float g=0){m.push_back({a,b,c,k,g});m.push_back({a,c,d,k,g});}
inline void put(Mesh&o,const Mesh&m,const M&t){for(auto q:m){q.a=t.p(q.a);q.b=t.p(q.b);q.c=t.p(q.c);o.push_back(q);}}
// box from -s to s, top scaled by tx,tz
inline void box(Mesh&o,const M&t,V s,u32 k,float tx=1,float tz=1,float g=0){V p[8];for(int i=0;i<8;i++){bool u=i&4;float X=(i&1?1:-1)*s.x*(u?tx:1),Z=(i&2?1:-1)*s.z*(u?tz:1);p[i]=t.p({X,u?s.y:-s.y,Z});}
  quad(o,p[0],p[2],p[3],p[1],k,g);quad(o,p[4],p[5],p[7],p[6],k,g);quad(o,p[0],p[1],p[5],p[4],k,g);quad(o,p[1],p[3],p[7],p[5],k,g);quad(o,p[3],p[2],p[6],p[7],k,g);quad(o,p[2],p[0],p[4],p[6],k,g);}
// tapered limb between two points
inline void limb(Mesh&o,V a,V b,float ra,float rb,u32 k,V up={0,0,1}){V y=unit(b-a),x=unit(cross(y,up)),z=cross(x,y);const int n=5;for(int i=0;i<n;i++){float u=i*6.2831853f/n,v=(i+1)*6.2831853f/n;auto r=[&](V c,float R,float q){return c+x*(std::cos(q)*R)+z*(std::sin(q)*R);};quad(o,r(a,ra,u),r(a,ra,v),r(b,rb,v),r(b,rb,u),k);o.push_back({b,r(b,rb,u),r(b,rb,v),k,0});o.push_back({a,r(a,ra,v),r(a,ra,u),k,0});}}
struct Rng{u32 s;float operator()(){s^=s<<13;s^=s>>17;s^=s<<5;return (s&0xffffff)/16777216.f;}float r(float a,float b){return a+(b-a)*(*this)();}};
inline u32 tint(u32 c,float k){Col q=hex(c);return pack({q.r*k,q.g*k,q.b*k})&0xffffff;}
struct IslandDef{V c;float r,h;u32 seed;u32 grass;bool ruins;};
inline float topY(const IslandDef&d,float x,float z){return d.r*(.055f*std::sin(x*5.1f/d.r+d.seed)+.05f*std::cos(z*4.3f/d.r+d.seed*1.7f));}
inline Mesh island(const IslandDef&d){Mesh m;Rng q{d.seed*2654435761u|1};const int N=18;float rim[N];for(auto&r:rim)r=q.r(.78f,1.12f);
  auto ring=[&](float f,int i){i%=N;float a=(i+.35f*std::sin(i*9.7f+d.seed))*6.2831853f/N;float R=d.r*f*(f>.5f?rim[i]:1);float x=std::cos(a)*R,z=std::sin(a)*R*.8f;return V{x,topY(d,x,z)-(f>.9f?d.r*.03f:0),z};};
  const float rs[4]={.0f,.34f,.68f,1.f};for(int k=0;k<3;k++)for(int i=0;i<N;i++){V a=ring(rs[k],i),b=ring(rs[k],i+1),c=ring(rs[k+1],i+1),e=ring(rs[k+1],i);u32 g=tint(d.grass,q.r(.9f,1.1f));if(k)m.push_back({a,b,c,g,0});m.push_back({a,c,e,tint(g,q.r(.95f,1.05f)),0});}
  std::vector<V> pr(N),cu(N);for(int i=0;i<N;i++)pr[i]=ring(1,i);const float dr[5]={1.03f,.80f,.55f,.30f,.0f},dy[5]={.10f,.34f,.60f,.86f,1.25f};const u32 rock[5]={0x9a7f74,0x7c6a78,0x675f7c,0x575478,0x4b4c72};
  for(int k=0;k<5;k++){for(int i=0;i<N;i++){float a=(i+.35f*std::sin(i*9.7f+d.seed))*6.2831853f/N;float R=d.r*dr[k]*rim[i]*q.r(.86f,1.1f);cu[i]={std::cos(a)*R,-d.h*dy[k]*q.r(.82f,1.18f),std::sin(a)*R*.8f};if(k==4)cu[i]={q.r(-.05f,.05f)*d.r,-d.h*1.25f,0};}
    for(int i=0;i<N;i++){int j=(i+1)%N;u32 c=tint(rock[k],q.r(.86f,1.14f));m.push_back({pr[i],cu[j],pr[j],c,0});m.push_back({pr[i],cu[i],cu[j],tint(c,q.r(.93f,1.07f)),0});}pr=cu;}
  // low-poly firs
  for(int i=0;i<(int)(d.r*1.5f)+4;i++){float a=q.r(0,6.28f),f=q.r(.25f,.88f)*d.r;float x=std::cos(a)*f*.95f,z=std::sin(a)*f*.72f;if(d.ruins&&x>-d.r*.18f&&x<d.r*.62f&&z<d.r*.32f)continue;V b{x,topY(d,x,z),z};float s=q.r(.55f,1.f);u32 g=tint(0x2c7a6b,q.r(.8f,1.15f));limb(m,b,b+V{0,s*.6f,0},.07f,.06f,0x6b4a3a);for(int k=0;k<3;k++){float y0=s*(.35f+k*.5f),r=s*(.52f-k*.13f);for(int j=0;j<6;j++){float u=j*1.0472f+k,v=u+1.0472f;m.push_back({b+V{0,y0+s*.75f,0},b+V{std::cos(v)*r,y0,std::sin(v)*r},b+V{std::cos(u)*r,y0,std::sin(u)*r},tint(g,1+k*.08f),0});}}}
  if(d.ruins){auto T=[&](float x,float z,float yaw){V b{x*d.r,topY(d,x*d.r,z*d.r),z*d.r};return mul(at(b),rotY(yaw));};
    // ancient machinery: dark slabs, pale caps, ember seams
    struct S{float x,z,w,h,dp,yaw;u32 c;};const S sl[]={{.10f,.05f,.75f,2.6f,.65f,.3f,0x2c3152},{.34f,-.02f,.55f,1.7f,.6f,-.2f,0x39406a},{.50f,.12f,.42f,1.05f,.5f,.5f,0x2c3152},{-.05f,-.10f,.42f,1.25f,.45f,.1f,0x454d78}};
    for(auto&e:sl){M t=T(e.x,e.z,e.yaw);box(m,mul(t,at({0,e.h,0})),{e.w,e.h,e.dp},e.c,.94f,.94f);box(m,mul(t,at({0,e.h*2+.09f,0})),{e.w*1.08f,.10f,e.dp*1.08f},0xe9eef2);box(m,mul(t,at({0,e.h*1.25f,-e.dp-.0f})),{e.w*.11f,e.h*.55f,.05f},0xff8a2a,1,1,1);}
    M a=T(.62f,-.12f,.9f);box(m,mul(mul(a,at({0,.5f,0})),rotZ(.5f)),{1.1f,.16f,.35f},0xd19a35);box(m,mul(mul(T(-.32f,.02f,.4f),at({0,.35f,0})),rotZ(-.3f)),{.9f,.13f,.3f},0xe9eef2);}
  return m;}
struct Rider{V pos;float yaw=0,lean=0,pitch=0,crouch=.4f;V hook;float rope=0;float glow=1;};
inline void rider(Mesh&o,const Rider&r,float t){ // local: board along x, rider faces +x sideways stance, unit = metres
  M w=mul(mul(mul(at(r.pos),rotY(r.yaw)),rotZ(r.pitch)),rotX(r.lean));
  const u32 suit=0xd8452f,dark=0x27304a,pale=0xf1f5f7,skin=0xc98d6b,vis=0x18202f;
  { // board: six-sided deck with raised nose and ember jets
    V d[6]={{-.95f,0,-.16f},{-.70f,0,-.26f},{.72f,0,-.26f},{1.08f,.10f,0},{.72f,0,.26f},{-.70f,0,.26f}},e[6];V tl{-.95f,0,.16f};(void)tl;for(int i=0;i<6;i++)e[i]=d[i]+V{0,-.09f,0};
    for(int i=1;i<5;i++)o.push_back({w.p(d[0]),w.p(d[i+1]),w.p(d[i]),pale,0});for(int i=1;i<5;i++)o.push_back({w.p(e[0]),w.p(e[i]),w.p(e[i+1]),dark,0});for(int i=0;i<6;i++){int j=(i+1)%6;quad(o,w.p(d[i]),w.p(d[j]),w.p(e[j]),w.p(e[i]),dark);}
    box(o,mul(w,at({-.45f,-.13f,0})),{.16f,.04f,.12f},0xffa13a,.8f,.8f,1);box(o,mul(w,at({.45f,-.13f,0})),{.16f,.04f,.12f},0xffa13a,.8f,.8f,1);box(o,mul(w,at({0,.012f,0})),{.30f,.012f,.05f},0xffa13a,1,1,1);}
  float c=r.crouch,hipY=.86f-.34f*c;V hip{-.06f,hipY,.02f};V fF{.40f,.06f,.02f},fB{-.42f,.06f,0};
  auto L=[&](V a,V b,float ra,float rb,u32 k){limb(o,w.p(a),w.p(b),ra,rb,k,w.d({0,0,1}));};
  V kF{.34f+.08f*c,(hipY)*.55f+.04f,-.16f-.12f*c},kB{-.36f-.05f*c,(hipY)*.52f+.03f,-.18f-.12f*c};
  L(hip+V{.09f,0,0},kF,.105f,.08f,dark);L(kF,fF+V{0,.08f,0},.078f,.06f,dark);L(hip+V{-.09f,0,0},kB,.105f,.08f,dark);L(kB,fB+V{0,.08f,0},.078f,.06f,dark);
  box(o,mul(w,at(fF+V{0,.02f,-.04f})),{.07f,.06f,.15f},pale);box(o,mul(w,at(fB+V{0,.02f,-.04f})),{.07f,.06f,.15f},pale);
  V ch=hip+V{.10f+.10f*c,.47f-.06f*c,-.05f-.06f*c};L(hip+V{0,-.03f,0},hip+V{.03f,.16f,-.01f},.145f,.135f,dark);L(hip+V{.03f,.12f,-.01f},ch,.135f,.19f,suit);L(ch,ch+V{.03f,.09f,-.01f},.19f,.09f,suit);
  V nk=ch+V{.05f,.11f,-.02f},hd=nk+V{.05f,.15f,-.02f};L(nk+V{0,-.03f,0},nk+V{.02f,.07f,0},.05f,.05f,skin);
  // head turned to travel (+x), wearing the headset
  M H=mul(w,mul(at(hd),rotZ(-.10f*c)));box(o,H,{.105f,.13f,.095f},skin,.9f,.9f);box(o,mul(H,at({-.03f,.075f,0})),{.115f,.085f,.108f},0x3a2a2c,.72f,.72f);box(o,mul(H,at({.125f,.015f,0})),{.065f,.062f,.115f},pale,.92f,.94f);box(o,mul(H,at({.186f,.012f,0})),{.012f,.045f,.10f},vis);box(o,mul(H,at({-.01f,.03f,0})),{.118f,.018f,.104f},pale);
  float sway=std::sin(t*1.7f)*.03f;V sF=ch+V{.12f,.03f,-.13f},sB=ch+V{-.10f,.03f,.12f};V hF=r.rope>0?sF+V{.30f,.34f,-.08f}:ch+V{.52f,-.02f+sway,-.26f};V eF=(sF+hF)*.5f+V{.02f,-.11f,-.05f};V hB=ch+V{-.48f,-.02f-sway,.22f},eB=(sB+hB)*.5f+V{0,-.10f,.04f};
  L(sF,eF,.075f,.06f,suit);L(eF,hF,.058f,.045f,suit);L(sB,eB,.075f,.06f,suit);L(eB,hB,.058f,.045f,suit);
  for(V h:{hF,hB}){box(o,mul(w,at(h)),{.05f,.05f,.045f},pale);box(o,mul(w,mul(at(h+V{.06f,.03f,0}),rotZ(.4f))),{.06f,.02f,.06f},vis);}
  if(r.rope>0){V a=w.p(hF),b=r.hook;V dir=b-a;for(int i=0;i<1;i++)limb(o,a,a+dir*r.rope,.02f,.012f,0xffc04a);for(auto it=o.end()-15;it!=o.end();++it)it->glow=1;}
}
struct View{ // camera
  float fov=.92f;V eye{0,2.2f,-14};float yaw=0,pitch=.02f;};
class Renderer{
public:
  int W=0,H=0;std::vector<u32> col;std::vector<float> dep;std::vector<uint16_t> nid;int threads=std::max(1u,std::min(6u,std::thread::hardware_concurrency()));
  Mesh world,frame;std::vector<IslandDef> defs;struct Pop{V p;float s,ph;};std::vector<Pop> pops;std::vector<V> grassA;std::vector<float> cloud;std::vector<Col> base;int bw=0,bh=0;Mesh rocks[3];
  V land{4.9f,2.05f,3.0f};
  Renderer(){
    defs={{{6.2f,1.5f,5.5f},4.6f,4.4f,7,0x49b18a,true},{{-3.2f,5.2f,24},4.2f,4.4f,3,0x46a98c,false},{{16.5f,5.6f,26},5.4f,5.6f,11,0x4db08a,false},{{3.5f,8.6f,44},6.5f,7.5f,5,0x54b496,true},{{-15,2.2f,46},9.5f,8.5f,9,0x54b496,false},{{27,-1.5f,58},12,11,13,0x54b496,false}};
    for(auto&d:defs)put(world,island(d),at(d.c));
    Rng q{99};// far slabs drifting with the ruins
    for(int i=0;i<3;i++){IslandDef d{{},1,.9f,(u32)(31+i*7),0x7c6a78,false};Rng z{(u32)(i+5)*977};Mesh&m=rocks[i];V p[8];for(auto&v:p){(void)v;}for(int k=0;k<8;k++)p[k]={(k&1?1:-1)*z.r(.5f,1.1f),(k&4?1:-1)*z.r(.35f,.8f),(k&2?1:-1)*z.r(.5f,1.1f)};u32 c=i==1?0x8a7078:0x5e5a7e;quad(m,p[0],p[2],p[3],p[1],tint(c,.8f));quad(m,p[4],p[5],p[7],p[6],0x49a184);quad(m,p[0],p[1],p[5],p[4],c);quad(m,p[1],p[3],p[7],p[5],tint(c,1.1f));quad(m,p[3],p[2],p[6],p[7],c);quad(m,p[2],p[0],p[4],p[6],tint(c,.92f));}
    for(int i=0;i<520;i++){float z=q.r(-10.8f,-3.2f);float x=q.r(-1.0f,1.0f)*(z+14.6f)*1.15f+q.r(-.3f,.3f);pops.push_back({{x,hill(x,z),z},q.r(.7f,1.25f),q.r(0,6.28f)});}
    for(int i=0;i<1500;i++){float z=q.r(-11.2f,-2.8f);float x=q.r(-1.0f,1.0f)*(z+14.8f)*1.2f;grassA.push_back({x,hill(x,z),z});}
    cloud.resize(512*256);for(int y=0;y<256;y++)for(int x=0;x<512;x++){float v=0,a=.5f;for(int o=0;o<5;o++){int f=2<<o;v+=a*noise(x*f/512.f,y*f*3.1f/256.f+o*17,f);a*=.55f;}cloud[y*512+x]=v;}
  }
  static float hill(float x,float z){return .10f+.24f*std::sin(x*.55f+1.2f)+.18f*std::sin(z*.9f+x*.3f)-.055f*(z+8)*(z+8)*(z>-8?1:.0f);}
  static float hash(int x,int y){u32 h=(u32)x*374761393u+(u32)y*668265263u;h=(h^h>>13)*1274126177u;return ((h^h>>16)&0xffff)/65535.f;}
  static float noise(float x,float y,int per){int X=(int)std::floor(x),Y=(int)std::floor(y);float fx=x-X,fy=y-Y;fx=fx*fx*(3-2*fx);fy=fy*fy*(3-2*fy);auto h=[&](int a,int b){return hash(((a%per)+per)%per,b);};float a=h(X,Y)+(h(X+1,Y)-h(X,Y))*fx,b=h(X,Y+1)+(h(X+1,Y+1)-h(X,Y+1))*fx;return a+(b-a)*fy;}
  template<class F>void par(int n,F f){if(threads<=1||n<2){f(0,n);return;}std::vector<std::thread> t;int k=std::min(threads,n);for(int i=0;i<k;i++)t.emplace_back([=,&f]{f(n*i/k,n*(i+1)/k);});for(auto&x:t)x.join();}
  static constexpr u32 zenith=0x0e4a94,mid=0x2b8ed0,haze=0xc6f1ee;
  static Col sky(float v){return v<.5f?mix(hex(zenith),hex(mid),ease(v/.5f)):mix(hex(mid),hex(haze),ease((v-.5f)/.42f));}
  // draws the scene behind the UI. progress<0: idle. 0..1: rider crosses the sky to the island. ready: rider rests at the island
  void draw(Canvas&c,float t,float progress,float ready,float px,float py){
    const int SS=2;W=c.w*SS;H=c.h*SS;col.resize((size_t)W*H);dep.resize((size_t)W*H);nid.resize((size_t)W*H);
    float asp=(float)c.w/c.h;V eye{px*.55f,2.3f+py*.25f,-14};float yaw=px*.012f,f=1/std::tan(.46f);float cy=std::cos(yaw),sy=std::sin(yaw);
    // --- frame geometry
    frame=world;Mesh dyn;
    for(int i=0;i<16;i++){float a=i*2.39996f;V p{6.2f+std::cos(a)*(5.6f+(i%4)*1.7f),1.2f+std::sin(i*1.3f)*2.6f+.12f*std::sin(t*.6f+i),6+std::sin(a)*4.5f+(i%3)*5};M m=mul(at(p),mul(rotY(a+t*.07f*(i%2?1:-1)),rotX(i*.7f+t*.04f)));float s=.14f+.30f*hash(i,5);m.x=m.x*s;m.y=m.y*s;m.z=m.z*s;put(frame,rocks[i%3],m);}
    // foreground poppy hill
    for(int i=0;i<26;i++)for(int j=0;j<9;j++){auto v=[&](int a,int b){float z=-11.6f+b*1.05f;float x=(a/13.f-1)*(z+15.5f)*1.45f;return V{x,hill(x,z),z};};u32 g=tint(j<3?0x1f6f63:0x2f8f74,.92f+.16f*hash(i,j));quad(frame,v(i,j),v(i,j+1),v(i+1,j+1),v(i+1,j),g);}
    for(size_t i=0;i<grassA.size();i++){V p=grassA[i];float w=std::sin(t*2.1f+p.x*1.4f+p.z)*.05f+.05f;float h=.16f+.14f*hash((int)i,3);frame.push_back({p+V{-.018f,0,0},p+V{w,h,0},p+V{.018f,0,0},tint(0x43a884,.75f+.5f*hash((int)i,8)),.18f});}
    for(auto&p:pops){float w=std::sin(t*1.9f+p.p.x*1.4f+p.p.z+p.ph*.2f)*.06f+.05f;V h=p.p+V{w,.30f*p.s,0};float r=.070f*p.s;frame.push_back({p.p+V{-.008f,0,0},h,p.p+V{.008f,0,0},0x2b7f66,.1f});V u{0,.085f*p.s,0};V q[4]={h+V{-r,0,-r*.5f}+u,h+V{r,0,-r*.5f}+u,h+V{r*.8f,0,r*.7f}+u,h+V{-r*.8f,0,r*.7f}+u};for(int k=0;k<4;k++)frame.push_back({h,q[(k+1)&3],q[k],k&1?0xf4583au:0xd63c28u,.30f});frame.push_back({q[0]+V{0,-.02f,0},q[1]+V{0,-.02f,0},h+V{0,.02f,0},0x7a1f22,.2f});}
    Rider R;V home{2.3f,2.5f,.4f};float bob=std::sin(t*1.3f)*.10f;
    if(progress>=0){float u=ease(progress);V a=home,b=defs[0].c+V{.42f,6.05f,.2f};V m1{-2.6f,.6f,-1.5f},m2{-1.2f,8.6f,4.5f};float v=1-u;R.pos=a*(v*v*v)+m1*(3*v*v*u)+m2*(3*v*u*u)+b*(u*u*u);V tan=(m1-a)*(3*v*v)+(m2-m1)*(6*v*u)+(b-m2)*(3*u*u);R.yaw=-std::atan2(tan.z,tan.x)*.7f;R.pitch=std::atan2(tan.y,std::sqrt(tan.x*tan.x+tan.z*tan.z))*.7f;R.lean=-.32f*std::sin(u*9);R.crouch=.75f;R.pos.y+=bob*.5f;trail(dyn,a,m1,m2,b,u);}
    else if(ready>0){V b=defs[0].c+V{.42f,6.05f,.2f};R.pos=b+V{std::sin(t*.5f)*.18f,bob*.6f+.05f,0};R.yaw=.20f+std::sin(t*.5f+.8f)*.16f;R.lean=std::cos(t*.5f)*.14f;R.crouch=.35f;}
    else{R.pos=home+V{std::sin(t*.45f)*.5f,bob,0};R.yaw=.25f+std::cos(t*.45f)*.15f;R.lean=-std::cos(t*.45f)*.16f;R.pitch=.05f*std::sin(t*.9f);R.crouch=.5f;}
    float big=1.28f;Mesh rm;Rider R0=R;R0.pos={};if(progress>.45f&&progress<.98f){R0.rope=sat((progress-.45f)*9);R0.hook=(defs[0].c+V{.45f,5.2f,-.5f}-R.pos)*(1/big);}rider(rm,R0,t);M rs=at(R.pos);rs.x=rs.x*big;rs.y=rs.y*big;rs.z=rs.z*big;size_t riderStart=frame.size();put(frame,rm,rs);
    size_t trailStart=frame.size();
    // --- project
    struct S{float x[3],y[3],z[3];u32 c;uint16_t id;float top,bot;};std::vector<S> st;st.reserve(frame.size());V sun=unit({.55f,.62f,-.56f});
    for(size_t i=0;i<frame.size();i++){auto&q=frame[i];V p[3]={q.a,q.b,q.c};S s;bool bad=false;V v[3];for(int k=0;k<3;k++){V d=p[k]-eye;v[k]={d.x*cy-d.z*sy,d.y,d.x*sy+d.z*cy};if(v[k].z<.25f)bad=true;}if(bad)continue;
      for(int k=0;k<3;k++){s.x[k]=(v[k].x*f/asp/v[k].z*.5f+.5f)*W;s.y[k]=(.5f-(v[k].y*f/v[k].z)*.5f)*H;s.z[k]=1/v[k].z;}
      s.top=std::min({s.y[0],s.y[1],s.y[2]});s.bot=std::max({s.y[0],s.y[1],s.y[2]});if(s.bot<0||s.top>H||std::max({s.x[0],s.x[1],s.x[2]})<0||std::min({s.x[0],s.x[1],s.x[2]})>W)continue;
      V n=unit(cross(q.b-q.a,q.c-q.a));if(dot(n,q.a-eye)>0)n=n*-1;float l=std::max(0.f,dot(n,sun)),up=n.y*.5f+.5f;Col b=hex(q.col);Col lit{b.r*(.30f+.95f*l+.26f*up),b.g*(.34f+.90f*l+.32f*up),b.b*(.46f+.74f*l+.40f*up)};lit=mix(lit,b,q.glow);if(q.glow>.9f)lit=mix(lit,{1.f,.82f,.50f},.25f+.15f*std::sin(t*3));
      float zz=(v[0].z+v[1].z+v[2].z)/3;float fog=sat((zz-15)/52);fog=1-(1-fog)*(1-fog);Col h=mix(hex(0x6fc3e2),hex(haze),sat((s.bot/H-.15f)*1.3f));lit=mix(lit,h,fog*.93f*(q.glow>.9f?.6f:1));s.c=pack(lit);
      V an=n;int qn=(int)((an.x+1)*7.4f)*225+(int)((an.y+1)*7.4f)*15+(int)((an.z+1)*7.4f);s.id=(uint16_t)(1+(qn%8000)+(i>=riderStart?20000:0)+(zz<4.8f&&q.glow>.05f&&i<riderStart?40000:0));st.push_back(s);}
    (void)trailStart;
    // --- raster in bands
    par(H/16+1,[&](int b0,int b1){int y0=b0*16,y1=std::min(H,b1*16);for(int y=y0;y<y1;y++){std::fill(&dep[(size_t)y*W],&dep[(size_t)y*W]+W,0.f);std::fill(&nid[(size_t)y*W],&nid[(size_t)y*W]+W,0);}
      for(auto&s:st){if(s.bot<y0||s.top>=y1)continue;float A=(s.x[1]-s.x[0])*(s.y[2]-s.y[0])-(s.x[2]-s.x[0])*(s.y[1]-s.y[0]);if(std::fabs(A)<.01f)continue;float ia=1/A;int ya=std::max(y0,(int)std::ceil(s.top-.5f)),yb=std::min(y1-1,(int)std::floor(s.bot-.5f));
        float dzx=((s.z[1]-s.z[0])*(s.y[2]-s.y[0])-(s.z[2]-s.z[0])*(s.y[1]-s.y[0]))*ia,dzy=((s.x[1]-s.x[0])*(s.z[2]-s.z[0])-(s.x[2]-s.x[0])*(s.z[1]-s.z[0]))*ia;
        for(int y=ya;y<=yb;y++){float Y=y+.5f,l=1e9,r=-1e9;for(int k=0;k<3;k++){int n=(k+1)%3;float a=s.y[k],b=s.y[n];if((a<=Y)==(b<=Y))continue;float x=s.x[k]+(Y-a)/(b-a)*(s.x[n]-s.x[k]);l=std::min(l,x);r=std::max(r,x);}int xa=std::max(0,(int)std::ceil(l-.5f)),xb=std::min(W-1,(int)std::floor(r-.5f));size_t o=(size_t)y*W;float z=s.z[0]+(xa+.5f-s.x[0])*dzx+(Y-s.y[0])*dzy;for(int x=xa;x<=xb;x++,z+=dzx)if(z>dep[o+x]){dep[o+x]=z;col[o+x]=s.c;nid[o+x]=s.id;}}}});
    // --- sky, ink edges, resolve
    float drift=t*.006f;float sx=.80f*c.w,syy=.17f*c.h;if(bw!=c.w||bh!=c.h){bw=c.w;bh=c.h;base.resize((size_t)bw*bh);for(int y=0;y<bh;y++){Col sk=sky((y+.5f)/bh*1.12f);for(int x=0;x<bw;x++){float dx=(x-sx)/bh,dy=(y-syy)/bh,d2=dx*dx+dy*dy;Col b=mix(sk,{1,1,.95f},sat(.0042f/(d2+.0042f)*1.05f));base[(size_t)y*bw+x]=mix(b,{1,.98f,.90f},.22f*std::exp(-d2*7));}}}
    par(c.h,[&](int a,int b){for(int y=a;y<b;y++){float v=(y+.5f)/c.h;for(int x=0;x<c.w;x++){
        size_t o0=(size_t)(y*SS)*W+x*SS;bool full=dep[o0]>0&&dep[o0+1]>0&&dep[o0+W]>0&&dep[o0+W+1]>0;Col bg=base[(size_t)y*c.w+x];float u=(float)x/c.w;if(!full&&v<.8f){float cx=(u*.55f+drift)*512,cyv=(v*.8f)*256;int X=(int)cx&511,X1=(X+1)&511,Yv=std::min(254,(int)cyv);float fx=cx-std::floor(cx),fy=cyv-(int)cyv;float q=(cloud[Yv*512+X]*(1-fx)+cloud[Yv*512+X1]*fx)*(1-fy)+(cloud[(Yv+1)*512+X]*(1-fx)+cloud[(Yv+1)*512+X1]*fx)*fy;q=sat((q-.50f)*3.2f)*sat((v-.03f)*4)*.55f;bg=mix(bg,{.93f,.99f,1},q);}
        float R_=0,G_=0,B_=0;for(int j=0;j<SS;j++)for(int i=0;i<SS;i++){size_t o=(size_t)(y*SS+j)*W+x*SS+i;float z=dep[o];Col q=bg;if(z>0){u32 k=col[o];q={(k>>16&255)/255.f,(k>>8&255)/255.f,(k&255)/255.f};
              // ink: silhouettes and creases, thinning with distance
              if(x>0&&y>0&&x<c.w-1&&y<c.h-1&&nid[o]<40000){float e=0;const int of[4]={1,-1,W,-W};for(int k2=0;k2<4;k2++){size_t n=o+of[k2]*(z>.075f?2:1);float dz=z-dep[n];if(dz>z*.10f&&nid[n]<40000)e=1;else if(nid[n]!=nid[o]&&std::fabs(dz)<z*.10f&&nid[n]<40000)e=std::max(e,.34f);}if(e>0){float str=sat((z-.016f)*17)*.72f;q=mix(q,{.07f,.10f,.22f},e*str);}}}
            R_+=q.r;G_+=q.g;B_+=q.b;}
        float dn=(((x*73+y*151)&15)-7.5f)/16/255;c.px[(size_t)y*c.w+x]=pack({R_*.25f+dn,G_*.25f+dn,B_*.25f+dn});}}});
    // --- light: far beacons, wind, the ribbon behind the rider
    auto proj=[&](V p){V d=p-eye;float zz=d.x*sy+d.z*cy;return P{(( d.x*cy-d.z*sy)*f/asp/zz*.5f+.5f)*c.w/c.s,(.5f-d.y*f/zz*.5f)*c.h/c.s};};
    auto beam=[&](V b,float w,float a){P p=proj(b),q=proj(b+V{0,30,0});float pw=w/c.s;q.y=std::max(q.y,-40.f);float m=p.y-(p.y-q.y)*.12f;for(int k=0;k<2;k++){float g=k?pw*.30f:pw;Col hot=k?hex(0xfff3da,a):hex(0xff9a3c,a*.8f),z=fade(hot,0);c.poly({{p.x-g,q.y},{p.x+g,q.y},{p.x+g,m},{p.x-g,m}},z,&hot);c.poly({{p.x-g,m},{p.x+g,m},{p.x+g*.2f,p.y+4},{p.x-g*.2f,p.y+4}},hot,&z);}};
    beam({3.5f,8.8f,44},4.5f*c.s,.6f);beam({-15,3,46},4*c.s,.45f);if(ready>0)beam(defs[0].c+V{.45f,5.4f,.2f},7*c.s,.75f*ready);
    for(auto&q:dyn){Col k=hex(q.col,q.glow);P a=proj(q.a),b=proj(q.b),d=proj(q.c);c.poly({a,b,d},k);}
    float U=c.w/c.s,Vh=c.h/c.s;for(int i=0;i<26;i++){float sp=520+780*hash(i,1);float len=70+190*hash(i,2);float x=std::fmod(hash(i,3)*3000+t*sp,U+len*2+900)-len-300;float y=Vh*(.05f+.74f*hash(i,4));float a=(.10f+.20f*hash(i,6))*(progress>=0?1.6f:1);x=U-x;for(int k=0;k<3;k++)c.line({x+len*k/3,y},{x+len*(k+1)/3,y},.9f+.8f*hash(i,7),{1,1,1,a*(1-k*.33f)});}
  }
private:
  void trail(Mesh&o,V a,V m1,V m2,V b,float u){V pr[2];bool has=false;const int n=46;for(int i=0;i<=n;i++){float q=std::max(0.f,u-.42f)+(u-std::max(0.f,u-.42f))*i/n;float v=1-q;V p=a*(v*v*v)+m1*(3*v*v*q)+m2*(3*v*q*q)+b*(q*q*q);float w=.55f*(float)i/n;V c[2]={p+V{0,w*.35f-.12f,0},p+V{0,-w*.35f-.12f,0}};if(has){u32 k=pack(mix(hex(0xf04a24),hex(0xffd35a),(float)i/n))&0xffffff;float al=.85f*(float)i/n;o.push_back({pr[0],c[0],c[1],k,al});o.push_back({pr[0],c[1],pr[1],k,al});}pr[0]=c[0];pr[1]=c[1];has=true;}}
};
}
