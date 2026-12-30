// A made-up pistol and rifle with a made-up reload, so everything can be tried and tested before any weapon has been learned from the game.
#pragma once
#include "hands.hpp"
namespace vr {
struct ManBone{const char*n,*p;V3 P;Q q;};
static const ManBone kMan[]={
#include "../tests/mannequin.inc"
};
inline Skeleton mannequin(){Skeleton s;std::vector<T>cs;for(auto&b:kMan){T t{norm(b.q),b.P,1};int p=*b.p?s.find(b.p):-1;s.idx[b.n]=(int)s.name.size();s.name.push_back(b.n);s.parent.push_back(p);cs.push_back(t);s.ref.push_back(p<0?t:inv(cs[p])*t);}  // the stand-in skeleton stops at the first finger joint: add the other two, straight on
  static const char*F[5]={"thumb","index","middle","ring","pinky"};static const float len_[5][2]={{3.4f,2.9f},{4.2f,2.7f},{4.6f,2.9f},{4.2f,2.7f},{3.3f,2.2f}};
  for(auto*S:{"_l","_r"})for(int f=0;f<5;f++){std::string b=F[f];int a=s.find(b+"_01"+S),h=s.find(std::string("hand")+S);if(a<0||h<0||s.find(b+"_02"+S)>=0)continue;V3 fw=unit(cs[s.find(std::string("middle_01")+S)].p-cs[h].p);V3 d=f==0?unit(unit(cs[a].p-cs[h].p)*.55f+fw*.8f):unit(unit(cs[a].p-cs[h].p)*.25f+fw);int par=a;for(int j=0;j<2;j++){T t{cs[par].r,cs[par].p+d*len_[f][j],1};std::string n=b+"_0"+char('2'+j)+S;s.idx[n]=(int)s.name.size();s.name.push_back(n);s.parent.push_back(par);s.ref.push_back(inv(cs[par])*t);cs.push_back(t);par=(int)s.name.size()-1;}}
  s.build();return s;}
inline Rec sampleRec(bool rifle){
  Rec r;r.weapon=rifle?"Sample rifle":"Sample handgun";r.M=basisXZ({0,1,0},{0,0,1});r.palmR={0,0,0};r.muzzle=rifle?V3{0,52,7}:V3{0,17,6.5f};
  Skeleton sk=mannequin();BodyRig rig;rig.sk=sk;rig.init();HandDef h[2];defineHand(sk,0,h[0]);defineHand(sk,1,h[1]);r.bones=sk.name;r.parent=sk.parent;r.ref=sk.ref;
  r.parts={{"body",true,rifle?V3{0,18,6}:V3{0,7,5},rifle?V3{2.2f,30,4}:V3{1.4f,10,3}},{"magazine",true,{0,0,0},rifle?V3{1.3f,3.2f,8}:V3{1,1.8f,5.5f}},{rifle?"charging_handle":"slide",true,rifle?V3{2.5f,0,0}:V3{0,6,0},rifle?V3{1.5f,1.5f,.8f}:V3{1.5f,9,1.4f}}};
  T seat{rifle?axisAngle({1,0,0},-8*DEG):axisAngle({1,0,0},14*DEG),rifle?V3{0,16,-5}:V3{0,-1.2f,-3},1};V3 in=rot(seat.r,{0,0,1});T rack{Q{},rifle?V3{0,12,9}:V3{0,0,7},1};
  auto wrist=[&](int side,V3 palm,V3 fingers,V3 thumb){Q c=basisXZ(fingers,thumb);Q q=norm(c*inv(h[side].B));return T{q,palm-rot(q,h[side].palm),1};};
  T main=wrist(1,{0,0,0},{0,.9f,-.1f},{0,.1f,1}),fore=rifle?wrist(0,{0,33,3},{.75f,.6f,.1f},{0,.4f,1}):wrist(0,{-1,2.5f,-1.5f},{.45f,.85f,-.1f},{0,.1f,1});
  T magH=inv(T{seat.r,{},1})*wrist(0,rot(seat.r,{-1.5f,0,rifle?-5.f:-4.f}),{.6f,.75f,.1f},{.1f,0,1});magH=inv(T{Q{},{},1})*magH;T rackH=wrist(0,rifle?V3{4,-1,1}:V3{-1,-1,3.5f},rifle?V3{-.4f,-.2f,-.9f}:V3{-.93f,0,-.36f},{0,-1,0});
  float fist[5]={.7f,.85f,.95f,1,1},hold[5]={.45f,.55f,.6f,.62f,.6f},trig[5]={.7f,.5f,.95f,1,1},pinch[5]={.55f,.6f,.8f,.85f,.9f};Q fm[15],ff[15],fg[15],fr[15];curlPose(sk,1,h[1],trig,0,fm);curlPose(sk,0,h[0],rifle?hold:fist,0,ff);curlPose(sk,0,h[0],hold,3,fg);curlPose(sk,0,h[0],pinch,0,fr);
  const float dur=2.3f;const int N=(int)(dur*72);T camW{r.M,r.palmR+rot(r.M,{-34,-14,22}),1};   // where the player's eyes are, seen from the gun
  for(int i=0;i<=N;i++){float t=dur*i/N;RecFrame F;F.t=t;auto S=[&](float a,float b){return sstep(a,b,t);};
    T mag=seat;float out=S(.38f,.55f),away=S(.5f,.85f),back=S(.95f,1.18f),ins=S(1.16f,1.36f);if(t<1){mag.p+=in*(-10*out);mag.p+=V3{-9,-10,-30}*away;}else{mag.p+=in*(-10*(1-ins));mag.p+=V3{-9,-10,-30}*(1-back);}
    float rk=S(1.66f,1.78f)*(1-S(1.80f,1.84f));T rc=rack;rc.p+=V3{0,rifle?-6.f:-3.6f,0}*rk;
    T hand=fore;Q fng[15];auto mixF=[&](const Q*a,const Q*b,float u){for(int k=0;k<15;k++)fng[k]=slerp(a[k],b[k],u);};T onMag=mag*magH,onRack=rc*rackH;auto mix=[&](T a,T b,float u){return T{slerp(a.r,b.r,u),lerp(a.p,b.p,u),1};};
    if(t<1.4f){float u=S(.1f,.36f);hand=mix(fore,onMag,u);mixF(ff,fg,u);}else if(t<1.82f){float u=S(1.4f,1.62f);hand=mix(onMag,onRack,u);mixF(fg,fr,u);}else{T last=T{Q{},rack.p+V3{0,rifle?-6.f:-3.6f,0},1}*rackH;float u=S(1.82f,2.2f);hand=mix(last,fore,u);mixF(fr,ff,u);}
    // full arms: solve the body around the hands, in gun space turned upright
    T up{inv(r.M),{},1};T toP=T{Q{},{0,0,165},1}*T{Q{},rot(inv(r.M),-camW.p),1}*up;RigInput ri;ri.dt=1/72.f;ri.head={0,0,165};ri.hand[0]={true,toP*hand};ri.hand[1]={true,toP*main};std::vector<T> loc;rig.cfg.hideHead=false;std::vector<T> an=sk.ref;applyFingers(sk,1,fm,1,an);applyFingers(sk,0,fng,1,an);rig.solve(an,ri,loc);
    T fromP=inv(toP);F.arm.resize(sk.name.size());for(size_t b=0;b<F.arm.size();b++)F.arm[b]=fromP*rig.cs[b];F.part={T{},mag,rc};r.fr.push_back(F);}
  return r;}
inline bool samplePalms(V3&l,V3&r){Skeleton s=mannequin();HandDef a,b;bool ok=defineHand(s,0,a)&&defineHand(s,1,b);l=a.palm;r=b.palm;return ok;}
}
