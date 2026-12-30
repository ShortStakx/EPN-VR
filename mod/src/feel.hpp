// The engine side of the senses: gathers what is happening to your body this frame and hands it to touch, breath and fingers. Makes no sound: everything you hear is the game.
// Included by plugin.cpp inside its namespace, after extras.hpp.
inline Fn fDilate{&cGS,L"GetGlobalTimeDilation"};
Vest vest;VestOut vestOut;Body life;Work work;Drag drag[2];FingerLife fingers;ShoulderReach reach[2];float hurt=0,health=1,slowRate=1,landed=0;std::atomic<int> swapAsk{0};std::atomic<bool> reachR{false};
void buzz(int s,Touch::Channel ch,float amp,float freq){if(cfg.touch_detail>0){touch.hold(s,ch,amp,freq);return;}static double at[2][6]={};double t=now();if(t-at[s][ch]>.08){at[s][ch]=t;haptic(s,.04f,freq,amp);}}
void flushTouch(float dt){if(cfg.touch_detail<=0)return;for(int s=0;s<2;s++){auto b=touch.step(s,dt);if(b.send)hapticNow(s,b.dur,b.freq,b.amp);}}
V3 headV,headAt;Q headR;
// what is this made of? The game's physical material first, then the names of the thing itself
Mat matAt(int pm,void*comp){struct E{Mat m;};static std::unordered_map<uint64_t,E> seen_;uint64_t key=((uint64_t)(uint32_t)pm<<32)^(uint64_t)(uintptr_t)comp;auto i=seen_.find(key);if(i!=seen_.end())return i->second.m;if(seen_.size()>600)seen_.clear();Mat m=Mat::Plain;if(Obj*p=pm>=0?atSlot(pm):nullptr)m=matOf(nameOf(p).c_str());
  Obj*c=(Obj*)comp;if(m==Mat::Plain&&c&&isA(c,cScene.get())){if(isA(c,cSMC.get()))if(Obj*s=pStatic.get<Obj*>(c))m=matOf(nameOf(s).c_str());if(m==Mat::Plain)m=matOf(nameOf(cls(c)).c_str());if(m==Mat::Plain){Obj*o=outerOf(c);if(o)m=matOf(nameOf(o).c_str());}}
  seen_[key]={m};return m;}
void readBody(double t){static unsigned at=0;if(tickNo-at<3)return;at=tickNo;
  {struct{Obj*w;float r;float pad;}a{g.pawn,1,0};Obj*lib=cdo(cGS);slowRate=lib&&fDilate.call(lib,&a)&&std::isfinite(a.r)&&a.r>.01f?clampf(a.r,.05f,1.2f):1;}
  (void)t;}
struct Now_{float dt;V3 vel;bool air,sliding,roped,have,scoped;V3 hp[2];Q ha[2];V3 headP;Q headQ;T G;V3 trackHead;V3 trackHand[2];float climb;};
void sensesStep(double t,const Now_&n){const float dt=n.dt;headAt=n.headP;headR=n.headQ;readBody(t);hurt*=1-damp(1.6f,dt);
  // --- landing
  static bool wasAir=false;static float fall=0;float slam=0;if(n.air)fall=std::min(fall,n.vel.z);else{if(wasAir&&fall<-330){slam=clampf((-fall-330)/1500,.08f,1);for(int i=0;i<2;i++){touch.hit(i,(.25f+.6f*slam)*std::min(1.f,cfg.move_buzz*1.4f),44,.07f+.08f*slam);shKick[i].kick({1.5f*slam,-7.f*slam,0},.07f);}vest.hit(false,.5f,.9f,.6f,.3f+.6f*slam,.12f);vest.hit(true,.5f,.9f,.6f,.3f+.6f*slam,.12f);}fall=0;}wasAir=n.air;
  // --- effort, breath, pulse
  float w=work.step(n.trackHand,n.trackHead,n.climb,slam,dt);float low=health<.45f?(1-health/.45f)*.8f:0;bool steady=n.have&&gun.weapon&&(n.scoped||(two.held&&stk.on&&len(n.vel)<200));life.step(w,std::max(hurt*.8f,low),steady,cfg.breath_sync>0,n.trackHead,std::asin(clampf(rot(n.headQ,{1,0,0}).z,-1,1))/DEG,dt);
  if(life.sense.sureRate>.5f&&t>12){static bool once=false,both=false;if(!once){once=true;log("breathing: your rate found, %.0f a minute",life.sense.rate*60);}if(!both&&life.sense.sure>.5f){both=true;log("breathing: in step with you");}}
  static double dub=0;static float dubG=0;float strain=std::max(sstep(.62f,.95f,life.effort),std::max(hurt,low));if(life.beat&&cfg.heartbeat>0&&strain>.12f){float k=strain*cfg.heartbeat;for(int i=0;i<2;i++)touch.hit(i,.13f*k,42,.06f);vest.hit(false,.35f,.3f,.22f,.35f*k,.09f);dub=t+.17/std::max(.8f,life.bpm/80);dubG=.11f*k;}
  if(dub>0&&t>=dub){dub=0;for(int i=0;i<2;i++)touch.hit(i,dubG*.6f,48,.045f);}
  // --- hands on things
  for(int i=0;i<2;i++){auto&h=phys.hand[i];Mat m=h.touch?matAt(h.mat,h.comp):Mat::Plain;bool rub=h.touch&&!h.grip&&!carry[i].on&&cfg.hand_collision>0&&(i==0||!n.have);float a=0,f=0;if(drag[i].step(rub,h.x,h.n,h.force,m,dt,a,f)&&cfg.surface_touch>0)touch.hit(i,a*cfg.surface_touch,f,.011f);
  }
  if(cfg.board_legs>0&&n.sliding){float s=len(n.vel);float a=(.05f+.07f*sstep(600,3000,s))*cfg.move_buzz;if(a>.012f){buzz(0,Touch::Board,a,38+s*.012f);buzz(1,Touch::Board,a,38+s*.012f);}}
  flushTouch(dt);}
