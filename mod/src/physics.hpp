// EPN-VR body physics. Our own rules, independent of the game and of UEVR.
//  1. You weigh something, and your arms have limited strength.
//  2. Hands are solid. What a hand cannot move pushes back on you (Newton's third law), so pushing off, vaulting and climbing are the same rule.
//  3. Standing gives you footing: small pushes are absorbed by your feet. In the air nothing absorbs them.
//  4. A grip is an anchor. Your body moves relative to the hand, and keeps its speed when you let go.
//  5. Held things have mass. Accelerating your body or a heavy object shows up in your hands.
//  6. Nothing here ever moves the camera except by really moving the body.
#pragma once
#include "vmath.hpp"
#include <functional>
#include <cstdint>
namespace vr {
struct BodyRules{
  float mass=75;            // kg
  float arm=950;            // N one arm can push with
  float grip=2700;          // N one grip can hold (a bit superhuman, the game is)
  float footing=430;        // N of sideways push your feet absorb when standing
  float stiffness=65;       // N per cm the real hand goes past the surface
  float give=4;             // cm of slack before a push counts
  float gripTau=.045f;      // s to pull the body onto the grip
  float gripBreak=85;       // cm of stretch that tears a grip loose
  float maxPushSpeed=480;   // cm/s a push can give you
  float maxFling=1600;      // cm/s cap when letting go
  float friction=.7f;       // hand on surface
  float radius=5.5f;        // cm
};
struct HitInfo{bool hit=false,inside=false;V3 at,n;void*comp=nullptr;uint64_t bone=0;int mat=-1;};
using SweepFn=std::function<bool(V3,V3,float,HitInfo&)>;
struct HandBody{
  V3 x,n,anchor,err;bool init=false,touch=false,grip=false,wasDown=false;float force=0,impact=0;void*comp=nullptr;uint64_t bone=0;int mat=-1;V3 lastT;
  void drop(){grip=false;touch=false;force=0;}
};
struct BodyInput{V3 target[2];bool valid[2]={false,false},gripDown[2]={false,false},canGrip[2]={true,true};V3 bodyDelta,velocity,chest;bool grounded=true,riding=false,allowBody=true,clear=false;float dt=.011f;};
struct BodyOutput{V3 dv;bool lift=false,climbing=false;int sweeps=0;};
class BodyPhysics{
public:
  BodyRules rules;HandBody hand[2];
  void reset(){hand[0]=HandBody{};hand[1]=HandBody{};}
  BodyOutput step(const BodyInput&in,const SweepFn&sweep){
    BodyOutput out;const float dt=clampf(in.dt,.001f,.05f);
    for(int i=0;i<2;i++)contact(hand[i],in,i,sweep,out,dt);
    if(!in.allowBody){return out;}
    // --- gripping: the body follows the anchors
    int grips=0;V3 pull;for(auto&h:hand)if(h.grip){grips++;pull+=h.anchor-h.err;}      // err holds the free target while gripped
    if(grips){V3 want=clampLen(pull*(1.f/grips)*(1/rules.gripTau),rules.maxFling);V3 dv=want-in.velocity;dv=clampLen(dv,rules.grip*grips/rules.mass*100*dt);out.dv+=dv;out.climbing=true;out.lift=in.grounded&&(in.velocity.z+dv.z>45||want.z>90);return out;}
    // --- pushing: reaction force minus what the feet can hold
    V3 F;for(auto&h:hand)if(h.touch&&h.force>0)F+=h.n*h.force;
    if(len(F)>0){
      if(in.grounded){float up=F.z-rules.mass*9.81f;V3 flat{F.x,F.y,0};float f=len(flat),hold=in.riding?rules.footing*.5f:rules.footing;
        F=f>hold?flat*((f-hold)/f):V3{};if(up>0){F.z=up;out.lift=true;}}
      V3 dv=F*(100*dt/rules.mass);float fl=len(dv);if(fl>0){V3 d=dv*(1/fl);float have=dot(in.velocity,d);dv=d*clampf(fl,0,std::max(0.f,rules.maxPushSpeed-have));}out.dv+=dv;}
    return out;
  }
private:
  void contact(HandBody&h,const BodyInput&in,int i,const SweepFn&sweep,BodyOutput&out,float dt){
    h.impact=0;if(!in.valid[i]){h=HandBody{};return;}V3 T=in.target[i];
    if(!h.init){h.init=true;h.x=T;h.lastT=T;}const V3 tv=(T-h.lastT)*(1/dt);h.lastT=T;const bool wasOn=h.touch;
    bool pressed=in.gripDown[i]&&!h.wasDown;h.wasDown=in.gripDown[i];
    if(h.grip){h.err=T;if(!in.gripDown[i]||len(T-h.anchor)>rules.gripBreak){h.grip=false;}else{h.x=h.anchor;h.touch=true;h.force=clampf(len(T-h.anchor)*rules.stiffness,0,rules.grip);return;}}
    h.x+=in.bodyDelta;
    if(in.clear&&!h.touch){h.x=T;h.force=0;h.comp=nullptr;return;}                        // nothing within reach: no query at all
    V3 from=h.x,goal=T;bool touched=false;V3 nn;HitInfo c;
    for(int k=0;k<3;k++){V3 d=goal-from;if(k&&len(d)<.05f)break;
      if(len(d)<.6f)d=touched||!h.touch?unit(goal-in.chest)*.6f:-h.n*.8f;                 // resting contact: feel for the surface
      out.sweeps++;c=HitInfo{};if(!sweep(from,k==0&&len(goal-from)<.6f?from+d:goal,rules.radius,c)){from=goal;break;}
      if(c.inside){ // started inside something: come back in from the body
        HitInfo b;out.sweeps++;if(sweep(in.chest,T,rules.radius,b)&&!b.inside){from=b.at;nn=b.n;touched=true;h.comp=b.comp;h.bone=b.bone;h.mat=b.mat;}else from=T;break;}
      if(!touched&&!wasOn)h.impact=std::max(0.f,-dot(tv,c.n));   // only the moment of arriving, at the speed you really arrived with
     
      touched=true;nn=c.n;h.comp=c.comp;h.bone=c.bone;h.mat=c.mat;from=c.at+c.n*.05f;V3 rest=goal-from;float into=dot(rest,c.n);V3 slide=rest-c.n*std::min(0.f,into);
      float s=len(slide),grab=rules.friction*std::max(0.f,-into)*.35f;goal=from+(s>grab?slide*((s-grab)/s):V3{});}
    bool leaving=h.touch&&!touched;h.touch=touched;
    if(touched){h.x=from;h.n=nn;float deep=dot(T-from,-nn),slack=in.riding?rules.give+6:rules.give;h.force=clampf((deep-slack)*rules.stiffness,0,rules.arm);h.err=T-from;}
    else{h.force=0;h.comp=nullptr;V3 e=T-from;h.x=len(e)>.01f?from+e*damp(.02f,dt):T;if(!leaving&&len(e)<.5f)h.x=T;}
    if(pressed&&touched&&in.canGrip[i]){h.grip=true;h.anchor=h.x;h.err=T;}
  }
};
// Carrying loose objects: velocity control limited by strength / mass, so light things snap to the hand and heavy ones drag
struct Carry{bool on=false;void*comp=nullptr;uint64_t bone=0;V3 local;Q relRot;float mass=1;
  V3 linear(V3 point,V3 goal,V3 vel,float strength,float dt)const{V3 want=(goal-point)*(1/.035f);V3 dv=want-vel;return vel+clampLen(dv,strength/std::max(mass,.5f)*100*dt+2);}
  V3 angular(Q now,Q goal)const{return clampLen(rotvec(goal*inv(now))*(1/.06f),14/(1+mass/18));}};
// What your own acceleration does to the things in your hands and to your torso
struct Inertia{V3 lastV,a;bool init=false;SpringV tilt;
  V3 step(V3 v,float dt){if(!init){init=true;lastV=v;return{};}V3 dv=clampLen(v-lastV,420);lastV=v;a=lerp(a,dv*(1/dt),damp(.03f,dt));tilt.step(clampLen(V3{a.x,a.y,0}*(1/3200.f),.16f),.12f,dt);return dv;}};   // returns this frame's change in body speed, cm/s
}
