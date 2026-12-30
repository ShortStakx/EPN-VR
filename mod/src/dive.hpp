// Being there: a body measured from yours, instruments you wear, a board you lean, things you throw, enemies you can push. Pure logic, no engine calls.
#pragma once
#include "senses.hpp"
#include "rig.hpp"
#include <string>
#include <vector>
#include <cstdint>
namespace vr {
// ---------------------------------------------------------------- measuring you. Arms straight out to the sides with both grips held, then straight ahead.
struct Fit{
  enum St{Idle,Tee,Ahead};St st=Idle;float hold=0,wait=0,span=0,reach=0,width=0,cool=0;V3 last[2];int n=0;
  struct Out{bool started=false,tick=false,half=false,done=false,failed=false;};
  float arm=0,shoulder=0,height=0;   // results, cm: shoulder joint to wrist, joint to joint, floor to top of the head
  // palm: how far the middle of your palm is from the wrist
  Out step(const V3*h,bool ok,const bool*grip,V3 head,Q headQ,float palm,float dt){Out o;cool-=dt;if(!ok){st=Idle;hold=0;return o;}Q y=yawQ(-headingYaw(headQ));V3 a=rot(y,h[0]-head),b=rot(y,h[1]-head);float v=std::max(len(h[0]-last[0]),len(h[1]-last[1]))/dt;last[0]=h[0];last[1]=h[1];const bool level=std::fabs(a.z-b.z)<14&&a.z<4&&a.z>-46&&b.z<4&&b.z>-46,sq=grip[0]&&grip[1];
    if(st==Idle||st==Tee){bool tee=sq&&level&&v<18&&a.y<-52&&b.y>52&&std::fabs(a.x)<28&&std::fabs(b.x)<28&&cool<=0;if(!tee){if(st==Tee)st=Idle;hold=0;n=0;span=0;return o;}if(st==Idle){st=Tee;o.started=true;}int k=(int)(hold/.3f);hold+=dt;span+=len(h[1]-h[0]);n++;o.tick=(int)(hold/.3f)!=k;if(hold>=1.5f){span/=n;st=Ahead;hold=wait=0;n=0;reach=width=0;o.half=true;}return o;}
    wait+=dt;if(wait>12){st=Idle;cool=2;o.failed=true;return o;}bool fwd=level&&v<18&&a.x>40&&b.x>40&&b.y-a.y>12&&b.y-a.y<72;if(!fwd){hold=0;n=0;reach=width=0;return o;}int k=(int)(hold/.3f);hold+=dt;n++;reach+=(a.x+b.x)*.5f;width+=b.y-a.y;o.tick=(int)(hold/.3f)!=k;if(hold<1.2f)return o;
    reach/=n;width/=n;st=Idle;hold=0;n=0;cool=2;float w=clampf(width,29,46),a1=(span-w)*.5f-palm,a2=reach+7-palm;   // the shoulder sits about 7 cm behind the eyes
    if(span<110||span>215||std::fabs(a1-a2)>16){o.failed=true;return o;}arm=clampf(a1*.65f+a2*.35f,38,74);shoulder=w;height=clampf(span+17,135,215);/* your span to the fingertips is close to your height */o.done=true;return o;}
};
// Your own elbows. The headset cannot see them, but with a straight wrist your hand points exactly away from your elbow. So: straight arms first, to learn
// how the controllers sit in your hands, then three easy poses with straight wrists. Any pose you skip simply keeps the general rule.
struct Elbows{
  static constexpr int N=3;int at=-1;float hold=0,wait=0;V3 last[2];double sum[2]={0,0},wt[2]={0,0};float deg[2][N]={};bool got[N]={};V3 fore[2];bool foreOk=false;
  static const char*title(int i){static const char*const n[N]={"ELBOWS AT YOUR SIDES","FISTS TOGETHER AT YOUR CHEST","HANDS UP BESIDE YOUR HEAD"};return n[i];}
  // both arms straight out: the line between the hands is the line of both forearms. aim: how each controller is turned
  void straight(const V3*hand,const Q*aim){V3 d=unit(hand[1]-hand[0]);V3 l=rot(inv(aim[0]),d*-1.f),r=rot(inv(aim[1]),d);fore[0]=foreOk?unit(lerp(fore[0],l,.12f)):l;fore[1]=foreOk?unit(lerp(fore[1],r,.12f)):r;foreOk=true;}
  void begin(){V3 a=fore[0],b=fore[1];bool k=foreOk;*this=Elbows{};fore[0]=a;fore[1]=b;foreOk=k;if(k)at=0;}
  static bool pose(int i,V3 a,V3 b){auto side=[](V3 v,float s,float lo,float hi){return v.y*s>lo&&v.y*s<hi;};if(i==0)return side(a,-1,8,44)&&side(b,1,8,44)&&a.x>16&&b.x>16&&a.x<58&&b.x<58&&a.z<-30&&b.z<-30&&a.z>-70&&b.z>-70;
    if(i==1)return len(a-b)<26&&a.x>8&&b.x>8&&a.x<48&&b.x<48&&a.z<-10&&a.z>-52&&b.z<-10&&b.z>-52;return side(a,-1,16,66)&&side(b,1,16,66)&&a.z>-26&&b.z>-26&&a.z<45&&b.z<45&&a.x<46&&b.x<46;}
  struct Out{bool tick=false,next=false,done=false;};
  // ask, conf: what the solver reads from the wrists right now
  Out step(const V3*h,bool ok,V3 head,Q headQ,const float*ask,const float*conf,float dt){Out o;if(at<0)return o;if(!ok){at=-1;return o;}Q y=yawQ(-headingYaw(headQ));V3 a=rot(y,h[0]-head),b=rot(y,h[1]-head);float v=std::max(len(h[0]-last[0]),len(h[1]-last[1]))/dt;last[0]=h[0];last[1]=h[1];wait+=dt;
    if(pose(at,a,b)&&v<16){int k=(int)(hold/.3f);hold+=dt;o.tick=(int)(hold/.3f)!=k;if(hold>.45f)for(int i=0;i<2;i++){sum[i]+=ask[i]*conf[i];wt[i]+=conf[i];}
      if(hold>=1.35f){got[at]=true;for(int i=0;i<2;i++)deg[i][at]=wt[i]>10?clampf((float)(sum[i]/wt[i]),-60,60):0;o.next=true;}}
    else{hold=0;sum[0]=sum[1]=wt[0]=wt[1]=0;if(wait>8){at=-1;o.done=true;return o;}}   // not interested: keep what there is
    if(o.next){hold=wait=0;sum[0]=sum[1]=wt[0]=wt[1]=0;if(++at>=N){at=-1;o.done=true;}}return o;}
};
// how much each part of the game's body has to change. 1 = as it is. The legs make up the difference so your eyes stay where the game puts them
struct Shape{float arm=1,width=1,torso=1,leg=1;bool same()const{return std::fabs(arm-1)+std::fabs(width-1)+std::fabs(torso-1)<.004f;}};
struct ScaleSet{std::vector<std::pair<int,float>> v;void apply(std::vector<T>&loc)const{for(auto&x:v)if(x.first<(int)loc.size())loc[x.first].p=loc[x.first].p*x.second;}};
inline ScaleSet shapeBody(Skeleton&sk,float armCm,float widthCm,float heightCm,Shape&out){out=Shape{};ScaleSet s;auto f=[&](const std::string&n){return sk.find(n);};int up[2]={f("upperarm_l"),f("upperarm_r")},lo[2]={f("lowerarm_l"),f("lowerarm_r")},ha[2]={f("hand_l"),f("hand_r")},pe=f("pelvis"),he=f("head"),th=f("thigh_l"),ft=f("foot_l");if(up[0]<0||up[1]<0||lo[1]<0||ha[1]<0||pe<0||he<0||th<0||ft<0)return s;auto&C=sk.refCS;
  float A=len(C[lo[1]].p-C[up[1]].p)+len(C[ha[1]].p-C[lo[1]].p),W=len(C[up[1]].p-C[up[0]].p),torso=C[he].p.z-C[pe].p.z,leg=C[pe].p.z-C[ft].p.z,H=C[he].p.z+20;if(A<10||W<10||torso<10||leg<10)return s;
  if(armCm>0)out.arm=clampf(armCm/A,.82f,1.22f);if(widthCm>0){V3 cl=C[f("clavicle_r")<0?up[1]:f("clavicle_r")].p,cr=C[f("clavicle_l")<0?up[0]:f("clavicle_l")].p;float root=len(cl-cr);out.width=W-root>4?clampf((widthCm-root)/(W-root),.75f,1.3f):1;}if(heightCm>0)out.torso=clampf(heightCm/H,.88f,1.12f);out.leg=clampf((leg+torso*(1-out.torso))/leg,.86f,1.14f);
  auto under=[&](int b,int a){while(b>=0){if(b==a)return true;b=sk.parent[b];}return false;};
  for(size_t i=0;i<sk.name.size();i++){const auto&n=sk.name[i];int b=(int)i;float k=1;auto is=[&](const char*q){return n.rfind(q,0)==0;};
    if(is("lowerarm")||is("hand_l")||is("hand_r")||is("upperarm_twist"))k=out.arm;else if(b==up[0]||b==up[1])k=out.width;else if(is("spine_")||is("neck_")||b==he)k=out.torso;else if(b==pe||is("calf")||is("foot_")||is("thigh_twist"))k=out.leg;
    if((is("hand_")&&b!=ha[0]&&b!=ha[1])||is("ik_"))k=1;if(std::fabs(k-1)>.001f&&(b==pe||under(b,pe)))s.v.push_back({b,k});}
  s.apply(sk.ref);sk.build();return s;}

// ---------------------------------------------------------------- drawing: small screens made of plain rectangles, so nothing has to be loaded
struct Box{float x,y,w,h;uint32_t c;std::string s;const wchar_t*pic=nullptr;bool keep=false;};   // 0xRRGGBB. s: words instead of a box, h is then the size of one dot of a letter. pic: one of the game's own pictures, keep: in its own proportions
inline const uint8_t* glyph(char c){static const uint8_t D[10][7]={{14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},{31,2,4,2,1,17,14},{2,6,10,18,31,2,2},{31,16,30,1,1,17,14},{6,8,16,30,17,17,14},{31,1,2,4,8,8,8},{14,17,17,14,17,17,14},{14,17,17,15,1,2,12}};
  static const uint8_t A[26][7]={{14,17,17,31,17,17,17},{30,17,17,30,17,17,30},{14,17,16,16,16,17,14},{28,18,17,17,17,18,28},{31,16,16,30,16,16,31},{31,16,16,30,16,16,16},{14,17,16,23,17,17,15},{17,17,17,31,17,17,17},{14,4,4,4,4,4,14},{7,2,2,2,2,18,12},{17,18,20,24,20,18,17},{16,16,16,16,16,16,31},{17,27,21,21,17,17,17},{17,17,25,21,19,17,17},{14,17,17,17,17,17,14},{30,17,17,30,16,16,16},{14,17,17,17,21,18,13},{30,17,17,30,20,18,17},{15,16,16,14,1,1,30},{31,4,4,4,4,4,4},{17,17,17,17,17,17,14},{17,17,17,17,17,10,4},{17,17,17,21,21,21,10},{17,17,10,4,10,17,17},{17,17,17,10,4,4,4},{31,1,2,4,8,16,31}};
  static const uint8_t dash[7]={0,0,0,31,0,0,0},slash[7]={1,1,2,4,8,16,16},dot[7]={0,0,0,0,0,12,12},none[7]={};if(c>='0'&&c<='9')return D[c-'0'];if(c>='a'&&c<='z')c-=32;if(c>='A'&&c<='Z')return A[c-'A'];if(c=='-')return dash;if(c=='/')return slash;if(c=='.')return dot;return none;}
inline float textW(const std::string&s,float px){return s.empty()?0:(s.size()*6-1)*px;}
inline void text(std::vector<Box>&o,float x,float y,float px,const std::string&s,uint32_t c){if(!s.empty())o.push_back({x,y,0,px,c,s});}
// letters made of boxes, for when the game's font cannot be had
inline void letters(std::vector<Box>&o,const Box&t){float x=t.x,px=t.h;for(char ch:t.s){const uint8_t*g=glyph(ch);for(int r=0;r<7;r++)for(int i=0;i<5;){if(!(g[r]>>(4-i)&1)){i++;continue;}int j=i;while(j<5&&(g[r]>>(4-j)&1))j++;o.push_back({x+i*px,t.y+r*px,(j-i)*px,px,t.c});i=j;}x+=6*px;}}
constexpr uint32_t cInk=0x1d1d1d,cLine=0x484848,cText=0xffffff,cDim=0xa8a8a8,cWarm=0xffb03a,cHurt=0xff4a3a,cGood=0xffffff;   // the colours of the game's own menus
struct WristInfo{int hearts=0,maxHearts=0,mag=-1,magMax=0,spare=0;std::string power;const wchar_t*gun=nullptr,*powerPic=nullptr;bool operator==(const WristInfo&b)const{return hearts==b.hearts&&maxHearts==b.maxHearts&&mag==b.mag&&magMax==b.magMax&&spare==b.spare&&power==b.power&&gun==b.gun&&powerPic==b.powerPic;}};
constexpr int kWristW=384,kWristH=192;
// pictures from the game's own HUD
#define EPN_HUD(f,n) L"Texture2D /Game/UI/AdamHUD/" f n L"." n
constexpr const wchar_t*kHeartFull=L"Texture2D /Game/pixel_art_gui/widgets/templates/hearts/whitehealth.whitehealth",*kHeartIcon=L"Texture2D /Game/pixel_art_gui/widgets/templates/hearts/HealthIcon.HealthIcon";
inline const wchar_t*gunPic(const std::string&c){static const struct{const char*k;const wchar_t*p;}M[]={{"Handgun",EPN_HUD(L"Inventory/Iconsv2/",L"PistolIcon")},{"SMG",EPN_HUD(L"Inventory/Iconsv2/",L"SMGIcon")},{"Shotgun",EPN_HUD(L"Inventory/Iconsv2/",L"ShotgunIcon")},{"Sniper",EPN_HUD(L"Inventory/Iconsv2/",L"SniperIcon")},{"_RL",EPN_HUD(L"Inventory/Iconsv2/",L"RPGIcon")},{"_GL",EPN_HUD(L"Inventory/Iconsv2/",L"RPGIcon")},{"_AR",EPN_HUD(L"Inventory/Iconsv2/",L"AssaultRifleIcon")}};for(auto&m:M)if(c.find(m.k)!=std::string::npos)return m.p;return nullptr;}
inline const wchar_t*powerPic(int p){return p==6?EPN_HUD(L"Inventory/Iconsv2/",L"FlamePowerIcon"):p==9?EPN_HUD(L"Inventory/Iconsv2/",L"TornadoLiftIcon"):p==11?EPN_HUD(L"Inventory/Iconsv2/",L"nade"):nullptr;}
#undef EPN_HUD
// only for when the game's HUD itself cannot be put on the arm
inline std::vector<Box> drawWrist(const WristInfo&w){std::vector<Box> o;o.push_back({0,0,(float)kWristW,(float)kWristH,cInk});auto pic=[&](float x,float y,float W,float H,const wchar_t*p){Box b{x,y,W,H,cText};b.pic=p;b.keep=true;o.push_back(b);};
  pic(12,12,36,36,kHeartIcon);int n=std::clamp(w.maxHearts,0,24);if(n>0){float W=std::min(40.f,(kWristW-68.f)/n);for(int i=0;i<n;i++){pic(56+i*W,12,W-6,36,kHeartFull);if(i>=w.hearts)o.back().c=cLine;}}
  if(w.gun)pic(12,64,120,64,w.gun);if(w.mag>=0){std::string a=std::to_string(std::min(w.mag,999));text(o,148,60,10,a,w.mag==0?cHurt:w.magMax>0&&w.mag*4<=w.magMax?cWarm:cText);std::string b=std::to_string(std::min(std::max(0,w.spare),9999));text(o,kWristW-12-textW(b,3.5f),105.5f-7,3.5f,b,cDim);}
  if(w.powerPic)pic(12,140,44,44,w.powerPic);if(!w.power.empty())text(o,w.powerPic?68:12,152,std::min(4.f,(kWristW-(w.powerPic?80:24))/std::max(1.f,w.power.size()*6.f-1)),w.power,cText);return o;}
constexpr int kMagW=128,kMagH=64;
inline std::vector<Box> drawCount(int n,int full,bool ready){std::vector<Box> o;o.push_back({0,0,(float)kMagW,(float)kMagH,cInk});std::string s=std::to_string(std::clamp(n,0,999));text(o,(kMagW-textW(s,6))/2,8,6,s,n==0?cHurt:full>0&&n*4<=full?cWarm:cText);float f=full>0?clampf((float)n/full,0,1):0;o.push_back({8,56,(float)kMagW-16,4,cLine});if(f>0)o.push_back({8,56,(kMagW-16)*f,4,ready?cGood:cWarm});return o;}
constexpr int kMsgW=512,kMsgH=128;
inline std::vector<Box> drawMessage(const std::string&a,const std::string&b,float bar){std::vector<Box> o;o.push_back({0,0,(float)kMsgW,(float)kMsgH,cInk});float p1=std::min(6.f,(kMsgW-24)/std::max(1.f,a.size()*6.f-1)),p2=std::min(3.f,(kMsgW-24)/std::max(1.f,b.size()*6.f-1));text(o,(kMsgW-textW(a,p1))/2,18,p1,a,cText);text(o,(kMsgW-textW(b,p2))/2,76,p2,b,cDim);o.push_back({24,112,(float)kMsgW-48,5,cLine});if(bar>0)o.push_back({24,112,(kMsgW-48)*clampf(bar,0,1),5,cGood});return o;}
static const char*const kPowerName[]={"","SLOW TIME","HEAL","QUAD DAMAGE","AMMO","BUBBLE SHIELD","FIRE BURST","FORCE PUSH","METEORS","LIFT","SHOCK","GRENADE","MINE","CLOAK","TURRET","FULTON","GOO","LAUNCHER"};
inline bool thrown(int p){return p==6||p==8||p==9||p==10||p==11||p==12||(p>=14&&p<=17);}   // powers that leave your hand in a direction

// ---------------------------------------------------------------- the board: your weight steers it
// The game's rope stays until it breaks or you jump. Held instead: letting go of the grip ends it, through the game's own stop. true: stop it now
struct GrappleHold{double down=-9;int up=0;bool on=false,mine=false;bool step(bool btn,bool roped,double t){if(btn){down=t;up=0;}else up=std::min(up+1,100);if(roped&&!on)mine=t-down<1.5;/* only a rope you threw. It can catch a moment after you let go */on=roped;if(roped&&mine&&up>=2){mine=false;return true;}return false;}};
// Hold to ride, whichever way the game's own setting has the button. As a toggle (its default) a press puts you on and the next one takes you off; as a hold
// it lets go of the board when the button comes up. So: press for as long as you hold, and press once more if you are still on it after letting go
struct HoldRide{double since=-9,on=-9,gap=-9,tap=-9;bool was=false,mine=false,had=false;
  bool step(bool held,bool riding,double t){if(held!=was){was=held;since=t;if(held){mine=true;gap=tap=-9;had=riding;}}
    if(held){if(had){if(riding)return false;had=false;since=t;}   // already on it: a press now would take you off
      if(riding)on=t;else if(t-since>.5&&t-on>.5&&t-gap>.6)gap=t;return t-gap>=.08;}   // thrown off, or it did not take: again
    if(!riding){if(t-since>.5)mine=false;}else if(mine&&t-since>.10&&t-tap>.5)tap=t;return t-tap<.10;}};
struct Lean{bool on=false;V3 zero;float t=0,steer=0,tuck=0;
  void step(bool riding,V3 head,Q headQ,float dt){if(!riding){on=false;steer*=1-damp(.05f,dt);tuck*=1-damp(.05f,dt);return;}if(!on){on=true;t=0;zero=head;}t+=dt;zero=lerp(zero,head,t<.4f?damp(.08f,dt):damp(18,dt));V3 d=rot(yawQ(-headingYaw(headQ)),head-zero);V3 r=rot(headQ,{0,1,0});float roll=std::asin(clampf(-r.z,-1,1))/DEG;   // tipping your head to the side counts a little too
    auto dead=[](float x,float a,float b){float s=std::fabs(x);return (x<0?-1.f:1.f)*sstep(a,b,s);};float w=clampf(dead(d.y,3,17)+.35f*dead(roll,8,30),-1,1)*sstep(.3f,.7f,t);steer+=(w-steer)*damp(.06f,dt);float k=sstep(9,34,-d.z)*sstep(.3f,.7f,t);tuck+=(k-tuck)*damp(.09f,dt);}
  // turns where you are going without changing how fast. Tucking low adds a little speed up to `top`
  V3 ride(V3 v,float amount,float top,float dt)const{V3 h{v.x,v.y,0};float s=len(h);if(s<250||amount<=0)return v;V3 n=rot(yawQ(steer*amount*62*DEG*dt),h);float add=tuck*amount*260*dt;if(s<top)n=n*(std::min(top,s+add)/s);return{n.x,n.y,v.z};}};

// ---------------------------------------------------------------- hands doing things buttons used to do
struct Toss{bool held=false,was=false;V3 last,v,best;float bestAge=9,age=0;enum Ev{None,Took,Threw,Dropped};V3 dir;
  static bool zone(V3 h,V3 head,Q hq){V3 r=rot(yawQ(-headingYaw(hq)),h-head);return r.x>0&&r.x<25&&r.y>0&&r.y<24&&r.z>-52&&r.z<-24;}   // your right chest, reached across with the left hand
  Ev step(V3 h,V3 head,Q hq,bool grip,bool can,float dt){Ev e=None;V3 nv=(h-last)*(1/dt);last=h;if(len(nv)>2500)nv={};v=lerp(v,nv,damp(.012f,dt));bestAge+=dt;if(held){age+=dt;if(len(v)>len(best)*(1-1.6f*std::min(bestAge,.6f))){best=v;bestAge=0;}}
    if(!held&&grip&&!was&&can&&zone(h,head,hq)){held=true;age=0;best={};bestAge=9;e=Took;}else if(held&&!grip){held=false;if(len(best)>135&&bestAge<.14f&&age>.08f){V3 d=unit(best);d.z+=.10f;dir=unit(d);e=Threw;}else e=Dropped;}was=grip;return e;}};
struct RaisedFist{bool was=false;bool step(V3 h,V3 head,Q hq,bool grip,bool can){V3 r=rot(yawQ(-headingYaw(hq)),h-head);bool go=can&&grip&&!was&&r.z>3&&r.x>-4&&std::fabs(r.y)<55&&r.z<60;was=grip;return go;}};   // squeezed above eye level

// ---------------------------------------------------------------- people in reach
struct Bodyish{V3 p;float r=34,half=88;};   // an upright capsule
// how deep a point is inside, and which way out
inline float inside(const Bodyish&b,V3 q,float pad,V3&out){V3 a=b.p;a.z=clampf(q.z,b.p.z-(b.half-b.r),b.p.z+(b.half-b.r));V3 d=q-a;float l=len(d);out=l>1e-3f?d*(1/l):V3{1,0,0};return b.r+pad-l;}
struct Shove{float cool=0;bool in=false;V3 last;bool init=false;V3 vel;
  // returns the speed to give them, or nothing
  bool step(const Bodyish*b,V3 hand,V3 mine,float dt,float heavy,V3&push,float&hard){cool-=dt;if(!init){init=true;last=hand;return false;}V3 v=(hand-last)*(1/dt)-mine;last=hand;if(len(v)>2200)v={};vel=lerp(vel,v,damp(.016f,dt));if(!b){in=false;return false;}V3 o;bool now=inside(*b,hand,3,o)>0;float into=-dot(vel,o);bool go=now&&cool<=0&&into>130;if(go){cool=.45f;hard=clampf((into-130)/420,.1f,1);V3 f=unit(V3{vel.x,vel.y,0},-o);push=f*(lerpf(260,900,hard)/std::max(.6f,heavy))+V3{0,0,lerpf(70,220,hard)/std::max(.6f,heavy)};}in=now;return go;}};

// ---------------------------------------------------------------- where it hurt
struct HitSide{float l=1,r=1,front=.5f;};
inline HitSide sideOf(V3 from,V3 me,Q headQ){V3 d=rot(yawQ(-headingYaw(headQ)),from-me);d.z=0;d=unit(d,{1,0,0});HitSide h;h.r=clampf(.55f+.45f*d.y,0,1);h.l=clampf(.55f-.45f*d.y,0,1);float m=std::max(h.l,h.r);h.l=std::pow(h.l/m,2.f);h.r=std::pow(h.r/m,2.f);h.front=.5f+.5f*d.x;return h;}

// ---------------------------------------------------------------- a haptic vest: 5 rows of 4 on the chest, the same on the back
struct Vest{struct Hit{bool on=false,back=false;float x=.5f,y=.5f,r=.3f,a=0,t=0,dur=.1f;};Hit h[16];float hold[2][20]={};
  void hit(bool back,float x,float y,float r,float a,float dur){int k=0;float low=9;for(int i=0;i<16;i++){if(!h[i].on){k=i;break;}float l=h[i].a*(1-h[i].t/h[i].dur);if(l<low){low=l;k=i;}}h[k]={true,back,x,y,r,clampf(a,0,1),0,std::max(.03f,dur)};}
  void steady(bool back,float x,float y,float r,float a){for(int i=0;i<20;i++){float X=(i%4+.5f)/4,Y=(i/4+.5f)/5,d=std::hypot(X-x,Y-y);hold[back][i]=std::max(hold[back][i],a*(1-sstep(r*.4f,r,d)));}}
  // Motors are numbered from the wearer's left on both sides (docs.bhaptics.com/sdk/further/motor). x: 0 the wearer's left .. 1 right, y: 0 top .. 1 waist. Intensities 0..100. false: nothing to feel
  bool step(float dt,uint8_t out[2][20]){bool any=false;float m[2][20];memcpy(m,hold,sizeof m);memset(hold,0,sizeof hold);for(auto&q:h)if(q.on){float e=q.a*(1-q.t/q.dur);for(int i=0;i<20;i++){float X=(i%4+.5f)/4,Y=(i/4+.5f)/5,d=std::hypot(X-q.x,Y-q.y);m[q.back][i]=std::max(m[q.back][i],e*(1-sstep(q.r*.4f,q.r,d)));}q.t+=dt;if(q.t>=q.dur)q.on=false;}
    for(int s=0;s<2;s++)for(int i=0;i<20;i++){out[s][i]=(uint8_t)clampf(m[s][i]*100,0,100);any|=out[s][i]>2;}return any;}};
inline std::string vestJson(const uint8_t m[2][20],int ms){std::string s="{\"Register\":[],\"Submit\":[";for(int k=0;k<2;k++){s+=std::string(k?",":"")+"{\"type\":\"frame\",\"key\":\"epnvr"+(k?"b":"f")+"\",\"Frame\":{\"durationMillis\":"+std::to_string(ms)+",\"position\":\""+(k?"VestBack":"VestFront")+"\",\"dotPoints\":[";bool c=false;for(int i=0;i<20;i++)if(m[k][i]>2){s+=std::string(c?",":"")+"{\"index\":"+std::to_string(i)+",\"intensity\":"+std::to_string(m[k][i])+"}";c=true;}s+="],\"pathPoints\":[]}}";}return s+"]}";}
}
