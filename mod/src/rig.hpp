// Full-body solver. Works on any UE-mannequin-named skeleton: axes, lengths and twist fractions are measured from the reference pose.
#pragma once
#include "vmath.hpp"
#include <vector>
#include <string>
#include <array>
#include <unordered_map>
#include <functional>
namespace vr {
struct Skeleton{
  std::vector<std::string> name; std::vector<int> parent; std::vector<T> ref,refCS; std::unordered_map<std::string,int> idx;
  int find(const std::string&n)const{auto i=idx.find(n);return i==idx.end()?-1:i->second;}
  void build(){refCS.resize(ref.size());idx.clear();for(size_t i=0;i<ref.size();i++){idx[name[i]]=(int)i;refCS[i]=parent[i]<0?ref[i]:refCS[parent[i]]*ref[i];}}
};
inline void fk(const Skeleton&s,const std::vector<T>&loc,std::vector<T>&cs,const T&root){cs.resize(loc.size());for(size_t i=0;i<loc.size();i++)cs[i]=(s.parent[i]<0?root:cs[s.parent[i]])*loc[i];}

struct RigConfig{
  V3 eye{9,0,7};                 // head bone -> eyes, facing frame
  float shoulderReach=1,armStretch=1.12f,maxTwist=88,bodyBack=3,leanScale=1; bool hideHead=true;
  bool solidTorso=true,wristElbow=true,helpReach=true;float foreShare=.5f,upShare=.35f;
  float elbow[2][3]={};          // your own elbows: degrees away from the general rule in three poses, see kElbowAt. 0 = not measured
};
struct HandTarget{bool valid=false;T wrist;V3 fore;/* where your real forearm runs if your wrist is straight, elbow to hand. zero: not known */};             // hand bone transform in player space (world axes, origin at feet)
struct RigInput{
  float dt=.011f; V3 head;Q headRot;                      // HMD centre pose, player space, X fwd Z up
  float eyeHeight=165;                                    // standing eye height above the feet
  HandTarget hand[2];                                     // 0 left, 1 right
  float meshYaw=0;                                        // facing of the animated body
  float board=0;                                          // 0 = walk/air, 1 = follow animated body (hoverboard, slide, wall-run)
  float speed=0; V3 feetShift; bool twoHand=false; V3 tilt; V3 shoulder[2];/* degrees: forward, up */
  V3 vel,origin;                                          // movement in the world, and where player space sits in it
  bool legIk=false,grounded=true;float footRange=28,landIn=-1;/* seconds until you touch down, -1 unknown */
  float deck=0;V3 deckFoot[2];Q deckRot[2];float deckYaw=0;    // standing on something: where each sole goes (facing frame), and which way the hips turn
  std::function<bool(V3,V3,V3&,V3&)> ground;              // from, to, hit point, normal: player space
};
class BodyRig{
public:
  Skeleton sk; RigConfig cfg; bool ok=false; std::string why;
  Q K;                                                    // component -> facing (X fwd)
  std::vector<T> cs;                                      // last solved pose, player space
  T comp;                                                 // component transform in player space
  float chestYaw=0;
  // the three measured poses, wrist seen from the shoulder (forward, outward, up) in arm lengths: elbows at your sides, fists at the chest, hands up
  static constexpr V3 kElbowAt[3]={{.47f,.02f,-.52f},{.34f,-.30f,-.16f},{.12f,.32f,.36f}};
  float askDeg[2]={0,0},askConf[2]={0,0};                 // what your wrists say about your elbows, against the general rule
  float foreTurn[2]={0,0},upTurn[2]={0,0};
  float hinge=0,hunch=0,pushed[2]={0,0},helping[2]={0,0};    // for tests and the log

  bool init(){
    sk.build(); ok=false;
    auto need=[&](const char*n){int i=sk.find(n);if(i<0)why+=std::string(n)+" ";return i;};
    pelvis=need("pelvis");spine[0]=sk.find("spine_01");spine[1]=sk.find("spine_02");spine[2]=need("spine_03");neck=sk.find("neck_01");head=need("head");
    const char*S[2]={"_l","_r"};
    for(int i=0;i<2;i++){auto n=[&](const char*b){return std::string(b)+S[i];};Arm&a=arm[i];Leg&l=leg[i];
      a.clav=need(n("clavicle").c_str());a.up=need(n("upperarm").c_str());a.lo=need(n("lowerarm").c_str());a.hand=need(n("hand").c_str());
      l.th=need(n("thigh").c_str());l.ca=need(n("calf").c_str());l.ft=need(n("foot").c_str());}
    if(!why.empty())return false;
    V3 r=unit(sk.refCS[arm[1].up].p-sk.refCS[arm[0].up].p);r.z=0;r=unit(r);V3 f=cross(r,{0,0,1}); // right x up = fwd
    K=yawQ(-std::atan2(f.y,f.x));
    refF.resize(sk.ref.size());for(size_t i=0;i<refF.size();i++){refF[i]=sk.refCS[i];refF[i].r=norm(K*refF[i].r);refF[i].p=rot(K,refF[i].p);}
    for(int i=0;i<2;i++){Arm&a=arm[i];a.a=len(refF[a.lo].p-refF[a.up].p);a.b=len(refF[a.hand].p-refF[a.lo].p);
      a.axUp=localDir(a.up,a.lo);a.axLo=localDir(a.lo,a.hand);
      V3 du=unit(refF[a.lo].p-refF[a.up].p),dl=unit(refF[a.hand].p-refF[a.lo].p);V3 h=cross(du,dl);
      if(len(h)<.02f){h=cross(du,unit(V3{-.3f,0,-1}));}
      a.hinge=unit(h);a.prevLo=a.prevUp=0;
      findTwist("upperarm_twist_",S[i],a.up,a.lo,a.twUp);findTwist("lowerarm_twist_",S[i],a.lo,a.hand,a.twLo);
      Leg&l=leg[i];l.a=len(refF[l.ca].p-refF[l.th].p);l.b=len(refF[l.ft].p-refF[l.ca].p);l.axTh=localDir(l.th,l.ca);l.axCa=localDir(l.ca,l.ft);
      findTwist("thigh_twist_",S[i],l.th,l.ca,l.twTh);findTwist("calf_twist_",S[i],l.ca,l.ft,l.twCa);}
    reset(); return ok=true;
  }
  void reset(){for(auto&a:arm){a.prevLo=a.prevUp=0;a.extra=a.cy=a.cl=a.corr=a.out=a.help=0;}for(auto&l:leg){l=Leg{l.th,l.ca,l.ft,l.a,l.b,l.axTh,l.axCa,l.twTh,l.twCa};}lean_=SpringV{};bodyMem=0;first=true;}
  int twistCount()const{int n=0;for(auto&a:arm)n+=(int)(a.twUp.size()+a.twLo.size());for(auto&l:leg)n+=(int)(l.twTh.size()+l.twCa.size());return n;}
  float armLen(int i)const{return arm[i].a+arm[i].b;}
  const T& refFacing(int b)const{return refF[b];}

  // anim: the game's local pose (or reference pose). out: local pose to write to the poseable mesh.
  void solve(const std::vector<T>&anim,const RigInput&in,std::vector<T>&out){
    const float dt=clampf(in.dt,.001f,.05f); out=anim;
    float headYaw=headingYaw(in.headRot); if(first){chestYaw=headYaw;chestSpring={headYaw,0};bodyMem=headYaw;}
    // --- chest heading: head direction + normal of the line between the hands
    // Looking around is done with the neck. The chest remembers where it was facing and only comes along when you keep looking, look far, or walk
    {float off=wrapPi(headYaw-bodyMem);bodyMem+=off*damp(lerpf(1.6f,.12f,std::max(sstep(38*DEG,62*DEG,std::fabs(off)),sstep(60,220,in.speed))),dt);bodyMem=headYaw+clampf(wrapPi(bodyMem-headYaw),-60*DEG,60*DEG);}
    V3 hf{std::cos(headYaw),std::sin(headYaw),0};V3 s=hf*.45f+V3{std::cos(bodyMem),std::sin(bodyMem),0}*.75f;const float L=armLen(1);
    if(in.hand[0].valid&&in.hand[1].valid){V3 m=(in.hand[0].wrist.p+in.hand[1].wrist.p)*.5f-in.head;m.z=0;float n=len(m);if(n>1)s+=m*(.55f/n*sstep(14,34,n)*sstep(-.1f,.5f,dot(m*(1/n),hf)));}
    if(in.hand[0].valid&&in.hand[1].valid){V3 d=in.hand[1].wrist.p-in.hand[0].wrist.p;d.z=0;float n=len(d);if(n>1){V3 nr{d.y/n,-d.x/n,0};
        s+=nr*((in.twoHand?.6f:1.5f)*sstep(.15f,.6f,n/L)*sstep(-.2f,.5f,dot(nr,hf)));}}
    for(auto&h:in.hand)if(h.valid){V3 r=h.wrist.p-in.head;r.z=0;float n=len(r);if(n>1){V3 e=r*(1/n);s+=e*(.4f*sstep(.75f,1.05f,n/L)*sstep(-.1f,.5f,dot(e,hf)));}}
    float want=len(s)>.15f?std::atan2(s.y,s.x):chestYaw; want=headYaw+clampf(wrapPi(want-headYaw),-70*DEG,70*DEG);
    float err=std::fabs(wrapPi(want-chestSpring.x)); if(err>10*DEG)following=true; else if(err<2*DEG)following=false;
    if(first)chestSpring.x=want;
    chestSpring.step(following?unwrap(want,chestSpring.x):chestSpring.x,.10f,dt); chestSpring.x=headYaw+clampf(wrapPi(chestSpring.x-headYaw),-70*DEG,70*DEG); chestYaw=chestSpring.x;if(following)bodyMem+=wrapPi(chestYaw-bodyMem)*damp(.25f,dt);
    // an arm that is out of reach takes the shoulder and the chest with it, before anything stretches
    float turn=0,side_=0;for(int i=0;i<2;i++){const float sd=i==1?1.f:-1.f;V3 u=rot(yawQ(-chestYaw),arm[i].helpDir);float k=cfg.helpReach&&in.hand[i].valid?arm[i].help:0;turn+=-sd*u.x*24*DEG*k;side_+=sd*(std::max(0.f,u.z)*13+std::max(0.f,sd*u.y)*16)*DEG*k;}
    const float chestAt=chestYaw;chestYaw+=turn;
    // --- component facing: chest when walking, the game's animated body when riding. Never let the spine wind past 75 degrees.
    float face=lerpAngle(chestYaw,in.meshYaw,in.board);if(in.deck>0)face=lerpAngle(face,in.deckYaw,in.deck); face=chestYaw+clampf(wrapPi(face-chestYaw),-75*DEG,75*DEG); bodyYaw=face;
    comp={norm(yawQ(face)*K),{0,0,0},1};
    fk(sk,anim,cs,comp);
    // --- how the back is bent. Three different things a person does, told apart by how the head moves:
    //     bowing (head goes forward and down along an arc: the hips hinge), crouching (head goes straight down: knees, and a little back),
    //     hunching (chin down over a sight or your belt: the upper back rolls)
    V3 hfw=rot(in.headRot,{1,0,0});float down=std::asin(clampf(-hfw.z,-1,1));V3 cf{std::cos(chestYaw),std::sin(chestYaw),0},cr{-cf.y,cf.x,0};
    const float w[3]={.235f,.588f,1.f};T P,SP[3],N{},H;Q Dchest;V3 d;const float limb=refF[neck>=0?neck:head].p.z-refF[pelvis].p.z;// measured at the base of the neck: nodding lowers your eyes without lowering you
    const V3 nod=neck>=0?refF[head].p-refF[neck].p+cfg.eye:cfg.eye;const float drop=std::max(0.f,in.eyeHeight-(in.head.z-rot(in.headRot,nod).z+nod.z));float curl=1;
    V3 headGoal=in.head-rot(in.headRot,cfg.eye)-V3{std::cos(chestAt),std::sin(chestAt),0}*cfg.bodyBack;
    bool upright=false;auto bend=[&](V3 bow){ // bow: forward and sideways hinge at the hips, radians
      float gone=limb*(1-std::cos(std::min(len(bow),1.2f))),c=upright?0:clampf((drop-gone)/in.eyeHeight,0,1);float crouch=clampf(cfg.leanScale*(.75f*135.3f*DEG*c+.333f*std::max(0.f,down)*sstep(0,.15f,c)),0,55*DEG)*(1-.6f*in.board);
      hunch=curl*clampf(down>0?.26f*down:.12f*down,-8*DEG,19*DEG)*(1-.5f*sstep(0,.3f,c));float fwd=std::min(bow.x+crouch,75*DEG);
      Q tilt=norm(fromRotvec(cf*(side_-bow.y)));Dchest=norm(fromRotvec(in.tilt)*tilt*yawQ(chestYaw)*axisAngle({0,1,0},fwd+hunch));
      Q pel=norm(fromRotvec(cf*(bow.y*-.75f))*axisAngle(rot(yawQ(face),{0,1,0}),.72f*bow.x+.35f*crouch)*cs[pelvis].r);
      // rotations first, then one rigid shift puts the head exactly on the HMD
      P=cs[pelvis];P.r=pel;T cur=P;int prev=pelvis;Q low=norm(axisAngle(rot(Dchest,{0,1,0}),-hunch)*Dchest);
      for(int i=0;i<3;i++){if(spine[i]<0)continue;T l=rel(prev,spine[i],out);T base=cur*l;T carried=P*inv(sk.refCS[pelvis])*sk.refCS[spine[i]];
        Q goal=norm((i==0?low:i==1?slerp(low,Dchest,.35f):Dchest)*refF[spine[i]].r);base.r=slerp(carried.r,goal,w[i]);cur=base;SP[i]=base;prev=spine[i];}
      T hc=cur;int hp=prev;if(neck>=0){N=cur*rel(prev,neck,out);N.r=norm(slerp(Dchest,in.headRot,.45f)*refF[neck].r);hc=N;hp=neck;}
      H=hc*rel(hp,head,out);H.r=norm(in.headRot*refF[head].r);d=headGoal-H.p;};
    V3 stand;{V3 bow;upright=true;bend({});upright=false;stand=d;if(!first&&in.board<.5f&&in.deck<.5f&&in.grounded&&in.speed<140){ // how far would an upright body stand away from its own feet?
        V3 feet=(leg[0].plant+leg[1].plant)*.5f-in.origin-(cs[leg[0].ft].p+cs[leg[1].ft].p)*.5f;V3 o{d.x-feet.x,d.y-feet.y,0};float n=len(o);
        // a head that moved without sinking is somebody taking a step, not bowing
        if(n>2){float arc=std::asin(clampf(n/limb,0,.92f)),sunk=std::acos(clampf(1-std::max(0.f,drop-.8f)/limb,.2f,1));float a=std::min(arc,sunk*1.05f)*(1-sstep(70,140,in.speed));V3 q=o*(1/n);bow={clampf(a*dot(q,cf),-16*DEG,64*DEG),clampf(a*dot(q,cr),-26*DEG,26*DEG),0};}}
      lean_.step(bow,.055f,dt);hinge=len(lean_.x);bend(lean_.x);if(in.grounded&&in.deck<.5f){float high=d.z-1;if(high>0&&hunch>0){curl=clampf(1-high/3,0,1);bend(lean_.x);}}/* never hunch yourself off the floor */float a=hinge;V3 q=a>1e-4f?lean_.x*(1/a):V3{};stand-=(cf*q.x+cr*q.y)*(limb*std::sin(std::min(a,1.2f)));}
    if(P.p.z+d.z<22)d.z=22-P.p.z;
    P.p+=d;H.p+=d;N.p+=d;for(int i=0;i<3;i++)SP[i].p+=d;
    // --- feet stay where the game's animation puts them, relative to a stepping anchor
    V3 flat{stand.x,stand.y,0};   // feet belong under the person, not under hips pushed back by a squat
    stepFeet(flat,in,dt);
    for(int i=0;i<2;i++)solveLeg(i,P,anim,in,out);
    set(pelvis,P,out);for(int i=0;i<3;i++)if(spine[i]>=0)set(spine[i],SP[i],out);
    if(neck>=0){set(neck,N,out);}
    set(head,H,out);
    for(int i=0;i<2;i++)writeLeg(i,out);
    refresh(out);torso();chestYaw=chestAt;
    for(int i=0;i<2;i++)solveArm(i,in,Dchest,dt,out);
    refresh(out);
    if(cfg.hideHead)out[head].s=.001f;
    first=false;
  }
  // measured arm errors for diagnostics
  float reachError[2]={0,0}; float bodyYaw=0; float elbowTwist(int i)const{return arm[i].prevLo;}
  int hand(int i)const{return arm[i].hand;} int headBone()const{return head;} int pelvisBone()const{return pelvis;} int footBone(int i)const{return leg[i].ft;}
  int lowerarm(int i)const{return arm[i].lo;} int upperarm(int i)const{return arm[i].up;}
private:
  struct Tw{int b;float s;};
  struct Arm{int clav,up,lo,hand;float a,b;V3 axUp,axLo,hinge;float prevLo=0,prevUp=0,extra=0,cy=0,cl=0,corr=0,out=0,help=0;V3 helpDir;V3 pole{0,0,-1};std::vector<Tw> twUp,twLo;};
  struct Leg{int th,ca,ft;float a,b;V3 axTh,axCa;std::vector<Tw> twTh,twCa;V3 plant,from,to,goal,n{0,0,1},nf{0,0,1};float t=-1,yaw=0,yaw0=0,gz=0,gzWant=0,toZ=0;bool hasTo=false;int age=0;Q turn;T T0,C0,F0;};int probe_=0;
  int pelvis=-1,spine[3]={-1,-1,-1},neck=-1,head=-1;Arm arm[2];Leg leg[2];std::vector<T> refF;Spring1 chestSpring;bool following=false,first=true;SpringV lean_;float bodyMem=0;
  struct Slice{V3 c;Q q;float w,f,b;};Slice slice[4];
  V3 localDir(int b,int child)const{return unit(rot(inv(refF[b].r),refF[child].p-refF[b].p));}
  void findTwist(const char*base,const char*side,int b,int child,std::vector<Tw>&v){v.clear();for(int k=1;k<=4;k++){char buf[64];snprintf(buf,64,"%s%02d%s",base,k,side);int i=sk.find(buf);if(i<0)continue;
      int p=sk.parent[i];bool under=false;while(p>=0){if(p==b){under=true;break;}p=sk.parent[p];}if(!under||sk.parent[i]!=b)continue;
      V3 ax=refF[child].p-refF[b].p;float L2=dot(ax,ax);v.push_back({i,clampf(dot(refF[i].p-refF[b].p,ax)/L2,0,1)});}}
  // transform of descendant b relative to ancestor a in the current local pose
  T rel(int a,int b,const std::vector<T>&loc)const{T t=loc[b];int p=sk.parent[b];while(p>=0&&p!=a){t=loc[p]*t;p=sk.parent[p];}return t;}
  void set(int b,const T&t,std::vector<T>&out){cs[b]=t;int p=sk.parent[b];
    // parent may be an untouched in-between bone: recompute it first
    std::vector<int>&st=stack;st.clear();int q=p;while(q>=0&&!key(q)){st.push_back(q);q=sk.parent[q];}
    while(!st.empty()){int i=st.back();st.pop_back();cs[i]=(sk.parent[i]<0?comp:cs[sk.parent[i]])*out[i];}
    out[b]=inv(p<0?comp:cs[p])*t;}
  std::vector<int> stack;
  bool key(int b)const{if(b==pelvis||b==neck||b==head)return true;for(int s:spine)if(b==s)return true;for(auto&a:arm)if(b==a.clav||b==a.up||b==a.lo||b==a.hand)return true;for(auto&l:leg)if(b==l.th||b==l.ca||b==l.ft)return true;return false;}
  void refresh(std::vector<T>&out){fk(sk,out,cs,comp);}
  // orient bone b so that its local axis points along dir, with the reference hinge carried onto hinge
  Q aim(int b,V3 refDir,V3 refHinge,V3 dir,V3 hinge)const{Q a=basisXZ(refDir,refHinge),n=basisXZ(dir,hinge);return norm(n*inv(a)*refF[b].r);}

  // Feet. Standing and strolling: each foot stays planted in the world and steps to where you are going to be, not where you are.
  // Running: the game's own stride, lifted or lowered onto the ground it is about to meet.
  void stepFeet(V3 flat,const RigInput&in,float dt){
    const float follow=std::max(in.legIk?sstep(70,190,in.speed):sstep(40,160,in.speed),std::max(in.board,in.grounded?0.f:1.f));const bool probe=in.legIk&&in.ground&&in.board<.5f;const V3 O=in.origin,vxy{in.vel.x,in.vel.y,0};
    auto look=[&](V3 at,float&z,V3&n){V3 h,nn;if(!in.ground({at.x,at.y,in.footRange+4},{at.x,at.y,-in.footRange-4},h,nn)||nn.z<.55f)return false;z=clampf(h.z,-in.footRange,in.footRange);n=nn;return true;};
    for(int i=0;i<2;i++){Leg&l=leg[i];V3 G=cs[l.ft].p+flat;const float animZ=cs[l.ft].p.z;
      if(first||len(l.plant-O-G)>140){l.plant=O+G;l.yaw=bodyYaw;l.t=-1;l.gz=l.gzWant=0;l.n=l.nf={0,0,1};}
      V3 pl=l.plant-O;
      if(l.t>=0){const float T_=lerpf(.27f,.20f,sstep(20,180,in.speed));l.t+=dt/T_;float u=clampf(l.t,0,1);V3 to=G+vxy*((1-u)*T_+.10f);if(probe&&(!l.hasTo||(u>.45f&&l.age++==0))){float z;V3 n;if(look(to,z,n)){l.toZ=z;l.n=n;}l.hasTo=true;}
        to.z=animZ+l.toZ;V3 f=l.from-O;float e=sstep(0,1,u);pl=lerp(f,to,e);pl.z=lerpf(f.z,to.z,sstep(0,.8f,u))+(7+.35f*std::max(0.f,to.z-f.z)+4*sstep(60,180,in.speed))*4*u*(1-u);l.yaw=l.yaw0+wrapPi(bodyYaw-l.yaw0)*e;l.plant=O+pl;if(l.t>=1)l.t=-1;}
      else if(probe&&follow<.5f&&(probe_%12)==i*6){float z;V3 n;if(look(pl,z,n)){l.toZ=z;l.n=n;}}   // the floor can move
      if(l.t<0&&follow<.5f)pl.z+=(animZ+l.toZ-pl.z)*damp(.05f,dt),l.plant.z=pl.z+O.z;
      V3 run=G;if(probe&&in.grounded){if((probe_&1)==i&&follow>.01f){float z;V3 n;V3 ahead=G+vxy*.07f;if(look(ahead,z,n)){l.gzWant=z;if(follow>.5f)l.n=n;}}}else l.gzWant=0;
      if(!in.grounded&&in.board<.5f&&in.legIk){ // in the air: legs trail your movement, then reach down for the landing
        V3 tr=clampLen(in.vel*-.010f,12);tr.z=clampf(-in.vel.z*.006f,-4,9);float reach=in.landIn>=0?1-sstep(.05f,.38f,in.landIn):0;run+=tr*(1-reach);run.z-=reach*4;run.x+=std::cos(bodyYaw)*reach*(i?7.f:-3.f);run.y+=std::sin(bodyYaw)*reach*(i?7.f:-3.f);if(follow>.5f)l.n={0,0,1};}
      l.gz+=(l.gzWant-l.gz)*damp(.035f,dt);run.z+=l.gz;
      if(follow>.5f){l.plant=O+run;l.yaw=bodyYaw;l.t=-1;l.toZ=l.gz;}
      l.goal=lerp(pl,run,follow);l.nf=unit(lerp(l.nf,l.n,damp(.05f,dt)));float lift=clampf(1-(l.goal.z-animZ-l.toZ)/10,0,1);V3 nn=unit(lerp({0,0,1},l.nf,lift*(in.legIk?1.f:0.f)*(1-in.board)));Q tl=fromTo({0,0,1},nn);tl=norm(fromRotvec(clampLen(rotvec(tl),32*DEG)));l.turn=norm(tl*yawQ(wrapPi(l.yaw-bodyYaw)*(1-follow)));}
    probe_++;
    if(follow<.5f&&leg[0].t<0&&leg[1].t<0){float e[2];for(int i=0;i<2;i++){Leg&l=leg[i];V3 G=cs[l.ft].p+flat+vxy*.12f,d=l.plant-O-G;d.z=0;e[i]=len(d)/14+std::fabs(wrapPi(l.yaw-bodyYaw))/(34*DEG);}int i=e[1]>e[0]?1:0;if(e[i]>1){Leg&l=leg[i];l.t=0;l.from=l.plant;l.yaw0=l.yaw;l.hasTo=false;l.age=0;}}
  }
  void solveLeg(int i,const T&P,const std::vector<T>&anim,const RigInput&in,std::vector<T>&){
    Leg&l=leg[i];T aTh=cs[l.th],aCa=cs[l.ca],aFt=cs[l.ft];                              // still the animated pose here
    T hip=P*rel(pelvis,l.th,anim);V3 goal=l.goal+in.feetShift*(in.board*(1-in.deck));Q footR=norm(l.turn*aFt.r);
    if(in.deck>0){const float sole=clampf(refF[l.ft].p.z,4,22);V3 up=rot(in.deckRot[i],{0,0,1});goal=lerp(goal,in.deckFoot[i]+up*sole,sstep(0,1,in.deck));footR=slerp(footR,norm(in.deckRot[i]*refF[l.ft].r),sstep(0,1,in.deck));}V3 v=goal-hip.p;float D=len(v);V3 u=unit(v,{0,0,-1});
    float R=(l.a+l.b);D=clampf(D,std::fabs(l.a-l.b)+.5f,R*.999f);
    V3 line=unit(aFt.p-aTh.p,{0,0,-1});V3 pole=perp(aCa.p-aTh.p,line);V3 fwd=rot(yawQ(lerpAngle(bodyYaw,l.yaw,.5f)),{1,0,0});if(in.deck>0)fwd=unit(lerp(fwd,rot(in.deckRot[i],{1,0,0}),in.deck));pole=unit(pole*(1-.85f*in.deck)+fwd*2.f);V3 n=unit(perp(pole,u),fwd);
    float ca=clampf((l.a*l.a+D*D-l.b*l.b)/(2*l.a*D),-1,1);V3 knee=hip.p+u*(l.a*ca)+n*(l.a*std::sqrt(1-ca*ca)),ankle=hip.p+u*D;
    // swing the animated bones onto the solved directions: keeps the game's own thigh and calf roll
    l.T0={norm(fromTo(unit(aCa.p-aTh.p),unit(knee-hip.p))*aTh.r),hip.p,1};l.C0={norm(fromTo(unit(aFt.p-aCa.p),unit(ankle-knee))*aCa.r),knee,1};l.F0={footR,ankle,1};
  }
  void writeLeg(int i,std::vector<T>&out){Leg&l=leg[i];set(l.th,l.T0,out);set(l.ca,l.C0,out);set(l.ft,l.F0,out);}

  // Your torso as four slices, measured on the game's own body: half width, front, back (cm at its original size)
  void torso(){const float k=clampf(refF[arm[1].up].p.y/17.7f,.7f,1.4f);const struct{int b;V3 o;float w,f,b_;}S[4]={{pelvis,{0,0,4},18,12,14},{spine[0]>=0?spine[0]:pelvis,{0,0,8},14.2f,10.8f,12},{spine[1]>=0?spine[1]:spine[2],{1,0,5},17.5f,11.6f,15},{spine[2],{3,0,6},14.5f,9.2f,15}};
    for(int i=0;i<4;i++){Q q=norm(cs[S[i].b].r*inv(refF[S[i].b].r));slice[i]={cs[S[i].b].p+rot(q,S[i].o),q,S[i].w*k,S[i].f,S[i].b_};}}
public:
  // how deep a ball sits in the torso, cm. 0 or less: outside
  float inTorso(V3 p,float r)const{float best=-99;for(int i=0;i<3;i++){const Slice&A=slice[i],&B=slice[i+1];V3 ax=B.c-A.c;float t=dot(p-A.c,ax)/std::max(1.f,dot(ax,ax));if(t<(i==0?-.6f:-.25f)||t>(i==2?1.2f:1.25f))continue;t=clampf(t,0,1);V3 q=rot(inv(slerp(A.q,B.q,t)),p-lerp(A.c,B.c,t));float w=lerpf(A.w,B.w,t)+r,dp=(q.x>0?lerpf(A.f,B.f,t):lerpf(A.b,B.b,t))+r;float e=std::sqrt(q.y*q.y/(w*w)+q.x*q.x/(dp*dp));best=std::max(best,(1-e)*std::min(w,dp));}return best;}
private:
  void solveArm(int i,const RigInput&in,Q Dchest,float dt,std::vector<T>&out){
    Arm&a=arm[i];if(!in.hand[i].valid)return;const float side=i==1?1.f:-1.f;const float R=a.a+a.b;T W=in.hand[i].wrist;
    const T chest=cs[sk.parent[a.clav]];T clav0=chest*sk.ref[a.clav];V3 sh0=xf(clav0,sk.ref[a.up].p);
    auto toChest=[&](V3 v){V3 q=rot(inv(Dchest),v);return V3{q.x,q.y*side,q.z};};        // fwd, outward, up
    auto fromChest=[&](V3 v){return rot(Dchest,V3{v.x,v.y*side,v.z});};
    // clavicle: reach forward, across, overhead
    V3 h=toChest(W.p-sh0)*(1/R);float reach=cfg.shoulderReach;
    float yaw=clampf(45*std::max(0.f,h.x-.55f)+20*std::max(0.f,-h.y-.1f)-25*std::max(0.f,-h.x-.1f),-15,30)*reach;
    float lift=clampf(40*std::max(0.f,h.z-.10f)-8*std::max(0.f,-h.z-.8f),-5,35)*reach;
    { // out of reach: ask for help until the arm is just about straight, and give it back when it is not needed. One frame feeds the next, gently
      V3 S0=xf(clav0*T{norm(inv(clav0.r)*(axisAngle(rot(Dchest,{0,0,1}),-side*a.cy*DEG)*axisAngle(rot(Dchest,{1,0,0}),side*a.cl*DEG))*clav0.r),{},1},sk.ref[a.up].p);float miss=len(W.p-S0)-R*.985f;
      if(cfg.helpReach){a.help=clampf(a.help+clampf(miss/9,-1,1)*dt/.09f,0,1);a.helpDir=lerp(a.helpDir,unit(W.p-S0),first?1.f:damp(.04f,dt));}else a.help=0;helping[i]=a.help;V3 u_=toChest(a.helpDir);yaw+=a.help*(15*std::max(0.f,u_.x)-10*std::max(0.f,-u_.x))*reach;lift+=a.help*16*std::max(0.f,u_.z)*reach;}
    yaw+=in.shoulder[i].x;lift+=in.shoulder[i].y;float k=damp(.03f,dt);if(first)k=1;a.cy=lerpf(a.cy,yaw,k);a.cl=lerpf(a.cl,lift,k);
    Q sw=norm(axisAngle(rot(Dchest,{0,0,1}),-side*a.cy*DEG)*axisAngle(rot(Dchest,{1,0,0}),side*a.cl*DEG));
    T cl=clav0;cl.r=norm(sw*clav0.r);V3 S=xf(cl,sk.ref[a.up].p);
    // elbow pole: rest pole carried by minimal rotation, then a swivel. Only singular behind the back.
    h=toChest(W.p-S);V3 D0=unit({1,.10f,-.25f}),P0=unit(perp({-.10f,.20f,-1},D0)),d=unit(h,D0);float c=dot(D0,d);V3 p;
    if(c<-.9999f)p=P0;else{V3 ax=cross(D0,d);p=P0*c+cross(ax,P0)+ax*(dot(ax,P0)/(1+c));}
    float o=h.y/R,z=h.z/R;float swv=26+10*sstep(-1,-.1f,z)+30*sstep(0,.7f,-o)+15*sstep(.1f,.9f,z)+a.extra;
    p=rot(axisAngle(d,clampf(swv,-30,110)*DEG),p);
    // wrist almost inside the shoulder: direction is noise, so hold the last pole
    if(!first){float nr=sstep(4,35,len(h));p=unit(lerp(a.pole,p,lerpf(.02f,1,nr*nr)),a.pole);}a.pole=p;V3 pole;
    // two bones. What is still missing now, after shoulder and chest, is made up by a limited stretch
    V3 v=W.p-S;float D=len(v);V3 u=unit(v,fromChest(D0));float st=clampf(D/(R*.999f),1,cfg.armStretch);float A=a.a*st,B=a.b*st;D=clampf(D,std::fabs(A-B)+.5f,(A+B)*.999f);
    reachError[i]=len(v)-D;float ca=clampf((A*A+D*D-B*B)/(2*A*D),-1,1);const float up_=A*ca,ring=A*std::sqrt(1-ca*ca);
    // the elbow can only be somewhere on a ring around the line from shoulder to wrist. Everything below decides where, in degrees along that ring
    V3 uc=toChest(u),pc=unit(perp(p,uc),{0,0,-1});auto along=[&](float deg){return unit(perp(rot(axisAngle(uc,deg*DEG),pc),uc),pc);};
    float mine=0;{float sum=.06f,v_=0;for(int k_=0;k_<3;k_++){V3 e=h*(1/R)-kElbowAt[k_];float w=std::exp(-dot(e,e)/(2*.20f*.20f));sum+=w;v_+=w*cfg.elbow[i][k_];}mine=v_/sum;}
    // your wrist knows: a wrist bends only so far, so the way your hand points says where the forearm behind it has to come from
    askConf[i]=0;float want=mine;if(len(in.hand[i].fore)>.5f){V3 fw=toChest(unit(in.hand[i].fore)),q=toChest(W.p-S)-fw*B,nq=perp(q,uc);float m=len(nq);askConf[i]=sstep(4,12,m)*sstep(5,13,ring);
      if(askConf[i]>0){nq=nq*(1/m);askDeg[i]=std::atan2(dot(cross(pc,nq),uc),dot(pc,nq))/DEG;if(cfg.wristElbow){V3 el_=uc*up_+along(mine)*ring;float bent=std::acos(clampf(dot(unit(uc*D-el_),fw),-1,1))/DEG;float df=wrapPi((askDeg[i]-mine)*DEG)/DEG;want=mine+clampf(df,-65,65)*(1-sstep(105,165,std::fabs(df)))*.9f*sstep(9,30,bent)*askConf[i];}}}
    if(first)a.corr=want;a.corr+=clampf((want-a.corr)*damp(.05f,dt),-240*dt,240*dt);
    // and an elbow cannot be inside your ribs: turn it out along the ring, no further than it takes
    float free_=0;if(cfg.solidTorso&&ring>1){auto deep=[&](float dg){V3 e=S+fromChest(uc*up_+along(a.corr+dg)*ring),wr_=S+u*D;float m=inTorso(e,4.5f);for(float t:{.62f,.82f})m=std::max(m,inTorso(lerp(S,e,t),4.2f));for(float t:{.22f,.45f,.65f})m=std::max(m,inTorso(lerp(e,wr_,t),3.6f));return m;};
      const float okay=.4f;float d0=deep(0);if(d0>okay){float best=0,bd=d0;bool got=false;for(int k_=1;k_<=13&&!got;k_++)for(int sg=0;sg<2&&!got;sg++){float g=(sg?-6.f:8.f)*k_,q=deep(g);if(q<=okay){float lo=(sg?-6.f:8.f)*(k_-1),hi=g;for(int b=0;b<5;b++){float md=(lo+hi)*.5f;(deep(md)<=okay?hi:lo)=md;}best=hi;got=true;}else if(q<bd-.6f){bd=q;best=g;}}free_=best;}}
    if(first)a.out=free_;a.out+=clampf((free_-a.out)*damp(std::fabs(free_)>std::fabs(a.out)?.022f:.08f,dt),-260*dt,260*dt);pushed[i]=a.out;
    pole=fromChest(along(a.corr+a.out));V3 n=unit(perp(pole,u),{0,0,-1});
    V3 el=S+u*up_+n*ring,wr=S+u*D;V3 du=unit(el-S),dl=unit(wr-el);
    V3 hinge=cross(du,dl);if(len(hinge)<.01f)hinge=cross(u,n)*-1.f;hinge=unit(hinge);
    V3 rdu=unit(refF[a.lo].p-refF[a.up].p),rdl=unit(refF[a.hand].p-refF[a.lo].p);
    T U{aim(a.up,rdu,a.hinge,du,hinge),S,1},Lo{aim(a.lo,rdl,a.hinge,dl,hinge),el,1},Ha{W.r,wr,1};
    // --- twist. The game's bodies have twist bones, but not one corner of the skin is tied to them: turning those does nothing, and the whole turn of
    // your hand ends up as a wrung-out wrist. So the turn is shared out over the bones the skin does follow: half in the forearm, a third up the arm.
    Q rd=norm(inv(refF[a.lo].r)*refF[a.hand].r);Q dq=norm(inv(Lo.r)*Ha.r*inv(rd));float cf;float tw=twist(dq,a.axLo,cf);
    if(cf>.05f){float t=unwrap(tw,first?0:a.prevLo);a.prevLo=std::fabs(t)>215*DEG?tw:t;}   // no wrist turns past 215: re-seat instead of sticking
    float tau=softLimit(a.prevLo,150*DEG,30*DEG);
    Q dU=norm(inv(norm(inv(refF[a.clav].r)*refF[a.up].r))*norm(inv(cl.r)*U.r));tw=twist(dU,a.axUp,cf);if(cf>.05f){float t=unwrap(tw,first?0:a.prevUp);a.prevUp=std::fabs(t)>200*DEG?tw:t;}
    const float us=a.prevUp*sstep(.10f,.35f,cf),beta=softLimit(tau*cfg.foreShare,75*DEG,25*DEG),alpha=softLimit((beta-us)*cfg.upShare,32*DEG,14*DEG);
    U.r=norm(U.r*axisAngle(a.axUp,alpha));Lo.r=norm(Lo.r*axisAngle(a.axLo,beta));foreTurn[i]=beta;upTurn[i]=alpha;
    set(a.clav,cl,out);set(a.up,U,out);set(a.lo,Lo,out);set(a.hand,Ha,out);
    for(auto&t:a.twLo){T l=sk.ref[t.b];l.r=norm(axisAngle(a.axLo,t.s*tau-beta)*l.r);l.p=l.p*st;out[t.b]=l;}
    for(auto&t:a.twUp){T l=sk.ref[t.b];l.r=norm(axisAngle(a.axUp,-(1-t.s)*us-alpha)*l.r);l.p=l.p*st;out[t.b]=l;}
    // hand rolled past comfort swings the elbow instead of wringing the forearm. + = pronation on both sides
    float deg=a.prevLo/DEG*pronSign(i);float ex=.55f*std::max(0.f,deg-80)-.55f*std::max(0.f,-70-deg);a.extra+=clampf((clampf(ex,-40,50)-a.extra)*damp(.08f,dt),-200*dt,200*dt);
  }
  float pronSign(int i)const{ // twist sign that turns the thumb inwards, measured on this skeleton
    const Arm&a=arm[i];V3 ax=unit(refF[a.hand].p-refF[a.lo].p);V3 bone=rot(refF[a.lo].r,a.axLo);return (dot(ax,bone)>0?1.f:-1.f)*(i==1?1.f:-1.f);}
};
}
