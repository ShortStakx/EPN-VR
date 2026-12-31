// Manual reloading. Our own rules, in one place, so the game plugin and the Workshop behave exactly the same.
//  1. A held magazine is locked to your hand. No spring, no lag.
//  2. Near the well, sideways error is taken out for you. Pushing it in is always your own movement, one to one.
//  3. It seats with a click when your hand gets it there, never on a timer.
//  4. An empty gun needs its slide released or racked before it fires. Pulling the trigger does it for you.
//  5. A pump is where your other hand holds the gun. It is locked until you fire; then it slides under your hand, back and forward, once per shot. A bolt works itself while there are rounds, and is yours when you reload: it stays where you leave it.
//     Rifles loaded round by round take them through the open bolt.
//  6. A rocket is its own magazine: once fired it is gone, and the next one goes straight into the tube.
//  7. On the SAS-9 the handle locks back when you lift it into its notch, or let go of it on an empty gun. Slap it down to close it.
#pragma once
#include "kit.hpp"
namespace vr {
struct ReloadRules{int mode=2;                                  // 1 simple: seating also chambers. 2 full
  float assist=1,pouchR=17,grabR=13,rackR=13;bool triggerRacks=true;bool pumpHold=false;/* the pump is the foregrip: your hand stays on it, see 5 */};
enum Snd:unsigned{SndOut=1,SndIn=2,SndBack=4,SndHome=8,SndDry=16,SndGrab=32,SndOpen=64,SndShell=128};
enum class Mark{None,Pouch,Magazine,Rack,Well};                       // where to put your hand next
struct ReloadIn{float dt=.011f;T gun;T wristL;V3 palmL,palmLlocal;bool gripL=false,release=false,busy=false,trigger=false,flick=false;V3 pouch[2];V3 gunVel;int rounds=0,maxRounds=30;bool spare=true;bool cycle=false;/* a bolt or pump gun just fired */bool looseNear=false;/* one lies there to be picked up */float along=1e9f;/* how far back your other hand is along the barrel, without the recoil */float floorZ=-1e9f;V3 wristVel(float dt,V3 last)const{return clampLen((wristL.p-last)*(1/dt),900);}};
struct Buzz{float t=0,f=0,a=0;void set(float T_,float F,float A){if(A>=a){t=T_;f=F;a=A;}}};
struct ReloadOut{bool eject=false,insert=false,shell=false,chambered=false,dry=false,grabbed=false,slap=false,picked=false;       // things that happened this frame
  T seated;bool seatedOn=true;T held;bool heldOn=false;T drop;bool dropOn=false;float slide=0;bool block=false;T wrist;float wristW=0;int pose=-1;Buzz buzz[2];float guide=0,along=0;bool nearPouch=false;float open=0;V3 pumpBy;/* how far the pump, and the hand on it, are from where they rest */T openPart;unsigned snd=0;bool tossed=false;T tossAt;V3 tossV,tossW;/* something left the gun or your hand just now */Mark mark=Mark::None;T markAt;float reachMag=1e9f,reachRack=1e9f;};   // reach: how far your hand is, 1 is just close enough
class Reload{
public:
  enum Mag{Seated,Leaving,Out};enum Hand{Free,Holding,Pulling,Racking};
  ReloadRules rules;Mag mag=Seated;Hand hand=Free;bool chamber=true,locked=false,inWell=false;
  float slide=0,open=0,notch=0;
  bool working()const{return auto_>0;}
  // the same gun comes back into your hand (after a swing, or another gun): exactly as you left it, with nothing half done
  void resume(int rounds){hand=Free;auto_=0;inWell=false;pulled=settle=spin=0;dropT=0;guideNow=0;gripOff=9;if(mag==Leaving)mag=Out;slide=locked?1.f:0.f;notch=locked?1.f:0.f;lastRounds=rounds;latch=true;went=clacked=spent=false;prOk=false;above=9;}
  void reset(bool loaded){*this=keep();chamber=loaded;locked=!loaded;slide=loaded?0.f:1.f;open=0;}
  bool busy()const{return hand!=Free;}
  const char*stateName()const{return auto_>0?"Working the action":hand==Racking?"Pulling the slide":hand==Pulling?"Pulling the magazine":hand==Holding?(inWell?"Magazine in the well":"Holding a magazine"):mag!=Seated?"Empty, take a magazine":!chamber&&open>.5f?"Open, close it":!chamber?"Needs chambering":"Ready";}
  ReloadOut step(const Kit&k,const ReloadIn&in){
    ReloadOut o;const float dt=clampf(in.dt,.001f,.05f);if(in.gripL){gripOff=0;relV=in.wristVel(dt,lastL);}else gripOff+=dt;const bool gripL=in.gripL||(hand!=Free&&gripOff<.05f);/* a light grip flickers: that is not letting go */const bool press=gripL&&!wasGrip,rel=in.release&&!wasRel,trig=in.trigger&&!wasTrig;wasGrip=gripL;wasRel=in.release;wasTrig=in.trigger;clock+=dt;
    const bool shells=k.kind==RKind::Shell,rocket=k.kind==RKind::Single&&!k.openOk,open_=(k.kind==RKind::Cylinder||k.kind==RKind::Single)&&!rocket,bolt=k.boltGun()&&!open_&&!rocket,breech=shells&&bolt,loose=k.kind!=RKind::Mag,byHand=(manual||k.cycles)&&rules.mode>=2&&!open_&&!rocket;const T ig=vr::inv(in.gun);const bool sl_=k.slaps();
    // --- fired: the last round leaves the slide back
    if(rocket){if(in.rounds==0&&mag==Seated&&hand!=Holding){mag=Out;chamber=false;locked=false;}else if(in.rounds>0&&mag!=Seated&&hand!=Holding&&lastRounds==0){mag=Seated;chamber=true;}}
    else if(lastRounds>0&&in.rounds==0&&mag==Seated&&chamber){chamber=false;locked=!shells&&!bolt&&!in.cycle&&!manual&&!k.slaps();}
    if(in.cycle&&bolt&&in.rounds>0){cyc=kCyc;}else if(in.cycle&&!rocket&&!open_){manual=true;owed=true;if(rules.mode>=2){chamber=false;locked=false;}}lastRounds=in.rounds;
    if(in.rounds>0&&mag==Seated&&!chamber&&rules.mode<2&&hand!=Racking){chamber=true;locked=false;o.chambered=true;}
    // --- B button: slide release if it is back on a loaded magazine, otherwise the magazine catch
    if(rel){
      if(rocket)o.buzz[1].set(.02f,60,.2f);
      else if(mag==Seated&&!chamber&&in.rounds>0&&hand!=Holding&&(locked||open_||shells||sl_)&&(!byHand||locked))act(o,open_);
      else if(!shells&&mag==Seated&&hand!=Pulling){eject(k,in,o,in.gunVel);}
      else if(open_&&mag!=Seated&&hand!=Holding){}                                // still empty: stay open
      else o.buzz[1].set(.02f,60,.2f);}
    // --- the trigger, on a loaded gun that is not ready: it works the action for you, and fires on the next pull
    if(!in.trigger)latch=false;
    if(trig&&rules.triggerRacks&&!byHand&&!chamber&&mag==Seated&&in.rounds>0&&hand!=Racking&&hand!=Holding&&hand!=Pulling&&auto_<=0){act(o,open_);latch=true;}
    // --- a quick flick of the wrist closes an open cylinder or barrel
    {float w=len(rotvec(in.gun.r*vr::inv(lastGun)))/dt;lastGun=in.gun.r;spin+=(w-spin)*damp(.02f,dt);if(open_&&mag==Seated&&!chamber&&in.rounds>0&&open>.9f&&(spin>7.f||in.busy))close(o);}   // so does taking the gun in both hands
    // --- left hand
    V3 magPt=xf(in.gun,k.seat.p);V3 grabPt=k.pose[SlotMag].ok?xf(in.gun*k.seat*k.pose[SlotMag].hand,in.palmLlocal):magPt-rot(in.gun.r,k.in)*(k.depth*.6f);
    V3 shutPt=in.gun.p,brk=in.gun.p;if(open_&&k.openOk){T c=k.openRest*vr::inv(k.openAt)*k.seat;brk=xf(in.gun,c.p);shutPt=xf(in.gun*o_open(k),ixf(k.openRest,k.palmR+k.fwd()*20.f+k.up()*4.f));}
    const bool pump=rules.pumpHold&&shells&&!bolt&&k.rackOk&&byHand;const bool canRack=k.rackOk&&!open_&&!rocket&&!pump;
    if(pump){const float tr=clampf(k.travel*.8f,4,9),a=in.along<1e8f?in.along:dot(ixf(in.gun,in.palmL),k.back);
      if(owed&&in.busy){if(!pumpOn){pumpOn=true;pump0=a-slide*tr;}float s=(a-pump0)/tr;if(s>1){pump0=a-tr;s=1;}else if(s<0){pump0=a;s=0;}/* both ends follow your hand, so turning round is felt at once */s=slide+clampf(s-slide,-dt/.03f,dt/.03f);
        if(int(s*6)!=int(slide*6))o.buzz[0].set(.01f,150+90*s,.2f+.25f*s);slide=s;if(s>.80f&&!clacked){clacked=true;o.snd|=SndBack;o.buzz[0].set(.03f,85,.8f);o.buzz[1].set(.02f,90,.4f);}
        if(clacked&&s<.12f){owed=clacked=pumpOn=false;slide=0;if(mag==Seated&&in.rounds>0)close(o);else o.snd|=SndHome;o.buzz[0].set(.04f,75,.9f);}}
      else pumpOn=false;
      if(!owed){slide=std::max(0.f,slide-dt/.03f);if(!chamber&&mag==Seated&&in.rounds>0){chamber=true;locked=false;o.chambered=true;}}   // loaded from empty: it was pumped already
    }const T rackNow=rackAt(k,slide);V3 rackPt=k.pose[SlotRack].ok?xf(in.gun*rackNow*k.pose[SlotRack].hand,in.palmLlocal):xf(in.gun*rackNow,V3{});
    float dp=std::min(len(in.palmL-in.pouch[0]),len(in.palmL-in.pouch[1]));o.nearPouch=hand==Free&&dp<rules.pouchR;if(o.nearPouch&&!wasNear&&in.spare)o.buzz[0].set(.02f,150,.25f);wasNear=o.nearPouch;
    // you can take a slide anywhere along it, and a magazine anywhere down its length
    auto seg=[](V3 p,V3 a,V3 b){V3 d=b-a;float t=clampf(dot(p-a,d)/std::max(1e-3f,dot(d,d)),0,1);return len(p-(a+d*t));};V3 bk=rot(in.gun.r,k.back),dn=rot(in.gun.r,k.in)*-1.f;
    float dr=canRack?seg(in.palmL,rackPt-bk*4.f,rackPt+bk*4.f)/rules.rackR:1e9f,dm=!shells&&!open_&&!rocket&&mag==Seated?seg(in.palmL,grabPt-dn*2.f,grabPt+dn*std::min(6.f,k.depth*.5f))/rules.grabR:1e9f;
    const float dopen=open_&&k.openOk&&mag==Seated&&chamber==false&&in.rounds==0&&open<.1f?len(in.palmL-brk)/rules.grabR:1e9f,dshut=open_&&k.openOk&&mag==Seated&&!chamber&&in.rounds>0&&open>.9f?std::min(len(in.palmL-shutPt),len(in.palmL-brk))/18.f:1e9f;if(open_)dm=std::min(dopen,dshut);o.reachRack=dr;o.reachMag=dm;
    {bool nr=hand==Free&&!in.busy&&std::min(dr,dm)<1&&!o.nearPouch;if(nr&&!wasReach)o.buzz[0].set(.015f,170,.22f);wasReach=nr;}
    // --- the slap: an open hand or a fist, down across the locked handle. No button
    if(sl_){V3 pr=ixf(in.gun,in.palmL);if(!prOk)lastPr=pr;prOk=true;V3 v=(pr-lastPr)*(1/dt),kn=xf(rackAt(k,slide),k.knob);if(len(v)>1500)v={};above+=dt;if(dot(pr-kn,k.up())>6)above=0;/* it has to come from above: leaving the handle for the magazine is not a slap */if(locked&&notch>.8f&&above<.35f&&hand==Free&&!in.busy&&auto_<=0&&dot(v,k.up())<-75&&dot(v,k.up())<-.55f*len(v)&&seg(kn,lastPr,pr)<11){
        if(mag==Seated&&in.rounds>0)close(o);else{o.snd|=SndHome;locked=false;chamber=false;}o.slap=true;o.buzz[0].set(.07f,60,1);o.buzz[1].set(.05f,75,.9f);}lastPr=pr;}
    if(press&&hand==Free&&!in.busy&&!o.slap){
      if(o.nearPouch||(in.looseNear&&in.spare&&dr>=1&&dm>=1)){if(in.spare){o.picked=!o.nearPouch;hand=Holding;inWell=false;o.grabbed=true;o.snd|=SndGrab;o.buzz[0].set(.04f,110,.6f);}else o.buzz[0].set(.03f,50,.3f);}
      else if(dshut<1)close(o);else if(dopen<1)eject(k,in,o,in.gunVel);   // your hand on the barrel: snap it shut, or break it open
      else if(dr<1&&dr<=dm&&mag!=Leaving){hand=Racking;auto_=0;went=slide>.55f;clacked=went;hold0=ixf(in.gun,in.palmL);notch0=notch;nref=0;nset=notch>.5f;{T t=rackAt(k,slide);hold0-=t.p-rackAt(k,0).p;lift0=len(k.turn)>.3f&&slide>=kLift?1.f:clampf(slide/kLift,0,1);}peak=slide;o.buzz[0].set(.02f,130,.4f);}
      else if(dm<1&&!open_){hand=Pulling;pull0=dot(ixf(in.gun,in.palmL),k.in);o.buzz[0].set(.02f,120,.4f);}}
    if(hand==Racking){V3 mv=ixf(in.gun,in.palmL)-hold0;float pull=dot(mv,k.back)/std::max(1.f,k.travel),s;
      if(len(k.turn)>.3f){ // lift the handle, or simply pull and it lifts itself
        V3 e=k.knobOk?rot(k.rackRest.r,k.knob*k.rackRest.s):rot(k.M,{0,3,-2});V3 tan_=unit(cross(unit(k.turn),perp(e,unit(k.turn))));float arm=std::max(2.f,len(perp(e,unit(k.turn))));float up=lift0+dot(mv,tan_)/(arm*len(k.turn)*.55f);lift=clampf(std::max(up,pull*5.f),0,1);if(slide>kLift+.03f)lift=1;s=lift<.98f?lift*kLift:kLift+(1-kLift)*clampf(pull,0,1);if(pull<.02f&&lift0+dot(mv,tan_)/(arm*len(k.turn)*.55f)<.98f)s=std::min(s,clampf(up,0,1)*kLift);}
      else s=clampf(pull,0,1);
      if(sl_){V3 e=perp(rot(k.rackRest.r,k.knob*k.rackRest.s),k.fwd());if(len(e)<1)e=rot(k.M,{0,-3,0});/* no knob known: the handle sticks out to the left */V3 tan_=unit(cross(k.fwd()*-1.f,e));float w=dot(mv,tan_);if(slide>.93f&&!nset){nset=true;nref=w;}if(slide<.85f)nset=false,notch0=0;float was=notch,want=nset?clampf(notch0+(w-nref)/3.6f,0,1):0;notch+=clampf(want-notch,-dt/.05f,dt/.05f);if(was<.5f&&notch>=.5f)o.buzz[0].set(.025f,120,.6f);if(notch>.45f)s=1;}   // in the notch it cannot go forward
      s=slide+clampf(s-slide,-dt/.03f,dt/.03f);/* never teleports */if(int(s*6)!=int(slide*6))o.buzz[0].set(.01f,150+90*s,.2f+.25f*s);if(s>.55f&&!went){went=true;o.snd|=SndBack;}if(s>.55f&&bolt&&!breech&&mag==Seated&&in.rounds>0&&manual)chamber=false;if(s>.55f&&breech)chamber=false;if(went&&s<(bolt?.215f:.12f)&&peak>.6f){/* pushed home by hand, the way a bolt is */if(mag==Seated&&in.rounds>0&&!chamber)close(o);else o.snd|=SndHome;locked=false;peak=0;went=false;clacked=false;}slide=s;peak=std::max(peak,s);
      if(peak>.8f&&peak-s<.02f&&!clacked){clacked=true;o.buzz[0].set(.03f,90,.7f);o.buzz[1].set(.02f,90,.35f);}
      if(!gripL){hand=Free;if(bolt){locked=slide>.45f;if(locked)chamber=false;else if(went&&mag==Seated&&in.rounds>0&&!chamber)close(o);}else if(sl_&&(notch>.45f||(slide>.85f&&(in.rounds<=0||mag!=Seated)))){locked=true;chamber=false;o.buzz[0].set(.03f,100,.6f);}else if(peak>.6f){if(mag==Seated&&in.rounds>0)close(o);else if(manual||sl_){locked=false;chamber=false;o.snd|=SndHome;}else{locked=true;chamber=false;}}clacked=false;}}
    if(hand==Pulling){float s=std::max(0.f,pull0-dot(ixf(in.gun,in.palmL),k.in));pulled=s;if(!gripL){hand=Free;pulled=0;}else if(s>k.depth*.8f){pulled=0;eject(k,in,o,{},true);hand=Holding;inWell=true;spent=true;pull0=0;}}
    if(hand==Holding){
      T free=in.wristL*(k.pose[SlotMag].ok?vr::inv(k.pose[SlotMag].hand):T{});if(!k.pose[SlotMag].ok)free.p=in.palmL;
      T m=ig*free;m.s=k.seat.s;if(!k.pose[SlotMag].ok)m.r=k.seat.r;/* not learned yet: keep it lined up with the gun */ V3 e=m.p-k.seat.p;float along=dot(e,k.in);V3 lat=e-k.in*along;float ang=len(rotvec(m.r*vr::inv(k.seat.r)))/DEG,A=std::max(.05f,rules.assist);bool blocked=mag!=Seated?false:!(shells);const bool shut=breech&&slide<.6f,full=shells&&in.rounds>=std::max(1,in.maxRounds);if(shut||full)blocked=true;
      const V3 nose=rot(k.seat.r,{0,1,0}),mine=rot(m.r,{0,1,0});if(loose)ang=std::acos(clampf(dot(nose,mine),-1,1))/DEG;const Q home=loose?norm(fromTo(mine,nose)*m.r):k.seat.r;/* a round has no wrong way round its own middle, so your hand is never twisted to suit it */const float wide=rocket?2.1f:loose?1.6f:1.f,ahead=rocket?15.f:9.f;
      // funnel: wide at the mouth, exact inside
      float mouth=-k.depth,near_=sstep(mouth-ahead*A,mouth-.5f,along);float rad=lerpf(8.5f,5.f,near_)*A*wide,maxAng=loose?lerpf(125,105,near_):lerpf(80,58,near_)*std::min(1.4f,.5f+.5f*A);
      bool fits=len(lat)<rad&&ang<maxAng&&along>mouth-ahead*A&&along<(loose?6.f:3.f);
      if(!inWell&&fits&&!blocked&&along>mouth-1.f){inWell=true;depthMax=along;o.buzz[0].set(.02f,160,.45f);o.buzz[1].set(.015f,160,.2f);}
      if(inWell&&(along<mouth-2.5f||len(lat)>rad*2.6f))inWell=false,spent=false;
      float g=inWell?1.f:(fits&&!blocked?near_*(1-sstep(.55f,1,std::max(len(lat)/rad,ang/maxAng))*.6f):0.f);{float mv=dt/.055f;g=clampf(g,guideNow-mv,guideNow+mv);}guideNow=g;   // drawn in, never jerked in
      if(blocked&&fits&&along>mouth-1)o.buzz[0].set(.02f,60,.35f),along=mouth-1,g=1;
      float al=inWell?std::min(along,0.f):along;T q;q.s=m.s;q.r=slerp(m.r,home,g);q.p=k.seat.p+k.in*al+lat*(1-g);
      if(inWell&&int(al)!=tick){tick=int(al);o.buzz[0].set(.008f,190,.18f);}
      o.along=al;o.held=in.gun*q;o.heldOn=true;
      if(k.pose[SlotMag].ok){o.wrist=o.held*k.pose[SlotMag].hand;o.wrist.s=1;}else{o.wrist=in.wristL;o.wrist.p+=o.held.p-free.p;}o.wristW=1;o.pose=SlotMag;
      const bool there=al>-1.1f||(loose&&(!gripL||al>-k.depth*(rocket?.72f:.5f)));if(loose&&!inWell&&!gripL&&fits&&!blocked&&g>.30f)inWell=true;/* let go of it at the opening and it drops in */
      if(inWell&&!spent&&there){soft=loose;o.buzz[0].set(.05f,75,1);o.buzz[1].set(.04f,75,.7f);o.heldOn=false;hand=Free;inWell=false;settle=al;lastIn=clock;if(shells){o.shell=true;}else{mag=Seated;o.insert=true;}o.snd|=shells?SndShell:SndIn;
        if((rules.mode<2||rocket)&&!chamber){chamber=true;locked=false;o.chambered=true;}lastRounds=std::max(lastRounds,0);follow=.12f;lastWrist=o.wrist;}
      else if(!gripL&&!inWell){hand=Free;o.heldOn=false;o.wristW=0;o.pose=-1;throwIt(o.held,relV);}
      else if(!gripL&&inWell){/* let go half way: it stays in the well, take hold again or push */ }}
    lastL=in.wristL.p;
    // --- seated magazine, the slide and anything falling
    settle*=std::exp(-dt/(soft?.045f:.012f));
    if(auto_>0&&hand!=Racking){float was=auto_;auto_-=dt;const float D=kWork;if(was>D*.62f&&auto_<=D*.62f){o.snd|=SndBack;o.buzz[1].set(.025f,95,.6f);}float u=1-clampf(auto_/D,0,1);slide=u<.42f?sstep(0,.42f,u):u<.55f?1.f:1-sstep(.55f,1,u);if(auto_<=0){auto_=0;slide=0;if(mag==Seated&&in.rounds>0)close(o);}}
    else if(cyc>0&&hand!=Racking&&!locked){cyc=std::max(0.f,cyc-dt);float u=1-cyc/kCyc;slide=u<.18f?0.f:u<.5f?sstep(.18f,.5f,u):u<.62f?1.f:1-sstep(.62f,.95f,u);}
    else if(hand!=Racking&&!pump){cyc=0;if(sl_)notch+=clampf((locked?1.f:0.f)-notch,-dt/.03f,dt/.07f);float goal=locked?1.f:0.f;slide+=clampf(goal-slide,-dt/.028f,dt/.02f);}
    {bool want=open_&&(mag!=Seated||(!chamber&&in.rounds>0));open+=clampf((want?1.f:0.f)-open,-dt/.06f,dt/.09f);o.open=open;if(k.openOk){float e=open*open*(3-2*open);o.openPart={slerp(k.openRest.r,k.openAt.r,e),lerp(k.openRest.p,k.openAt.p,e),k.openRest.s};}}
    T s=k.seat;s.p+=k.in*(settle-(hand==Pulling?pulled:0));if(k.openOk)s=o.openPart*vr::inv(k.openAt)*s;o.seated=in.gun*s;if(pump)o.pumpBy=rackAt(k,slide).p-rackAt(k,0).p;o.seatedOn=mag==Seated&&k.kind!=RKind::Cylinder&&!(breech&&(in.rounds<=0||slide<.25f));o.slide=slide;
    if(hand==Pulling&&k.pose[SlotMag].ok){o.wrist=o.seated*k.pose[SlotMag].hand;o.wrist.s=1;o.wristW=1;o.pose=SlotMag;}
    if(hand==Racking){if(k.pose[SlotRack].ok){o.wrist=in.gun*rackAt(k,slide)*k.pose[SlotRack].hand;o.wrist.s=1;o.wristW=1;}o.pose=SlotRack;}
    if(tossed_){tossed_=false;o.tossed=true;o.tossAt=dp_;o.tossV=dv;o.tossW=dw;}
    if(dropT>0){dropT-=dt;dv.z-=980*dt;dp_.p+=dv*dt;dp_.r=norm(fromRotvec(dw*dt)*dp_.r);if(dp_.p.z<in.floorZ+2&&dv.z<0){dp_.p.z=in.floorZ+2;dv.z=dv.z<-120?-dv.z*.28f:0;dv.x*=.55f;dv.y*=.55f;dw=dw*.35f;}}o.drop=dp_;o.dropOn=dropT>0;
    if(mag==Leaving&&(leave-=dt)<=0)mag=Out;
    o.block=!chamber||(mag!=Seated&&in.rounds==0)||hand==Racking||auto_>0||latch;if(open_&&mag!=Seated)o.block=true;if(trig&&o.block&&!latch){o.dry=true;o.snd|=SndDry;o.buzz[1].set(.012f,220,.3f);}
    // --- what to do next, for the marker
    if(hand==Holding){o.mark=Mark::Well;o.markAt=in.gun*k.seat;}
    else if(hand==Free){guideNow=0;if(open_&&k.openOk&&mag==Seated&&!chamber&&in.rounds==0&&in.spare){o.mark=Mark::Rack;o.markAt={in.gun.r,brk,1};}else if(open_&&k.openOk&&mag==Seated&&!chamber&&in.rounds>0&&open>.9f){o.mark=Mark::Rack;o.markAt={in.gun.r,shutPt,1};}else if(!shells&&mag!=Seated&&in.spare)o.mark=Mark::Pouch;else if(breech&&slide>.6f&&in.spare&&in.rounds<in.maxRounds&&in.maxRounds>1&&clock-lastIn<1.6)o.mark=Mark::Pouch;else if(mag==Seated&&!chamber&&in.rounds>0&&canRack&&auto_<=0){o.mark=Mark::Rack;o.markAt={in.gun.r,rackPt,1};}
      else if(breech&&in.rounds==0&&in.spare){if(slide<.6f){o.mark=Mark::Rack;o.markAt={in.gun.r,rackPt,1};}else o.mark=Mark::Pouch;}else if(pump&&owed&&!in.busy&&in.rounds>0){o.mark=Mark::Rack;o.markAt={in.gun.r,rackPt,1};}else if(shells&&in.spare&&in.rounds==0)o.mark=Mark::Pouch;else if(in.rounds==0&&mag==Seated&&!shells&&!open_&&in.spare){o.mark=Mark::Magazine;o.markAt=o.seated;}}o.guide=hand==Holding?guideNow:0;return o;}
  T rackAt(const Kit&k,float s)const{return vr::rackAt(k,s,k.slaps()?notch:0);}
private:
  float gripOff=9;V3 relV;T o_open(const Kit&k)const{float e=open*open*(3-2*open);return{slerp(k.openRest.r,k.openAt.r,e),lerp(k.openRest.p,k.openAt.p,e),k.openRest.s};}
  static constexpr float kWork=.30f,kCyc=.70f;float cyc=0;bool owed=false,pumpOn=false;float pump0=0;bool soft=false;double lastIn=-9;bool wasReach=false,went=false,latch=false,manual=false;float auto_=0,lift=0,lift0=0,notch0=0,nref=0,above=9;bool nset=false,prOk=false;V3 hold0,lastPr;
  bool wasGrip=false,wasRel=false,wasTrig=false,wasNear=false,clacked=false,spent=false;int lastRounds=-1,tick=0;float pull0=0,peak=0,pulled=0,settle=0,depthMax=0,guideNow=0,leave=0,dropT=0,follow=0;Q lastGun;float spin=0;double clock=0;bool tossed_=false;T dp_,lastWrist;V3 dv,dw,lastL;
  Reload keep()const{Reload r;r.rules=rules;r.wasGrip=wasGrip;r.wasRel=wasRel;r.wasTrig=wasTrig;r.latch=wasTrig;return r;}
  // finish loading: let a held slide go, snap an open gun shut, or run the action once
  void act(ReloadOut&o,bool open_){if(locked||open_)close(o);else{auto_=kWork;o.buzz[1].set(.02f,120,.35f);}}
  void close(ReloadOut&o){o.snd|=SndHome;chamber=true;locked=false;o.chambered=true;o.buzz[1].set(.045f,80,.9f);o.buzz[0].set(.02f,80,.3f);}
  void eject(const Kit&k,const ReloadIn&in,ReloadOut&o,V3 v,bool inHand=false){o.eject=true;o.snd|=k.openOk?SndOut|SndOpen:SndOut;mag=Leaving;leave=.05f;if(k.kind==RKind::Cylinder||k.kind==RKind::Single){chamber=false;locked=true;}o.buzz[1].set(.035f,120,.7f);if(!inHand&&k.kind!=RKind::Cylinder){T s=in.gun*k.seat;V3 d=rot(in.gun.r,k.in)*-1.f;throwIt(s,v+d*150.f);}}
  void throwIt(const T&t,V3 v){dp_=t;dv=clampLen(v,900);dw=V3{2.1f,-3.2f,1.3f}*(1+len(v)/260);dropT=1.6f;tossed_=true;}
};
}
