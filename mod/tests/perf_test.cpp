// The performance pilot against pretend graphics cards, processors and headsets.
#include "../src/perf.hpp"
#include <cstdarg>
#include <random>
using namespace vr;static int F=0,N=0;static void ok(const char*n,bool c,const char*f="",...){char b[200]="";va_list a;va_start(a,f);vsnprintf(b,200,f,a);va_end(a);N++;F+=!c;printf("%s %-72s %s\n",c?"ok  ":"FAIL",n,b);}
// one frame: the card needs base*cost ms, the headset shows it on its next refresh
struct World{Pilot p;Tally t;Tier tier=Tier::Mid;double base=14,cpu=6,other=.1;bool known=true;int changes=0,frames=0,late=0;std::mt19937 g{7};
  World(double hz,Tier tr,LadderWant w={}){tier=tr;w.tier=tr;p.start(makeLadder(w),tr);p.setHz((float)hz,tr);}
  void run(double sec){for(double s=0;s<sec;){double jit=.95+.1*(g()%1000)/1000.;double c=base*p.r[p.at].cost*jit,ms=std::max(c+other*p.period(),cpu*jit);int k=(int)std::ceil(ms/p.period()-1e-6);double dt=std::max(1,k)*p.period()/1000;s+=dt;frames++;if(dt*1000>p.goalMs()*1.35)late++;t.frame(dt,p.goalMs());if(t.due()){Look l=t.take();l.gpu=known?base*p.r[p.at].cost:-1;l.other=other;l.cpu=known?cpu:-1;changes+=p.look(l);}}}
  double share(double sec){frames=late=changes=0;run(sec);return (double)late/std::max(1,frames);}double scale()const{return p.r[p.at].scale;}};
int main(){
 ok("his headset line reads as 120 Hz",hzFromLog("[2026-12-30 14:11:13.113] [UnrealVR] [info] [OpenXR] Got first valid poses at time: 5485752678100 5485752678100 8333300")==120);ok("72 Hz and nonsense",hzFromLog("Got first valid poses at time: 1 1 13888888")==72&&hzFromLog("Got first valid poses at time: 1 1 0")==0&&hzFromLog("hello")==0);
 ok("cards are sorted by name and memory",tierOf("NVIDIA GeForce RTX 3050",8018)==Tier::Mid&&tierOf("NVIDIA GeForce RTX 3050",5966)==Tier::Mid&&tierOf("NVIDIA GeForce GTX 1650",4007)==Tier::Low&&tierOf("NVIDIA GeForce RTX 4070",12010)==Tier::High&&tierOf("AMD Radeon RX 6600",8176)==Tier::Mid&&tierOf("NVIDIA GeForce GTX 1060 6GB",6072)==Tier::Low&&tierOf("NVIDIA GeForce RTX 3050 Laptop GPU",3962)==Tier::Low);
 {auto sc=[](const char*n,int mb,unsigned w,unsigned h){return eyeScale(eyeBudget(tierOf(n,mb),n,mb),w,h);};float a=sc("NVIDIA GeForce RTX 3050",8018,2900,3104),b=sc("NVIDIA GeForce RTX 3050",5966,2900,3104),c=sc("NVIDIA GeForce GTX 1650",4007,2900,3104),d=sc("NVIDIA GeForce RTX 4070",12010,2900,3104);ok("eye buffers fit the card: 6.5, 5.5, 4.5 and 11 million pixels",a==.6f&&b==.56f&&c==.5f&&d==.78f&&sc("NVIDIA GeForce RTX 4090",24000,2900,3104)==0&&sc("NVIDIA GeForce RTX 3050",8018,1440,1584)==1,"%.2f %.2f %.2f %.2f",a,b,c,d);}
 ok("one key is replaced, the rest stays",setKey("A=1\r\nB=2\r\nC=3\r\n","B","9")=="A=1\r\nB=9\r\nC=3\r\n"&&setKey("AB=1\nB=2","B","x")=="AB=1\nB=x"&&setKey("A=1","B","2")=="A=1\nB=2\n");
 ok("texture room fits the memory",texturePool(4007)<1100&&texturePool(5966)>1500&&texturePool(8018)>2200&&texturePool(0)==0);
 {bool g=true;for(auto e:{false,true})for(auto d:{false,true}){auto r=makeLadder({Tier::Mid,true,e,d,70});for(size_t i=1;i<r.size();i++)g&=r[i].cost<r[i-1].cost;g&=r.size()>2&&(d?r.back().scale==50:r.back().scale==70);}ok("every step down is cheaper, and the floor is the one you set",g);}
 {World w(72,Tier::Mid);w.base=17;w.run(20);double s=w.share(60);ok("a card that is a little short settles and holds the rate",s<.02&&w.changes<=4&&w.scale()>70,"%.1f%% late, %.0f %%, %d changes",s*100,w.scale(),w.changes);}
 {World w(72,Tier::Mid);w.base=8;w.run(120);ok("with room to spare the full picture comes back",w.p.at==0&&w.changes<14,"step %d, %d changes",w.p.at,w.changes);w.base=20;w.run(10);ok("a heavy scene steps down within seconds",w.p.load<1.05,"load %.2f at %.0f %%",w.p.load,w.scale());w.base=8;w.run(120);ok("and up again after it",w.p.at==0);}
 {World w(72,Tier::Mid);w.base=8;w.run(120);w.cpu=18;double s=w.share(30);ok("a slow processor does not cost resolution",w.scale()==100&&s>.5,"%.0f %%, %.0f%% late",w.scale(),s*100);ok("... it shortens distances instead",w.p.cpuLevel==2&&!strcmp(w.p.bound,"processor"),"%s",w.p.bound);w.cpu=5;w.run(120);ok("... and gives them back",w.p.cpuLevel==0);}
 {World w(120,Tier::Mid);w.base=14;w.run(20);double s=w.share(120);ok("at 120 Hz this card aims for a steady 60, not for the floor",w.p.goal==2&&w.scale()>=85&&s<.03,"%.0f %%, %.1f%% late",w.scale(),s*100);}
 {World w(72,Tier::Mid);w.base=9;w.run(60);int a=w.p.at;Look l;l.frames=3;l.sec=.6;l.worst=.4;l.late=3;l.gpu=30;bool m=false;for(int i=0;i<3;i++)m|=w.p.look(l);l.frames=30;l.late=30;l.worst=.13;m|=w.p.look(l);ok("loading and stalls change nothing",!m&&w.p.at==a);}
 {World w(72,Tier::Mid);w.known=false;w.base=17;w.run(20);double s=w.share(120);ok("without card times it goes by late frames",s<.06&&w.scale()>=70,"%.1f%% late, %.0f %%",s*100,w.scale());}
 {World w(72,Tier::Mid);w.known=false;w.base=8;w.run(200);double a=w.scale();w.cpu=18;w.run(30);ok("without card times it notices that fewer pixels do not help",w.p.useless&&w.scale()>=a-5,"%.0f -> %.0f %%",a,w.scale());}
 {World w(90,Tier::High);w.base=6;w.run(30);ok("a strong card is left alone",w.p.at==0&&w.p.goal==1&&w.changes==0);}
 printf("%d/%d passed\n",N-F,N);return F;}
