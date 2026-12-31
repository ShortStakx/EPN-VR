// Full-body solver. Works on any UE-mannequin-named skeleton: axes, lengths and twist fractions are measured from the reference pose.
#pragma once
#include "vmath.hpp"
#include <vector>
#include <string>
#include <array>
#include <unordered_map>
#include <functional>
namespace vr {
#ifdef IK_TUNE
inline float TT(int i,float d){static float v[96];static bool h[96];static bool in=[]{for(int k=0;k<96;k++){char b[8];snprintf(b,8,"T%d",k);if(const char*e=getenv(b)){v[k]=atof(e);h[k]=true;}}return true;}();return h[i]?v[i]:d;}
#else
constexpr float TT(int,float d){return d;}
#endif
// How a controller sits in a hand: which way the forearm runs, seen from the controller. Nobody has to be asked. The shoulder, the wrist and the lengths of
// the two bones fix the angle between the forearm and the line to the shoulder, whatever the elbow does. Every pose is one such equation; together they leave one answer
struct ForeLearn{
  float m[6]={},b[3]={};V3 f,f0;float seen=0,since=0;Q last;V3 lastG;bool on=false;
  void begin(V3 guess,float sure){*this=ForeLearn{};f=f0=unit(guess);on=true;const float w=TT(70,.8f)+sure*TT(71,14);add(w,f0);}
  void add(float w,V3 q){m[0]+=w;m[3]+=w;m[5]+=w;b[0]+=w*q.x;b[1]+=w*q.y;b[2]+=w*q.z;}
  // u: shoulder to wrist. line: that line's own best guess at the forearm, from the general rule alone. c: cosine of the angle between forearm and u
  void step(Q ctrl,V3 u,float c,V3 rule,float dt){if(!on)return;V3 g=rot(inv(ctrl),u);since+=dt;const float moved=len(g-lastG)+len(rotvec(ctrl*inv(last)))*.5f;if(moved<.10f&&since<.7f)return;last=ctrl;lastG=g;const float dtw=std::min(since,.25f);since=0;
    const float s2=std::max(0.f,1-c*c),w=dtw/(.05f*s2+.004f)*TT(72,.1f);m[0]+=w*g.x*g.x;m[1]+=w*g.x*g.y;m[2]+=w*g.x*g.z;m[3]+=w*g.y*g.y;m[4]+=w*g.y*g.z;m[5]+=w*g.z*g.z;b[0]+=w*c*g.x;b[1]+=w*c*g.y;b[2]+=w*c*g.z;
    const V3 r=rot(inv(ctrl),rule);add(dtw*TT(73,.004f)/(.15f+s2),r);seen+=dtw;const float top=TT(74,40);if(seen>top){const float k=top/seen;for(float&x:m)x*=k;for(float&x:b)x*=k;seen=top;}solve();}
  void solve(){const float a=m[0]+1e-4f,d=m[3]+1e-4f,e=m[5]+1e-4f,p=m[1],q=m[2],r=m[4];const float A=d*e-r*r,B=q*r-p*e,C=p*r-q*d,det=a*A+p*B+q*C;if(!(det>1e-9f))return;
    V3 x{(A*b[0]+B*b[1]+C*b[2])/det,(B*b[0]+(a*e-q*q)*b[1]+(p*q-a*r)*b[2])/det,(C*b[0]+(p*q-a*r)*b[1]+(a*d-p*p)*b[2])/det};if(!finite(x)||len(x)<.3f)return;x=unit(x);const float g=std::acos(clampf(dot(x,f0),-1,1));if(g>75*DEG)x=slerpDir(f0,x,75*DEG/g);f=x;}
  static V3 slerpDir(V3 a,V3 c,float t){return unit(rot(fromRotvec(rotvec(fromTo(a,c))*t),a));}
};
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
struct HandTarget{bool valid=false;T wrist;Q ctrl;float foreSure=0;bool noLearn=false;/* how the controller is turned, and how well its place in the hand is known: 1 measured, 0 a guess */V3 fore;/* where your real forearm runs if your wrist is straight, elbow to hand. zero: not known */bool elbowOk=false;V3 elbow;/* your real elbow, where something tracks it */};             // hand bone transform in player space (world axes, origin at feet)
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
      a.hinge=unit(h);{const int f1=sk.find(std::string("index_01")+S[i]),f2=sk.find(std::string("pinky_01")+S[i]);a.thumb=f1>=0&&f2>=0?unit(rot(inv(refF[a.hand].r),refF[f1].p-refF[f2].p)):V3{};}a.prevLo=a.prevUp=0;
      findTwist("upperarm_twist_",S[i],a.up,a.lo,a.twUp);findTwist("lowerarm_twist_",S[i],a.lo,a.hand,a.twLo);
      Leg&l=leg[i];l.a=len(refF[l.ca].p-refF[l.th].p);l.b=len(refF[l.ft].p-refF[l.ca].p);l.axTh=localDir(l.th,l.ca);l.axCa=localDir(l.ca,l.ft);
      findTwist("thigh_twist_",S[i],l.th,l.ca,l.twTh);findTwist("calf_twist_",S[i],l.ca,l.ft,l.twCa);}
    reset(); return ok=true;
  }
  void reset(){for(auto&a:arm){a.wc=1;a.ws=0;a.prevLo=a.prevUp=0;a.extra=a.cy=a.cl=a.outWant=a.help=a.turn=a.ask=0;a.had=false;a.outS={};}int i_=0;for(auto&l:leg){l=Leg{l.th,l.ca,l.ft,l.a,l.b,l.axTh,l.axCa,l.twTh,l.twCa};l.ball=ballOf(i_++);}lean_=SpringV{};bodyMem=0;still=sway=stoop=yawV=0;homeV={};first=true;}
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
    V3 hf{std::cos(headYaw),std::sin(headYaw),0};V3 s=hf*.5f+V3{std::cos(bodyMem),std::sin(bodyMem),0}*.5f;const float L=armLen(1);
    bool seen[2];V3 at_[2];for(int i=0;i<2;i++){seen[i]=in.hand[i].valid||(arm[i].had&&!first);at_[i]=in.hand[i].valid?in.hand[i].wrist.p:cs.empty()?V3{}:cs[arm[i].hand].p;}   // a hand that is lost for a moment still counts where it was drawn
    if(seen[0]&&seen[1]){V3 m=(at_[0]+at_[1])*.5f-in.head;m.z=0;float n=len(m);if(n>1)s+=m*(.55f/n*sstep(14,34,n)*sstep(-.1f,.5f,dot(m*(1/n),hf)));}
    if(seen[0]&&seen[1]){V3 d=at_[1]-at_[0];d.z=0;float n=len(d);if(n>1){V3 nr{d.y/n,-d.x/n,0};
        s+=nr*((in.twoHand?.6f:1.1f)*sstep(.15f,.6f,n/L)*sstep(-.2f,.5f,dot(nr,hf)));}}
    for(int i=0;i<2;i++)if(seen[i]){V3 r=at_[i]-in.head;r.z=0;float n=len(r);if(n>1){V3 e=r*(1/n);s+=e*(.4f*sstep(.75f,1.05f,n/L)*sstep(-.1f,.5f,dot(e,hf)));}}
    float want=len(s)>.15f?std::atan2(s.y,s.x):chestYaw; want=headYaw+clampf(wrapPi(want-headYaw),-70*DEG,70*DEG);if(first)chestSpring.x=want;
    {float e=wrapPi(want-chestSpring.x),q=2*DEG;/* a soft dead zone instead of a switch: it eases off, it never lets go */const float was=chestSpring.x,top=320*DEG;chestSpring.step(was+e*e*e/(e*e+q*q),.03f,dt);chestSpring.v=clampf(chestSpring.v,-top,top);chestSpring.x=clampf(chestSpring.x,was-top*dt,was+top*dt);} chestSpring.x=headYaw+clampf(wrapPi(chestSpring.x-headYaw),-70*DEG,70*DEG); chestYaw=chestSpring.x;bodyMem+=wrapPi(chestYaw-bodyMem)*damp(.25f,dt);
    // an arm that is out of reach takes the shoulder and the chest with it, before anything stretches
    float turn=0,side_=0;for(int i=0;i<2;i++){const float sd=i==1?1.f:-1.f;V3 u=rot(yawQ(-chestYaw),arm[i].helpDir);float k=cfg.helpReach&&seen[i]?arm[i].help:0;turn+=-sd*u.x*24*DEG*k;side_+=sd*(std::max(0.f,u.z)*13+std::max(0.f,sd*u.y)*16)*DEG*k;}
    const float chestAt=chestYaw;chestYaw+=turn;
    // --- component facing: chest when walking, the game's animated body when riding. Never let the spine wind past 75 degrees.
    // standing, the hips go half the way between your feet and your chest: the back turns before the feet do
    {wantYaw=chestYaw;const float k_=first?0:.45f*(1-sstep(30,90,std::max(in.speed,len(homeV))))*(in.grounded?1.f:0.f);hipK=first?0:hipK+(k_-hipK)*damp(.12f,dt);hipYaw=chestYaw;if(hipK>.001f){const float mid=leg[0].yaw+wrapPi(leg[1].yaw-leg[0].yaw)*.5f;hipYaw=chestYaw+clampf(wrapPi(mid-chestYaw),-60*DEG,60*DEG)*hipK;}}
    float face=lerpAngle(hipYaw,in.meshYaw,in.board);if(in.deck>0)face=lerpAngle(face,in.deckYaw,in.deck); face=chestYaw+clampf(wrapPi(face-chestYaw),-75*DEG,75*DEG); bodyYaw=face;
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
        if(n>2){float arc=std::asin(clampf(n/limb,0,.92f)),sunk=std::acos(clampf(1-std::max(0.f,drop-.8f-stoop)/limb,.2f,1));float a=std::min(arc,sunk*1.05f)*(1-sstep(70,140,in.speed))*(1-sstep(40,90,len(homeV)));V3 q=o*(1/n);bow={clampf(a*dot(q,cf),-16*DEG,64*DEG),clampf(a*dot(q,cr),-26*DEG,26*DEG),0};}}
      {float w=sstep(20,60,len(homeV));stoop+=(clampf(drop,0,7)-stoop)*damp(w>0?.5f/w:drop<stoop?.3f:20.f,dt);}   // people walk a little lower than they stand: that is no bow
      {V3 run{};if(in.grounded&&in.board<.5f&&in.deck<.5f){float k_=4*DEG*sstep(60,260,in.speed);V3 vd=unit(V3{in.vel.x,in.vel.y,0},{});run={k_*std::max(0.f,dot(vd,cf)),k_*.35f*dot(vd,cr),0};}bow+=run*(1-in.board);}   // you lean into a run
      lean_.step(bow,.055f,dt);hinge=len(lean_.x);const V3 sw{0,sway,0};bend(lean_.x+sw);if(in.grounded&&in.deck<.5f){float high=d.z-1;if(high>0&&hunch>0){curl=clampf(1-high/3,0,1);bend(lean_.x+sw);}}/* never hunch yourself off the floor */float a=hinge;V3 q=a>1e-4f?lean_.x*(1/a):V3{};stand-=(cf*q.x+cr*q.y)*(limb*std::sin(std::min(a,1.2f)));}
    if(P.p.z+d.z<22)d.z=22-P.p.z;
    P.p+=d;H.p+=d;N.p+=d;for(int i=0;i<3;i++)SP[i].p+=d;
    // --- feet stay where the game's animation puts them, relative to a stepping anchor
    V3 flat{stand.x,stand.y,0};   // feet belong under the person, not under hips pushed back by a squat
    stepFeet(flat,in,dt,P,out);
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
  ForeLearn learn[2];float habit[2]={0,0};
  float reachError[2]={0,0}; float bodyYaw=0; float elbowTwist(int i)const{return arm[i].prevLo;}
  int hand(int i)const{return arm[i].hand;} int headBone()const{return head;} int pelvisBone()const{return pelvis;} int footBone(int i)const{return leg[i].ft;}
  int lowerarm(int i)const{return arm[i].lo;} int upperarm(int i)const{return arm[i].up;}
private:
  struct Tw{int b;float s;};
  struct Arm{float trk=0;V3 seenAt;int clav,up,lo,hand;float a,b;V3 axUp,axLo,hinge;V3 thumb;float tight=0,wc=1,ws=0;float prevLo=0,prevUp=0,extra=0,cy=0,cl=0,outWant=0,help=0,go=0,turn=0,ask=0,lost=0;bool had=false;T held;V3 heldFore;Spring1 outS;V3 helpDir,lastH;Q lastR;V3 pole{0,0,-1},dir{1,0,0};std::vector<Tw> twUp,twLo;};
  struct Leg{int th,ca,ft;float a,b;V3 axTh,axCa;std::vector<Tw> twTh,twCa;V3 plant,from,to,goal,n{0,0,1},nf{0,0,1};float t=-1,yaw=0,yaw0=0,gz=0,gzWant=0,toZ=0;bool hasTo=false;int age=0;Q turn;T T0,C0,F0;bool known=false;V3 gAt,gN{0,0,1};float T_=.3f,by=0,big=0,pitch=0;V3 ball;};int probe_=0,lastStep=0;float floorWas=0,hipK=0,hipYaw=0,wantYaw=0,still=0,sway=0,stoop=0;V3 homeWas,homeV;float yawWas=0,yawV=0;
  int pelvis=-1,spine[3]={-1,-1,-1},neck=-1,head=-1;Arm arm[2];Leg leg[2];std::vector<T> refF;Spring1 chestSpring;bool first=true;SpringV lean_;float bodyMem=0;
  struct Slice{V3 c;Q q;float w,f,b;};Slice slice[4];
  static float sq(float x){return x*x;}
  V3 ballOf(int i)const{int b=sk.find(i?"ball_r":"ball_l");V3 a=refF[leg[i].ft].p;if(b>=0)return refF[b].p-a;const float z=clampf(a.z,4,22);return{z,0,2.5f-z};}   // from the ankle to where the foot rolls over its toes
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
  void stepFeet(V3 flat,const RigInput&in,float dt,const T&P,const std::vector<T>&loc){
    const float follow=std::max(in.legIk?sstep(TT(50,70),TT(51,190),in.speed):sstep(40,160,in.speed),std::max(in.board,in.grounded?0.f:1.f));const bool probe=in.legIk&&in.ground&&in.board<.5f;const V3 O=in.origin,vxy{in.vel.x,in.vel.y,0};
    auto look=[&](V3 at,float&z,V3&n){V3 h,nn;if(!in.ground({at.x,at.y,in.footRange+4},{at.x,at.y,-in.footRange-4},h,nn)||nn.z<.55f)return false;z=clampf(h.z,-in.footRange,in.footRange);n=nn;return true;};
    // how fast the place you stand on is moving, whether the stick or your own legs move it, and how fast you turn
    {V3 w=flat+O;w.z=0;V3 v=(w-homeWas)*(1/dt);const float yv=wrapPi(wantYaw-yawWas)/dt;if(first||len(v)>1500){v={};}homeWas=w;yawWas=wantYaw;if(first){homeV={};yawV=0;}else{homeV+=(v-homeV)*damp(.05f,dt);yawV+=(clampf(yv,-6,6)-yawV)*damp(.06f,dt);}still=len(homeV)<8&&std::fabs(yawV)<.25f?still+dt:0;}
    const float hs=len(homeV),up_=O.z-floorWas,rose=first||!in.grounded||std::fabs(up_)<4||std::fabs(up_)>60?0:up_;floorWas=O.z;for(auto&l:leg){l.toZ-=rose;l.gz-=rose;l.gzWant-=rose;}   // you went up a step: the floor under your feet did not
    for(int i=0;i<2;i++){Leg&l=leg[i];V3 G=cs[l.ft].p+flat;const float animZ=cs[l.ft].p.z;l.pitch=0;
      if(first||len(l.plant-O-G)>140){l.plant=O+G;l.yaw=bodyYaw;l.t=-1;l.gz=l.gzWant=0;l.n=l.nf={0,0,1};}
      V3 pl=l.plant-O;
      if(l.t>=0){l.t+=dt/l.T_;float u=clampf(l.t,0,1);V3 to=G+clampLen(homeV*((1-u)*l.T_+.20f),34);
        {const float sd=i?1.f:-1.f;V3 rt{-std::sin(bodyYaw),std::cos(bodyYaw),0};float gap=dot(to-(leg[1-i].plant-O),rt)*sd;if(gap<11)to+=rt*(sd*(11-gap));}            // legs do not cross
        if(probe&&(!l.hasTo||(u>.45f&&l.age++==0))){float z;V3 n;if(look(to,z,n)){l.toZ=z;l.n=n;}l.hasTo=true;}
        {V3 w=to+O;if(u<.05f)l.to=w;l.to=lerp(l.to,w,1-sstep(.6f,.8f,u));to.x=l.to.x-O.x;to.y=l.to.y-O.y;}   // the last stretch is a landing, not a chase
        // off the toes, through, and down on the heel. How high and how rolled goes with how far
        to.z=animZ+l.toZ;V3 f=l.from-O,go=to-f;go.z=0;l.big+=(sstep(6,45,len(go))-l.big)*(u<.1f?1.f:damp(.05f,dt));float e=u*u*u*(10+u*(-15+6*u)),up=16*u*u*(1-u)*(1-u);V3 q=lerp(f,to,e);
        const float fwd=dot(unit(go),{std::cos(l.yaw),std::sin(l.yaw),0});l.pitch=l.big*(20*sstep(0,.22f,u)*(1-sstep(.25f,.7f,u))*sstep(-.2f,.8f,fwd)-9*sstep(.55f,.85f,u)*(1-sstep(.88f,1,u))*std::max(0.f,fwd))*DEG;
        q.z=lerpf(f.z,to.z,sstep(0,.8f,u))+(2.2f+4.3f*l.big+.25f*std::max(0.f,to.z-f.z)+4*sstep(60,180,in.speed))*up;
        l.by=unwrap(wantYaw+clampf(yawV*.12f,-22*DEG,22*DEG)-l.yaw0,l.by);l.yaw=l.yaw0+l.by*e;pl=q;l.plant=O+pl;if(l.t>=1)l.t=-1;}
      else if(probe&&follow<.5f&&(probe_%(still>.5f?24:12))==i*(still>.5f?12:6)){float z;V3 n;if(look(pl,z,n)){l.toZ=z;l.n=n;}}   // the floor can move
      if(l.t<0&&follow<.5f)pl.z+=(animZ+l.toZ-pl.z)*damp(.05f,dt),l.plant.z=pl.z+O.z;
      V3 run=G;if(probe&&in.grounded){if(follow>.01f){ // one look every other frame, each foot in turn. In between the ground goes on the way it was sloping
          V3 ahead=G+vxy*.07f;if((probe_&3)==i*2){float z;V3 n;l.known=look(ahead,z,n);if(l.known){l.gAt={ahead.x+O.x,ahead.y+O.y,z+O.z};l.gN=n;if(follow>.5f)l.n=n;}}
          if(l.known){V3 q=ahead+O-l.gAt;q.z=0;q=clampLen(q,60);l.gzWant=clampf(l.gAt.z-O.z-(l.gN.x*q.x+l.gN.y*q.y)/l.gN.z,-in.footRange,in.footRange);}}else l.known=false;}else{l.gzWant=0;l.known=false;}
      if(!in.grounded&&in.board<.5f&&in.legIk){ // in the air: legs trail your movement, then reach down for the landing
        V3 tr=clampLen(in.vel*-.010f,12);tr.z=clampf(-in.vel.z*.006f,-4,9);float reach=in.landIn>=0?1-sstep(.05f,.38f,in.landIn):0;run+=tr*(1-reach);run.z-=reach*4;run.x+=std::cos(bodyYaw)*reach*(i?7.f:-3.f);run.y+=std::sin(bodyYaw)*reach*(i?7.f:-3.f);if(follow>.5f)l.n={0,0,1};}
      l.gz+=(l.gzWant-l.gz)*damp(.035f,dt);run.z+=l.gz;
      if(follow>.5f){l.plant=O+run;l.yaw=bodyYaw;l.t=-1;l.toZ=l.gz;}
      l.goal=lerp(pl,run,follow);l.nf=unit(lerp(l.nf,l.n,damp(.05f,dt)));float lift=clampf(1-(l.goal.z-animZ-l.toZ)/10,0,1);V3 nn=unit(lerp({0,0,1},l.nf,lift*(in.legIk?1.f:0.f)*(1-in.board)));Q tl=fromTo({0,0,1},nn);tl=norm(fromRotvec(clampLen(rotvec(tl),32*DEG)));l.turn=norm(tl*yawQ(wrapPi(l.yaw-bodyYaw)*(1-follow)));}
    probe_++;float shift=0;   // weight goes onto the other leg while one is up
    if(follow<.5f&&leg[0].t<0&&leg[1].t<0){float e[2];V3 lead=clampLen(homeV*.08f,16);const float room=14+.28f*std::min(hs,90.f);V3 rt{-std::sin(bodyYaw),std::cos(bodyYaw),0};
      for(int i=0;i<2;i++){Leg&l=leg[i];V3 d=cs[l.ft].p+flat+lead-(l.plant-O);d.z=0;d+=rt*(dot(d,rt)*.6f*sstep(15,40,hs));const float turn_=std::fabs(wrapPi(l.yaw-wantYaw))/(32*DEG);e[i]=len(d)/room+turn_+(len(d)/room>.5f?.35f*dot(unit(d),rt)*(i?1.f:-1.f):0)+(i!=lastStep?.12f:0);   // going sideways, the outer foot goes first
        e[i]+=1.3f*sstep(1.03f,1.12f,len(l.plant-O-xf(P*rel(pelvis,l.th,loc),{}))/(l.a+l.b));                                 // left behind on a step below, or on a ledge
        if(still>.5f&&(len(d)>lerpf(4.5f,13,sstep(4*DEG,12*DEG,hinge))||turn_*32>24))e[i]+=1.1f;}                                                          // standing again: put your feet back under you, one after the other. Not while you lean round a corner
      int i=e[1]>e[0]?1:0;if(e[i]>1.06f){Leg&l=leg[i];l.t=0;l.from=l.plant;l.yaw0=wrapPi(l.yaw);l.by=clampf(yawV,-1,1);l.hasTo=false;l.age=0;l.big=0;lastStep=i;l.T_=lerpf(.40f,.29f,std::min(1.f,std::max(sstep(10,120,hs)+.35f*sstep(15,60,std::fabs(dot(homeV,rt))),sstep(1.7f,3.2f,e[i]))))*lerpf(1,.7f,sstep(2.6f,4.5f,e[i]));}}
    for(int i=0;i<2;i++)if(leg[i].t>=0&&follow<.5f)shift=(i?-1.f:1.f)*std::sin(PI*leg[i].t);sway+=(shift*1.3f*DEG-sway)*damp(.05f,dt);
  }
  void solveLeg(int i,const T&P,const std::vector<T>&anim,const RigInput&in,std::vector<T>&){
    Leg&l=leg[i];T aTh=cs[l.th],aCa=cs[l.ca],aFt=cs[l.ft];                              // still the animated pose here
    T hip=P*rel(pelvis,l.th,anim);V3 goal=l.goal+in.feetShift*(in.board*(1-in.deck));Q footR=norm(l.turn*aFt.r);
    if(in.deck>0){const float sole=clampf(refF[l.ft].p.z,4,22);V3 up=rot(in.deckRot[i],{0,0,1});goal=lerp(goal,in.deckFoot[i]+up*sole,sstep(0,1,in.deck));footR=slerp(footR,norm(in.deckRot[i]*refF[l.ft].r),sstep(0,1,in.deck));}V3 v=goal-hip.p;float D=len(v);V3 u=unit(v,{0,0,-1});
    float R=(l.a+l.b);
    // a leg that is too short for the step: the heel comes up and the foot rolls over its toes. What is still missing is made up by a stretch nobody sees
    {const float free_=(1-in.deck)*(1-in.board);const Q fq=norm(l.turn*yawQ(bodyYaw));const V3 ax=rot(fq,{0,1,0}),bl=rot(fq,l.ball),pv=goal+bl;auto at=[&](float g){return g>0?pv-rot(axisAngle(ax,g),bl):goal;};float th=l.pitch*free_;
      if(free_>.5f&&in.grounded){const float full=R*TT(61,.996f),behind=1-sstep(-6,14,dot(goal-hip.p,rot(fq,{1,0,0})));float lo=std::max(0.f,th),hi=45*DEG;const float have=len(at(lo)-hip.p),s_=TT(62,.8f),x_=(have-full)/s_;
        if(x_>-4&&behind>0){const float most=std::max(.1f,have-len(at(hi)-hip.p)),q_=(x_>9?have-full:s_*std::log1p(std::exp(x_)))/most,want=have-most*q_/std::sqrt(std::sqrt(1+q_*q_*q_*q_));for(int k=0;k<7;k++){float m=(lo+hi)*.5f;(len(at(m)-hip.p)>want?lo:hi)=m;}const float t0=std::max(0.f,th);if(hi>t0)th=t0+(hi-t0)*behind;}}
      if(th!=0){goal=at(th);footR=norm(axisAngle(ax,th)*footR);v=goal-hip.p;D=len(v);u=unit(v,{0,0,-1});}}
    {const float x_=(D-R*1.02f)/.7f;D=x_<-6?D:x_>9?R*1.02f:D-.7f*std::log1p(std::exp(x_));}float st=D/(R*.999f)-1;st=st>.03f?1+st:1+.004f*std::log1p(std::exp(st/.004f));const float A_=l.a*st,B_=l.b*st;D=clampf(D,std::fabs(A_-B_)+.5f,(A_+B_)*.999f);
    V3 line=unit(aFt.p-aTh.p,{0,0,-1});V3 pole=perp(aCa.p-aTh.p,line);V3 fwd=rot(yawQ(lerpAngle(bodyYaw,l.yaw,.5f)),{1,0,0});if(in.deck>0)fwd=unit(lerp(fwd,rot(in.deckRot[i],{1,0,0}),in.deck));pole=unit(pole*(1-.85f*in.deck)+fwd*2.f);V3 n=unit(perp(pole,u),fwd);
    float ca=clampf((A_*A_+D*D-B_*B_)/(2*A_*D),-1,1);V3 knee=hip.p+u*(A_*ca)+n*(A_*std::sqrt(1-ca*ca)),ankle=hip.p+u*D;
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
    Arm&a=arm[i];const float side=i==1?1.f:-1.f;const float R=a.a+a.b;T W=in.hand[i].wrist;V3 fore=in.hand[i].fore;if(learn[i].on&&in.hand[i].valid)fore=rot(in.hand[i].ctrl,learn[i].f);
    {const T at{Dchest,cs[sk.parent[a.clav]].p,1};if(in.hand[i].valid){a.held=inv(at)*W;a.heldFore=rot(inv(Dchest),fore);a.lost=0;a.had=true;}   // lost sight of a hand for a moment: it stays where it was on you, then sinks into the game's own pose
     else{a.lost+=dt;if(!a.had||a.lost>1.2f){a.had=false;return;}W=at*a.held;fore=rot(Dchest,a.heldFore);const float w=sstep(.35f,1.15f,a.lost);if(w>0){const T g=cs[a.hand];W={slerp(W.r,g.r,w),lerp(W.p,g.p,w),1};fore=fore*(1-w);if(w>.5f)fore={};}}}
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
    float o=h.y/R,z=h.z/R;float swv=TT(10,10)+TT(11,14)*(1-sstep(.2f,.6f,h.x/R))+TT(12,40)*sstep(0,.6f,-o)+TT(13,12)*sstep(.1f,.9f,z)+a.extra;   // reaching out, people let the elbow hang; close to the body it stands off
    p=rot(axisAngle(d,clampf(swv,-30,110)*DEG),p);
    // two bones. What is still missing now, after shoulder and chest, is made up by a limited stretch
    V3 v=W.p-S;float D=len(v);V3 u=unit(v,fromChest(D0));float st=D/(R*.999f)-1;st=st>.03f?1+st:1+.004f*std::log1p(std::exp(st/.004f));/* the last centimetre comes gradually: a straight arm does not snap */st=std::min(st,std::max(1.f,cfg.armStretch));float A=a.a*st,B=a.b*st;D=clampf(D,std::fabs(A-B)+.5f,(A+B)*.999f);
    reachError[i]=len(v)-D;float ca=clampf((A*A+D*D-B*B)/(2*A*D),-1,1);const float up_=A*ca,ring=A*std::sqrt(1-ca*ca);
    // the elbow can only be somewhere on a ring around the line from shoulder to wrist. Everything below decides where, in degrees along that ring
    V3 uc=toChest(u),pc=unit(perp(p,uc),{0,0,-1});auto along=[&](float deg){return unit(perp(rot(axisAngle(uc,deg*DEG),pc),uc),pc);};
    float mine=0;{float sum=.06f,v_=0;for(int k_=0;k_<3;k_++){V3 e=h*(1/R)-kElbowAt[k_];float w=std::exp(-dot(e,e)/(2*.20f*.20f));sum+=w;v_+=w*cfg.elbow[i][k_];}mine=clampf(v_/sum+clampf(habit[i]*TT(81,.6f),-15,25),-70,70);}   // habit: how far out you carry your elbows, seen over the last minutes
    // Which elbow is the likely one? Everything that is known is weighed at once, all the way round the ring: how far a wrist bends (a lot up and down, little to the
    // sides), how far a forearm turns, and where people hold their elbow when their hand is there
    askConf[i]=0;float want=mine;V3 fw{};if(len(fore)>.4f){fw=toChest(unit(fore));V3 q=toChest(W.p-S)-fw*B,nq=perp(q,uc);const float m=len(nq);askConf[i]=sstep(4,12,m)*sstep(3,8,ring);if(m>1e-3f){nq=nq*(1/m);askDeg[i]=std::atan2(dot(cross(pc,nq),uc),dot(pc,nq))/DEG;}
      if(in.hand[i].valid&&!in.hand[i].noLearn&&cfg.wristElbow){const float sure_=std::max(in.hand[i].foreSure,learn[i].on?.9f*sstep(3,25,learn[i].seen):0.f);habit[i]+=(clampf(askDeg[i],-60,60)-habit[i])*std::min(.1f,dt/TT(80,40)*askConf[i]*sure_*(1-sstep(80,130,std::fabs(askDeg[i]))));}
      if(cfg.wristElbow&&ring>.5f){const V3 qc=cross(uc,pc);const float unsure=1-clampf(std::max(in.hand[i].foreSure,learn[i].on?.9f*sstep(3,25,learn[i].seen):0.f),0,1);const float kf=.5f/((sq(TT(20,20))+sq(TT(21,14)*unsure))*DEG*DEG),kd=.5f/((sq(TT(22,13))+sq(TT(21,14)*unsure))*DEG*DEG),kr=TT(23,2.5f),kt=TT(24,1.2f),kp=TT(25,.6f),b0=mine*DEG;
        V3 th{},pn{};const bool palm=a.thumb.x!=0||a.thumb.y!=0||a.thumb.z!=0;if(palm){th=unit(perp(toChest(rot(W.r,a.thumb)),fw));pn=cross(th,fw);}
        // A bent wrist is no reason to throw the elbow about: in front of you it stays within a few hand widths of where it hangs, and only by your head or behind you may it go further
        const float up3=sstep(0,.30f,h.z/R)*(1-sstep(.25f,.75f,h.x/R)),back=1-sstep(0,.25f,h.x/R),tight=(1-up3)*(1-back)*TT(94,10.0f),close_=1-sstep(.55f,.90f,len(h)/R),lo_=TT(90,14),hi_=lerpf(TT(92,24),TT(93,38),close_),mid_=(hi_-lo_)*.5f*DEG,cm=std::cos(mid_),sm=std::sin(mid_),edge=std::cos((hi_+lo_)*.5f*DEG);
        auto cost=[&](float cs_,float sn_){const V3 r=pc*cs_+qc*sn_,e=uc*up_+r*ring,g=(uc*D-e)*(1/B);const float x=dot(g,fw),n=palm?dot(g,pn):0,s_=palm?dot(g,th):0,t2=std::max(0.f,1-x*x),an=std::acos(clampf(x,-1,1)),k2=t2>1e-5f?an*an/t2:1;float c=palm?(n*n*kf+s_*s_*kd)*k2:an*an*(kf+kd)*.5f;if(an>70*DEG)c+=sq((an-70*DEG)*4);
          {const float over=edge-(cs_*cm+sn_*sm);if(over>0)c+=tight*over;}const float cd=cs_*std::cos(b0)+sn_*std::sin(b0);c+=kr*(1-cd);
          if(palm){V3 up2=perp(e*-1.f,g),tp=perp(th,g);float a_=len(up2),b_=len(tp);if(a_>1&&b_>.05f){up2=up2*(1/a_);const float co=dot(up2,tp)/b_,si=dot(cross(up2,tp),g)/b_;const float mu=TT(26,15)*DEG;c+=kt*std::min(1.f,a_/15)*(1-(co*std::cos(mu)+si*std::sin(mu)));}}
          const float pd=cs_*a.wc+sn_*a.ws;return c+(first?0:kp*(1-pd));};
        static const struct Tab{float c[24],s[24];Tab(){for(int k=0;k<24;k++){c[k]=std::cos(k*15*DEG);s[k]=std::sin(k*15*DEG);}}}tab;float v[24];int bi=0;for(int k=0;k<24;k++){v[k]=cost(tab.c[k],tab.s[k]);if(v[k]<v[bi])bi=k;}
        float x0=bi*15*DEG,h_=7.5f*DEG,c1=v[bi];const float l_=v[(bi+23)%24],r_=v[(bi+1)%24],den=l_-2*c1+r_;if(den>1e-6f)x0+=clampf(.5f*(l_-r_)/den,-.5f,.5f)*15*DEG;
        {const float a0=cost(std::cos(x0-h_*.5f),std::sin(x0-h_*.5f)),a1=cost(std::cos(x0),std::sin(x0)),a2=cost(std::cos(x0+h_*.5f),std::sin(x0+h_*.5f)),dn=a0-2*a1+a2;if(dn>1e-6f)x0+=clampf(.5f*(a0-a2)/dn,-1.f,1.f)*h_*.5f;}
        a.wc=std::cos(x0);a.ws=std::sin(x0);want=unwrap(x0,a.ask*DEG)/DEG;if(std::fabs(want)>200)want=wrapPi(want*DEG)/DEG;a.ask=want;}}
    // an elbow that is really seen beats every guess. Only which way it points is used: how long your arm is, is known better
    {const bool on=in.hand[i].valid&&in.hand[i].elbowOk;if(on)a.seenAt=a.trk<=0?toChest(in.hand[i].elbow-S):lerp(a.seenAt,toChest(in.hand[i].elbow-S),first?1.f:damp(.025f,dt));V3 nq=perp(a.seenAt,uc);const float m=len(nq),sure=on?sstep(3,9,m)*sstep(2,7,ring):0.f;a.trk+=(sure-a.trk)*damp(.12f,dt);
      if(a.trk>.01f&&m>1){nq=nq*(1/m);const float dg=std::atan2(dot(cross(pc,nq),uc),dot(pc,nq))/DEG;want+=wrapPi((dg-want)*DEG)/DEG*a.trk;a.wc=std::cos(want*DEG);a.ws=std::sin(want*DEG);a.ask=want;if(sure>.5f)habit[i]+=(clampf(dg-mine+habit[i],-60,60)-habit[i])*std::min(.1f,dt/15);}else if(!on&&a.trk<.01f)a.trk=0;}
    if(in.hand[i].valid&&learn[i].on&&D<R*1.02f&&len(h)>12&&!in.hand[i].noLearn){const V3 el_=S+fromChest(uc*up_+along(mine)*ring);learn[i].step(in.hand[i].ctrl,u,clampf((B*B+D*D-A*A)/(2*B*D),-1,1),unit(S+u*D-el_),dt);}
    // and an elbow cannot be inside your ribs: turn it out along the ring, no further than it takes
    // A wrist can itself be in there (the drawn body is not yours): the part of the forearm next to it is then left alone, or the elbow would thrash about
    float free_=0;if(cfg.solidTorso&&ring>1){const V3 wr_=S+u*D;const float sunk=std::max(0.f,inTorso(wr_,3.6f));auto cost=[&](float dg){V3 e=S+fromChest(uc*up_+along(want+dg)*ring);float m=std::max(inTorso(e,4.5f),std::max(inTorso(lerp(S,e,.62f),4.2f),inTorso(lerp(S,e,.82f),4.2f)));for(float t:{.22f,.45f,.65f})m=std::max(m,inTorso(lerp(e,wr_,t),3.6f)-sunk*(.4f+t));m=std::max(0.f,m-.4f);return m+std::fabs(dg)*.012f;};
      // stay with the way round it already took, unless another one is clearly better
      float best=a.outWant,bc=cost(best);{const float c0=cost(0);if(c0<=.02f||c0<bc){best=0;bc=c0;}}if(bc>.02f){const float from=best;for(int k_=-6;k_<=8;k_++){float g=k_*13.f,q=cost(g)+(std::fabs(g-from)>30?.6f:0);if(q<bc){bc=q;best=g;}}for(float st_=6;st_>.7f;st_*=.5f)for(int sg=0;sg<2;sg++){float g=best+(sg?-st_:st_),q=cost(g);if(q<bc){bc=q;best=g;}}}free_=best;}
    a.outWant=free_;if(first)a.outS={free_,0};a.outS.step(free_,.03f,dt);a.outS.v=clampf(a.outS.v,-700,700);free_=a.outS.x;
    pushed[i]=free_;
    // From where the elbow is to where it belongs. It is carried along with the arm first, so moving your hand costs no lag; only the turn that is left is
    // eased: softly for a hand at rest, at once for a fast one, and never faster than an elbow goes with a hand that slow
    {V3 goal=along(want+free_);const float hv=first?0:len(h-a.lastH)/dt,hw=first?0:len(rotvec(W.r*inv(a.lastR)))/dt;a.lastH=h;a.lastR=W.r;a.go=first?1:std::max(sstep(8,120,hv),sstep(1,8,hw));
      if(first)a.pole=goal;else{V3 cur=unit(perp(rot(fromTo(a.dir,uc),a.pole),uc),goal);float df=std::atan2(dot(cross(cur,goal),uc),dot(cur,goal));if(std::fabs(df)>150*DEG&&df*a.turn<0)df-=std::copysign(2*PI,df);
        const float cap=std::min((70+.8f*hv+4*hw),350.f+hv)/std::max(ring,5.f);Spring1 sp{0,a.turn};float m=sp.step(df,lerpf(.05f,.015f,a.go)*lerpf(6,1,sstep(4,20,len(h))),dt);a.turn=clampf(sp.v,-cap,cap);m=clampf(m,-cap*dt,cap*dt);a.pole=unit(perp(rot(axisAngle(uc,m),cur),uc),goal);}
      a.dir=uc;}
    const V3 pole=fromChest(a.pole);V3 n=unit(perp(pole,u),{0,0,-1});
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
    float deg=a.prevLo/DEG*pronSign(i);float ex=.55f*std::max(0.f,deg-80)-.55f*std::max(0.f,-70-deg);a.extra+=clampf((clampf(ex,-15,25)-a.extra)*damp(.08f,dt),-200*dt,200*dt);
  }
  float pronSign(int i)const{ // twist sign that turns the thumb inwards, measured on this skeleton
    const Arm&a=arm[i];V3 ax=unit(refF[a.hand].p-refF[a.lo].p);V3 bone=rot(refF[a.lo].r,a.axLo);return (dot(ax,bone)>0?1.f:-1.f)*(i==1?1.f:-1.f);}
};
}
