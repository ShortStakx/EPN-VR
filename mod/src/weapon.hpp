// Gun handling in player space (translation-free of locomotion). All springs run on real time, never game time.
#pragma once
#include "vmath.hpp"
#include <string>
#include <cctype>
namespace vr {
struct WeaponFeel{float fPos,fRot,aMax;float back,pitch,side;float hapA,hapT,hapF;};   // Hz, Hz, m/s2 ; recoil cm, deg, deg ; haptics
enum class WClass{Pistol,SMG,Rifle,Shotgun,Sniper,Heavy,Melee,LMG};
inline WClass classify(std::string n){for(char&c:n)c=(char)std::tolower((unsigned char)c);auto h=[&](const char*s){return n.find(s)!=std::string::npos;};
  if(h("sledge")||h("pickaxe")||h("hammer")||h("melee"))return WClass::Melee;
  if(h("handgun")||h("revolver")||h("pistol"))return WClass::Pistol; if(h("smg"))return WClass::SMG; if(h("sawn")||h("shotgun"))return WClass::Shotgun;
  if(h("sniper")||h("mr22"))return WClass::Sniper; if(h("lmg"))return WClass::LMG; if(h("launcher")||h("rpg")||h("_gl_")||h("_rl_")||h("elephant")||h("rocket"))return WClass::Heavy; return WClass::Rifle;}
inline WeaponFeel feelOf(WClass c){switch(c){
  case WClass::Pistol: return{12,12,300,2.2f,5.5f,1.2f,.70f,.045f,120};
  case WClass::SMG:    return{10,10,200,1.3f,1.7f,.9f,.55f,.030f,140};
  case WClass::Shotgun:return{7.5f,6.5f,110,5.5f,9,1.5f,1,.090f,60};
  case WClass::Sniper: return{6.5f,6,90,6.0f,10,1.2f,1,.110f,55};
  case WClass::Heavy:  return{5.5f,5,70,6.5f,8,1.5f,1,.140f,45};
  case WClass::LMG:    return{6,5.5f,80,1.7f,1.5f,1.1f,.75f,.040f,85};
  case WClass::Melee:  return{8,7,110,0,0,0,.8f,.080f,70};
  default:             return{8,7.5f,120,2.0f,2.6f,1.0f,.65f,.040f,110};}}

// implicit PD with an acceleration cap: stable at any frame rate, no steady lag because goal velocity is fed forward
struct Drive{
  V3 p,v,pg;Q q;V3 w;Q qg;bool init=false;
  void reset(V3 P,Q R){p=pg=P;q=qg=R;v={};w={};init=true;}
  void step(V3 goal,Q rot_,float fp,float fr,float amax,float dt){
    if(!init||len(goal-p)>90){reset(goal,rot_);return;}
    V3 gv=(goal-pg)*(1/dt);pg=goal;float wn=2*PI*fp,kp=wn*wn,kd=2*wn,k=1/(1+kd*dt+kp*dt*dt);
    V3 a=(goal-p)*(kp*k)+(gv-v)*((kd+kp*dt)*k);a=clampLen(a,amax*100);v+=a*dt;p+=v*dt;
    V3 gw=rotvec(rot_*inv(qg))*(1/dt);qg=rot_;wn=2*PI*fr;kp=wn*wn;kd=2*wn;k=1/(1+kd*dt+kp*dt*dt);
    V3 e=rotvec(rot_*inv(q));V3 aa=e*(kp*k)+(gw-w)*((kd+kp*dt)*k);aa=clampLen(aa,amax*6);w+=aa*dt;q=norm(fromRotvec(w*dt)*q);
  }
  // what you see: your real hand, plus only the leftover share of what the spring is doing. At 1 there is no lag at all.
  T shown(float tight)const{float k=clampf(tight,0,1);return{slerp(q,qg,k),lerp(p,pg,k),1};}
};
// ---------------------------------------------------------------- how heavy a gun is, and how you feel it
// The grip never leaves your hand, not by a millimetre. What makes a gun heavy is that it is hard to START and STOP turning: move it steadily and it
// points exactly where you point, flick it and a heavy one needs a moment to catch up. Nothing here knows how fast you run, fall or surf.
struct Heft{float inertia,balance,length,stock;};   // 0..1 how hard to turn, 0..1 how muzzle-heavy, cm grip to muzzle, cm grip to butt (0: no stock)
inline Heft heftOf(WClass c){switch(c){case WClass::Pistol:return{.22f,.12f,16,0};case WClass::SMG:return{.40f,.30f,30,24};case WClass::Rifle:return{.62f,.50f,50,30};case WClass::Shotgun:return{.70f,.58f,55,31};
  case WClass::Sniper:return{.86f,.78f,72,33};case WClass::Heavy:return{.95f,.70f,55,20};case WClass::LMG:return{1.f,.90f,62,31};case WClass::Melee:return{.70f,.6f,45,0};}return{.5f,.5f,45,0};}
struct Weight{
  bool init=false;Q q,qg,rel;V3 w,wg,hp,hv,acc;float sag=0,load=0,support=0;V3 lag,lagV;   // load: 0..1 how hard the gun is pulling on you right now, for the shoulders
  void reset(){*this=Weight{};}
  // the headset did not have a new hand position this frame: keep the gun exactly as it sits in the hand
  Q hold(Q hand)const{return init?norm(rel*hand):hand;}
  // hand: where the hand wants the gun to point. support 0 one hand, 1 two hands, 1.5 shouldered. calm 1 while you are working on the gun with your other hand.
  Q step(V3 pos,Q hand,Q level,const Heft&h,float amount,float support_,float reach,float calm,float dt,V3&offset){
    offset={};if(!init||len(pos-hp)>60){*this=Weight{};q=qg=hand;hp=pos;init=true;support=support_;return hand;}
    support+=(support_-support)*damp(.07f,dt);amount*=1-.85f*clampf(calm,0,1);const float I=clampf(h.inertia*amount,0,1),help=std::min(support,1.f)+.6f*std::max(0.f,support-1);
    V3 v=(pos-hp)*(1/dt);hp=pos;V3 a0=(v-hv)*(1/dt);hv=v;acc=lerp(acc,clampLen(a0,9000),damp(.030f,dt));
    // your hand's turning speed, taken a little smoother than the tracking gives it so its noise never shakes the gun
    V3 gd=rotvec(hand*inv(qg));V3 gw=clampLen(gd*(1/dt),45);wg=lerp(wg,gw,damp(.008f,dt));const Q from=qg;qg=hand;
    if(I<.004f){q=hand;w=gw;rel=Q{};load+=(0-load)*damp(.09f,dt);sag=0;lag=lagV={};return hand;}
    // strength of the wrist against the gun: plenty for a pistol, not quite enough for a machine gun held in one hand
    const float amax=std::exp(lerpf(std::log(700.f),std::log(17.f),std::pow(I,.62f)))*(1+2.6f*help),f=lerpf(17,6.2f,I)*(1+.45f*help);
    int n=std::max(1,(int)std::ceil(dt/.004f));float d=dt/n;const float wn=2*PI*f;
    for(int i=0;i<n;i++){Q gi=norm(fromRotvec(gd*((i+1.f)/n))*from);V3 e=rotvec(gi*inv(q));float el=len(e);
      // close the gap as fast as can still be stopped in time (no swinging past), on top of moving along with the hand
      float vs=std::min(el*wn*.5f,std::sqrt(1.5f*amax*el));V3 want=wg+(el>1e-6f?e*(vs/el):V3{});V3 al=(want-w)*(2*wn/(1+2*wn*d));al=clampLen(al,dot(al,w)<0?amax*2.2f:amax);w+=al*d;q=norm(fromRotvec(w*d)*q);}
    // Its middle is not in your fist, it is out in front of it. So a gun held in one hand wants to hang, and when the hand moves the muzzle comes after
    // it: push it right and it points left for a moment, stop and it swings through. A second hand in front of that middle takes most of it away.
    const float one=1-std::min(1.f,support),arm=h.balance*amount;V3 fw=rot(hand,{1,0,0});float down=clampf(1-std::fabs(rot(inv(level),fw).z),0,1);float ws=arm*7.f*one*(.35f+.65f*clampf(reach,0,1))*down;sag+=(ws-sag)*damp(.18f,dt);
    {V3 a=acc;float al=len(a);a=al>260?a*((al-260)/al):V3{};V3 want=clampLen(cross(fw,a*-1.f)*(.0050f*arm*(.45f+.55f*one)*DEG),lerpf(3.f,9.f,one)*DEG*std::min(1.f,amount*2)*(.4f+.6f*h.balance));const float k=2*PI*lerpf(6.5f,3.6f,h.inertia*one),z=.55f;for(int i=0;i<n;i++){lagV+=((want-lag)*(k*k)-lagV*(2*z*k))*d;lag+=lagV*d;}lag=clampLen(lag,11*DEG);}
    V3 e=rotvec(q*inv(hand));float lim=(1.5f+(8.5f+5*one)*I)*DEG;if(len(e)>lim){e=clampLen(e,lim);q=norm(fromRotvec(e)*hand);w=lerp(w,wg,.5f);}
    V3 side=unit(cross({0,0,1},fw),rot(hand,{0,1,0}));if(std::fabs(fw.z)>.97f)side=rot(hand,{0,1,0});
    Q out=norm(fromRotvec(lag)*axisAngle(side,sag*DEG)*q);rel=norm(out*inv(hand));
    float l=clampf(len(e)/(6*DEG)+len(acc)/7000*h.balance,0,1)*std::min(1.f,I*1.6f);load+=(l-load)*damp(l>load?.03f:.12f,dt);if(!finite(w)||!std::isfinite(q.w)||!finite(lag))reset();return out;}
};
// the second hand. Once it has the gun it keeps it until you let go of the grip: turning your wrists, or pulling, never tears it off.
struct TwoHand{
  bool held=false;float w=0,off=0,pull=0;Q ease;bool easing=false;   // pull: cm your real hand is away from the grip it is holding
  void letGo(){held=false;off=0;}
  // g: vector from main grip to foregrip in weapon-canonical space (X = barrel). returns aim rotation
  Q step(Q aim,V3 mainP,V3 offP,V3 g,bool grip,bool sticky,float dt,float strength,bool allowed,bool drop=false){
    V3 fore=mainP+rot(aim,g);float dist=len(offP-fore);float reach=len(g);const Q raw=aim;
    bool want=allowed&&reach>2&&(grip||sticky);
    if(!held){if(want&&dist<(sticky&&!grip?9.f:18.f)){held=true;off=0;}}
    else{off=want?0:off+dt;if(!allowed||off>(sticky?.05f:.16f)||len(offP-mainP)>reach+110||(sticky&&!grip&&dist>42)||drop)held=false;}   // a grip button that flickers does not count as letting go
    pull=held?std::fabs(len(offP-mainP)-reach):0;const Q before=last_;
    w+=clampf((held?1.f:0.f)-w,-dt/.32f,dt/.12f);
    Q out=aim;if(w>0&&reach>=14){V3 a=unit(rot(aim,g)),b=held?unit(offP-mainP,a):lastDir;if(held)lastDir=b;float c=dot(a,b);if(c>-.2f){V3 x=cross(a,b);float n=len(x);if(n>1e-6f)out=norm(axisAngle(x*(1/n),std::atan2(n,c)*sstep(0,1,w)*strength)*aim);}}
    (void)before;(void)raw;last_=out;return out;}
  V3 lastDir{1,0,0};Q last_;
};
// The stock in your shoulder. The gun then pivots about the shoulder, not the trigger hand, so a shaky wrist hardly moves the muzzle.
struct Stock{
  bool on=false;float w=0;V3 rest;
  // butt: how far behind the grip the stock ends. shoulder: the pocket of the shoulder, tracking space. returns the steadied aim
  Q step(Q aim,V3 mainP,V3 offP,V3 g,V3 shoulder,float butt,bool twoHands,bool enabled,float dt,bool&click){
    click=false;V3 end=mainP-rot(aim,{butt,0,0});float d=len(end-shoulder);bool can=enabled&&butt>5&&twoHands;
    if(!on&&can&&d<13){on=true;click=true;rest=end-shoulder;}else if(on&&(!can||d>24))on=false;w+=clampf((on?1.f:0.f)-w,-dt/.18f,dt/.16f);if(w<=0)return aim;
    if(on)rest=lerp(rest,(end-shoulder)*.35f,damp(.5f,dt));V3 pivot=shoulder+rest;V3 gs=g+V3{butt,0,0};V3 a=unit(rot(aim,gs)),b=unit(offP-pivot,a);float c=dot(a,b);if(c<.8f)return aim;V3 x=cross(a,b);float n=len(x);if(n<1e-6f)return aim;return norm(axisAngle(x*(1/n),std::atan2(n,c)*sstep(0,1,w)*.85f)*aim);}
};
// A kick has two parts: the jolt, which is over at once, and the climb, which stays until you bring the gun back down. Two hands and a shoulder are what
// you bring it down with. In one hand anything bigger than a pistol climbs, wanders and takes its time coming back.
// a rocket launcher is its own thing: thrown by one hand, held down by two
inline bool isRocket(const std::string&n){auto l=n;for(char&c:l)c=(char)std::tolower((unsigned char)c);return l.find("_rl_")!=std::string::npos||l.find("rpg")!=std::string::npos||l.find("rocket")!=std::string::npos;}
inline WeaponFeel rocketFeel(){return{5.5f,5,70,11,17,4,1,.20f,38};}
inline Heft rocketHeft(){return{1,2.4f,60,20};}
struct Hold_{float jolt,climb,back;};   // how much of the jolt you feel, how far it climbs, seconds to come back
inline Hold_ holdOf(WClass c,bool two,float stock,float extra){float heavy=0;switch(c){case WClass::Pistol:heavy=.22f;break;case WClass::SMG:heavy=.55f;break;case WClass::Rifle:heavy=.85f;break;case WClass::Shotgun:heavy=.95f;break;case WClass::Melee:heavy=0;break;case WClass::LMG:heavy=1.7f;break;default:heavy=1.15f;}
  extra=clampf(extra,0,2);if(two)return{.50f-.15f*stock,.16f*(1-.6f*stock),.10f};return{1+.75f*heavy*extra,(.30f+1.15f*heavy)*(.35f+.65f*extra),.16f+.26f*heavy*std::min(1.f,extra)};}
inline Hold_ rocketHold(bool two,float stock,float extra){extra=clampf(extra,0,2);return two?Hold_{.95f-.2f*stock,.55f*(1-.35f*stock),.22f}:Hold_{1.2f+1.f*extra,.8f+2.6f*extra,.55f};}
struct Recoil{
  Spring1 back,pitch,yaw,roll;V3 climb;float hold=.12f,top=26;unsigned seed=1;float rnd(){seed=seed*1664525u+1013904223u;return ((seed>>8)&0xffff)/32767.5f-1;}
  void fire(const WeaponFeel&f,float amt,const Hold_&h){float k=amt*h.jolt;back.kick(f.back*k,.05f);pitch.kick(f.pitch*k,.06f);yaw.kick(f.side*rnd()*k,.06f);roll.kick(f.side*rnd()*k,.06f);hold=h.back;
    back.v=clampf(back.v,0,900);pitch.v=clampf(pitch.v,0,1500);float room=1-clampf(climb.y/top,0,1);climb.y+=f.pitch*amt*h.climb*room;climb.x+=f.side*rnd()*amt*h.climb*1.1f;climb.x=clampf(climb.x,-9,9);}
  void step(float dt){back.step(0,.05f,dt);pitch.step(0,.06f,dt);yaw.step(0,.06f,dt);roll.step(0,.06f,dt);climb=climb*std::exp(-dt/std::max(.03f,hold));if(len(climb)<.01f)climb={};}
  Q rotation()const{return norm(yawQ((yaw.x+climb.x)*DEG)*axisAngle({0,1,0},-(std::min(pitch.x,top*.7f)+climb.y)*DEG)*axisAngle({1,0,0},roll.x*DEG));}      // -Y raises the muzzle
};
// nobody holds a rifle still at arm's length in one hand
struct Sway{float t=0,w=0;Q step(float amount,float dt){t+=dt;w+=(amount-w)*damp(.25f,dt);if(w<.002f)return Q{};float y=.62f*std::sin(t*1.31f)+.38f*std::sin(t*2.87f+1.3f),p=.6f*std::sin(t*1.73f+.7f)+.4f*std::sin(t*3.41f);return norm(yawQ(y*w*DEG)*axisAngle({0,1,0},p*w*DEG));}};
struct Swing{V3 last;bool init=false;float speed=0,cool=0;
  bool step(V3 hand,float dt,float thr){if(!init){last=hand;init=true;return false;}float s=len(hand-last)/dt/100;last=hand;if(s>25)s=0;speed+=(s-speed)*damp(.018f,dt);cool-=dt;if(cool<=0&&speed>thr){cool=.42f;return true;}return false;}};
}
