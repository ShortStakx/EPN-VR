// Hand description: canonical frame X = fingers, Z = thumb side. Finger curls for any mannequin-named hand.
#pragma once
#include "rig.hpp"
#include "kit.hpp"
namespace vr {
struct HandDef{int hand=-1;Q B;V3 palm;std::vector<std::pair<int,int>> fingers;};
inline bool defineHand(const Skeleton&s,int side,HandDef&h){const char*S=side?"_r":"_l";auto f=[&](const char*n){return s.find(std::string(n)+S);};h.hand=f("hand");if(h.hand<0)return false;int m=f("middle_01"),i=f("index_01"),p=f("pinky_01"),r_=f("ring_01"),lo=f("lowerarm");
  T H=s.refCS[h.hand];V3 d,t;float Lm=9;auto rel=[&](int b){return ixf(H,s.refCS[b].p);};
  if(m>=0){d=rel(m);Lm=len(d);d=unit(d);}else if(lo>=0)d=unit(rel(lo)*-1.f);else return false;
  int far_=p>=0?p:r_;if(i>=0&&far_>=0)t=rel(i)-rel(far_);else t=V3{0,0,side?1.f:-1.f};t=unit(perp(t,d));h.B=basisXZ(d,t);h.palm=rot(h.B,{Lm*.72f,side?-2.5f:2.5f,0});return true;}
inline void mapFingers(const Skeleton&b,const Skeleton&a,int side,HandDef&hb){hb.fingers.clear();const char*S=side?"_r":"_l";for(size_t i=0;i<b.name.size();i++){const auto&n=b.name[i];for(const char*k:{"thumb_","index_","middle_","ring_","pinky_"})if(n.rfind(k,0)==0&&n.size()>2&&n.compare(n.size()-2,2,S)==0){int j=a.find(n);if(j>=0)hb.fingers.push_back({(int)i,j});}}}
// finger rotations for a curl per finger (0 open, 1 fist: thumb, index, middle, ring, pinky) and a spread in degrees
inline void curlPose(const Skeleton&s,int side,const HandDef&h,const float c[5],float spread,Q out[15]){const char*S=side?"_r":"_l";if(h.hand<0)return;T H=s.refCS[h.hand];V3 pn=rot(H.r,rot(h.B,{0,side?-1.f:1.f,0})),th=rot(H.r,rot(h.B,{0,0,1}));
  for(int i=0;i<15;i++){out[i]=Q{};int b=s.find(std::string(kFingers[i])+S);if(b<0)continue;int p=s.parent[b],ch=i%3<2?s.find(std::string(kFingers[i+1])+S):-1;V3 d=ch>=0?unit(s.refCS[ch].p-s.refCS[b].p):unit(s.refCS[b].p-s.refCS[s.parent[b]].p);
    int f=i/3,j=i%3;V3 to=f==0?unit(pn*.75f-th*.65f):pn;V3 ax=unit(cross(d,to));float a=c[f]*(f==0?(j==0?38.f:j==1?42.f:50.f):(j==0?72.f:j==1?88.f:58.f))*DEG;Q q=axisAngle(ax,a);if(j==0&&f>0)q=norm(axisAngle(pn,(side?-1.f:1.f)*(2.2f-f)*spread*DEG)*q);Q P=p<0?Q{}:s.refCS[p].r;out[i]=norm(inv(P)*q*P);}}
inline void applyFingers(const Skeleton&s,int side,const Q f[15],float w,std::vector<T>&loc){const char*S=side?"_r":"_l";for(int i=0;i<15;i++){int b=s.find(std::string(kFingers[i])+S);if(b<0)continue;loc[b]=s.ref[b];loc[b].r=norm(slerp(Q{},f[i],clampf(w,0,1))*loc[b].r);}}
// a hand on the slide or handle, for weapons whose animation never shows one. With a knob the hand closes round it, otherwise it comes over the top.
inline void rackFallback(Kit&k,const Skeleton&sk,const HandDef&L_,bool force=false){if(!k.rackOk||(k.pose[SlotRack].ok&&!force)||k.openOk||L_.hand<0)return;V3 f=k.fwd(),u=k.up(),r=rot(k.M,{0,1,0});bool slide=has(k.rackPart,{"slide"}),fore=has(k.rackPart,{"fore","pump"});V3 fing,thumb,at;
  if(k.knobOk&&!slide&&!fore){V3 kn=xf(k.rackRest,k.knob);float sd=dot(kn-k.rackRest.p,r)>=0?1.f:-1.f;if(sd>0){fing=unit(r*.75f-u*.45f-f*.25f);thumb=unit(u*.55f-f*.65f);at=kn+u*2.6f-f*1.2f-r*1.2f;}else{fing=unit(f*.55f+r*.35f+u*.45f);thumb=unit(u*.8f-f*.4f);at=kn-r*2.4f-f*.6f;}}
  else{fing=fore?unit(r*.8f+f*.45f+u*.2f):unit(r*.93f-u*.36f);thumb=fore?unit(f*.6f-r*.1f+u*.7f):-f;at=xf(k.rackRest,V3{})+(fore?u*-2.5f:slide?u*2.6f-f*3.f:u*3.4f)-r*(slide||fore?.4f:1.6f);}
  Q q=norm(basisXZ(fing,unit(perp(thumb,fing)))*inv(L_.B));T w{q,at-rot(q,L_.palm),1};HandPose&p=k.pose[SlotRack];p.ok=true;p.hand=inv(k.rackRest)*w;float c[5]={.42f,.5f,.55f,.6f,.62f};if(k.knobOk&&!slide&&!fore)for(float&x:c)x+=.14f;curlPose(sk,0,L_,c,1,p.f);}
// Loading one round at a time. The game's own animations hide the hand while it does this, so what was learned from them is a hand that holds nothing, and
// for some guns a round that goes in the wrong way. These are held the way you hold a cartridge: between thumb and two fingers, nose first, ready to go in.
inline bool oneByOne(const Kit&k){return k.kind==RKind::Shell||(k.kind==RKind::Single&&has(k.weapon,{"sawn"}));}
inline void refineKit(Kit&k,const Skeleton&sk,const HandDef&H){if(k.refined||!k.seatOk||H.hand<0)return;k.refined=true;V3 f=k.fwd(),u=k.up(),r=rot(k.M,{0,1,0});
  if(k.kind==RKind::Shell){if(k.boltGun()){k.in=unit(f*.22f-u*.90f+r*.30f);k.depth=4.5f;}   /* lay it in the open bolt from above */else{k.in=unit(f*.62f+u*.78f);k.depth=4.5f;}}   // or up through the gate and forward into the tube
  if(k.kind==RKind::Single&&has(k.weapon,{"_rl_"}))k.depth=20;   // the tail of a rocket has to reach the tube before it can slide down it
  if(!oneByOne(k)||k.edited)return;   // a pose somebody made in the Workshop is left alone
  HandPose p;p.ok=true;float c[5]={.34f,.40f,.44f,.62f,.70f};curlPose(sk,0,H,c,0,p.f);std::vector<T> l=sk.ref,cs;applyFingers(sk,0,p.f,1,l);l[0].s=1;T root{};fk(sk,l,cs,root);
  auto tip=[&](const char*n){int b=sk.find(std::string(n)+"_03_l"),q=sk.find(std::string(n)+"_02_l");if(b<0||q<0)return V3{};V3 e=cs[b].p,d=e-cs[q].p;return ixf(cs[H.hand],e+d*.8f);};V3 t=tip("thumb"),i=(tip("index")+tip("middle"))*.5f;if(len(t)<1||len(i)<1)return;
  const V3 fing=rot(H.B,{1,0,0}),palm=rot(H.B,{0,1,0});V3 ax=unit(fing+palm*.10f),c0=lerp(i,t,.5f);   // along the fingers, between the tips
  Q R=basisXZ(ax,palm)*inv(basisXZ({0,1,0},{0,0,1}));const bool big=has(k.weapon,{"sniper"});T mag{norm(R),c0-ax*(big?.6f:1.2f)*1.f,1};k.pose[SlotMag]=p;k.pose[SlotMag].hand=inv(mag);}
}
