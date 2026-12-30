#include "../src/sim.hpp"
#include <cstdio>
using namespace sim;int bad=0;void ok(const char*n,bool c){printf("%s %s\n",c?"ok  ":"FAIL",n);bad+=!c;}
int main(){Player p;Keys k;p.step(k,.01f);V3 f=rot(p.head.q,{0,0,-1});ok("starts level, facing ahead",f.z<-.999f);
 auto hit=[&](int i){V3 d=rot(p.aim[i].q,{0,0,-1}),t=p.head.p+rot(p.head.q,{0,0,-p.aimDist})-p.aim[i].p;return len(cross(d,t))/len(t);};ok("both hands point at the middle of the view",hit(0)<.001f&&hit(1)<.001f);
 k.dx=100;p.step(k,.01f);f=rot(p.head.q,{0,0,-1});ok("mouse right turns right",f.x>.1f);k.dx=0;k.dy=100;p.step(k,.01f);f=rot(p.head.q,{0,0,-1});ok("mouse down looks down",f.y<-.1f);ok("hands still on target after turning",hit(0)<.001f&&hit(1)<.001f);k={};
 p.resetAll();p.mode=Right;V3 a=p.aim[1].p,l;p.step(k,.01f);a=p.aim[1].p;l=p.aim[0].p;k.dx=100;p.step(k,.01f);ok("hand mode moves only that hand",p.aim[1].p.x>a.x+.05f&&len(p.aim[0].p-l)<1e-4f&&std::fabs(p.yawR)<1e-6f);k={};k.wheel=100;p.step(k,.01f);ok("reach is limited",len(p.aim[1].p-p.head.p)<.951f);k={};
 p.resetAll();p.step(k,.01f);p.stay=true;V3 h=p.aim[1].p;k.dx=300;p.step(k,.01f);ok("G leaves hands in place while looking",len(p.aim[1].p-h)<1e-5f);k={};
 p.resetAll();float top=0;V3 last=p.aim[1].p;k.v=true;for(int i=0;i<60;i++){p.step(k,1/72.f);V3 n=p.grip[1].p;if(i>1)top=std::max(top,len(n-last)*72);last=n;}printf("     swing peak %.1f m/s\n",top);ok("swing is fast enough to count as melee",top>4&&top<20);k={};
 int on=0;k.wheel=1;p.mode=Look;p.step(k,.01f);k={};for(int i=0;i<40;i++){p.step(k,.01f);on+=p.pad.sy[1]>.9f;}ok("one wheel notch is one short stick flick",on>=6&&on<=10&&p.pad.sy[1]==0);
 k.w=k.d=true;p.step(k,.01f);ok("diagonal stick stays in the circle",std::fabs(p.pad.sx[0]*p.pad.sx[0]+p.pad.sy[0]*p.pad.sy[0]-1)<.001f);k.alt=true;V3 r=p.room;p.step(k,.1f);ok("Alt steps in the room instead",p.pad.sx[0]==0&&len(p.room-r)>.05f);
 // panel straight ahead, 2 m wide at 2 m: middle pixel is its middle, left edge at -45 degrees... checked against a hand-made projection
 Homo H;Pose e;Pose q;q.p={0,0,-2};bool g=panel(e,-1,1,1,-1,200,200,q,2,2,H);auto at=[&](double x,double y,double&s,double&t){double w=H.m[6]*x+H.m[7]*y+H.m[8];s=(H.m[0]*x+H.m[1]*y+H.m[2])/w;t=(H.m[3]*x+H.m[4]*y+H.m[5])/w;return w>0;};double s,t;at(99.5,99.5,s,t);ok("panel centre lands in the view centre",g&&std::fabs(s-.5)<1e-4&&std::fabs(t-.5)<1e-4);at(149.5,49.5,s,t);ok("panel right-top corner",std::fabs(s-1)<1e-3&&std::fabs(t)<1e-3);
 e.p={.3f,.1f,.2f};e.q=yaw(.3f)*pitch(-.2f);q.q=yaw(-.4f);panel(e,-1.2f,1,.8f,-.9f,320,200,q,1.6f,.9f,H);V3 w=q.p+rot(q.q,{(.7f-.5f)*1.6f,(.5f-.3f)*.9f,0}),v=rot(conj(e.q),w-e.p);double X=((v.x/-v.z)+1.2)/2.2*320-.5,Y=(.8-(v.y/-v.z))/1.7*200-.5;at(X,Y,s,t);ok("panel at an odd angle",std::fabs(s-.7)<1e-3&&std::fabs(t-.3)<1e-3);
 printf(bad?"%d FAILED\n":"all passed\n",bad);return bad;}
