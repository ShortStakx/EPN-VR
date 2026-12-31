#include "../src/loose.hpp"
#include <cstdio>
using namespace vr;int bad=0,all=0;void ok(const char*n,bool b,float a=0){all++;bad+=!b;printf("%s %-60s %.2f\n",b?"ok  ":"FAIL",n,a);}
int main(){auto floor_=[](V3 a,V3 b,float r,V3&at,V3&n){/* a floor at 0 and a wall at x=300 */bool h=false;float best=2;if(b.z<r&&a.z>=r-.5f&&b.z<a.z){float u=clampf((a.z-r)/(a.z-b.z),0,1);best=u;n={0,0,1};h=true;}if(b.x>300-r&&b.x>a.x){float u=clampf((300-r-a.x)/(b.x-a.x),0,1);if(u<best){best=u;n={-1,0,0};h=true;}}if(h)at=a+(b-a)*best;return h;};
  for(float hz:{40.f,60.f,120.f}){LooseSet s;LooseThing x;x.at.p={0,0,120};x.half={1.2f,3,9};x.mid={0,1,-8};x.v={260,40,120};x.w={5,-7,3};int i=s.add(x);float t=0,top=0,low=99,pen=0;bool b=false;for(;t<6&&!s.a[i].rest;t+=1/hz){s.step(1/hz,{},floor_);V3 c=s.a[i].centre();if(c.z<3)b=true;if(b)top=std::max(top,c.z);low=std::min(low,c.z);pen=std::max(pen,c.x-300);}
    ok("it comes to rest",s.a[i].rest,t);ok("after a bounce",top>4&&top<60,top);ok("on the floor, not through it",low>1.0f&&std::fabs(s.a[i].centre().z-1.25f)<.4f,s.a[i].centre().z);ok("not through the wall",pen<=0,pen);ok("lying on its flat side",std::fabs(rot(s.a[i].at.r,V3{1,0,0}).z)>.97f,rot(s.a[i].at.r,V3{1,0,0}).z);
    ok("can be found by your hand",s.closest(s.a[i].centre()+V3{0,0,6},9,0)==i);for(int k=0;k<(int)(2.2f*hz);k++)s.step(1/hz,s.a[i].at.p,floor_);ok("still there two seconds later",s.a[i].on);for(int k=0;k<(int)(3*hz);k++)s.step(1/hz,s.a[i].at.p,floor_);ok("gone five seconds after it landed",!s.a[i].on);}
  LooseSet s;for(int k=0;k<14;k++){LooseThing x;x.at.p={(float)k*5,0,50};s.add(x);s.step(.02f,{},floor_);}int n=0;for(auto&x:s.a)n+=x.on;ok("never more than ten",n==10,n);
  LooseThing f;f.at.p={0,0,500};f.v={9000,0,-6000};int i=s.add(f);for(int k=0;k<200;k++)s.step(1/60.f,{},floor_);ok("thrown at full speed it still does not go through",s.a[i].centre().x<300&&s.a[i].centre().z>.5f,s.a[i].centre().x);
  printf("%d/%d passed\n",all-bad,all);return bad;}
