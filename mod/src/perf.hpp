#pragma once
#include "vmath.hpp"
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
namespace vr {
struct Meter{double acc=0,peak=0,avg=0,worst=0;int n=0;using C=std::chrono::steady_clock;C::time_point t;void begin(){t=C::now();}void end(){double u=std::chrono::duration<double,std::micro>(C::now()-t).count();acc+=u;peak=std::max(peak,u);if(++n>=180){avg=acc/n;worst=peak;acc=peak=0;n=0;}}};
// Which step of a frame took long. A stall you can feel is 5 ms or more, and a name beats a guess
struct Steps{using C=std::chrono::steady_clock;C::time_point t;const char*worst="";double ms=0;void begin(){t=C::now();ms=0;worst="";}void at(const char*n){auto q=C::now();double d=std::chrono::duration<double,std::milli>(q-t).count();t=q;if(d>ms){ms=d;worst=n;}}};
// ---------------------------------------------------------------- which class of graphics card is this
enum class Tier{Low,Mid,High};   // GTX 1650 / RTX 3050 / RTX 3070 and up
inline const char*tierName(Tier t){return t==Tier::Low?"light":t==Tier::Mid?"middle":"strong";}
inline Tier tierOf(const std::string&n,int mb){auto has=[&](std::initializer_list<const char*>l){for(auto*x:l)if(n.find(x)!=std::string::npos)return true;return false;};
  if(mb>0&&mb<5000)return Tier::Low;if(has({"GTX 9","GTX 10","GTX 16","RX 5","RX 64","RX 65","Intel(R) UHD","Iris","Arc(TM) A3"})&&!has({"GTX 1070","GTX 1080","GTX 166","RX 57","RX 56"}))return Tier::Low;
  if(has({"RTX 3050","RTX 2050","RTX 2060","RTX 3060 Laptop","RTX 4050","RTX 5050","GTX 166","GTX 1070","GTX 1080","RX 56","RX 57","RX 66","RX 76"}))return Tier::Mid;
  if(has({"RTX 30","RTX 40","RTX 50","RTX 2070","RTX 2080","RX 67","RX 68","RX 69","RX 77","RX 78","RX 79","RX 90"}))return Tier::High;return mb>=11000?Tier::High:mb>0?Tier::Mid:Tier::Low;}
// Pixels of both eyes together worth handing to the headset, and the render scale that gives them. 0: no limit
inline double eyeBudget(Tier t,const std::string&n,int mb){if(t==Tier::Low)return 3.4e6;if(t==Tier::Mid)return mb>7000?6.2e6:4.8e6;/* most of what this game costs goes by the size of the finished picture, not by the size it is drawn at */for(auto*x:{"3090","4080","4090","5070 Ti","5080","5090","7900","9070"})if(n.find(x)!=std::string::npos)return 0;return 11e6;}
inline float eyeScale(double both,unsigned w,unsigned h){double n=2.*w*h;return both<=0||n<=0?0:(float)std::clamp(std::round(std::sqrt(both/n)*50)/50,.4,1.);}
// Room for textures: what is left of the card's memory after the eye buffers, the headset's own share and Windows
inline int texturePool(int mb){return mb>0?std::clamp((int)(mb*.35)-400,700,3000):0;}
// ---------------------------------------------------------------- steps from full quality down to the lowest resolution, cheap to see first
enum Cut{CutGlass=1,CutSparks=2,CutEdges=4,CutClouds=8,CutFar=16,CutFar2=32};   // CutFar: simpler things in the distance
// The engine picks a model's detail by how much of the view it fills. A headset sees twice as much at once as a flat screen, so everything counts as half the size and turns crude far too near.
// This is by how much: the headset's lens against the flat game's own picture (100 degrees across, 16:9)
inline float lensShare(float m00,float m11){const float flat=.745f,h=.5f*std::max(m00,m11);return h>.15f&&h<2.5f?std::clamp(h/flat,.4f,1.f):.58f;}
struct Detail{float mesh=1,plants=1,people=1,reach=1,tiny=.0002f;};   // engine values: mesh above 1 is cruder, plants and reach below 1 are cruder, tiny: plants smaller than this part of the view are left out
inline Detail detailFor(Tier t,int preset,unsigned cuts,int cpu,float boost,float lens){float c=preset>1||t==Tier::Low?2.0f:preset==1||t==Tier::Mid?1.5f:1.28f;if(cuts&CutFar)c*=1.25f;if(cuts&CutFar2)c*=1.3f;c*=1+.28f*cpu;c*=boost<=1?.7f+.3f*boost:1+.4f*(boost-1);
  Detail d;d.mesh=std::clamp(lens*c,.45f,3.f);d.plants=std::clamp(1/(lens*c),.35f,2.f);d.people=std::clamp(1.3f/c,.35f,1.f);d.reach=std::clamp((t==Tier::Low||preset>1?.75f:t==Tier::Mid||preset==1?.92f:1.f)*(cuts&CutFar2?.88f:1.f)*(1-.12f*cpu),.5f,1.f);d.tiny=(t==Tier::Low||preset>1?.0012f:t==Tier::Mid||preset==1?.0006f:.0003f)*(1+cpu);return d;}
struct Rung{float scale;unsigned cuts;double cost;};
struct LadderWant{Tier tier=Tier::Mid;bool cuts=true,edges=false,dlss=false;int lo=70;bool operator==(const LadderWant&)const=default;};
inline std::vector<Rung> makeLadder(const LadderWant&w){std::vector<Rung>o;double fx=1;unsigned c=0;auto px=[](float s){return .25+.75*s*s/1e4;};   // a quarter of the frame does not care about resolution
  float s=w.dlss?200/3.f:100;auto add=[&]{o.push_back({s,c,fx*px(s)});};add();
  if(w.cuts){c|=CutGlass;fx*=.97;add();c|=CutSparks;fx*=.97;add();}
  if(w.edges&&!w.dlss){c|=CutEdges;fx*=.93;add();c&=~CutEdges;fx/=.93;}   // the engine centres it on the full picture, so it only fits at 100 %
  if(w.dlss){s=58;add();s=50;add();return o;}
  for(int v=w.edges?90:95;v>=std::max(50,w.lo);v-=5){s=(float)v;if(v==85&&w.cuts){c|=CutFar;fx*=.97;}if(v==70&&w.cuts){c|=CutFar2;fx*=.96;}if(v==80&&w.cuts&&w.tier!=Tier::High){c|=CutClouds;fx*=.97;}add();}
  if(o.back().scale>w.lo){s=(float)w.lo;add();}return o;}
// ---------------------------------------------------------------- the controller
// One look at the game every half second
struct Look{int frames=0,late=0;double sec=0,worst=0,gpu=-1,other=0,cpu=-1;};   // gpu, cpu: ms per frame, -1 unknown. other: share of the card used by SteamVR and the rest
// Follows the card's real working time when it is known, so a slow processor, a loading screen or a stall never costs picture. Without it, it goes by late frames and undoes itself if fewer pixels did not help
struct Pilot{std::vector<Rung> r;int at=0;float hz=72;int goal=1;double wait=4,calm=0,since=99,skip=0;int hot=0,cpuLevel=0;double cpuBad=0,cpuGood=0;bool raised=false;int tries=0;double before=0,lock=0;const char*bound="?";bool useless=false;double load=0,low=0,easy=0;bool settled=false;/* true once, when the rate we aim for was changed */
  double period()const{return 1000./hz;}double goalMs()const{return period()*goal;}
  double budget(const Look&k)const{return goalMs()*(.90-std::clamp(k.other,0.,.35));}
  void start(std::vector<Rung> v,Tier t){double was=r.empty()?-1:r[at].scale;r=std::move(v);at=0;if(was<0){if(t!=Tier::High)while(at+1<(int)r.size()&&r[at].scale>85)at++;}else while(at+1<(int)r.size()&&r[at].scale>was)at++;hot=0;calm=0;}
  void setHz(float h,Tier t){hz=h;goal=h>100&&t!=Tier::High?2:1;low=easy=0;}   // 120 Hz means 8.3 ms, out of reach for these cards: a steady half of it beats jumping between 60 and 40
  void pause(double s){skip=std::max(skip,s);hot=0;calm=0;}
  bool move(int d){int n=std::clamp(at+d,0,(int)r.size()-1);if(n==at)return false;at=n;since=0;hot=0;calm=0;return true;}
  bool look(const Look&k){   // true when the rung changed
    since+=k.sec;if(k.frames<8||r.empty())return false;if(k.worst>.12){skip=std::max(skip,1.);return false;}if(skip>0){skip-=k.sec;return false;}
    double share=(double)k.late/k.frames,ms=k.sec*1000/k.frames;bool late=share>.12;
    bound=k.gpu>=0&&k.gpu>=.85*std::min(ms,goalMs())?"graphics card":k.cpu>.75*std::min(ms,goalMs())?"processor":late?k.gpu>=0?"headset timing or short stalls":"unknown":"nothing, on time";
    if(late&&k.gpu>=0&&k.gpu<.85*budget(k)&&k.cpu>.7*goalMs()){cpuBad+=k.sec;cpuGood=0;if(cpuBad>3&&cpuLevel<3){cpuLevel++;cpuBad=0;}}else{cpuBad=0;if(!late&&k.cpu>=0&&k.cpu<.55*goalMs()){if((cpuGood+=k.sec)>40&&cpuLevel>0){cpuLevel--;cpuGood=0;}}else cpuGood=0;}
    if(k.gpu<0)return blind(share,k.sec);
    load=k.gpu/std::max(1.,budget(k));
    // The lowest picture and still too slow: a steady rate one step down, with a sharp picture, beats a blurred one that misses its beat all the time
    if(at+1>=(int)r.size()&&load>1.12){if((low+=k.sec)>8&&goal<(hz>100?3:2)){goal++;low=easy=0;settled=true;at=std::max(0,at-3);since=0;return true;}}else low=std::max(0.,low-k.sec);
    if(goal>1&&at==0&&load<.58*(goal-1)/goal*1.5){if((easy+=k.sec)>40){goal--;easy=0;settled=true;return true;}}else easy=0;
    if(load>1){hot++;calm=0;if((load>1.25||hot>=2)&&since>.9){if(raised&&since<10)wait=std::min(wait*2,120.);raised=false;int d=1;double c=r[at].cost;while(at+d<(int)r.size()-1&&d<4&&load*r[at+d].cost/c>.97)d++;return move(d);}return false;}
    hot=0;if(at>0&&load*r[at-1].cost/r[at].cost<.88){if((calm+=k.sec)>wait){raised=true;return move(-1);}}else calm=0;if(raised&&since>30){raised=false;wait=std::max(4.,wait*.5);}return false;}
  bool blind(double share,double sec){if(lock>0){lock-=sec;return false;}
    if(share>.12){calm=0;if(++hot<2||since<1.2)return false;if(!tries)before=share;if(tries>=4&&share>.8*before){tries=0;lock=120;useless=true;return move(-4);}tries++;if(raised&&since<20)wait=std::min(wait*2,120.);raised=false;return move(1);}
    hot=0;if(share<.02){useless=false;if((calm+=sec)>std::max(wait,8.)&&at>0){raised=true;tries=0;return move(-1);}if(raised&&since>30){raised=false;tries=0;wait=std::max(4.,wait*.5);}}else calm=0;return false;}
};
// Frames into looks. A frame is late when it misses the rate we aim for
struct Tally{Look k;void frame(double dt,double goalMs){k.frames++;k.sec+=dt;k.worst=std::max(k.worst,dt);if(dt*1000>goalMs*1.35)k.late++;}bool due()const{return k.sec>=.5;}Look take(){Look o=k;k=Look{};return o;}};
// The headset's rate out of UEVR's own log: "Got first valid poses at time: a b 8333300", the last number is one refresh in nanoseconds
inline float hzFromLog(const char*line){auto*p=strstr(line,"Got first valid poses at time:");if(!p)return 0;double a,b,c;if(sscanf(p+30,"%lf %lf %lf",&a,&b,&c)!=3||c<4e6||c>4e7)return 0;double h=1e9/c;for(double x:{60.,72.,80.,90.,100.,120.,144.})if(std::fabs(h-x)<x*.03)return (float)x;return (float)h;}
// Replaces or adds one key in a "key=value" file
inline std::string setKey(std::string t,const std::string&k,const std::string&v){size_t i=0;while(i<t.size()){size_t e=t.find('\n',i);if(e==std::string::npos)e=t.size();if(!t.compare(i,k.size()+1,k+"=")){size_t q=e;if(q>i&&t[q-1]=='\r')q--;return t.replace(i,q-i,k+"="+v);}i=e+1;}if(!t.empty()&&t.back()!='\n')t+="\n";return t+k+"="+v+"\n";}
}
