// EPN-VR: full-body motion-controlled VR rig for Echo Point Nova, on top of UEVR.
#include "ue.hpp"
#include "rig.hpp"
#include "weapon.hpp"
#include "peview.hpp"
#include "physics.hpp"
#include "perf.hpp"
#include "gpu.hpp"
#include "config.hpp"
#include "hands.hpp"
#include "reload.hpp"
#include "live.hpp"
#include "meshgrab.hpp"
#include "bindings.hpp"
#include "senses.hpp"
#include "vest_out.hpp"
#include "moves.hpp"
#include "loose.hpp"
#include "scenefile.hpp"
#include <xinput.h>
#include <atomic>
#include <chrono>
#include <algorithm>
#include <set>
#include <cmath>
using namespace ue;
namespace {
Config cfg;std::wstring dir;std::atomic<bool> cfgDirty{false};
constexpr int L=0,R=1;constexpr int kBoneSpace=0x698,kNeedRefresh=0x7f8,kRefreshSlot=0x900,kTickSlot=0x460,kEyesSlot=0x608,kCamRotSlot=0x710,kCamLocSlot=0x718;

// ---------------------------------------------------------------- shared aim, written by the view callback, read by the hooks (same thread)
struct Aim{bool gun=false,left=false;V3 gunRel;Q gunQ;V3 leftRel;Q leftQ;Q headQ;unsigned stamp=0;}aim_;
struct Live{Obj*pc=nullptr,*pawn=nullptr,*pcm=nullptr,*hands=nullptr,*mesh=nullptr,*tool=nullptr;bool active=false;}g;
unsigned tickNo=0,solvedTick=~0u;bool inFire=false;std::atomic<int> shots{0};
PEView pe;CallerMap callers;
// ---------------------------------------------------------------- vtable hooks
struct Patch{void**slot;void*orig;void*mine;};std::vector<Patch> patches;
void* patch(void**slot,void*mine){for(auto&p:patches)if(p.slot==slot)return p.orig;DWORD o;if(!VirtualProtect(slot,8,PAGE_READWRITE,&o))return nullptr;void*orig=*slot;*slot=mine;VirtualProtect(slot,8,o,&o);patches.push_back({slot,orig,mine});return orig;}
void unpatchAll(){for(auto&p:patches){DWORD o;if(readable(p.slot)&&*p.slot==p.mine&&VirtualProtect(p.slot,8,PAGE_READWRITE,&o)){*p.slot=p.orig;VirtualProtect(p.slot,8,o,&o);}}patches.clear();}
using TickFn=void(*)(void*,float);using V3Fn=V3*(*)(void*,V3*);using RotFn=Rot*(*)(void*,Rot*);using EyesFn=void(*)(void*,V3*,Rot*);
TickFn oTick;V3Fn oCamLoc;RotFn oCamRot;EyesFn oEyes;
std::unordered_map<void**,TickFn> tickOrig;            // each weapon class table keeps its own original
bool fresh(){return g.active&&tickNo-aim_.stamp<20;}
void hkTick(void*self,float dt){
  auto it=tickOrig.find(*(void***)self);TickFn o=it!=tickOrig.end()?it->second:oTick;
  bool mine=cfg.real_aim>0&&fresh()&&aim_.gun&&g.pcm&&pHolder.get<Obj*>(self)==g.pcm;
  if(!mine){o(self,dt);return;}
  Rot keep=pAimRot.get<Rot>(g.pawn);pAimRot.set(g.pawn,toRot(aim_.gunQ));inFire=true;int before=pBurst.get<int>(self);
  o(self,dt);
  inFire=false;pAimRot.set(g.pawn,keep);if(pBurst.get<int>(self)>before)shots++;
}
V3* hkCamLoc(void*self,V3*out){V3*r=oCamLoc(self,out);if(inFire&&self==g.pcm)*r=*r+outV(aim_.gunRel);return r;}
Rot* hkCamRot(void*self,Rot*out){Rot*r=oCamRot(self,out);if(self!=g.pcm)return r;if(inFire){*r=toRot(aim_.gunQ);return r;}
  if(cfg.grapple_hand>0&&fresh()&&aim_.left&&callers.get(__builtin_return_address(0))==Caller::Throw)*r=toRot(aim_.leftQ);return r;}
void hkEyes(void*self,V3*loc,Rot*rot_){void*ra=__builtin_return_address(0);oEyes(self,loc,rot_);if(self!=g.pawn||!fresh()||!g.pcm)return;V3 cam;oCamLoc(g.pcm,&cam);
  if(inFire){*loc=cam+outV(aim_.gunRel);*rot_=toRot(aim_.gunQ);return;}
  if(cfg.grapple_hand<=0||!aim_.left)return;
  Caller c=callers.get(ra);
  if(c==Caller::GrappleTarget){static bool told=false;if(!told){told=true;log("grapple: the game's search now runs from your left hand");}*loc=cam+outV(aim_.leftRel);*rot_=toRot(aim_.leftQ);}
  else if(c==Caller::GrapplePull){ // keep the line while either the head or the hand still points at the anchor
    int o=pGrapRes.offset();if(o<0)return;V3 at=*(V3*)((uint8_t*)self+o+4);V3 d=unit(at-*loc);if(dot(rot(aim_.leftQ,{1,0,0}),d)>dot(rot(fromRot(*rot_),{1,0,0}),d))*rot_=toRot(aim_.leftQ);}
}
bool hookState[4]={};bool hookTried[4]={};
bool slotOk(void**vt,int slot,uint32_t must=0){if(!readable(vt+slot/8))return false;void*f=vt[slot/8];uint32_t b,e;if(!pe.extent(f,b,e))return false;return !must||pe.touches(b,e,must);}
void installHooks(){
  if(g.tool&&isA(g.tool,cWeapon.get())){void**vt=*(void***)g.tool;if(!tickOrig.count(vt)){
      if(slotOk(vt,kTickSlot,(uint32_t)pBurst.offset())&&(void*)vt[kTickSlot/8]!=(void*)hkTick){oTick=(TickFn)patch(vt+kTickSlot/8,(void*)hkTick);tickOrig[vt]=oTick;hookState[0]=true;log("hook: weapon tick OK (%s)",nameOf(cls(g.tool)).c_str());}
      else if(!hookTried[0])log("hook: weapon tick NOT matched, bullets will follow the head");hookTried[0]=true;}}
  if(g.pcm&&!hookTried[1]){hookTried[1]=true;void**vt=*(void***)g.pcm;struct{V3 r;}a{};struct{Rot r;}b{};fCamLoc.call(g.pcm,&a);fCamRot.call(g.pcm,&b);
    if(slotOk(vt,kCamLocSlot)&&slotOk(vt,kCamRotSlot)){V3 v;Rot q;((V3Fn)vt[kCamLocSlot/8])(g.pcm,&v);((RotFn)vt[kCamRotSlot/8])(g.pcm,&q);
      if(len(v-a.r)<1&&std::fabs(q.pitch-b.r.pitch)<.1f&&std::fabs(q.yaw-b.r.yaw)<.1f){oCamLoc=(V3Fn)patch(vt+kCamLocSlot/8,(void*)hkCamLoc);oCamRot=(RotFn)patch(vt+kCamRotSlot/8,(void*)hkCamRot);hookState[1]=true;log("hook: camera getters OK");}}
    if(!hookState[1])log("hook: camera getters NOT matched");}
  if(g.pawn&&!hookTried[2]&&hookState[1]){hookTried[2]=true;void**vt=*(void***)g.pawn;struct{V3 l;Rot r;}a{};fEyes.call(g.pawn,&a);if(slotOk(vt,kEyesSlot)){V3 v;Rot q;((EyesFn)vt[kEyesSlot/8])(g.pawn,&v,&q);
      if(len(v-a.l)<1&&std::fabs(q.yaw-a.r.yaw)<.1f){oEyes=(EyesFn)patch(vt+kEyesSlot/8,(void*)hkEyes);hookState[2]=true;log("hook: eye view point OK");}}
    if(!hookState[2])log("hook: eye view point NOT matched, grapple will follow the head");}
}
// ---------------------------------------------------------------- poseable mesh wrapper
struct Poser{
  Obj*c=nullptr,*owner=nullptr,*mesh=nullptr;bool detached=false;Skeleton sk;std::vector<V3> scale;int arr=-1;bool good=false,fast=false;std::vector<FName> names;
  void drop(bool kill){if(kill&&alive(c)&&alive(owner))destroy(owner,c);*this=Poser{};}
  TArr* bones(){return (TArr*)((uint8_t*)c+arr);}
  bool create(Obj*actor,Obj*skelMesh,Obj*leader,const char*tag){
    drop(false);owner=actor;mesh=skelMesh;c=addComp(actor,cPose);track(c);track(actor);if(!c){log("%s: could not create a poseable mesh",tag);return false;}
    struct{Obj*m;bool re;uint8_t pad[7];}a{skelMesh,true,{}};fSetMesh.call(c,&a);
    if(leader){struct{Obj*m;bool f;uint8_t pad[7];}b{leader,true,{}};fMaster.call(c,&b);b.m=nullptr;fMaster.call(c,&b);}
    struct{int n;}n{0};fNumBones.call(c,&n);if(n.n<5||n.n>2000){log("%s: mesh reports %d bones",tag,n.n);return false;}
    auto fits=[&](int o){auto*t=(TArr*)((uint8_t*)c+o);return t->num==n.n&&t->max>=t->num&&readable(t->data,48*(size_t)n.n)&&std::fabs(qdot(((FTransform*)t->data)[0].r,((FTransform*)t->data)[0].r)-1)<.05f;};
    if(fits(kBoneSpace))arr=kBoneSpace;else for(int o=0x5c0;o<0x860;o+=8)if(fits(o)){arr=o;break;}
    if(arr<0){log("%s: bone array not found",tag);return false;}
    sk=Skeleton{};names.resize(n.n);std::unordered_map<std::string,int> ix;auto*bt=(FTransform*)bones()->data;
    for(int i=0;i<n.n;i++){struct{int i;FName r;}q{i,{}};fBoneName.call(c,&q);names[i]=q.r;std::string s=str(q.r);for(char&ch:s)ch=(char)tolower((unsigned char)ch);sk.name.push_back(s);ix[s]=i;}
    for(int i=0;i<n.n;i++){struct{FName b,r;}q{names[i],{}};fParent.call(c,&q);int p=-1;if(i>0){std::string s=str(q.r);for(char&ch:s)ch=(char)tolower((unsigned char)ch);auto it=ix.find(s);p=it!=ix.end()&&it->second<i?it->second:0;}sk.parent.push_back(p);T t=toT(bt[i]);sk.ref.push_back(t);scale.push_back(bt[i].s);}
    sk.build();
    void**vt=*(void***)c;uint32_t b,e;if(readable(vt+kRefreshSlot/8)&&pe.extent(vt[kRefreshSlot/8],b,e)&&e-b<400&&pe.touches(b,e,kNeedRefresh)&&pe.touches(b,e,0x938)&&pe.touches(b,e,0x4b8))fast=true;
    bool1(fShadow,c,cfg.body_shadow>0&&cfg.hide_head<=0);struct{uint8_t v;uint8_t pad[7];}nc{0,{}};fColl.call(c,&nc);struct{float v;}bs{8};fBounds.call(c,&bs);
    log("%s: %d bones, array at 0x%x, refresh %s, mesh %s",tag,n.n,arr,fast?"direct":"by name (slower)",nameOf(skelMesh).c_str());return good=true;}
  bool copy(Obj*src,std::vector<T>&loc){struct{Obj*s;}p{src};if(!fCopy.call(c,&p))return false;auto*t=bones();if(t->num!=(int)sk.ref.size()||!t->data)return false;auto*f=(FTransform*)t->data;loc.resize(t->num);for(int i=0;i<t->num;i++){loc[i]=toT(f[i]);if(!finite(loc[i].p))return false;}return true;}
  void write(const std::vector<T>&loc,const std::vector<T>&cs){auto*t=bones();if(t->num!=(int)loc.size())return;auto*f=(FTransform*)t->data;for(size_t i=0;i<loc.size();i++){f[i].r=loc[i].r;f[i].t=loc[i].p;f[i].s={loc[i].s,loc[i].s,loc[i].s};}
    if(fast){*((uint8_t*)c+kNeedRefresh)=1;((void(*)(void*,void*))(*(void***)c)[kRefreshSlot/8])(c,nullptr);}
    else{struct alignas(16){FName n;uint8_t pad[8];FTransform t;uint8_t s;uint8_t pad2[15];}p{};p.n=names[0];p.t=fromT(cs[0]);p.s=1;fSetBone.call(c,&p);}}
};
Poser body,arms;BodyRig rig;std::vector<T> animLoc,outLoc,armLoc,armCS;int bodyFails=0;double bodyRetry=0;bool bodyOk=false;
// The game's own arm pose, component space. Read in place from the engine's finished pose buffer when that is proven to match.
int fastArms=0;
bool armsPose(){
  auto*b=(uint8_t*)g.hands;int ix=*(int*)(b+0x4f4);auto*t=(ix==0||ix==1)?(TArr*)(b+0x4b0+16*ix):nullptr;size_t n=arms.sk.ref.size();
  if(fastArms>=0&&t&&t->num==(int)n&&t->data){auto*f=(FTransform*)t->data;
    if(fastArms>0){armCS.resize(n);for(size_t i=0;i<n;i++)armCS[i]=toT(f[i]);return finite(armCS[n-1].p);}
    int h=arms.sk.find("hand_r");if(h>=0&&readable(f,48*n)){T a=toT(f[h]),e=socket(g.hands,arms.names[h],2);static int good=0;if(len(a.p-e.p)<.05f&&std::fabs(std::fabs(qdot(a.r,e.r))-1)<1e-3f){if(++good>=10){fastArms=1;log("fast path: arm pose read in place, helper mesh removed");destroy(arms.owner,arms.c);arms.detached=true;arms.c=nullptr;armCS.resize(n);for(size_t i=0;i<n;i++)armCS[i]=toT(f[i]);return true;}}else fastArms=-1;}}
  if(arms.detached){fastArms=-1;arms=Poser{};return false;}
  if(!arms.copy(g.hands,armLoc))return false;fk(arms.sk,armLoc,armCS,T{});return true;}
HandDef hBody[2],hArms[2];int fingerBone[2][15];T bodyWT;
// ---------------------------------------------------------------- held tool
void newLife();
struct Gun{Obj*a=nullptr,*root=nullptr,*klass=nullptr;int ix=-1;std::string key;bool ready=false,weapon=false,rocket=false;WClass wc=WClass::Rifle;WeaponFeel feel=feelOf(WClass::Rifle);T rel;FName sock;bool bySocket=false;int sockBone=-1;T sockOff;T relHand;float scale=1;Q M;T handR,handL;V3 palmR,palmL,g;V3 muzzle;float barrel=30;double since=0;bool grip=false;}gun;
#ifdef EPN_TEST_CLOCK
double testClock=0;double now(){return testClock;}
#else
double now(){static auto t0=std::chrono::steady_clock::now();return std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count();}
#endif
std::atomic<float> trigNow{0};std::atomic<bool> actPower{false},actGrapple{false};std::atomic<bool> actReload{false},menuAsk{false},mapAsk{false},inAir{false};bool animBusy=false,kitUse=false,kitHold=false,kitFits=true;double busyAt=-9;Binder binder;
Drive drv[2];TwoHand two;Stock stk;Weight wfx;SpringV shKick[2];Recoil rec;Swing swing;double lastShot=-9;float offBlend=0;Spring1 fist[2];double pulseMelee=-9;std::atomic<bool> meleeNow{false},twoHeld{false};
std::atomic<unsigned> rawButtons{0};std::atomic<int> rawLT{0},rawRT{0};std::atomic<bool> uiActive{false};
double lastSolve=0;Obj*dot_=nullptr;Obj*dotOwner=nullptr;bool dotTried=false;int lastGrap=0;float worldScale=1;double slowPoll=0;V3 camFix;FName nMuzzle,nGrapple;
Touch touch;void hapticNow(int side,float dur,float freq,float amp){if(cfg.haptics<=0||!P->vr->is_using_controllers())return;auto s=side?P->vr->get_right_joystick_source():P->vr->get_left_joystick_source();P->vr->trigger_haptic_vibration(0,dur,freq,clampf(amp*cfg.haptics,0,1),s);}
void haptic(int side,float dur,float freq,float amp){if(cfg.touch_detail>0)touch.hit(side,amp,freq,dur*1.7f);else hapticNow(side,dur,freq,amp);}
unsigned seedless(){static unsigned x=91;x=x*1664525u+1013904223u;return x>>9;}

struct HandsHome{Obj*c=nullptr;T rel;}home;
T camT(){V3 v;Rot r;if(!oCamLoc)return T{};oCamLoc(g.pcm,&v);oCamRot(g.pcm,&r);return T{fromRot(r),inV(v),1/big};}
BodyPhysics phys;Inertia inert;Carry carry[2];std::atomic<bool> touchR{false};V3 lastCam;float lastS=0;bool authority=true;double lastPower=-9;struct SimKey{void*c;uint64_t b;bool sim;}simKey[2]={};
Pilot pilot;Probe probe;Meter mTick,mView;int queries=0;
FName asName(uint64_t v){FName n;memcpy(&n,&v,8);return n;}
bool isSim(int i,void*c,uint64_t b){auto&k=simKey[i];if(k.c!=c||k.b!=b)k={c,b,c&&simulating(c,asName(b))};return k.sim;}
T bodyT(void*c,uint64_t b){FName n=asName(b);return n.a?socket(c,n,0):getWT(c);}
bool findMuzzle(Obj*tool,const T&W,V3&m);T lastG;V3 camP_,lastGcam;float speedNow=0;void keepGun();void scanParts(Obj*tool,Obj*root);bool memGet(bool all);void memPut();Steps steps;
void setupGun(Obj*tool){
  keepGun();gun=Gun{};kitFits=true;wfx.reset();stk=Stock{};gun.a=tool;if(!tool)return;gun.root=pRoot.get<Obj*>(tool);if(!gun.root||!arms.good)return;
  gun.key=nameOf(cls(tool));T W=getWT(gun.root);/* a gun fresh from the game is life size on arms of its own; one the mod has held before still has the size it was given */gun.scale=std::fabs(W.s-1)<.04f?W.s:W.s*big;gun.weapon=isA(tool,cWeapon.get());std::string n=nameOf(cls(tool));gun.wc=classify(n);if(!gun.weapon)gun.wc=WClass::Melee;gun.feel=feelOf(gun.wc);gun.rocket=gun.weapon&&isRocket(n);if(gun.rocket)gun.feel=rocketFeel();
  gun.sock=pAttSocket.get<FName>(gun.root);Obj*par=pAttParent.get<Obj*>(gun.root);
  T HW=getWT(g.hands);
  T Wcs=inv(HW)*W;Wcs.s=gun.scale;
  if(par==g.hands&&hasSocket(g.hands,gun.sock)){gun.bySocket=true;T so=socket(g.hands,gun.sock,2);gun.rel=inv(so)*Wcs;
    struct{FName a,r;}q{gun.sock,{}};fSockBone.call(g.hands,&q);for(size_t i=0;i<arms.names.size();i++)if(arms.names[i]==q.r)gun.sockBone=(int)i;if(gun.sockBone>=0)gun.sockOff=inv(armCS[gun.sockBone])*so;}
  gun.relHand=inv(armCS[hArms[R].hand])*Wcs;gun.since=now();
  bool again=memGet(true);if(gun.weapon)scanParts(tool,gun.root);   // the parts first: the muzzle may only be found among them
  gun.muzzle={0,0,0};if(gun.weapon&&!findMuzzle(tool,W,gun.muzzle))gun.muzzle={0,0,0};
  if(again)log("equipped %s again",n.c_str());else log("equipped %s: class %d, attached to '%s' %s, scale %.2f, muzzle (%.1f %.1f %.1f)",n.c_str(),(int)gun.wc,str(gun.sock).c_str(),gun.bySocket?"on the game's arms":"indirectly",gun.scale,gun.muzzle.x,gun.muzzle.y,gun.muzzle.z);
}
T toolCS(){if(!gun.bySocket)return armCS[hArms[R].hand]*gun.relHand;return (gun.sockBone>=0?armCS[gun.sockBone]*gun.sockOff:socket(g.hands,gun.sock,2))*gun.rel;}   // where the game's animation holds the tool
V3 snapAxis(V3 v){V3 a{std::fabs(v.x),std::fabs(v.y),std::fabs(v.z)};if(a.x>=a.y&&a.x>=a.z)return{v.x>0?1.f:-1.f,0,0};if(a.y>=a.z)return{0,v.y>0?1.f:-1.f,0};return{0,0,v.z>0?1.f:-1.f};}
const Q*kit_M=nullptr;const HandPose*kit_main=nullptr,*kit_fore=nullptr;
// where the game's own animation holds the tool: gives both hands relative to it, live through reloads
void sampleGrip(float dt,bool reloading){
  if(!gun.root)return;T Wcs=toolCS();
  T hr=inv(Wcs)*armCS[hArms[R].hand],hl=inv(Wcs)*armCS[hArms[L].hand];double t=now();bool calm=!reloading&&!animBusy&&t-busyAt>.3&&t-lastShot>.35&&t-gun.since>.7&&!gun.grip;   // the hands leave the gun in many animations: grenades, inspecting, drawing. Those must never move it.
  if(gun.grip){hr=gun.handR;if(!gun.ready)hl=gun.handL;}bool kept=false;
  if(calm){static T was;static int still=0;still=len(was.p-hr.p)<.15f&&len(rotvec(was.r*inv(hr.r)))<.02f?still+1:0;was=hr;if(still==10&&kitHold&&!kitUse&&kit_main->ok){float d=len(hr.p-kit_main->hand.p)*gun.scale,an=len(rotvec(hr.r*inv(kit_main->hand.r)))/DEG;if(d>5||an>30){kitFits=false;log("the unpacked hand pose is %.1f cm and %.0f deg off in the running game, using the live one",d,an);}}if(still>12){gun.grip=true;still=0;log("grip measured and kept");kept=true;}else if(still<4)calm=false;}
  if(!gun.ready){gun.handR=hr;gun.handL=hl;}else{if(!gun.grip||reloading)gun.handL=hl;if(calm){float k=damp(.25f,dt);gun.handR.p=lerp(gun.handR.p,hr.p,k);gun.handR.r=slerp(gun.handR.r,hr.r,k);}}
  gun.palmR=xf(gun.handR,hArms[R].palm);V3 pl=xf(hl,hArms[L].palm);if(!gun.ready&&gun.grip)pl=gun.palmL;if(!gun.ready||(calm&&!gun.grip))gun.palmL=gun.ready?lerp(gun.palmL,pl,damp(.15f,dt)):pl;
  if(!gun.ready||calm){ // barrel and up axes, measured: grip to muzzle, and little finger to index finger
    V3 upish=rot(gun.handR.r,rot(hArms[R].B,{0,0,1})),fw=gun.weapon&&len(gun.muzzle)>1?gun.muzzle-gun.palmR:rot(gun.handR.r,rot(hArms[R].B,{1,0,0}));
    if(gun.weapon){V3 f=snapAxis(fw);V3 u=snapAxis(perp(upish,f));Q M=basisXZ(f,u);if(kit_M){M=*kit_M;f=rot(M,{1,0,0});u=rot(M,{0,0,1});}if(len(gun.muzzle)<2){gun.muzzle=gun.palmR+f*(gun.wc==WClass::Pistol?18.f:50.f)+u*6.f;log("muzzle not found on this weapon, estimated from the grip");}if(!gun.ready)log("grip: barrel axis (%.0f %.0f %.0f) up (%.0f %.0f %.0f) foregrip %.1f cm ahead",f.x,f.y,f.z,u.x,u.y,u.z,dot(gun.palmL-gun.palmR,f)*gun.scale);gun.M=M;gun.barrel=std::max(5.f,dot(gun.muzzle-gun.palmR,f)*gun.scale);}
    gun.g=rot(inv(gun.M),gun.palmL-gun.palmR)*gun.scale;}
  if(kitHold){if(kit_main->ok)gun.handR=kit_main->hand;if(kit_fore->ok&&!reloading)gun.handL=kit_fore->hand;gun.palmR=xf(gun.handR,hArms[R].palm);if(!reloading){gun.palmL=xf(gun.handL,hArms[L].palm);gun.g=rot(inv(gun.M),gun.palmL-gun.palmR)*gun.scale;}}   // poses changed by hand in the Workshop win
  if(kept)memPut();gun.ready=true;
}
std::unordered_map<Obj*,bool> visNow;void show(Obj*c,bool v){auto i=visNow.find(c);if(i!=visNow.end()&&i->second==v)return;visNow[c]=v;visible(c,v);}
void hideGameArms(bool hide){static int last=-1;static Obj*lh=nullptr;static unsigned at=0;if(last==(int)hide&&lh==g.hands&&tickNo-at<90)return;last=hide;lh=g.hands;at=tickNo;if(alive(g.hands))bool1(fMainPass,g.hands,!hide);}
void dropBody(bool kill){body.drop(kill);bodyOk=false;}
void bodyShape();bool bodyShapeChanged();
void ensureBody(){
  if(!g.mesh||!g.pawn)return;double t=now();
  if(arms.good&&((!arms.detached&&!alive(arms.c))||arms.owner!=g.pawn||arms.mesh!=pSkelMesh.get<Obj*>(g.hands))){arms.drop(true);gun=Gun{};}
  if(!arms.good&&g.hands&&t>bodyRetry){Obj*m=pSkelMesh.get<Obj*>(g.hands);if(m&&arms.create(g.pawn,m,g.hands,"game arms")){visible(arms.c,false);for(int i=0;i<2;i++)if(!defineHand(arms.sk,i,hArms[i])){log("game arms: no hand bones");arms.good=false;}pAnimOpt.set<uint8_t>(g.hands,0);}else bodyRetry=t+3;}
  Obj*bm=pSkelMesh.get<Obj*>(g.mesh);
  if(bodyOk&&bodyShapeChanged()){dropBody(true);bodyRetry=0;}if(body.good&&(!alive(body.c)||body.owner!=g.pawn||body.mesh!=bm))dropBody(true);
  if(cfg.body_mode==0&&!bodyOk&&arms.good&&bm&&t>bodyRetry&&bodyFails<4){
    if(body.create(g.pawn,bm,g.mesh,"body")){visNow.erase(body.c);rig=BodyRig{};rig.sk=body.sk;bodyShape();
      if(rig.init()&&defineHand(rig.sk,L,hBody[L])&&defineHand(rig.sk,R,hBody[R])){for(int i=0;i<2;i++){mapFingers(rig.sk,arms.sk,i,hBody[i]);for(int q=0;q<15;q++)fingerBone[i][q]=rig.sk.find(std::string(kFingers[q])+(i?"_r":"_l"));}pAnimOpt.set<uint8_t>(g.mesh,0);bodyOk=true;bodyFails=0;
        struct{int n;}nm{0};fNumMat.call(g.mesh,&nm);for(int i=0;i<nm.n&&i<32;i++){struct{int i;int pad;Obj*m;}a{i,0,nullptr};fGetMat.call(g.mesh,&a);struct{int i;int pad;Obj*m;}b{i,0,a.m};if(a.m)fSetMat.call(body.c,&b);}
        log("full body ready: %d twist bones, arm length %.1f cm, %d+%d finger bones matched",rig.twistCount(),rig.armLen(1),(int)hBody[L].fingers.size(),(int)hBody[R].fingers.size());
        if(cfg.log_verbose>0)for(size_t i=0;i<body.sk.name.size();i++)log("  bone %d %s parent %d",(int)i,body.sk.name[i].c_str(),body.sk.parent[i]);}
      else{log("body skeleton is missing: %s",rig.why.c_str());dropBody(true);bodyFails++;}}
    else{dropBody(true);bodyFails++;}
    if(!bodyOk)bodyRetry=t+3;if(bodyFails>=4)log("giving up on the full body, using the game's arms on the gun");}
  if(cfg.body_mode!=0&&bodyOk)dropBody(true);
}
Obj* ballMesh();
void ensureDot(){if(cfg.reticle<=0){if(alive(dot_)&&dotOwner==g.pawn)show(dot_,false);return;}if(dot_&&(dotOwner!=g.pawn||!alive(dot_)))dot_=nullptr,dotTried=false;if(dot_||dotTried)return;Obj*m=ballMesh();if(!m)return;dotTried=true;
  dot_=addComp(g.pawn,cSMC);track(dot_);visNow.erase(dot_);dotOwner=g.pawn;if(!dot_)return;struct{Obj*m;bool r;uint8_t pad[7];}a{m,false,{}};fSetSM.call(dot_,&a);bool1(fShadow,dot_,false);struct{uint8_t v;uint8_t pad[7];}nc{0,{}};fColl.call(dot_,&nc);}

void playClip(const Kit&k,int i,V3 at,float vol=1,float pitch=1);void playDry(const Kit&k,V3 at);void fetchClips(const Kit&k);void gameClips(Kit&k);void rackInShot(const Kit&k,bool on);
Obj*gameHandsAI=nullptr;
#include "handling.hpp"
#include "extras.hpp"
#include "tune.hpp"
#include "feel.hpp"
inline bool relPoseBusy(){return rel.busy();}
#include "deep.hpp"
#include "armhud.hpp"
Class cSSL{L"Class /Script/Engine.SubsystemBlueprintLibrary"},cProg{L"Class /Script/Greylock.GLProgressSubsystem"};Fn fSubsys{&cSSL,L"GetGameInstanceSubsystem"};
#include "play.hpp"
#include "campsite.hpp"
#include "items.hpp"
#include "menu.hpp"
bool menuUp(){return menu_.on;}
// what is known about a gun from the last time it was in your hand
bool memGet(bool){auto i=mem.find(gun.key);bool had=i!=mem.end()&&i->second.have&&i->second.sock==gun.bySocket;auto&m=mem[gun.key];if(!had){m.rel=gun.rel;m.relHand=gun.relHand;m.sock=gun.bySocket;m.have=true;}else{gun.rel=m.rel;gun.relHand=m.relHand;if(m.grip){gun.grip=true;gun.handR=m.hR;gun.handL=m.hL;gun.palmL=m.pL;}}return had;}
void memPut(){auto&m=mem[gun.key];m.grip=true;m.hR=gun.handR;m.hL=gun.handL;m.pL=gun.palmL;}
void bodyShape(){shapeApply();}bool bodyShapeChanged(){return shapeChanged();}
// ---------------------------------------------------------------- XR -> UE (UEVR's own convention, see research/02 section 5)
V3 xp(UEVR_Vector3f v){return{-v.z,v.x,v.y};}Q xq(UEVR_Quaternionf q){return norm(Q{q.z,-q.x,-q.y,q.w});}
struct Track{V3 rawHead,rawHand[2];V3 head;Q headQ;V3 hand[2];Q aim[2];bool ok[2]={false,false};Q S;};   // tracking space, UE axes, cm; S maps it to world
bool readTracking(float yawDeg,float w2m,Track&t){auto*vr=P->vr;if(!vr->is_runtime_ready()||!vr->is_hmd_active())return false;UEVR_Vector3f o,p;UEVR_Quaternionf ro,q;vr->get_standing_origin(&o);vr->get_rotation_offset(&ro);Q U=xq(ro);t.S=norm(yawQ(yawDeg*DEG)*U);float s=w2m*worldScale;
  auto pos=[&](UEVR_Vector3f v){return (xp(v)-xp(o))*s;};vr->get_pose(vr->get_hmd_index(),&p,&q);t.head=pos(p);t.headQ=xq(q);t.rawHead=xp(p)*100;if(!finite(t.head))return false;
  for(int i=0;i<2;i++){int ix=i?vr->get_right_controller_index():vr->get_left_controller_index();UEVR_Vector3f ap;UEVR_Quaternionf aq;vr->get_grip_pose(ix,&p,&q);vr->get_aim_pose(ix,&ap,&aq);t.hand[i]=pos(p);t.rawHand[i]=xp(p)*100;t.aim[i]=xq(aq);
    bool zero=std::fabs(p.x)+std::fabs(p.y)+std::fabs(p.z)<1e-5f;t.ok[i]=vr->is_using_controllers()&&!zero&&finite(t.hand[i])&&len(t.hand[i]-t.head)<220;}
  return true;}

Haul haul;Yank yank;Flow flow;Sway sway;std::atomic<bool> grapBtn{false},gripBusy{false},ropeGrip{false},ropedNow{false};std::atomic<float> stX{0},stY{0};float poseT=0;V3 poseP;Q poseQ;
// ---------------------------------------------------------------- running along walls
WallRun wallRun;V3 wallN;float wallW=0;std::atomic<bool> wallAsk{false},boardBtn{false},jumpBtn{false},sprintSwap{false};
// new game+ can trade the board for sprinting. Then the board's button is sprint, and walls are run on foot
void sprintCheck(double t){static double at=-9;if(t-at<2)return;at=t;bool on=false;Obj*l=cdo(cSSL),*k=cProg.get();if(l&&k){struct{Obj*ctx,*k,*r;}a{g.pawn,k,nullptr};if(fSubsys.call(l,&a)&&a.r){struct{bool r;uint8_t pad[7];}b{false,{}};on=callInst(a.r,L"ShouldSwapHoverboardForSprint",&b)&&b.r;}}
  static bool ours=false;const bool hold=on&&cfg.board_hold>0;if(hold||ours){static double say=-99;if(hold!=ours||t-say>20){say=t;P->sdk->functions->execute_command(hold?L"Character.ToggleSurfGamepad 0":L"Character.ToggleSurfGamepad 1");ours=hold;}}
  if(on!=sprintSwap){sprintSwap=on;log(on?"new game+: sprint instead of the hoverboard":"new game+: the hoverboard is back");}}
void wallStep(double t,float dt,V3 vel,float speed,bool sliding,bool roped,const Track&k){
  static double ground=-9,jump=-9;static bool wasJ=false;static V3 n;static bool hit=false;const bool jb=jumpBtn;if(jb&&!wasJ)jump=t;wasJ=jb;Obj*mv=pMove.get<Obj*>(g.pawn);const int mode=pMode.get<uint8_t>(mv);if(mode!=3)ground=t;
  WallIn i;i.air=mode==3;i.running=pWallrun.b(g.pawn);i.board=sliding;i.sprint=sprintSwap;i.held=boardBtn&&(cfg.board_hold>0||sprintSwap);i.roped=roped;i.jump=jb;i.climb=phys.hand[0].grip||phys.hand[1].grip;i.flip=flip.on;i.speed=speed;i.airTime=(float)(t-std::max(ground,jump));i.minAir=clampf(pWallAir.get<float>(g.pawn,.25f),0,5);i.minSpeed=clampf(pWallSpeed.get<float>(g.pawn,200),0,3000);
  // the game's own feelers: a ball of 20 cm, left and right of the way you move, twice as far while you are on the wall
  if(!i.air||speed<150)hit=false;else if(i.running||(tickNo&1)){Obj*r=pRoot.get<Obj*>(g.pawn);hit=false;if(r){V3 o=getWT(r).p,d=unit(V3{vel.x,vel.y,0});float reach=clampf(pWallDist.get<float>(g.pawn,150),20,600)*(i.running?2:1)/big;Obj*ig[1]={g.pawn};for(float s:{1.f,-1.f}){Hit h{};queries++;if(sphere(g.pawn,o,o+V3{-d.y,d.x,0}*(s*reach),20/big,ig,1,h)&&(h.flags&1)&&std::fabs(h.inormal.z)<.6f){V3 m=unit(V3{h.inormal.x,h.inormal.y,0},V3{d.y,-d.x,0}*s);hit=true;n=m;break;}}}}
  i.wall=hit;if(hit)i.into=-dot(vel,n);if(speed>1){V3 p=rot(yawQ(headingYaw(norm(k.S*k.headQ))),V3{stY.load(),stX.load(),0});i.push=dot(p,V3{vel.x,vel.y,0})/speed;}
  wallRun.step(i,cfg.wall_run>0&&authority&&(cfg.board_hold>0||!sprintSwap),t);wallAsk=wallRun.ask;
  if(!wallRun.say.empty()&&wallRun.runs+wallRun.refused<150)log("%s (%.0f cm/s, %.2f s in the air%s)",wallRun.say.c_str(),speed,i.airTime,!hit?"":dot(n,V3{-vel.y,vel.x,0})<0?", wall on the right":", wall on the left");
  if(i.running&&hit)wallN=wallW<.05f?n:unit(lerp(wallN,n,damp(.08f,dt)),n);wallW+=((i.running&&cfg.board_legs>0?1.f:0.f)-wallW)*damp(.10f,dt);if(wallW<.001f)wallW=0;}
void solve(V3 cam,float camYaw,float w2m){
  double t=now();float dt=clampf((float)(t-lastSolve),.001f,.05f);bool gap=t-lastSolve>.4;lastSolve=t;
  Track k;if(!readTracking(camYaw,w2m,k)){aim_.gun=aim_.left=false;return;}
  bool airNow=inAir.load();if(gap)flipEnd();flipStep(dt,airNow);if(flip.on&&!readTracking(camYaw,w2m,k))return;   // the room has turned: read the hands again in it
  const Q F=flip.on?norm(yawQ(camYaw*DEG)*flip.turn()*inv(yawQ(camYaw*DEG))):Q{};
  if(gap){wfx.reset();stk=Stock{};for(auto&d:drv)d.init=false;swing.init=false;two=TwoHand{};rig.reset();phys.reset();inert=Inertia{};carry[0]=carry[1]=Carry{};lastCam=cam;touch.clear();work.reset();drag[0]=drag[1]=Drag{};haul=Haul{};yank=Yank{};flow=Flow{};gbody.reset();deck=Deck{};poseT=0;}
  // some frames arrive without a new hand position (the game ran twice for one headset frame). Treating those as "the hand stopped" is what made guns shake.
  poseT+=dt;bool newPose=len(k.hand[R]-poseP)>1e-4f||std::fabs(qdot(k.aim[R],poseQ))<.9999999f||poseT>.05f;const float handDt=clampf(poseT,.001f,.05f);if(newPose){poseT=0;poseP=k.hand[R];poseQ=k.aim[R];}
  T meshW=getWT(g.mesh);V3 origin=meshW.p;/* the game hangs its own body a little above the ground */if(Obj*r_=pRoot.get<Obj*>(g.pawn)){const T c_=getWT(r_);const float h_=pCapH.get<float>(r_,0)*c_.s;if(h_>20&&h_<200)origin.z-=clampf(origin.z-(c_.p.z-h_),0,12);}V3 camP=cam-origin;auto toP=[&](V3 v){return camP+rot(k.S,v);};auto un=[&](T a){return flip.on?T{norm(inv(F)*a.r),camP+rot(inv(F),a.p-camP),a.s}:a;};auto fl=[&](T a){return flip.on?T{norm(F*a.r),camP+rot(F,a.p-camP),a.s}:a;};
  V3 vel=pVel.get<V3>(pMove.get<Obj*>(g.pawn));float speed=std::sqrt(vel.x*vel.x+vel.y*vel.y);   // the game's own numbers: every rule about moving is tuned in them. Where the body meets the world it is inV(vel)
  bool sliding=pSliding.b(g.pawn),reloading=pReloading.b(g.pawn);
  if(!armsPose()){aim_.gun=false;return;}
  {static Obj*ai=nullptr,*aiFor=nullptr;if(aiFor!=g.hands||(ai&&!alive(ai))){aiFor=g.hands;struct{Obj*r;}a{nullptr};fAnimI.call(g.hands,&a);ai=a.r;track(ai);}bool b=false;if(ai){struct{bool r;uint8_t pad[7];}a{false,{}};fMontage.call(ai,&a);b=a.r;}gameHandsAI=ai;animBusy=b;if(b)busyAt=t;}
  {int ix=g.tool?*(int*)((uint8_t*)g.tool+0xc):-1;Obj*k_=g.tool?cls(g.tool):nullptr;if(gun.a!=g.tool||gun.ix!=ix||gun.klass!=k_){setupGun(g.tool);gun.ix=ix;gun.klass=k_;}}/* a new gun can turn up at the address of the old one */kitUse=kitFromFile&&kit.edited&&kitFor==weaponName(g.tool);kitHold=kitUse||(kitFromFile&&kit.learned&&kitFor==weaponName(g.tool)&&kit.pose[SlotMain].ok&&kit.pose[SlotFore].ok&&kitFits);kit_main=&kit.pose[SlotMain];kit_fore=&kit.pose[SlotFore];sampleGrip(dt,reloading);recordFrame(reloading);
  // the pickaxe comes out while its button is held, and your gun waits, exactly as you left it
  const bool pick=cfg.melee_swing>0&&axeAsk.load()&&k.ok[R]&&!flip.on;if(gun.ready&&!gun.weapon)axeLearn();
  bool have=gun.ready&&gun.root&&!pick;steps.at("reading the gun");
  // ---- gestures
  unsigned btn=rawButtons.load();bool gripRaw=(btn&XINPUT_GAMEPAD_LEFT_SHOULDER)&&!ropeGrip;   // squeezing for the rope is not taking hold of anything
  {static bool latch[2]={false,false};bool gd_[2]={gripRaw,(btn&XINPUT_GAMEPAD_RIGHT_SHOULDER)!=0};for(int i=0;i<2;i++){bool enter=false,can=cfg.shoulder_draw>0&&k.ok[i]&&!flip.on&&!(i==L&&(two.held||rel.busy()||carry[L].on))&&!phys.hand[i].grip;bool go=can&&!pick&&reach[i].step(k.hand[i],k.head,headingYaw(k.headQ),i,gd_[i],enter);if(!can)reach[i]=ShoulderReach{false,gd_[i]};if(enter)haptic(i,.012f,170,.32f);if(go){latch[i]=true;int gi=cfg.holsters>0?hol.gun[i==R?Holsters::BackR:Holsters::BackL]:-1;if(gi<0||gi==heldIx||!drawSlot(gi))swapAsk=i==R?1:-1;haptic(i,.05f,75,.7f);log("gun drawn from the %s shoulder",i==R?"right":"left");}if(!gd_[i])latch[i]=false;}// the hips
    static bool hipLatch=false;bool hipNear=false;rackRead(t);if(bodyOk&&cfg.holsters>0&&!rack.empty()){static int pb=-1;static const void*pf=nullptr;if(pf!=body.c){pf=body.c;pb=rig.sk.find("pelvis");}if(pb>=0&&pb<(int)rig.cs.size()){V3 pv=rig.cs[pb].p;bool enter=false;int place=hol.step(toP(k.hand[R]),k.ok[R]&&!pick&&!two.held&&!flip.on&&!phys.hand[R].grip&&!latch[R],gd_[1],pv,rig.chestYaw,heldIx,cfg.holster_size,enter);if(enter)haptic(R,.012f,170,.35f);hipNear=hol.near_>=0;if(place>=0){hipLatch=true;if(drawSlot(hol.gun[place])){haptic(R,.05f,75,.7f);log("gun drawn from the %s",Holsters::kName[place]);}else haptic(R,.03f,50,.3f);}wornStep(origin,pv,rig.chestYaw,toP(k.head),rot(norm(k.S*k.headQ),{1,0,0}));}}if(!gd_[1])hipLatch=false;
    fitStep(t,k.rawHand,k.ok,k.rawHead,k.headQ,dt,k.aim);powerNow=aPower.byte(0);bool gest=gestures(t,k.hand,k.head,k.headQ,k.S,gd_[0]&&k.ok[L]&&!latch[L],!two.held&&!rel.busy()&&!rel.inWell&&fit.st==Fit::Idle,dt);reachR=fitBlock||hipNear||hipLatch||(cfg.shoulder_draw>0&&(reach[R].in||latch[R]));if(gest||(fitBlock&&fit.st!=Fit::Idle))gripRaw=false;if(cfg.shoulder_draw>0&&(reach[L].in||latch[L]))gripRaw=false;}fing.read(t);camP_=camP;speedNow=len(vel);handlingPre(t,toP(k.hand[L]),toP(k.head),norm(k.S*k.headQ),gripRaw);bool gripL=gripRaw&&!reloadNear;/* a gun you hold stays held: only opening your hand lets go of it, not where your hand happens to be */if(two.held&&!toss.held)gripL=(btn&XINPUT_GAMEPAD_LEFT_SHOULDER)!=0;
  if(k.ok[R]&&newPose&&swing.step(k.hand[R]-k.head,handDt,cfg.melee_speed)&&(pick||(cfg.melee_swing>0&&have&&!gun.weapon&&t-gun.since>1))){pulseMelee=t;haptic(R,.06f,70,.7f);}
  meleeNow=t-pulseMelee<.09;
  // ---- gun hand
  Q trim=fromRot({cfg.gun_pitch,cfg.gun_yaw,0});Q A=norm(k.aim[R]*trim);V3 gp=k.hand[R]+rot(k.aim[R],{cfg.gun_fwd,cfg.gun_right,cfg.gun_up});
  bool wasHeld=two.held;int s=shots.exchange(0);shotsNow=s;const Heft hf=gun.rocket?rocketHeft():heftOf(gun.wc);
  if(have&&gun.weapon){bool canHold=cfg.two_hand>0&&k.ok[L]&&k.ok[R]&&!reloading&&!rel.busy()&&!toss.held;A=two.step(A,gp,k.hand[L],gun.g,gripL,cfg.two_hand>=2,dt,cfg.two_hand_strength,canHold);
    // stock: the pocket of the right shoulder, found from the headset
    V3 sh=k.head+rot(yawQ(headingYaw(k.headQ)),{-3,13,-17});bool click;A=stk.step(A,gp,k.hand[L],gun.g,sh,hf.stock,two.held,cfg.stock>0,dt,click);if(click){haptic(R,.05f,60,.55f);haptic(L,.03f,60,.25f);shKick[R].kick({-2.5f,.6f,0},.05f);}
    // the gun sits in the hand to the millimetre. All of its weight is in how it turns, see Weight
    if(two.held&&two.pull>12)buzz(L,Touch::Pull,clampf(two.pull/60,.06f,.4f)*cfg.move_buzz,45);
    float sup=two.w*(gun.wc==WClass::Pistol?.75f:1.f)+stk.w*.5f,reach=clampf(len(gp-sh)/58,0,1);V3 none;A=newPose?wfx.step(gp,A,Q{},hf,cfg.weight,sup,reach,rel.busy()||reloadNear?1.f:0.f,handDt,none):wfx.hold(A);}
  else{two.letGo();two.w=0;wfx.reset();stk=Stock{};}
  foreAlong=have&&gun.weapon&&k.ok[L]?-dot(k.hand[L]-gp,rot(A,{1,0,0})):1e9f;
  if(have&&gun.weapon){float alone=1-std::min(1.f,two.w+stk.w);A=norm(A*sway.step(cfg.one_hand*alone*(rel.busy()?0.f:1.f)*2.1f*hf.inertia*hf.inertia*(gun.rocket?2.2f:1.f),dt));}
  if(two.held!=wasHeld)haptic(L,.03f,160,two.held?.5f:.2f);twoHeld=two.held;
  if(have&&gun.weapon)drv[R].reset(gp,A);else drv[R].step(gp,A,26,28,900,dt);
  // the rope: your weight comes onto it, then it launches you. By itself it pulls less than the flat game's; haul it in with your arm for the rest
  bool roped=pGrapState.get<uint8_t>(g.pawn)==2;V3 ropeAt;float ropeLen=0;if(roped){int o=pGrapRes.offset();ropeAt=inV(*(V3*)((uint8_t*)g.pawn+o+4))-(origin+toP(drv[L].p));ropeLen=len(ropeAt);roped=finite(ropeAt)&&ropeLen>1;}
  {const bool mine=authority&&!flip.on;V3 dirR=roped?unit(ropeAt):V3{1,0,0};haul.pull=cfg.grapple_pull;V3 nv=haul.step(roped,vel,dirR,ropeLen*big,mine?cfg.grapple_weight:0,dt);V3 heave=yank.step(roped&&k.ok[L]&&mine,rot(k.S,k.hand[L]-k.head),dirR,ropeLen*big,cfg.grapple_yank,dt);if(len(heave)>0){nv+=heave;haul.last=nv;buzz(L,Touch::Rope,clampf(.25f+yank.v/900,.25f,.8f),70);}
    if(yank.ended&&yank.gave>250)haptic(L,.05f,60,.6f);if(haul.thrown||(yank.ended&&yank.gave>800))flow.launched();
    ropedNow=roped;{const int mv=pMode.get<uint8_t>(pMove.get<Obj*>(g.pawn));if(mine&&!roped){V3 push=rot(yawQ(headingYaw(norm(k.S*k.headQ))),V3{stY.load(),stX.load(),0});nv=flow.step(nv,push,mv==3&&!sliding,sliding&&mv!=0,cfg.flow,dt);haul.last=nv;}else flow.had=false;}if(mine&&finite(nv)&&len(nv-vel)>.5f){pVel.set(pMove.get<Obj*>(g.pawn),nv);vel=nv;}
    if(haul.caught){haptic(L,.07f,58,1);shKick[L].kick({5,1.5f,0},.06f);}if(haul.launched){haptic(L,.09f,44,.75f);haptic(R,.06f,44,.3f);}if(haul.thrown)haptic(L,.03f,150,.35f);
    if(roped&&len(heave)==0){float vs=len(vel),a=clampf(.12f+vs/11000,.1f,.45f)*cfg.move_buzz;if(a>.012f)buzz(L,Touch::Rope,a,48+clampf(vs/60,0,70));}}
  V3 taut=rot(inv(k.S),haul.lean)*(6.f*std::min(1.f,cfg.grapple_weight))*(yank.on?.3f:1.f);   // your arm is drawn out along the rope
  drv[L].step(k.hand[L]+taut,k.aim[L],26,28,900,dt);
  inert.step(vel,dt);   // only leans your body. Running, falling and surfing never push your hands or your gun around
  if(s>0){lastShot=t;if(!kit.cycles)slideKick=1;rec.top=gun.rocket&&!two.held?70.f:26.f;rec.fire(gun.feel,cfg.recoil,gun.rocket?rocketHold(two.held,stk.w,cfg.one_hand):holdOf(gun.wc,two.held,stk.w,cfg.one_hand));
    if(gun.rocket){float k_=cfg.recoil*(two.held?1.f:.4f+.6f*cfg.one_hand*2.4f);haptic(R,.22f,40,1);haptic(L,.22f,40,two.held?1.f:.3f);if(authority&&!flip.on&&aim_.gun){V3 back=rot(aim_.gunQ,{-1,0,0});V3 nv=vel+back*(330*k_)+V3{0,0,90*k_};if(back.z>.4f||airNow)launch(g.pawn,nv);else pVel.set(pMove.get<Obj*>(g.pawn),nv);vel=nv;}}{float b=gun.feel.back*cfg.recoil*cfg.shoulders;shKick[R].kick({-b*(1.1f+1.1f*stk.w),b*.45f,0},.055f);if(two.held)shKick[L].kick({-b*.5f,b*.2f,0},.06f);}if(cfg.touch_detail>0)feelShot(touch,gun.wc,1,two.held,stk.on,!kit.cycles);else{if(stk.on)haptic(L,gun.feel.hapT,gun.feel.hapF*.7f,gun.feel.hapA*.3f);haptic(R,gun.feel.hapT,gun.feel.hapF,gun.feel.hapA);if(two.held)haptic(L,gun.feel.hapT*.8f,gun.feel.hapF,gun.feel.hapA*.5f);}}
  slideKick=slideKick>0?slideKick-dt/.075f:0;slideKick=std::max(0.f,slideKick);rec.step(dt);
  // shoulders: pushed back by recoil, pulled down and forward by the weight you hold, lifted a little when the gun swings
  {float hv=have&&gun.weapon?hf.inertia*cfg.weight*cfg.shoulders:0,ld=wfx.load*hv;V3 tr{ld*3.f,-hv*(3.4f*(1-.45f*two.w))-ld*4.f,0},tl{0,-hv*2.2f*two.w,0};if(rel.busy())tl.y+=1.2f*cfg.shoulders;shKick[R].step(tr,.055f,dt);{V3 q=rot(yawQ(-headingYaw(norm(k.S*k.headQ))),haul.lean);tl+=V3{q.x*6,-q.y*4,q.z*5}*std::min(1.f,cfg.grapple_weight);}shKick[L].step(tl,.06f,dt);}steps.at("hands");
  T dL=drv[L].shown(cfg.tight),dR=drv[R].shown(cfg.tight);V3 hp[2]={toP(dL.p),toP(dR.p)};Q ha[2]={norm(k.S*dL.r),norm(k.S*dR.r)};T raw_[2]={{norm(k.S*k.aim[L]),toP(k.hand[L]),1},{norm(k.S*A),toP(gp),1}};V3 headP=toP(k.head);Q headQ=norm(k.S*k.headQ);
  // ---- body physics: solid hands that push back on you, grips, loose objects (rules in physics.hpp)
  Obj*ign[4]={g.pawn,g.pcm,g.tool,nullptr};int ni=g.tool?3:2;if(heldIx>=0&&heldIx<(int)rack.size()&&alive(rack[heldIx]))ign[ni++]=rack[heldIx];V3 chest=headP+rot(F,{0,0,-25});bool clear=false;int gs=pGrapState.get<uint8_t>(g.pawn);
  auto sweepFn=[&](V3 a,V3 b,float r,HitInfo&o){queries++;Hit h{};bool hit=sphere(g.pawn,a,b,r,ign,ni,h)&&(h.flags&1);o.hit=hit;o.inside=hit&&(h.flags&2);o.at=h.loc;o.n=h.normal;if(hit){o.comp=atSlot(*(int*)(h.rest+16));memcpy(&o.bone,h.rest+24,8);o.mat=*(int*)h.rest;}return hit;};
  if(cfg.hand_collision>0&&!flip.on){
    float sy=headingYaw(k.S);V3 cd=cam-lastCam;if(len(cd)>500||std::fabs(wrapPi(sy-lastS))>12*DEG)phys.reset();lastCam=cam;lastS=sy;
    if(!phys.hand[0].touch&&!phys.hand[1].touch){HitInfo h;clear=!sweepFn(origin+chest,origin+chest+V3{0,0,1},88,h);}
    BodyInput bi;bi.dt=dt;bi.bodyDelta=cd;bi.velocity=inV(vel);bi.chest=origin+chest;int mode=pMode.get<uint8_t>(pMove.get<Obj*>(g.pawn));bi.grounded=mode==1||mode==2;bi.riding=sliding;bi.clear=clear;bi.allowBody=cfg.body_physics>0&&authority&&gs!=2;
    phys.rules.arm=cfg.arm_force;phys.rules.grip=cfg.grip_force;bool down[2]={gripL&&!two.held,(btn&XINPUT_GAMEPAD_RIGHT_SHOULDER)!=0};
    for(int i=0;i<2;i++){auto&c=carry[i];auto&h=phys.hand[i];bi.target[i]=origin+hp[i];bi.valid[i]=k.ok[i]&&!c.on;bi.gripDown[i]=down[i];bool sim=h.touch&&h.comp&&isSim(i,h.comp,h.bone);bi.canGrip[i]=!sim&&!(i==L&&(two.held||reloadNear));
      if(sim&&down[i]&&!h.wasDown&&cfg.carry>0&&!c.on&&!(i==R&&gun.weapon)&&!(i==L&&reloadNear)){T b=bodyT(h.comp,h.bone);c=Carry{};c.on=true;c.comp=h.comp;c.bone=h.bone;c.local=ixf(b,h.x);c.relRot=norm(inv(ha[i])*b.r);c.mass=massOf(h.comp);track(c.comp);bi.valid[i]=false;haptic(i,.05f,110,.6f);if(cfg.log_verbose>0)log("carrying %s, %.1f kg",nameOf(c.comp).c_str(),c.mass);}}
    BodyOutput bo=phys.step(bi,sweepFn);
    for(int i=0;i<2;i++){auto&h=phys.hand[i];auto&c=carry[i];
      if(c.on){T b;V3 at;bool ok=down[i]&&alive(c.comp);if(ok){b=bodyT(c.comp,c.bone);at=xf(b,c.local);ok=len(at-(origin+hp[i]))<70;}
        if(!ok){c.on=false;continue;}float str=cfg.arm_force*(carry[!i].on&&carry[!i].comp==c.comp?2.f:1.f);setVel(fSetLin,c.comp,c.linear(at,origin+hp[i],velAt(c.comp,at,asName(c.bone)),str,dt),asName(c.bone));setVel(fSetAng,c.comp,c.angular(b.r,norm(ha[i]*c.relRot)),asName(c.bone));hp[i]=at-origin;continue;}
      if(!k.ok[i])continue;V3 was=hp[i];hp[i]=h.x-origin;(void)was;
      static double lastHit[2]={-9,-9};static bool wasGrip[2]={false,false};
      if(h.grip!=wasGrip[i]){wasGrip[i]=h.grip;haptic(i,.04f,h.grip?120:60,h.grip?.7f:.3f);}
      if(h.impact>60&&t-lastHit[i]>.15){lastHit[i]=t;haptic(i,.03f,90,clampf(h.impact/500,.15f,.9f));if(h.impact>180&&h.comp&&isSim(i,h.comp,h.bone)){float m=have&&i==R?6.f:3.f;impulse(h.comp,-h.n*(std::min(h.impact,900.f)*m),h.x,asName(h.bone));}}
      {static float slow[2]={0,0};float df=std::fabs(h.force-slow[i]);slow[i]+=(h.force-slow[i])*damp(.18f,dt);if(!h.grip&&df>60)buzz(i,Touch::Edge,clampf(df/2600,.03f,.28f),66);}}   // skin notices pressure changing, not pressure
    if(len(bo.dv)>.5f){V3 nv=vel+outV(bo.dv);if(bo.lift)launch(g.pawn,nv);else pVel.set(pMove.get<Obj*>(g.pawn),nv);}
    touchR=phys.hand[R].touch||carry[R].on;}
  else{touchR=false;phys.reset();}
  {bool gr[2]={(btn&XINPUT_GAMEPAD_LEFT_SHOULDER)!=0&&gripRaw,(btn&XINPUT_GAMEPAD_RIGHT_SHOULDER)!=0};bool okh[2]={k.ok[0],k.ok[1]};foeStep(t,origin,hp,inV(vel),have,gr,okh,dt);if(foeHold[R].o)touchR=true;}
  wallStep(t,dt,vel,speed,sliding,roped,k);lean.step(sliding&&cfg.board_lean>0,k.head,k.headQ,dt);riding_=sliding;leanX=lean.steer*cfg.board_lean;if(sliding&&authority&&!flip.on&&gs!=2&&pMode.get<uint8_t>(pMove.get<Obj*>(g.pawn))!=3){Obj*mv=pMove.get<Obj*>(g.pawn);V3 a=pVel.get<V3>(mv),b=lean.ride(a,cfg.board_lean,cfg.board_tuck>0?1700+900*cfg.board_tuck:0,dt);if(len(a-b)>.05f)pVel.set(mv,b);}
  T G{};V3 bore{};Q gunA=ha[R];V3 muzzleP{};
  if(have){gunA=norm(ha[R]*rec.rotation());V3 grip=hp[R]-rot(ha[R],{std::min(rec.back.x,two.held?(gun.rocket?14.f:9.f):gun.rocket?26.f:13.f),0,0});
    if(gun.weapon){G.r=norm(gunA*inv(gun.M));G.s=gun.scale;G.p=grip-rot(G.r,gun.palmR*gun.scale);muzzleP=xf(G,gun.muzzle);
      steps.at("body physics");gunShape(hf);const bool moved_=gbody.touch||len(rotvec(gbody.turn))>1e-3f||len(gbody.slide)>.02f;
      if(cfg.gun_solid>0&&cfg.hand_collision>0&&!flip.on&&!fitBlock&&(!clear||tickNo%6==0||moved_)){V3 gw=origin+grip;Q ga=gunA;
        // things that are not fixed get pushed along, with the weight of a gun behind it
        auto light=[&](HitInfo&h,V3)->bool{static struct{void*c;uint64_t b;bool sim;float m;}cache[4]={};static int at=0;if(!h.comp)return false;for(auto&e:cache)if(e.c==h.comp&&e.b==h.bone)goto known;{auto&e=cache[at++&3];e={h.comp,h.bone,simulating(h.comp,asName(h.bone)),0};if(e.sim)e.m=massOf(h.comp);}known:for(auto&e:cache)if(e.c==h.comp&&e.b==h.bone){if(!e.sim||e.m>70)return false;V3 v{};for(int i=0;i<gbody.count;i++)if(len(gbody.pt[i].v)>len(v))v=gbody.pt[i].v;float need=-dot(v-velAt(h.comp,h.at,asName(h.bone)),h.n);if(need>5)impulse(h.comp,h.n*(-std::min(need,700.f)*std::min(e.m,5.f)*.6f),h.at,asName(h.bone));return true;}return false;};
        gbody.step(gw,ga,sweepFn,dt,light);if(gbody.touch||moved_){G.r=norm(ga*inv(gun.M));G.p=gw-origin-rot(G.r,gun.palmR*gun.scale);muzzleP=xf(G,gun.muzzle);gunA=ga;hp[R]+=gw-origin-grip;}
        static double kn=0;if(gbody.knock>70&&t-kn>.12){kn=t;float a=clampf(gbody.knock/550,.12f,.7f);haptic(R,.03f,95,a);if(two.held)haptic(L,.03f,95,a*.6f);}}
      bore=muzzleP-rot(gunA,{gun.barrel,0,0});}
    else{Q wr=norm(ha[R]*fromRot({-cfg.hand_pitch,0,0})*inv(hArms[R].B));T hand{wr,hp[R]-rot(wr,hArms[R].palm),1};T hr=gun.handR;hr.p=hr.p*gun.scale;T rel{hr.r,hr.p,1};T Gu=hand*inv(rel);G={Gu.r,Gu.p,gun.scale};}}
  // is there anything here for the left hand to take hold of? Then a squeeze is for that, and not for the grapple
  {static bool wall=false;if((tickNo&1)&&!flip.on&&cfg.body_physics>0&&!clear){HitInfo h;V3 a=origin+hp[L];wall=sweepFn(a,a+V3{0,0,1},13,h);}else if(clear)wall=false;const float near_=gun.wc==WClass::Pistol?11.f:17.f;
    gripBusy=k.ok[L]&&(wall||phys.hand[L].touch||phys.hand[L].grip||carry[L].on||foeHold[L].o||two.held||reloadNear||rel.busy()||ro.nearPouch||fitBlock||tossNear||toss.held||foeNear||(cfg.fist_slow>0&&k.hand[L].z-k.head.z>3&&k.hand[L].z-k.head.z<60)||(cfg.shoulder_draw>0&&reach[L].in)||(have&&gun.weapon&&cfg.two_hand>0&&len(gun.g)>2&&len(hp[L]-xf(G,gun.palmL))<near_));}
  steps.at("gun in the world");if(axeShow(pick,origin+hp[R],norm(ha[R]*fromRot({-cfg.hand_pitch,0,0})))&&!pick){}
  // ---- what the game's shooting and grapple code will see
  aim_.gun=have&&gun.weapon&&k.ok[R];aim_.gunQ=gunA;aim_.gunRel=origin+bore-cam+camFix;aim_.left=k.ok[L];aim_.leftQ=norm(ha[L]*fromRot({cfg.grapple_pitch,0,0}));aim_.leftRel=origin+hp[L]-cam+camFix;aim_.headQ=headQ;aim_.stamp=tickNo;if(t<tossUntil){aim_.left=true;aim_.leftQ=tossQ;}
  bool scoped=false;static float dist=5000;
  if(aim_.gun&&(dot_||sc.comp)){V3 a=origin+muzzleP,d=rot(gunA,{1,0,0});if(tickNo&1){Hit h{};queries++;bool hit=sphere(g.pawn,a,a+d*15000,1,ign,ni,h)&&(h.flags&1);dist=hit?len(h.loc-a):5000;}V3 at=a+d*dist;float D=len(at-cam);scoped=scopeStep(origin+headP,headQ,at,rot(gunA,{0,0,1}));if(dot_&&scoped)show(dot_,false);else if(dot_){setWT(dot_,T{Q{},at,.00005f*D*cfg.reticle_size+.004f});show(dot_,true);}}else{if(dot_)show(dot_,false);scopeOff();if(aim_.gun)scopeSetup();}
  // ---- reloading
  auto wristFree=[&](int i,const HandDef&h){Q r=norm(ha[i]*fromRot({-cfg.hand_pitch,0,0})*inv(h.B));return T{r,hp[i]-rot(r,h.palm),1};};
  {static V3 lg;V3 gv=(G.p-camP-lg)*(1/dt);lg=G.p-camP;/* measured from your head: the camera and the body are not in the same place every frame when you fly */if(have&&gun.weapon)handlingStep(t,dt,G,clampLen(gv,900),wristFree(L,hArms[L]),hp[L],gripRaw&&k.ok[L],toP(k.head).z>40?0.f:-1e9f);else{blockFire=false;blockTrigger=pick;}}
  // ---- hands
  static float relW=0;static int relPose=-1;static T relT;bool relOn=have&&ro.wristW>0;if(relOn){relT=ro.wrist;}if(ro.pose>=0)relPose=ro.pose;relW+=clampf((relOn?1.f:0.f)-relW,-dt/.09f,dt/.03f);bool busy=have&&gun.weapon&&!relOn&&(two.held||(reloading&&cfg.reload_hands>0));offBlend+=clampf((busy?1.f:0.f)-offBlend,-dt/.15f,dt/.12f);
  auto wristGun=[&](int i,const HandDef&h){T hg=i?gun.handR:gun.handL;if(i==L)hg.p+=ro.pumpBy;Q fr=norm(G.r*hg.r);Q r=norm(fr*hArms[i].B*inv(h.B));V3 palm=xf(G,xf(hg,hArms[i].palm));return T{r,palm-rot(r,h.palm),1};};
  auto blend=[&](T a,T b,float u){return T{slerp(a.r,b.r,u),lerp(a.p,b.p,u),1};};
  if(bodyOk&&body.copy(g.mesh,animLoc)){shape.apply(animLoc);foreKeep(t);
    rig.cfg.eye={cfg.eye_forward,0,cfg.eye_up};rig.cfg.bodyBack=cfg.body_back;rig.cfg.armStretch=cfg.arm_stretch;rig.cfg.hideHead=cfg.hide_head>0;rig.cfg.leanScale=cfg.lean_scale;rig.cfg.wristElbow=cfg.elbow_wrist>0;rig.cfg.solidTorso=cfg.solid_torso>0;rig.cfg.helpReach=cfg.help_reach>0;{const float e[2][3]={{cfg.elbow_l0,cfg.elbow_l1,cfg.elbow_l2},{cfg.elbow_r0,cfg.elbow_r1,cfg.elbow_r2}};for(int i=0;i<2;i++)for(int q=0;q<3;q++)rig.cfg.elbow[i][q]=e[i][q];}
    RigInput in;in.dt=dt;in.head=headP;in.headRot=headQ;in.speed=speed/big;in.twoHand=two.held;eyeInGame(camP.z,sliding||speed>700||airNow,k.rawHead.z,k.headQ,k.ok[L]&&k.ok[R]&&!flip.on,dt);in.eyeHeight=cfg.game_eye;
    Q mf=norm(meshW.r*inv(rig.K));V3 mx=rot(mf,{1,0,0});in.meshYaw=std::atan2(mx.y,mx.x);static float board=0;board+=clampf(((cfg.board_legs>0&&(sliding||pWallrun.b(g.pawn)))?1.f:0.f)-board,-dt/.2f,dt/.15f);in.board=board;
    {V3 under{0,0,0},n{0,0,1};bool ride=sliding&&cfg.board_legs>0&&!flip.on;if(ride&&wallW>.01f)n=unit(V3{0,0,1}+wallN*(.75f*wallW));else if(ride){Hit h{};queries++;if(sphere(g.pawn,origin+V3{0,0,70},origin+V3{0,0,-90},4,ign,ni,h)&&(h.flags&1)&&!(h.flags&2)&&h.normal.z>.3f){under.z=clampf(h.loc.z-4-origin.z,-60,45);n=h.normal;}}
      V3 fwd=rot(yawQ(headingYaw(headQ)),{1,0,0});deck.size=cfg.board_size;deck.step(ride,under,n,inV(vel),headingYaw(headQ),headP-fwd*9.f,dt);boardStep(origin);in.deck=bdm.on?deck.w:0;for(int i=0;i<2;i++){in.deckFoot[i]=deck.foot[i];in.deckRot[i]=deck.footR[i];}in.deckYaw=deck.bodyYaw();}
    for(int i=0;i<2;i++){in.hand[i].valid=k.ok[i];{const T w=wristFree(i,hBody[i]);const Q sw=handInGrip(i),q=norm(ha[i]*sw*inv(ha[i])*w.r);in.hand[i].wrist=T{q,hp[i]-rot(q,hBody[i].palm),1};}in.hand[i].ctrl=norm(k.S*k.aim[i]);in.hand[i].foreSure=cfg.fore_sure;if(fing.elbowOk[i]&&k.ok[i]){in.hand[i].elbowOk=true;in.hand[i].elbow=headP+rot(headQ,fing.elbow[i]);}in.hand[i].fore=rot(in.hand[i].ctrl,foreNow(i));}   // the real controller, not the gun in the hand: only that one is held by a forearm
    if(have&&gun.weapon)in.hand[R].wrist=wristGun(R,hBody[R]);if(offBlend>0&&have){in.hand[L].valid=true;in.hand[L].wrist=blend(in.hand[L].wrist,wristGun(L,hBody[L]),sstep(0,1,offBlend));}
    if(relW>0&&have){T w=relT;Q r=norm(w.r*hArms[L].B*inv(hBody[L].B));V3 pm=xf(w,hArms[L].palm);in.hand[L].valid=true;in.hand[L].wrist=blend(in.hand[L].wrist,T{r,pm-rot(r,hBody[L].palm),1},relOn?1.f:sstep(0,1,relW));}   // hand on the magazine or slide: fixed to it, not chasing it
    // fingers: the game's own finger pose on the gun, a grip-driven fist otherwise
    bool lt=btn&XINPUT_GAMEPAD_LEFT_SHOULDER,rt=btn&XINPUT_GAMEPAD_RIGHT_SHOULDER;for(int i=0;i<2;i++){float f=i?(have?1.f:(rt||rawRT>40?1.f:.25f)):std::max(offBlend,(lt||rawLT>40)?1.f:.25f);fist[i].step(f,.04f,dt);if(i==0)fingers.tick(dt);
      // a hand with nothing in it: closed, open when there is something to take hold of, or exactly your own fingers on Index controllers
      static const float rest5[5]={.20f,.20f,.30f,.38f,.46f};/* a hand hanging loose: each finger a little more closed than the one before it */const bool onGun=i==R&&have;float use=i==R?(have?0.f:1.f):1-std::max(offBlend,relOn?1.f:relW);bool grabby=i==L&&(ro.nearPouch||reloadNear||(have&&gun.weapon&&!two.held&&len(hp[L]-xf(G,gun.palmL))<18));bool holding=carry[i].on||phys.hand[i].grip;auto&cur=fingers.cur;bool sq=i?rt:lt;const bool lean=cfg.finger_life>0&&!sq&&!holding&&phys.hand[i].touch&&phys.hand[i].force>25;
      for(int f_=0;f_<5;f_++){float c=i==L&&toss.held?itemCurl[f_]:holding?.68f:lean?(f_==0?.16f:.03f+.02f*f_):grabby&&!sq?.16f:(i==R&&pick)?(f_==0?.72f:.78f):cfg.empty_hand>0||sq?(f_==0?.85f:.95f):rest5[f_]+.035f*std::sin((float)t*(.31f+.07f*f_)+f_*1.9f+i*2.3f);if(i==L&&!sq&&f_==1&&cfg.empty_hand<=0)c=std::max(c,rawLT/255.f*.9f);if(i==R&&!have&&f_==1&&cfg.empty_hand<=0)c=std::max(c,rawRT/255.f);if(fing.ok[i]&&!(i==R&&pick)){c=fing.c[i][f_];if(holding)c=std::max(c,.55f);}fingers.step(i,f_,c,fing.ok[i],cfg.finger_life>0,life.effort,dt);}
      for(auto&fb:hBody[i].fingers){int ap=arms.sk.parent[fb.second];Q al=ap<0?armCS[fb.second].r:inv(armCS[ap].r)*armCS[fb.second].r;Q delta=norm(al*inv(arms.sk.ref[fb.second].r));float amt=clampf(fist[i].x,0,1);{int slot=i==L&&relW>0&&relPose>=0?relPose:kitUse&&have&&(i==R||offBlend>.5f)?(i==R?SlotMain:SlotFore):-1;if(slot>=0&&kit.pose[slot].ok){int fi=fingerIx(rig.sk.name[fb.first]);if(fi>=0){float w=i==L&&relW>0?relW:1;delta=slerp(slerp(Q{},delta,amt),kit.pose[slot].f[fi],w);amt=1;}}}T l=rig.sk.ref[fb.first];l.r=norm(slerp(Q{},delta,amt)*l.r);animLoc[fb.first]=l;}
      if(use>.01f){Q fq[15];curlPose(rig.sk,i,hBody[i],cur[i],fing.ok[i]?6*(fing.s[i][0]+fing.s[i][2]-.5f):cur[i][2]<.4f?3.f:0.f,fq);for(int q=0;q<15;q++){int b=fingerBone[i][q];if(b<0)continue;T l=rig.sk.ref[b];l.r=norm(fq[q]*l.r);animLoc[b].r=slerp(animLoc[b].r,l.r,use);}}
      else if(onGun&&fing.ok[i]&&gun.weapon){for(int q=0;q<15;q++){int b=fingerBone[i][q];if(b<0||q<3)continue;float c=fing.c[i][q/3];float open=1-sstep(.05f,q/3==1?.55f:.35f,c);if(open>0)animLoc[b].r=slerp(animLoc[b].r,rig.sk.ref[b].r,open*(q/3==1?.75f:.6f));}}
      if(onGun&&gun.weapon&&cfg.finger_life>0){static float pull=0;pull+=(trigNow-pull)*damp(.012f,dt);if(pull>.01f){Q fq[15];float c5[5]={0,.13f*pull,0,0,0};curlPose(rig.sk,i,hBody[i],c5,0,fq);for(int q=3;q<6;q++){int b=fingerBone[i][q];if(b>=0)animLoc[b].r=norm(fq[q]*animLoc[b].r);}}}}   // the trigger finger follows the trigger
    for(int i=0;i<2;i++){in.hand[i].wrist=un(in.hand[i].wrist);if(flip.on){in.hand[i].fore=rot(inv(F),in.hand[i].fore);in.hand[i].ctrl=norm(inv(F)*in.hand[i].ctrl);}in.hand[i].elbow=un(T{Q{},in.hand[i].elbow,1}).p;in.shoulder[i]=shKick[i].x*(cfg.shoulders>0?1.f:0.f);if(cfg.breathing>0)in.shoulder[i].y+=2.4f*life.v;}
    {T uh=un(T{headQ,headP,1});in.head=uh.p;in.headRot=uh.r;}in.vel=inV(vel);in.origin=origin;in.legIk=cfg.leg_ik>0;in.footRange=cfg.foot_range;in.grounded=!airNow;
    if(in.legIk){in.ground=[&](V3 a,V3 b,V3&hp_,V3&nn){Hit h{};queries++;if(!sphere(g.pawn,origin+a,origin+b,2,ign,ni,h)||!(h.flags&1)||(h.flags&2))return false;hp_=h.loc-origin;hp_.z-=2;nn=h.normal;return true;};
      static float land=-1;if(airNow&&vel.z<-150){if(tickNo%3==0){Hit h{};queries++;V3 a=origin,b=origin+inV(vel)*.6f+V3{0,0,-60};bool hit=sphere(g.pawn,a,b,8,ign,ni,h)&&(h.flags&1)&&!(h.flags&2)&&h.normal.z>.5f;land=hit?len(h.loc-a)/std::max(1.f,len(inV(vel))):-1;}else if(land>0)land=std::max(0.f,land-dt);}else land=-1;in.landIn=land;}
    in.tilt=cross({0,0,1},-inert.tilt.x)*clampf(cfg.inertia,0,1.5f);in.tilt+=cross({0,0,1},wallN)*(11*DEG*wallW);/* you lean off the wall, your feet towards it. Your view stays level */if(cfg.breathing>0)in.tilt+=rot(yawQ(rig.chestYaw),{0,1,0})*(-1.7f*DEG*life.v);rig.solve(animLoc,in,outLoc);bool fin=true;for(auto&b:outLoc)if(!finite(b.p)||!std::isfinite(b.r.w)){fin=false;break;}
    if(fin){T c=fl(rig.comp);c.p=c.p+origin;bodyWT=c;setWT(body.c,c);std::vector<T>&cs=rig.cs;body.write(outLoc,cs);twinPose(outLoc,c);}else{rig.reset();log("solver produced a bad pose, reset");}
    if(actPower)lastPower=t;grappleModel(bodyWT,origin,origin+hp[L]+rot(ha[L],{5,0,0}),aim_.leftQ,gs);hideArmExtras(true);
    if(gs==0&&(actGrapple||t-lastPower<1.5)){V3 grab=origin+hp[L];static Obj*for_=nullptr;static bool has=false;if(for_!=g.hands){for_=g.hands;has=hasSocket(g.hands,nGrapple);}if(has){T sc_=socket(g.hands,nGrapple,2);T hw=getWT(g.hands);hw.p=grab-rot(hw.r,sc_.p*hw.s);setWT(g.hands,hw);}}   // thrown powers start at the hand
  }else if(cfg.body_mode<2&&have){ // game arms riding on the gun
    T Wcs=toolCS();T gw=G;gw.p+=origin;T hw=gw*inv(Wcs);setWT(g.hands,hw);}
  if(pick&&gun.root&&alive(gun.a)){T gw{ha[R],origin+hp[R],.001f};setWT(gun.root,gw);if(gun.weapon)drawParts(gw,origin,manualOn&&kitReady()&&!recording);}
  litterAt=origin;litterVel=inV(vel);litterStep(origin,dt,have&&gun.weapon&&manualOn);
  if(have){T gw=G;gw.p+=origin;setWT(gun.root,gw);drawParts(gw,origin,gun.weapon&&manualOn&&kitReady()&&!recording);{int mi=partIx(kit.magPart);Obj*mm=mi>=0&&wp.at[mi].bone<0&&alive(wp.at[mi].comp)?pStatic.get<Obj*>(wp.at[mi].comp):nullptr;if(manualOn&&gun.weapon)drawMarks(t,origin,mm,kit.seat.s*gun.scale,G);else{mkMag.off();mkDot.off();}}}
  else{mkMag.off();mkDot.off();scopeOff();}tickSounds(t);flipTell();
  {T out_[2]={{ha[L],hp[L],1},{ha[R],hp[R],1}};publish(t,G,have,headP,headQ,raw_,out_,speed,origin);}
  if(gs!=lastGrap){if(gs==1)haptic(L,.03f,150,.4f);lastGrap=gs;}
  {Now_ n;n.dt=dt;n.vel=vel;n.air=airNow;n.sliding=sliding;n.roped=roped;n.have=have;n.scoped=scoped;for(int i=0;i<2;i++){n.hp[i]=hp[i];n.ha[i]=ha[i];n.trackHand[i]=k.hand[i];}n.headP=headP;n.headQ=headQ;n.G=have?G:T{ha[R],hp[R],1};n.trackHead=k.head;n.climb=(phys.hand[0].grip?.5f:0)+(phys.hand[1].grip?.5f:0)+(roped?.35f:0);sensesStep(t,n);hitStep(t,origin+headP,headQ,dt);if(s>0){float a=gun.feel.hapA;vest.hit(false,.86f,.12f,stk.on?.42f:.26f,a*(stk.on?1.f:.45f),.09f);if(stk.on)vest.hit(true,.86f,.12f,.30f,a*.5f,.09f);}if(roped)vest.steady(false,.14f,.12f,.45f,.18f+.2f*clampf(len(vel)/3000,0,1));vestStep(dt);
   steps.at("body");wristStep(t,origin,headP);magStep(origin,G,headP,headQ,have);msgStep(t,origin,headP,headQ,dt);mirrorStep(origin,headP,headQ);{int b_=(int)cfg.bind_reload;static const char*const B[]={"","A","B","X","Y"};promptStep(t,origin,b_>0&&b_<5?B[b_]:"RELOAD");promptShow(t,origin,headP,headQ,dt);}{V3 from=cam-camFix+aim_.leftRel;V3 hold=origin+toP(drv[L].p)+ropeAt;/* how far beside your aim did it land? */{static V3 seen{1,0,0};static bool was=false;static int told=0;if(roped&&!was&&told<40){told++;log("grapple: landed %.1f degrees beside your aim, %.0f m away",std::acos(clampf(dot(seen,unit(hold-from)),-1,1))/DEG,len(hold-from)/100);}if(!roped)seen=rot(aim_.leftQ,{1,0,0});was=roped;}const bool byHand=cfg.grapple_hand>0&&hookState[2]&&aim_.left,gripIt=(int)cfg.bind_grapple==SrcLGrip||cfg.remap<=0;/* the grip takes hold of things first; any other button always throws */hookStep(origin+headP,byHand?from:cam,byHand?aim_.leftQ:headQ,gs==0&&!roped&&!flip.on&&!(gripIt&&(gripBusy||rel.busy()))&&t>=tossUntil,dt,ign,ni,roped?&hold:nullptr);}nadeStep(origin+hp[L],ha[L],t);steps.at("senses and screens");}
  if(cfg.log_verbose>0){static double lv=0;if(t-lv>5){lv=t;log("solve: dt %.1f ms speed %.0f sliding %d head z %.0f reach miss %.1f/%.1f twist %.0f/%.0f two-hand %.2f",dt*1000,speed,sliding,headP.z,rig.reachError[0],rig.reachError[1],bodyOk?rig.elbowTwist(0)/DEG:0,bodyOk?rig.elbowTwist(1)/DEG:0,two.w);}}
}
// ---------------------------------------------------------------- per tick upkeep
void refreshLive(){
  Live n;n.pc=P->sdk->functions->get_player_controller(0);n.pawn=P->sdk->functions->get_local_pawn(0);uiActive=n.pc&&pCursor.b(n.pc);if(!n.pc||!n.pawn||!isA(n.pawn,cHuman.get())){if(g.active)log("left first-person gameplay");g=Live{};return;}
  n.pcm=pPCM.get<Obj*>(n.pc);if(!isA(n.pcm,cGLPCM.get())){g=Live{};return;}
  n.hands=pHands.get<Obj*>(n.pcm);n.mesh=pCharMesh.get<Obj*>(n.pawn);n.tool=pProxy.get<Obj*>(n.pcm);if(!n.tool){Obj*o=pCurTool.get<Obj*>(n.pawn);n.tool=o&&pHolder.get<Obj*>(o)==n.pcm?o:nullptr;}
  if(n.tool&&pThrow.offset()&&!isA(n.tool,cHandTool.get()))n.tool=nullptr;
  struct{bool d;uint8_t pad[7];}dd{};fDead.call(n.pawn,&dd);int cs=pCamState.get<uint8_t>(n.pcm);bool cursor=uiActive||menu_.own||(menu_.on&&now()<menu_.keep);
  n.active=cfg.enabled>0&&n.hands&&n.mesh&&cs==0&&!dd.d&&!cursor&&P->vr->is_hmd_active();
  if(n.active!=g.active||n.pawn!=g.pawn)log("%s (pawn %s, camera state %d, dead %d, cursor %d, tool %s)",n.active?"VR rig on":"VR rig off",nameOf(n.pawn).c_str(),cs,dd.d,cursor,n.tool?nameOf(n.tool).c_str():"none");
  for(auto*o:{n.pawn,n.pcm,n.hands,n.mesh})if(o&&!alive(o))track(o);if(n.tool)track(n.tool);
  if(g.active&&!n.active){flipEnd();mkMag.off();mkDot.off();scopeOff();hideArmExtras(false);screensOff();axeShow(false,{},Q{});wornAll();boardOff();miniHide(false,false);keepReload();mirrorOff();hud(false);askW.hide();hookW.hide();hookP.off();tube.off();flatDot(false);if(alive(nade.c))show(nade.c,false);if(alive(twin.c))show(twin.c,false);}bool newPawn=n.pawn!=g.pawn,off=g.active&&!n.active;Live old=g;g=n;bool sameView=n.pcm==old.pcm&&n.hands==old.hands;if(newPawn){slots.clear();worn[0]=worn[1]=Worn{};rack.clear();rackT=-9;hol=Holsters{};bdm=BoardM{};axe.c=nullptr;gbKey.clear();for(auto*o:{n.pawn,n.pcm,n.hands,n.mesh,n.tool})track(o);struct{bool r;uint8_t pad[7];}au{true,{}};fAuth.call(n.pawn,&au);authority=au.r;if(!authority)log("co-op guest: climbing and pushing are off, the host decides your position");visNow.clear();if(!sameView){mem.clear();home={};}prefetch();arms=Poser{};body=Poser{};bodyOk=false;gun=Gun{};newLife();dot_=nullptr;dotTried=false;bodyFails=0;bodyRetry=0;}
  if(off&&!newPawn&&old.pawn){if(body.good&&alive(body.c))show(body.c,false);if(alive(dot_))show(dot_,false);hideGameArms(false);
    if(oCamLoc&&home.c&&home.c==g.hands&&alive(home.c)&&g.pcm){setWT(home.c,camT()*home.rel);if(gun.root&&gun.bySocket&&g.tool==gun.a&&alive(gun.a))setWT(gun.root,getWT(home.c)*socket(home.c,gun.sock,2)*gun.rel);}}   // give the flat game its view back
}
void saveCfg(){FILE*f=_wfopen((dir+L"\\epnvr.ini").c_str(),L"w");if(!f)return;fprintf(f,"; EPN-VR settings. Changes made here are picked up while the game runs.\n");const char*grp="";for(auto&d:kDefs){if(strcmp(grp,d.group)){grp=d.group;fprintf(f,"\n; --- %s\n",grp);}fprintf(f,"; %s (%g to %g, default %g)\n%s=%g\n",d.label,d.lo,d.hi,d.def,d.key,cfg.*d.ptr);}fclose(f);}
FILETIME cfgTime{};
void loadCfg(bool force){WIN32_FILE_ATTRIBUTE_DATA a;std::wstring p=dir+L"\\epnvr.ini";if(!GetFileAttributesExW(p.c_str(),GetFileExInfoStandard,&a)){if(force)saveCfg();return;}if(!force&&!CompareFileTime(&a.ftLastWriteTime,&cfgTime))return;cfgTime=a.ftLastWriteTime;FILE*f=_wfopen(p.c_str(),L"r");if(!f)return;char l[256];bool hasTight=false,has5=false;int ver=0;while(fgets(l,256,f)){if(l[0]==';')continue;if(!strncmp(l,"tight=",6))hasTight=true;if(!strncmp(l,"cfg_ver=",8)){ver=atoi(l+8);has5=ver>=5;}char*e=strchr(l,'=');if(!e)continue;*e=0;for(auto&d:kDefs)if(!strcmp(d.key,l)){float v=(float)atof(e+1);if(std::isfinite(v))cfg.*d.ptr=clampf(v,d.lo,d.hi);}}fclose(f);(void)has5;const bool odd=tidy(cfg);if(odd)log("a body measurement no person has was thrown away");if(carryOver(cfg,ver,true,hasTight)||odd){saveCfg();WIN32_FILE_ATTRIBUTE_DATA b;if(GetFileAttributesExW(p.c_str(),GetFileExInfoStandard,&b))cfgTime=b.ftLastWriteTime;if(!odd)log("settings carried over from version %d, performance is set to automatic",ver);}}
std::atomic<bool> wantState{false};void sendState();
struct Scope{Meter&m;Scope(Meter&x):m(x){m.begin();}~Scope(){m.end();}};
double lastTick_=0,padMenu=-9;std::atomic<bool> flipHeld{false};
// anything that takes long enough to feel goes into the log by name
void tellSlow(){static double at=-9;static int n=0;double t=now();if(steps.ms>5&&t-at>2&&n<60){at=t;n++;log("slow: %s took %.1f ms",steps.worst,steps.ms);}}
// how much bigger than life the game is built: its player, and with him everybody else, is drawn at 1.84
constexpr float kGameSize=1.84f;
void sizeStep(float is){const float want=cfg.world_size>0?clampf(cfg.world_size,.5f,3):kGameSize;if(std::fabs(big-want)>.002f){const bool first=big==1;big=want;log("world: the game is built %.2f times life size, shown at life size",big);if(!first){flipEnd();lastSolve=0;site.drop();menu_.placed=false;}}
  if(std::fabs(is-want)>.002f){char b[16];snprintf(b,16,"%.4f",want);mod("VR_WorldScale",b);is=want;}worldScale=is/big;
  static Obj*for_=nullptr;if(g.mesh&&for_!=g.pawn&&alive(g.mesh)){for_=g.pawn;static float said=0;const float s=getWT(g.mesh).s*big;if(std::fabs(s-said)>.01f){said=s;log("world: your character is drawn at %.2f",s);}}}
void onPreTick(UEVR_UGameEngineHandle,float){Scope sc(mTick);
  tickNo++;double t=now();if(wantState.exchange(false))sendState();if(cfgDirty.exchange(false))saveCfg();steps.begin();struct Tell{~Tell(){steps.at("upkeep");tellSlow();}}tell_;
  if(t-slowPoll>(workshopOpen()?.3:2.)){slowPoll=t;loadCfg(false);char b[64]={0};P->vr->get_mod_value("VR_WorldScale",b,64);float w=(float)atof(b);sizeStep(w>.05f&&w<20?w:1);}
  if(menuAsk.exchange(false)&&g.pc){flipEnd();if(!callInst(g.pc,L"PauseMenuPressed",nullptr))padMenu=t;}if(mapAsk.exchange(false)&&g.pc)callInst(g.pc,L"MapPressed",nullptr);
  if(loadoutAsk.exchange(false))openLoadout();
  pollLive(t);{Live was=g;refreshLive();if(was.active!=g.active||g.pawn!=was.pawn)steps.at("switching the rig");if(was.active&&!g.active){riding_=false;wallAsk=false;wallRun=WallRun{};wallW=0;manualOn=false;blockTrigger=false;recording=false;allowGame=false;if(alive(was.pawn))restoreParts();else{skinPose=Poser{};skinHid=nullptr;partsMoved=false;}wasTool=nullptr;kitFor.clear();if(live_)live_->active=0;}}{static double mt=0;menuStep(t,clampf((float)(t-mt),0,.1f));mt=t;}steps.at("menus");tuneStep(t);steps.at("performance settings");if(!g.active){if(menu_.on)loadOne();return;}
  static bool offs=false;if(!offs){offs=true;callers.pe=&pe;auto u=[](Prop&p){int o=p.offset();return o>0?(uint32_t)o:0u;};callers.o={u(pGrapR),u(pGrapL),u(pGrapDot),u(pAA1),u(pThrow),u(pHands)};nMuzzle=name(L"SOCKET_Muzzle");nGrapple=name(L"grapplesocket");}
  steps.at("menus");installHooks();if(home.c!=g.hands&&oCamLoc){home.c=g.hands;home.rel=inv(camT())*getWT(g.hands);}ensureBody();ensureDot();steps.at("building the body");
  static Obj*comfortFor=nullptr;if(cfg.comfort>0&&comfortFor!=g.pawn){comfortFor=g.pawn;for(auto*c:{L"Character.CanFlip 0",L"Character.SurfFOVBoost 0",L"Camera.ScreenShake 0",L"GLViz.MotionBlur 0",L"GL.ShowCrosshair 0"})P->sdk->functions->execute_command(c);}
  {static Obj*boardFor=nullptr;static double at=-9;static int was=-1;int want=cfg.board_stay>0||cfg.board_hold>0;if(boardFor!=g.pawn||want!=was||t-at>20){bool say_=want!=was;boardFor=g.pawn;was=want;at=t;P->sdk->functions->execute_command(want?L"Character.AutoStopSurfGamepad 0":L"Character.AutoStopSurfGamepad 1");P->sdk->functions->execute_command(want?L"Character.AutoStopSurfMKB 0":L"Character.AutoStopSurfMKB 1");/* pointing in a menu makes the game think of a mouse */if(say_)log(want?"hoverboard: only the button turns it off":"hoverboard: turns itself off like the game does");}}
  steps.at("settings");lastTick_=t;animCull();steps.at("enemies");scopeTick();if(mir.want){mir.want=false;if(alive(mir.cap)&&alive(mir.rt))fCapture.call(mir.cap,nullptr);}steps.at("scope and mirror");loadOne();steps.at("fetching game files");arm.tick(t);wristDraw(t);pWrist.paint();pMag.paint();pMsg.paint();twinStep(t);hud(now()>prompt.hudUntil&&cfg.hide_hud>0&&armShown());arm.swap(hudHidden);steps.at("arm hud");{int mv=pMode.get<uint8_t>(pMove.get<Obj*>(g.pawn));inAir=mv==3&&!pSliding.b(g.pawn);}
  tube.step();sprintCheck(t);
  // hold to grapple. The new game+ rope is left alone: there you let go to swing
  {static GrappleHold gh;static Obj*for_=nullptr;if(for_!=g.pawn){for_=g.pawn;gh=GrappleHold{};}const bool rp=pGrapState.get<uint8_t>(g.pawn)==2;if(gh.step(grapBtn,rp,t)&&cfg.grapple_hold>0&&!(pSolidRope.offset()>0&&pSolidRope.b(g.pawn))&&P->vr->is_using_controllers()){static bool said=false;bool ok=callInst(g.pawn,L"StopGrapplePulling",nullptr);if(!said){said=true;log("grapple: letting go %s",ok?"ends the rope":"could not end the rope, the game has no such call");}}}
  if(cfg.no_auto_aim>0){pAA1.set(g.pawn,0.f);pAA2.set(g.pawn,0.f);}
  hideGameArms(bodyOk||cfg.body_mode==2);if(bodyOk){show(body.c,true);if(twin.good&&alive(twin.c))show(twin.c,true);}
}
// these two only note which thread they run on, to see how busy it is
void onSlate(UEVR_FSlateRHIRendererHandle,UEVR_FViewportInfoHandle){probe.mark(ThRender);}
void onPresent(){probe.mark(ThRhi);}
void onView(UEVR_StereoRenderingDeviceHandle,int view,float w2m,UEVR_Vector3f*pos,UEVR_Rotatorf*r,bool dbl){
  if(menu_.on&&menu_.room){if(dbl){auto*p=(double*)pos;auto*q=(double*)r;V3 v_=outV(menu_.viewAt);p[0]=v_.x;p[1]=v_.y;p[2]=v_.z;q[0]=q[2]=0;q[1]=menu_.viewYaw;}else{V3 v_=outV(menu_.viewAt);*pos={v_.x,v_.y,v_.z};r->pitch=r->roll=0;r->yaw=menu_.viewYaw;}return;}   // stand in the menu room
  static V3 fixNow;auto shift=[&]{if(dbl){auto*p=(double*)pos;p[0]+=fixNow.x;p[1]+=fixNow.y;}else{pos->x+=fixNow.x;pos->y+=fixNow.y;}};if(g.active&&solvedTick==tickNo){shift();return;}   // the other eye
  if(!g.active||(view!=1&&view!=0&&view!=2))return;solvedTick=tickNo;fixNow={};
  Scope sc(mView);V3 cam;float yaw;if(dbl){auto*p=(double*)pos;auto*q=(double*)r;cam={(float)p[0],(float)p[1],(float)p[2]};yaw=(float)q[1];}else{cam={pos->x,pos->y,pos->z};yaw=r->yaw;}
  if(!arms.good||!finite(cam)||!alive(g.pawn)||!alive(g.pcm)||!alive(g.hands)||!alive(g.mesh))return;
  if(g.tool&&!alive(g.tool)){g.tool=nullptr;gun=Gun{};}
  { // The game hangs its camera on the middle of your body. Whatever sways it sideways from there (aiming, turning, landing) is for a flat screen: in a headset the world would shake with your head
      Obj*r_=pRoot.get<Obj*>(g.pawn);camFix={};if(r_&&cfg.comfort>0){V3 o=outV(getWT(r_).p)-cam;o.z=0;const float d=len(o);static double at=0;static float most=0;most=std::max(most,d<60?d:0.f);if(d<45)camFix=o;const double t_=now();if(t_-at>60){if(at>0&&most>.5f){static int n_=0;if(n_++<20)log("camera: the game moved it up to %.1f cm sideways, taken out",most);}at=t_;most=0;}}
      cam+=camFix;fixNow=camFix;shift();camFix=inV(camFix);}
    steps.begin();solve(inV(cam),yaw,w2m);steps.at("drawing the gun and body");tellSlow();
}
void onPad(unsigned*ret,unsigned idx,void*st){
  if(!st||*ret!=0)return;auto&p=((XINPUT_STATE*)st)->Gamepad;(void)idx;if(!P->vr->is_using_controllers()){rawButtons=p.wButtons;rawLT=p.bLeftTrigger;rawRT=p.bRightTrigger;trigNow=p.bRightTrigger/255.f;return;}
  const double t=now();Pad in{p.wButtons,p.bLeftTrigger,p.bRightTrigger,p.sThumbLX,p.sThumbLY,p.sThumbRX,p.sThumbRY};int use[ActCount];{int k=0;for(auto&d:kDefs)if(d.type=='k'&&k<ActCount)use[k++]=(int)(cfg.*d.ptr);}
  static const int plain[ActCount]={SrcRTrig,SrcLGrip,SrcA,SrcB,SrcX,SrcRGrip,SrcY,SrcRClick,SrcLClick,SrcNone,SrcNone,SrcLTrig,SrcNone,SrcNone,SrcNone,SrcNone,SrcNone};if(cfg.remap<=0){memcpy(use,plain,sizeof use);use[ActFlip]=(int)cfg.bind_flip;}
  bool air=inAir&&g.active&&!uiActive;
  // the right stick in the air: a flick changes gun, holding it turns you over. Same thumb, no second button
  static StickFlip sf;static double fk=-9;static int fd=0;Pad in2=in;int hold=sf.step(cfg.flips>0&&std::abs((int)in.ry)>std::abs((int)in.rx)?in.ry/32767.f:0,air&&cfg.flips>0,t);if(sf.flick&&air){fk=t;fd=sf.flick;}if(air&&cfg.flips>0)in2.ry=t-fk<.12?(int16_t)(fd*32767):(int16_t)0;
  bool turning=flip.on||hold!=0||(air&&cfg.flips>0&&flipHeld);Bound b=binder.step(in2,use,t,flipHeld&&air);
  // the left grip: hold on to something, or throw the grapple. Settled when you squeeze
  {static GripRole role;static double rt_=0;float d=clampf((float)(t-rt_),0,.05f);rt_=t;int gsrc=use[ActGrapple];if(gsrc==SrcLGrip&&g.active){auto r=role.step(in.b&PLB,gripBusy,ropedNow,d);ropeGrip=r==GripRole::Rope;if(r!=GripRole::Rope){b.act[ActGrapple]=false;b.out.b&=~PLB;}}else{role=GripRole{};ropeGrip=false;}}
  grapBtn=b.act[ActGrapple];
  if(cfg.full_stick>0&&cfg.remap>0){float f=Flow::full(in.lx/32767.f,in.ly/32767.f);b.out.lx=(int16_t)clampf(b.out.lx*f,-32767,32767);b.out.ly=(int16_t)clampf(b.out.ly*f,-32767,32767);}stX=b.out.lx/32767.f;stY=b.out.ly/32767.f;
  // something to use in front of you: the reload button is for that now
  {static bool use_=false,was=false;bool p_=b.act[ActReload];if(p_&&!was)use_=prompt.on&&g.active;was=p_;if(p_&&use_){b.act[ActReload]=false;b.out.b&=~PX;b.out.b|=(uint16_t)prompt.bits.load();}}flipHeld=b.act[ActFlip];
  static bool wasMenu=false,wasMap=false;if(b.act[ActMenu]&&!wasMenu)menuAsk=true;wasMenu=b.act[ActMenu];if(b.act[ActUp]&&!wasMap)mapAsk=true;wasMap=b.act[ActUp];static bool wasLo=false;if(b.act[ActLoadout]&&!wasLo&&!uiActive)loadoutAsk=true;wasLo=b.act[ActLoadout];axeAsk=cfg.melee_swing>0&&b.act[ActMelee]&&g.active&&!uiActive;
  if(menu_.on){mpad.trig[0]=in.lt;mpad.trig[1]=in.rt;mpad.scroll=std::abs((int)in.ry)>std::abs((int)in.ly)?in.ry:in.ly;mpad.a=in.b&PA;mpad.b=in.b&PX;mpad.x=in.b&PB;rawButtons=0;rawLT=rawRT=0;flipCmd=0;p.wButtons=0;p.bLeftTrigger=p.bRightTrigger=0;p.sThumbLX=p.sThumbLY=p.sThumbRX=p.sThumbRY=0;return;}
  static HoldRide hr;rawButtons=p.wButtons;rawLT=p.bLeftTrigger;rawRT=p.bRightTrigger;if(!g.active||uiActive){flipCmd=0;if(!g.active)hr=HoldRide{};return;}
  flipCmd=air&&cfg.flips>0?(hold?hold:b.act[ActFlip]&&std::abs((int)in.ry)>15000?(in.ry>0?1:-1):0):0;
  {static bool was=false;const bool p_=b.act[ActPower],mine=cfg.throw_hand>0&&thrown(powerNow)&&P->vr->is_using_controllers();if(mine&&p_){if(!was)giveAsk=1;b.act[ActPower]=false;b.out.b&=~PRB;}was=p_;}trigNow=b.fire;actReload=b.act[ActReload];actGrapple=b.act[ActGrapple];actPower=b.act[ActPower];
  Pad&o=b.out;boardBtn=b.act[ActBoard];jumpBtn=(o.b&PA)!=0;{const bool ask=wallAsk;if(sprintSwap){if(cfg.board_hold>0){o.b&=~PL3;if(b.act[ActBoard]||ask)o.b|=PL3;}hr=HoldRide{};}/* that button is sprint now: held is held */else{if(cfg.board_hold>0)o.b&=~PL3;if(hr.step((cfg.board_hold>0&&b.act[ActBoard])||ask,riding_,t))o.b|=PL3;}}o.b&=~(PStart|PUp|PBack);if(cfg.melee_swing>0)o.b&=~PR3;if((in.b&PStart)||t-padMenu<.12)o.b|=PStart;if(cfg.remap<=0){o.b|=in.b&(PUp|PDown|PLeft|PRight|PBack|PStart);o.ry=turning?0:in.ry;}
  if(cfg.ads_two_hand>0&&twoHeld)o.lt=255;if(blockTrigger)o.rt=0;                               // nothing in the chamber
  if(use[ActPower]==SrcRGrip&&((touchR&&cfg.body_physics>0)||reachR))o.b&=~PRB;{static double sw=-9;static int dir=0;if(int a=swapAsk.exchange(0)){sw=t;dir=a;}if(t-sw<.10)o.b|=dir>0?PRight:PLeft;static double ta=-9,sa=-9;if(tossAsk.exchange(0))ta=t;if(slowAsk.exchange(0))sa=t;if(t-ta<.10)o.b|=PRB;if(t-sa<.10)o.b|=PB;if(riding_)o.lx=(int16_t)clampf(o.lx+leanX*17000.f,-32767,32767);}if(meleeNow)o.b|=PR3;
  p.wButtons=o.b;p.bLeftTrigger=o.lt;p.bRightTrigger=o.rt;p.sThumbLX=o.lx;p.sThumbLY=o.ly;p.sThumbRX=turning?0:o.rx;p.sThumbRY=o.ry;
}
void sendState(){std::string s;for(auto&d:kDefs){char b[256];snprintf(b,sizeof b,"%s|%c|%g|%g|%g|%g|%s|%s\n",d.key,d.type,cfg.*d.ptr,d.def,d.lo,d.hi,d.label,d.group);s+=b;}char b[320];snprintf(b,sizeof b,"#status|%s|body %s|aim hook %s|camera hook %s|grapple hook %s|mod cost %.2f ms (worst %.2f)|resolution %d%%\n",g.active?"active":"waiting for gameplay",bodyOk?"ok":"off",hookState[0]?"ok":"waiting",hookState[1]?"ok":"waiting",hookState[2]?"ok":"waiting",(mTick.avg+mView.avg)/1000,(mTick.worst+mView.worst)/1000,(int)(pilot.r.empty()?100:pilot.r[pilot.at].scale));s+=b;P->functions->dispatch_lua_event("epnvr.state",s.c_str());}
void onEvent(const char*n,const char*d){if(!n||!d)return;if(!strcmp(n,"epnvr.get"))wantState=true;else if(!strcmp(n,"epnvr.reset")){cfg=Config{};cfgDirty=true;}else if(!strcmp(n,"epnvr.set")){std::string s=d;auto e=s.find('=');if(e==std::string::npos)return;std::string k=s.substr(0,e);for(auto&f:kDefs)if(k==f.key){float v=(float)atof(s.c_str()+e+1);if(std::isfinite(v)){cfg.*f.ptr=clampf(v,f.lo,f.hi);cfgDirty=true;}}}}
}
extern "C" __declspec(dllexport) void uevr_plugin_required_version(UEVR_PluginVersion*v){v->major=UEVR_PLUGIN_VERSION_MAJOR;v->minor=UEVR_PLUGIN_VERSION_MINOR;v->patch=UEVR_PLUGIN_VERSION_PATCH;}
extern "C" __declspec(dllexport) bool uevr_plugin_initialize(const UEVR_PluginInitializeParam*p){
  P=p;wchar_t b[1024]={0};p->functions->get_persistent_dir(b,1023);dir=b;logf_=_wfopen((dir+L"\\epnvr_log.txt").c_str(),L"w");
  wchar_t exe[MAX_PATH]={0};GetModuleFileNameW(nullptr,exe,MAX_PATH);bool right=wcsstr(exe,L"Greylock")!=nullptr;log("EPN-VR 1.8.3, UEVR plugin API %d.%d, exe %ls",p->version->major,p->version->minor,exe);
  if(!right){log("this is not Echo Point Nova, staying idle");return true;}
  if(!pe.init((const uint8_t*)GetModuleHandleW(nullptr))){log("could not read the game's executable layout");return true;}
  loadCfg(true);fitEyes();p->sdk->callbacks->on_pre_engine_tick(onPreTick);if(p->sdk->callbacks->on_post_slate_draw_window_render_thread)p->sdk->callbacks->on_post_slate_draw_window_render_thread(onSlate);if(p->callbacks->on_present)p->callbacks->on_present(onPresent);p->sdk->callbacks->on_pre_calculate_stereo_view_offset(onView);p->callbacks->on_xinput_get_state(onPad);p->callbacks->on_custom_event(onEvent);return true;}
BOOL APIENTRY DllMain(HMODULE,DWORD why,LPVOID res){if(why==DLL_PROCESS_DETACH&&!res){arm.point(false);unpatchAll();closeLive();vestOut.stop();if(logf_)fclose(logf_);}return TRUE;}
