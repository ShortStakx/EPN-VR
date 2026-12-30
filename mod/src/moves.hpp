// The gun as a solid thing, the weight of the grapple, the board under your feet, and flips on one thumb.
// Pure logic, no engine calls: the plugin hands in what it measured and applies what comes out.
#pragma once
#include "physics.hpp"
#include <algorithm>
namespace vr {
// ---------------------------------------------------------------- the gun hits things
// A few balls along the gun, held by your hand. Whatever one of them meets pushes it out: the gun turns about your grip first, and slides back in your
// hand only for what turning cannot solve. Bullets follow the real barrel, so a gun shoved aside by a door frame shoots aside too.
struct GunPoint{V3 at;float r=2;bool on=false;HitInfo hit;V3 v,was;bool had=false;};      // at: from the grip, barrel = X, up = Z, cm
struct GunBody{
  static constexpr int N=4;GunPoint pt[N];int count=0;Q turn;V3 slide;bool touch=false,rest=false;float knock=0;int sweeps=0;
  void reset(){turn=Q{};slide={};touch=rest=false;for(auto&p:pt){p.on=p.had=false;}}
  // barrel: grip to muzzle. up: how far the bore sits above the grip. stock: grip to butt. mag: how far the magazine hangs down, and how far ahead
  void shape(float barrel,float up,float stock,float magDown,float magFwd){count=0;auto add=[&](V3 a,float r){if(count<N){pt[count]=GunPoint{};pt[count].at=a;pt[count].r=r;count++;}};barrel=std::max(barrel,8.f);add({barrel,0,up},1.7f);if(barrel>26)add({barrel*.55f,0,up*.75f},2.4f);if(magDown>9)add({magFwd,0,-magDown},2.f);if(stock>8)add({-stock,0,up*.4f},2.6f);}
  // grip: where the hand holds it (already kept out of walls), aim: barrel = X. Everything in one space. light(comp): true for things the gun can just push along
  void step(V3&grip,Q&aim,const SweepFn&sweep,float dt,const std::function<bool(HitInfo&,V3)>&light={}){
    sweeps=0;knock=0;const Q A=aim;const V3 P=grip;turn=slerp(turn,Q{},damp(.030f,dt));slide=lerp(slide,{},damp(.030f,dt));if(len(rotvec(turn))<1e-4f)turn=Q{};if(len(slide)<.01f)slide={};
    bool any=false,held=false;Q t{};V3 s{};bool on[N]={};
    for(int it=0;it<3;it++){bool moved=false;Q R=norm(t*A);V3 p=P+s;
      for(int i=0;i<count;i++){auto&g=pt[i];V3 arm=rot(R,g.at),q=p+arm;HitInfo h;sweeps++;if(!sweep(p,q,g.r,h)||h.inside)continue;V3 miss=h.at-q;float deep=dot(miss,h.n);if(deep<=.02f)continue;if(!on[i]&&light&&light(h,q)){on[i]=false;continue;}
        on[i]=true;g.hit=h;any=moved=true;V3 push=h.n*(deep+.05f);const float L2=std::max(dot(arm,arm),25.f);V3 along=arm*(dot(push,arm)/L2),across=push-along;
        // across the gun: turn it. Along the gun: slide it back. A short gun turns less easily than a long one
        const float ease=clampf(std::sqrt(L2)/30,.35f,.92f);V3 w=cross(arm,across)*(ease/L2);t=norm(fromRotvec(w)*t);s+=along+across*(1-ease);
        if(h.n.z>.75f&&g.at.x>10)held=true;R=norm(t*A);p=P+s;}
      if(!moved)break;}
    V3 e=rotvec(t);if(len(e)>58*DEG)t=fromRotvec(clampLen(e,58*DEG));s=clampLen(s,55);
    if(any){ // meeting something is immediate, coming off it is quick but not a snap
      turn=len(rotvec(t))>=len(rotvec(turn))*.98f?t:slerp(turn,t,damp(.018f,dt));slide=len(s)>=len(slide)?s:lerp(slide,s,damp(.018f,dt));}
    aim=norm(turn*A);grip=P+slide;
    for(int i=0;i<count;i++){auto&g=pt[i];V3 w=P+rot(A,g.at);V3 v=g.had?(w-g.was)*(1/std::max(dt,.002f)):V3{};g.v=len(v)<2500?v:V3{};g.was=w;g.had=true;if(on[i]&&!g.on)knock=std::max(knock,-dot(g.v,g.hit.n));g.on=on[i];}
    touch=any;rest=held;}
};
// ---------------------------------------------------------------- the grapple has to move a person
// The game's pull is a straight line at full speed. This puts a body on the end of it: the rope goes tight, you hang on it for a tenth of a second,
// then it hauls you off your feet. Turning takes effort, you sag a little on a long pull, and letting go throws you.
struct Haul{
  float pull=.55f;/* how much of the game's own pull is left: the rest you do with your arm */float seen=0;bool sets=false,ready=false;
  float t=-1,peak=0;V3 last;bool caught=false,launched=false,thrown=false;float tension=0;V3 lean;   // caught/launched/thrown: true for one frame. lean: which way and how hard your arm is being pulled
  static constexpr float kSlack=.09f,kSurge=.42f,kDrag=1700;   // up to kDrag cm/s the rope always pulls fully, or it could not lift you
  V3 step(bool on,V3 v,V3 dir,float dist,float amount,float dt){caught=launched=thrown=false;amount=clampf(amount,0,2);
    if(!on){if(t>=0){if(amount>0&&t>kSlack&&len(v)>500){thrown=true;float s=len(v);v+=unit(v)*std::min(420.f,s*.07f)*amount;v.z+=260*amount;}t=-1;}tension+=(0-tension)*damp(.10f,dt);lean=lean*(1-damp(.09f,dt));last=v;ready=true;return v;}
    if(t<0){t=0;peak=len(v);if(!ready)last=v;caught=true;seen=0;sets=false;}const float was=t;t+=dt;dir=unit(dir,unit(v));if(was<kSlack&&t>=kSlack)launched=true;
    if(amount>0){
      // the game may add to your speed or set it outright; both arrive here as "how much it changed since last time"
      V3 dv=v-last;const float k=std::min(1.f,amount);{const float had=dot(last,dir),raw=dot(dv,dir);seen=std::max(seen,had+raw);if(raw>250)sets=true;if(raw>0){float d=raw,slow=std::max(0.f,std::min(d,kDrag-had));d=slow+(d-slow)*pull;if(sets)d=std::max(0.f,std::min(d,std::max(kDrag,seen*pull)-had));dv+=dir*(d-raw);}}
      if(t<kSlack)v=last+dv*lerpf(1,1-std::exp(-dt/.08f),k);                                             // weight comes onto the rope: the pull takes hold slowly
      else{float d=dot(dv,dir);if(d<0)dv+=dir*(std::max(d,-900.f*dt)-d)*k;v=last+dv;          // speed you were given is not taken straight back
        if(t<kSlack+kSurge){float u=(t-kSlack)/kSurge;v+=dir*(6500*(1-u)*(1-u)*pull*amount*dt);}              // and then it wins
        else if(dist>900)v.z-=240*amount*dt;}
      // a body keeps going the way it was going: the direction may only turn so fast, but never so slowly that the game lets go of the rope
      float a=len(last),b=len(v);if(a>300&&b>300){V3 ua=last*(1/a),ub=v*(1/b);float c=clampf(dot(ua,ub),-1,1),an=std::acos(c),mx=(5.2f/std::max(.25f,amount))*dt;if(an>mx&&an<2.6f){V3 ax=unit(cross(ua,ub),{0,0,1});V3 u=rot(axisAngle(ax,mx),ua);if(dot(u,dir)>.80f)v=u*b;}}}
    float want=t<kSlack?.45f:clampf(1-(t-kSlack)/1.1f,0,1)*.55f+.45f;tension+=(want-tension)*damp(t<kSlack?.02f:.06f,dt);lean=lerp(lean,dir*tension,damp(.035f,dt));last=v;return v;}
};
// ---------------------------------------------------------------- as fast as with a mouse
// On a desktop you hold a key all the way down and swing the view with a mouse: every turn keeps its speed. A thumb is never quite at the edge of a
// stick and a head turns slowly, so the same move loses speed in VR. This gives back what the controls cost, and nothing the game would not allow:
// in the air and on the board your speed follows where you push, top speed comes sooner, and a launch is not eaten by the air right after it.
struct Flow{
  static constexpr float kBoardTop=5400,kAirTop=3900;float guard=0;V3 last;bool had=false;
  void launched(){guard=2.2f;}
  // v: velocity. want: where you push, world axes, 0 to 1 long
  V3 step(V3 v,V3 want,bool air,bool board,float amount,float dt){amount=clampf(amount,0,2);V3 was=last;const bool h=had;last=v;had=true;guard=std::max(0.f,guard-dt);if(amount<=0||(!air&&!board)){if(!air)guard=0;return v;}
    want.z=0;float m=len(want);V3 f{v.x,v.y,0};float s=len(f);
    if(guard>0&&h){float a=std::hypot(was.x,was.y);if(a>1500&&s>300&&s<a&&s>a*.80f&&dot(f,V3{was.x,was.y,0})/(s*a)>.985f){float k=std::max(s,a-500*dt)/s;f=f*k;s*=k;}}   // air may not take a launch away. A wall may: that is a big loss at once, or a turn
    if(m>.30f){V3 d=want*(1/m);if(s>500){float an=wrapPi(std::atan2(d.y,d.x)-std::atan2(f.y,f.x)),mx=(board?2.3f:1.7f)*amount*std::min(1.f,m)*dt;if(std::fabs(an)<125*DEG)f=rot(yawQ(clampf(an,-mx,mx)),f);}
      float al=dot(f,d),top=board?kBoardTop:kAirTop;if(al<top)f+=d*std::min(top-al,(board?2600.f:1500.f)*amount*std::min(1.f,m)*dt);}
    v.x=f.x;v.y=f.y;last=v;return v;}
  // a stick pushed most of the way counts as all the way
  static float full(float x,float y){float m=std::hypot(x,y);return m<.12f?1.f:clampf(1/m,1.f,m>.62f?1.7f:lerpf(1,1/.62f,sstep(.35f,.62f,m)));}
};
// ---------------------------------------------------------------- one grip, two jobs
// The left grip takes hold of things, and throws the grapple when there is nothing to hold. Which of the two is settled the moment you squeeze.
struct GripRole{enum R{Open,Rope,Hold}r=Open;float free_=0;
  R step(bool down,bool near_,bool roped,float dt){if(!down){r=Open;free_=0;return r;}if(r==Open)r=near_?Hold:Rope;else if(r==Rope){free_=roped?0:free_+dt;if(near_&&free_>.12f)r=Hold;}return r;}};   // still squeezing when the rope has brought you to a ledge: you catch it
// ---------------------------------------------------------------- pull on the rope to launch yourself
// Speed for distance: every centimetre you haul in while the rope is tight throws you further along it. Fast pulls count more, and each new pull on the
// same rope is worth less, so one good heave beats pumping your arm.
struct Yank{
  V3 last;bool init=false,on=false,ended=false;float v=0,travel=0,gave=0,total=0,taut=0;int strokes=0;
  static constexpr float kStart=95,kStroke=6200,kRope=11000;   // the game runs at 20 m/s, boards at 40 to 55 and ropes at 40: a pull has to be worth more than that to be worth doing
  // hand: relative to your head, world axes. dir: from you to the hook. returns the speed to add this frame
  V3 step(bool roped,V3 hand,V3 dir,float dist,float amount,float dt){ended=false;if(!roped||amount<=0||!init||len(hand-last)>30){bool was=on;*this=Yank{};last=hand;init=true;ended=was;return{};}
    float sp=-dot(hand-last,unit(dir))/dt;last=hand;v+=(sp-v)*damp(.016f,dt);taut+=dt;
    if(!on){travel=v>40?travel+std::max(0.f,sp)*dt:0;if(taut>.05f&&v>kStart&&travel>3&&dist>250){on=true;gave=0;strokes++;}else return{};}
    if(v<kStart*.45f||gave>=kStroke*amount||dist<200){on=false;ended=true;travel=0;return{};}
    float g=155*clampf(v/260,.55f,1.4f)*std::pow(.72f,(float)(strokes-1))*amount,add=std::max(0.f,sp)*dt*g;add=std::min(add,std::min(kStroke*amount-gave,kRope*amount-total));if(add<=0)return{};gave+=add;total+=add;return unit(unit(dir)+V3{0,0,.16f})*add;}
};
// ---------------------------------------------------------------- holsters
// Small guns sit on your hips, long guns over your shoulders, and every gun keeps its place: reach for it and squeeze.
struct Holsters{
  enum Place{HipR,HipL,BackR,BackL,Places};int gun[Places]={-1,-1,-1,-1};int near_=-1;bool was[2]={false,false};
  static constexpr const char*kName[Places]={"right hip","left hip","right shoulder","left shoulder"};
  void assign(const bool*small,const bool*there,int n){for(int&g:gun)g=-1;static const int A[4]={HipR,HipL,BackR,BackL},B[4]={BackR,BackL,HipR,HipL};for(int i=0;i<n;i++)if(there[i])for(int k=0;k<4;k++){int p=small[i]?A[k]:B[k];if(gun[p]<0){gun[p]=i;break;}}}
  static V3 hip(V3 pelvis,float yaw,int side){return pelvis+rot(yawQ(yaw),{3,side?19.f:-19.f,-3});}
  // the right hand at the hips. returns the place a gun was drawn from, or -1
  int step(V3 hand,bool ok,bool grip,V3 pelvis,float yaw,int held,float r,bool&enter){enter=false;int n=-1;float best=1e9f;if(ok)for(int p=HipR;p<=HipL;p++){if(gun[p]<0||gun[p]==held)continue;V3 h=hip(pelvis,yaw,p==HipR);V3 d=hand-h;d.z*=.7f;float l=len(d);if(l<r*(near_==p?1.25f:1.f)&&l<best){best=l;n=p;}}
    enter=n>=0&&n!=near_&&!grip;near_=n;bool press=grip&&!was[1];was[1]=grip;return press&&n>=0?n:-1;}
};
// ---------------------------------------------------------------- the hoverboard
// Its real shape (read from the model): the flat deck runs from x -32 to 121 and is 21.7 high, the tail fin sits behind it, 61 wide.
struct Deck{
  static constexpr float kMid=44,kTop=21.7f,kHover=7;bool on=false;float w=0;V3 fwd{1,0,0},up{0,0,1};V3 at;T board;V3 foot[2];Q footR[2];float size=.68f;
  // under: point on the ground straight below you. n: its normal. vel: how you move. face: where your head looks. hips: the pelvis, all in player space
  void step(bool riding,V3 under,V3 n,V3 vel,float face,V3 hips,float dt){
    if(riding&&!on){on=true;V3 f{vel.x,vel.y,0};fwd=len(f)>120?unit(f):V3{std::cos(face),std::sin(face),0};up=n;at={hips.x,hips.y,under.z};}if(!riding)on=false;w+=clampf((riding?1.f:0.f)-w,-dt/.16f,dt/.12f);if(w<=0)return;
    if(riding){V3 f{vel.x,vel.y,0};float s=len(f);if(s>150){V3 d=f*(1/s);float an=wrapPi(std::atan2(d.y,d.x)-std::atan2(fwd.y,fwd.x));an*=damp(lerpf(.22f,.07f,clampf(s/1500,0,1)),dt);fwd=rot(yawQ(an),fwd);}
      if(n.z>.35f)up=unit(lerp(up,n,damp(.07f,dt)));at.x+=(hips.x-at.x)*damp(.05f,dt);at.y+=(hips.y-at.y)*damp(.05f,dt);at.z+=(under.z-at.z)*damp(.03f,dt);if(std::fabs(under.z-at.z)>60)at.z=under.z;}
    Q R=basisXZ(unit(perp(fwd,up),fwd),up);board={R,at+up*kHover-rot(R,{kMid*size,0,0}),size};
    // left foot forward, both across the board, a little open, knees free to bend. Never wider than the deck
    const float st=std::min(25.f,(121+32)*size*.5f-13);for(int i=0;i<2;i++){float x=i?-st:st;foot[i]=at+up*kHover+rot(R,{x,i?1.5f:-1.f,kTop*size});footR[i]=norm(R*yawQ((i?88.f:62.f)*DEG));}}
  float bodyYaw()const{return std::atan2(fwd.y,fwd.x)+52*DEG;}
};
// ---------------------------------------------------------------- flips with one thumb
// A and the right stick sit under the same thumb, so "hold A and push the stick" could never work. In the air the stick does both jobs:
// a flick changes gun, holding it turns you over for as long as you hold it.
struct StickFlip{double at=-9;int dir=0,flick=0;bool turning=false,armed=false;static constexpr double kHold=.17;
  // y: right stick, -1 to 1. returns -1, 0, 1. flick is set for one call when it was only a tap
  int step(float y,bool air,double t){flick=0;int want=y>.62f?1:y<-.62f?-1:0;if(!air&&!dir){turning=armed=false;return 0;}if(std::fabs(y)<.35f)armed=true;if(!armed)return 0;/* a stick already pushed when you jumped means something else */
    if(want&&want!=dir){dir=want;at=t;turning=false;}if(std::fabs(y)<.35f&&dir){if(!turning)flick=dir;dir=0;turning=false;return 0;}
    if(!air){if(!turning&&dir)flick=dir;dir=0;turning=false;return 0;}if(dir&&t-at>=kHold)turning=true;return turning?dir:0;}
};
}
