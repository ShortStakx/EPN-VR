// The places you stand in while a menu is open, as files: which of the game's models stand where. The Workshop writes them, the mod builds them.
// No engine in here. Centimetres; forward (x) is towards the menu, y is to the right, z is up, 0 is the ground under your feet.
#pragma once
#include "vmath.hpp"
#include <vector>
#include <map>
#include <string>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <algorithm>
namespace scn {
using namespace vr;
enum Life{Still,Burns,Hovers,Drifts,Turns,LifeCount};inline const char*const kLife[LifeCount]={"still","burns","hovers","drifts","turns"};
enum Flag:unsigned{Shadow=1,Far=2/* does not move outwards for a bigger menu */,Land=4/* ground: it widens for a bigger menu */};
struct Item{std::string model;V3 p;Q r;V3 s{1,1,1};int life=Still;unsigned flags=Shadow;std::string look;/* a finish of the game's to wear instead of its own */V3 tint{-1,0,0};bool tinted()const{return tint.x>=0;}};
struct Lamp{V3 p,colour{1,.392f,.098f};float power=460,reach=2000;bool flicker=true;};
struct Plant{V3 p;float yaw=0,s=1;};struct Bed{std::string model;std::vector<Plant> v;};
constexpr int kMostItems=600,kMostLamps=16,kMostPlants=6000,kMostBeds=24;
struct Place{std::vector<Item> items;std::vector<Lamp> lamps;std::vector<Bed> beds;float hour=-1;/* 0 to 24, where there is no sky of the game's own; below 0 is the sky as it comes */
  int plants()const{int n=0;for(auto&b:beds)n+=(int)b.v.size();return n;}bool empty()const{return items.empty()&&lamps.empty()&&!plants();}};
inline bool goodPath(const std::string&s){if(s.size()<8||s.size()>220||s[0]!='/'||s.find("..")!=std::string::npos||s.find('.')==std::string::npos)return false;for(unsigned char c:s)if(c<32||c=='"'||c=='\\'||c>126)return false;return true;}
inline std::string write(const Place&p){std::string o="EPN-VR place 1\n";char b[400];if(p.hour>=0){snprintf(b,400,"hour %.2f\n",p.hour);o+=b;}
  for(auto&i:p.items){snprintf(b,400,"item \"%s\" %.2f %.2f %.2f  %.5f %.5f %.5f %.5f  %.5g %.5g %.5g %s %u",i.model.c_str(),i.p.x,i.p.y,i.p.z,i.r.x,i.r.y,i.r.z,i.r.w,i.s.x,i.s.y,i.s.z,kLife[std::clamp(i.life,0,LifeCount-1)],i.flags);o+=b;if(!i.look.empty()){snprintf(b,400," \"%s\"",i.look.c_str());o+=b;if(i.tinted()){snprintf(b,400," %.4f %.4f %.4f",i.tint.x,i.tint.y,i.tint.z);o+=b;}}o+="\n";}
  for(auto&l:p.lamps){snprintf(b,400,"light %.1f %.1f %.1f  %.3f %.3f %.3f  %.1f %.0f %d\n",l.p.x,l.p.y,l.p.z,l.colour.x,l.colour.y,l.colour.z,l.power,l.reach,l.flicker?1:0);o+=b;}
  for(auto&g:p.beds)if(!g.v.empty()){o+="plants \""+g.model+"\"\n";for(auto&q:g.v){snprintf(b,400,"%.0f %.0f %.1f %.0f %.4g\n",q.p.x,q.p.y,q.p.z,q.yaw,q.s);o+=b;}}return o;}
// Anything that makes no sense is left out, so a damaged file gives a smaller place and never a broken game
inline bool read(const char*t,size_t n,Place&out,int*skipped=nullptr){Place p;int bad=0,plants=0;const char*e=t+n;bool head=false;int bed=-1;auto range=[](V3 v,float m){return finite(v)&&std::fabs(v.x)<m&&std::fabs(v.y)<m&&std::fabs(v.z)<m;};
  while(t<e){const char*q=(const char*)memchr(t,'\n',e-t);if(!q)q=e;std::string l(t,q);t=q+1;while(!l.empty()&&(l.back()=='\r'||l.back()==' '))l.pop_back();if(l.empty()||l[0]=='#')continue;if(!head){if(l.compare(0,12,"EPN-VR place"))return false;head=true;continue;}
    const char*c=l.c_str();auto num=[&](float&f){char*z;f=std::strtof(c,&z);if(z==c)return false;c=z;return true;};auto v3=[&](V3&v){return num(v.x)&&num(v.y)&&num(v.z);};auto sp=[&]{while(*c==' ')c++;};auto quoted=[&](std::string&s){sp();if(*c!='"')return false;const char*z=strchr(c+1,'"');if(!z)return false;s.assign(c+1,z);c=z+1;return goodPath(s);};auto word=[&]{sp();const char*z=c;while(*c&&*c!=' ')c++;return std::string(z,c);};
    if(!l.compare(0,5,"item ")){bed=-1;c+=5;Item i;float f=0;bool ok=quoted(i.model)&&v3(i.p)&&num(i.r.x)&&num(i.r.y)&&num(i.r.z)&&num(i.r.w)&&v3(i.s);std::string w=word();i.life=-1;for(int k=0;k<LifeCount;k++)if(w==kLife[k])i.life=k;ok=ok&&num(f)&&i.life>=0;i.flags=(unsigned)std::clamp(f,0.f,7.f);float m=i.r.x*i.r.x+i.r.y*i.r.y+i.r.z*i.r.z+i.r.w*i.r.w;ok=ok&&m>.5f&&m<2&&range(i.p,60000)&&range(i.s,2000)&&std::min({std::fabs(i.s.x),std::fabs(i.s.y),std::fabs(i.s.z)})>1e-5f;sp();if(ok&&*c){ok=quoted(i.look);sp();if(ok&&*c)ok=v3(i.tint)&&range(i.tint,50);}if(ok&&(int)p.items.size()<kMostItems){i.r=norm(i.r);p.items.push_back(i);}else bad++;}
    else if(!l.compare(0,6,"light ")){bed=-1;c+=6;Lamp a;float f=1;if(v3(a.p)&&v3(a.colour)&&num(a.power)&&num(a.reach)&&num(f)&&range(a.p,60000)&&range(a.colour,20)&&a.power>=0&&a.power<1e6f&&a.reach>1&&a.reach<20000&&(int)p.lamps.size()<kMostLamps){a.flicker=f>0;p.lamps.push_back(a);}else bad++;}
    else if(!l.compare(0,7,"plants ")){c+=7;Bed b;bed=-1;if(quoted(b.model)&&(int)p.beds.size()<kMostBeds){bed=(int)p.beds.size();p.beds.push_back(b);}else bad++;}
    else if(!l.compare(0,5,"hour ")){c+=5;float h;if(num(h)&&h>=0&&h<=24)p.hour=h;else bad++;}
    else if(bed>=0&&(l[0]=='-'||(l[0]>='0'&&l[0]<='9'))){Plant a;if(v3(a.p)&&num(a.yaw)&&num(a.s)&&range(a.p,60000)&&finite(V3{a.yaw,a.s,0})&&a.s>1e-4f&&a.s<500&&plants<kMostPlants){plants++;p.beds[bed].v.push_back(a);}else bad++;}else bad++;}
  if(skipped)*skipped=bad;if(!head)return false;out=std::move(p);return true;}
inline bool load(FILE*f,Place&p,int*skipped=nullptr){if(!f)return false;std::string s;char b[8192];size_t n;while((n=fread(b,1,sizeof b,f))&&s.size()<4000000)s.append(b,n);fclose(f);return read(s.data(),s.size(),p,skipped);}

// ---- how it is put round you
struct Box3{V3 lo,hi;V3 size()const{return hi-lo;}bool ok()const{V3 s=hi-lo;return finite(lo)&&finite(hi)&&len(s)>.01f&&len(s)<1e6f;}};
struct Put{Q r;V3 p,s{1,1,1};};
inline V3 mul(V3 a,V3 b){return{a.x*b.x,a.y*b.y,a.z*b.z};}
inline V3 put(const Put&t,V3 v){return t.p+rot(t.r,mul(v,t.s));}
inline Box3 outline(const Put&t,const Box3&b){Box3 o{{1e9f,1e9f,1e9f},{-1e9f,-1e9f,-1e9f}};for(int i=0;i<8;i++){V3 v=put(t,{i&1?b.hi.x:b.lo.x,i&2?b.hi.y:b.lo.y,i&4?b.hi.z:b.lo.z});o.lo={std::min(o.lo.x,v.x),std::min(o.lo.y,v.y),std::min(o.lo.z,v.z)};o.hi={std::max(o.hi.x,v.x),std::max(o.hi.y,v.y),std::max(o.hi.z,v.z)};}return o;}
// k: how far it is spread out for a big menu. Things move outwards and keep their size, the ground widens
inline Put placed(const Item&i,float k){Put t{i.r,i.p,i.s};if(i.flags&Far)return t;t.p.x*=k;t.p.y*=k;if(i.flags&Land){/* the sides that lie flat */V3 up=rot(inv(i.r),{0,0,1});auto w=[&](float u){return lerpf(k,1,u*u);};t.s=mul(t.s,{w(up.x),w(up.y),w(up.z)});}return t;}
// The menu glides round to wherever you turn, so a whole ring has to stay free, not just the place it hangs at first
constexpr float kRing=315;
inline float ring(float distance,float height,float aspect){return std::hypot(distance*100,height*aspect*50)+45;}
inline float spread(float distance,float height,float aspect){return clampf(ring(distance,height,aspect)/kRing,1,2.4f);}
// ---- life. t is our own clock: the game's stands still in the pause menu
inline float flicker(double t){float a=(float)std::fmod(t,1000.);return .5f+.5f*(.45f*std::sin(a*9.7f)+.30f*std::sin(a*17.3f+1.7f)+.25f*std::sin(a*29.1f+.6f));}   // 0..1
struct Stir{V3 move,grow{1,1,1};float turn=0;};
inline Stir stir(int life,int seed,double t){Stir o;float s=(float)std::fmod(t,3600.);if(life==Burns){float f=flicker(t+seed*.37),g=flicker(t*.8+seed*1.9+5);o.grow={.94f+.10f*g,.94f+.10f*g,.84f+.26f*f};o.turn=6*std::sin(s*1.9f+seed);}
  else if(life==Hovers){o.move.z=3.2f*std::sin(s*1.05f+(seed%7)*.9f);o.turn=1.4f*std::sin(s*.6f);}
  else if(life==Turns)o.turn=s*20;/* a full turn in 18 seconds, and 3600 seconds is a whole number of them */
  else if(life==Drifts){const float span=2600;float u=std::fmod(s*(9+seed%5*2.f)+seed*977.f,span*2);u=(u<span?u:span*2-u)/span;/* there and back, too slow to see it turn */o.move={0,(u*u*(3-2*u)-.5f)*span,18*std::sin(s*.09f+seed)};}return o;}
inline Put stirred(Put t,const Stir&s){t.p+=s.move;t.s=mul(t.s,s.grow);if(s.turn)t.r=norm(yawQ(s.turn*DEG)*t.r);return t;}
}
