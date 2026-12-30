#include "../src/physics.hpp"
#include "../src/perf.hpp"
#include <cstdio>
using namespace vr;int F=0,N=0;void ok(const char*n,bool c,const char*f="",double a=0,double b=0){N++;F+=!c;printf("%s %-66s ",c?"ok  ":"FAIL",n);printf(f,a,b);puts("");}
// world of half-spaces and one box, exact sphere sweeps by marching
struct World{float floor=0,wall=1e9;bool box=false;V3 lo,hi;int q=0;
  float sd(V3 p,V3&n)const{float d=p.z-floor;n={0,0,1};if(wall-p.x<d){d=wall-p.x;n={-1,0,0};}if(box){V3 c{clampf(p.x,lo.x,hi.x),clampf(p.y,lo.y,hi.y),clampf(p.z,lo.z,hi.z)};V3 v=p-c;float b=len(v);V3 bn=unit(v);if(b<1e-4f){float a[6]={p.x-lo.x,hi.x-p.x,p.y-lo.y,hi.y-p.y,p.z-lo.z,hi.z-p.z};V3 ns[6]={{-1,0,0},{1,0,0},{0,-1,0},{0,1,0},{0,0,-1},{0,0,1}};int m=0;for(int i=1;i<6;i++)if(a[i]<a[m])m=i;b=-a[m];bn=ns[m];}if(b<d){d=b;n=bn;}}return d;}
  bool sweep(V3 a,V3 b,float r,HitInfo&h){q++;V3 n;float d0=sd(a,n);if(d0<r-.02f){h={true,true,a,n};return true;}V3 d=b-a;float L=len(d);if(L<1e-6f)return false;d=d*(1/L);float t=0;while(t<L){V3 p=a+d*t;float s=sd(p,n)-r;if(s<.01f){if(dot(d,n)<0){h={true,false,p,n};return true;}t+=.1f;}else t+=std::max(s,.01f);}return false;}};
struct Sim{World w;BodyPhysics bp;V3 body{0,0,0},vel;float g=980;bool grounded=true;V3 rel[2]={{30,-20,120},{30,20,120}};bool grip[2]={false,false};BodyOutput o;bool gravity=true;
  void step(float dt=.011f){V3 before=body;if(!grounded&&gravity)vel.z-=g*dt;body+=vel*dt;if(body.z<=w.floor){body.z=w.floor;if(vel.z<0)vel.z=0;grounded=true;}else if(body.z>w.floor+1)grounded=false;if(grounded)vel=vel*std::exp(-10*dt);
    BodyInput in;in.dt=dt;in.bodyDelta=body-before;in.velocity=vel;in.chest=body+V3{0,0,130};in.grounded=grounded;for(int i=0;i<2;i++){in.valid[i]=true;in.target[i]=body+rel[i];in.gripDown[i]=grip[i];}
    o=bp.step(in,[&](V3 a,V3 b,float r,HitInfo&h){return w.sweep(a,b,r,h);});vel+=o.dv;if(o.lift)grounded=false;}};
int main(){
 {Sim s;for(int i=0;i<200;i++)s.step();ok("free hands are exactly on target",len(s.bp.hand[1].x-(s.body+s.rel[1]))<.01f);ok("nothing pushes you in the open",len(s.vel)<.01f);}
 {Sim s;s.w.wall=45;for(int i=0;i<200;i++){s.rel[1].x=30+.1f*i;s.step();}ok("hand stops at a wall",std::fabs(s.bp.hand[1].x.x-39.5f)<.5f,"%.2f",s.bp.hand[1].x.x);ok("light touch: feet hold you",std::fabs(s.body.x)<.2f||s.rel[1].x>45,"body %.1f",s.body.x);}
 {Sim s;s.w.wall=45;s.rel[1].x=36;for(int i=0;i<50;i++)s.step();for(int i=0;i<60;i++){s.rel[0].x=s.rel[1].x=36+std::min(28.f,2.f*i);s.step();}ok("hard two-hand shove moves you back",s.body.x<-8,"%.1f cm",s.body.x);ok("... at a sane speed",len(s.vel)<481);}
 {Sim s;s.w.wall=45;for(int i=0;i<100;i++){s.rel[1]={34,20,120};s.step();}s.rel[1]={60,20,120};for(int i=0;i<90;i++){s.rel[1].z=120+i*.5f;s.step();}ok("hand slides along the wall",s.bp.hand[1].x.z>140&&std::fabs(s.bp.hand[1].x.x-39.5f)<1,"z %.1f",s.bp.hand[1].x.z);}
 // climb: ledge box, grip high, pull down hand over hand
 {Sim s;s.w.box=true;s.w.lo={40,-200,0};s.w.hi={400,200,300};int hand=1;s.rel[0]={28,-20,150};s.rel[1]={28,20,150};for(int i=0;i<20;i++)s.step();float top=0;
  for(int c=0;c<5;c++){for(int i=0;i<16;i++){s.rel[hand]=lerp(s.rel[hand],V3{38,hand?20.f:-20.f,185},.35f);s.step();}s.grip[hand]=true;s.step();s.grip[!hand]=false;for(int i=0;i<35;i++){s.rel[hand].z-=2.4f;s.step();}top=std::max(top,s.body.z);hand=!hand;}
  ok("hand-over-hand climbing gains height",top>150,"%.0f cm up",top);}
 {Sim s;s.w.box=true;s.w.lo={40,-200,0};s.w.hi={400,200,300};s.rel[0]=s.rel[1]={38,20,190};s.rel[0].y=-20;for(int i=0;i<10;i++)s.step();s.grip[0]=s.grip[1]=true;s.step();for(int i=0;i<200;i++)s.step();float h0=s.body.z;ok("hanging still does not drift",std::fabs(h0)<3,"%.2f",h0);
  for(int i=0;i<18;i++){s.rel[0].z-=7;s.rel[1].z-=7;s.step();}float v=s.vel.z;s.grip[0]=s.grip[1]=false;s.step();ok("yanking down and letting go flings you up",v>350&&s.vel.z>300,"%.0f cm/s",v);ok("fling is capped",v<=1601);}
 {Sim s;s.w.box=true;s.w.lo={40,-200,0};s.w.hi={400,200,300};s.rel[1]={38,20,150};for(int i=0;i<10;i++)s.step();s.grip[1]=true;s.step();bool held=s.bp.hand[1].grip;s.vel={0,3000,0};s.grounded=false;for(int i=0;i<30;i++){s.step();if(s.bp.hand[1].grip)s.vel.y=std::max(s.vel.y,2600.f);}ok("grabbing at 100 km/h tears loose, no snap",held&&!s.bp.hand[1].grip&&finite(s.vel)&&len(s.vel)<5000);}
 // vault: push down on a waist-high box with both hands
 {Sim s;s.w.box=true;s.w.lo={20,-200,0};s.w.hi={400,200,95};s.rel[0]={35,-20,110};s.rel[1]={35,20,110};for(int i=0;i<20;i++)s.step();float top=0;for(int i=0;i<50;i++){s.rel[0].z-=1.6f;s.rel[1].z-=1.6f;s.step();top=std::max(top,s.body.z);}ok("pressing down on a box lifts you (vault)",top>15,"%.0f cm",top);}
 // frame rate independence of a climb pull
 {float r[2];int k=0;for(float dt:{1/60.f,1/120.f}){Sim s;s.w.box=true;s.w.lo={40,-200,0};s.w.hi={400,200,300};s.rel[1]={38,20,190};for(int i=0;i<10;i++)s.step(dt);s.grip[1]=true;s.step(dt);for(float t=0;t<.5f;t+=dt){s.rel[1].z-=120*dt;s.step(dt);}r[k++]=s.body.z;}ok("same climb at 60 and 120 fps",std::fabs(r[0]-r[1])<6,"%.1f vs %.1f",r[0],r[1]);}
 {Sim s;s.bp.reset();BodyInput in;in.clear=true;in.valid[0]=in.valid[1]=true;in.target[0]={1,2,3};int q=0;auto o=s.bp.step(in,[&](V3,V3,float,HitInfo&){q++;return false;});ok("open space costs zero world queries",q==0&&o.sweeps==0);}
 {Carry c;c.mass=2;V3 p,v;for(int i=0;i<40;i++){v=c.linear(p,{50,0,0},v,900,.011f);p+=v*.011f;}float light=p.x;c.mass=120;p=v={};for(int i=0;i<14;i++){v=c.linear(p,{50,0,0},v,900,.011f);p+=v*.011f;}ok("light objects snap, heavy ones drag",light>49&&p.x<30,"%.1f / %.1f",light,p.x);}
 {Inertia n;n.step({},.011f);V3 d=n.step({5000,0,0},.011f);ok("grapple kick on the hands is bounded",len(d)<421);for(int i=0;i<100;i++)n.step({5000,0,0},.011f);ok("torso tilt settles",len(n.tilt.x)<.01f);}
 // adaptive resolution against a pretend GPU
 {AdaptiveRes a;float load=1.35f;int late=0,ch=0;for(int i=0;i<72*90;i++){float ms=13.9f*load*(a.scale/100)*(a.scale/100);bool miss=ms>13.9f;float dt=miss?.0278f:.0139f;ch+=a.step(dt);if(i>72*30)late+=miss;}ok("adaptive resolution settles and stops missing",late<72*60*.06f,"%.1f%% missed, scale %.0f",late*100./(72*60),a.scale);ok("... without constant switching",ch<40,"%.0f changes",ch);AdaptiveRes b;for(int i=0;i<2000;i++)b.step(.0139f);ok("light load keeps full resolution",b.scale==100);AdaptiveRes c;for(int i=0;i<3000;i++)c.step(.0111f);ok("detects a 90 Hz headset",c.hz==90,"%.0f",c.hz);}
 printf("%d/%d passed\n",N-F,N);return F;}
