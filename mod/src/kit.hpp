// Weapon kits: what the mod knows about one weapon (hand poses, magazine well, slide), and how it learns that from the game's own reload animation.
// Shared by the game plugin and the Workshop. All transforms are relative to the weapon's root, in its own axes and centimetres.
#pragma once
#include "vmath.hpp"
#include <string>
#include <vector>
#include <cstdio>
#include <cstring>
#include <cstdint>
#include <cctype>
namespace vr {
static const char*const kFingers[15]={"thumb_01","thumb_02","thumb_03","index_01","index_02","index_03","middle_01","middle_02","middle_03","ring_01","ring_02","ring_03","pinky_01","pinky_02","pinky_03"};
struct HandPose{bool ok=false;T hand;Q f[15];};                 // hand bone relative to its anchor; fingers as rotation away from the reference pose
enum Slot{SlotMain,SlotFore,SlotMag,SlotRack,SlotCount};        // anchors: weapon, weapon, magazine, slide
static const char*const kSlotName[SlotCount]={"main","fore","mag","rack"};
enum class RKind{Mag,Shell,Cylinder,Single};
static const char*const kKindName[4]={"magazine","shells","cylinder","single"};
// one piece of the game's own reload sound: which cue, and the stretch of it that belongs to this moment
enum Clip_{ClipOut,ClipIn,ClipBack,ClipHome,ClipShell,ClipCount};static const char*const kClipName[ClipCount]={"out","in","back","home","shell"};
struct Clip{std::string cue;float at=0,len=.4f;bool ok()const{return !cue.empty();}};
struct Kit{
  std::string weapon,title;int rounds=0;RKind kind=RKind::Mag;Q M;V3 palmR;         // M: barrel = X, up = Z
  bool learned=false,edited=false,refined=false,stock=false;   // stock: the hands came with the mod, nobody edited them here
  std::string magPart,rackPart;
  T seat;V3 in{0,0,1};float depth=7;bool seatOk=false;           // seated magazine, direction it goes in, length of the well
  T rackRest;V3 back{-1,0,0};float travel=5;bool rackOk=false,rackRight=false;V3 turn;V3 knob;bool knobOk=false;   // a bolt lifts by this turn before it slides; knob: the bit you hold, on the part itself
  std::string openPart;T openRest,openAt;bool openOk=false;      // cylinder or barrel that swings out of the way; seat and in are for the open gun
  HandPose pose[SlotCount];Clip snd[ClipCount];bool cycles=false;   // cycles: a bolt or pump, worked after every shot
  bool boltGun()const{return rackOk&&len(turn)>.3f;}      // the kind you lift, pull, push and turn down
  // The SAS-9 is an MP5: its handle is pulled back, turned up into a notch, and slapped home. The angle is the one in the game's own reload
  bool slaps()const{return rackOk&&weapon.find("SMG_05")!=std::string::npos;}
  V3 up()const{return rot(M,{0,0,1});}V3 fwd()const{return rot(M,{1,0,0});}
};
// a sensible stand-in until the weapon has been learned
inline void kitDefaults(Kit&k){V3 u=k.up(),f=k.fwd();if(!k.seatOk){bool pistol=k.weapon.find("andgun")!=std::string::npos||k.weapon.find("istol")!=std::string::npos;k.in=pistol?unit(u+f*.18f):u;k.seat=T{k.M,k.palmR+(pistol?u*-3.f:f*11.f+u*1.f),1};
    if(k.kind==RKind::Shell)k.seat.p=k.palmR+f*13.f+u*2.f;if(k.kind==RKind::Cylinder){k.seat.p=k.palmR+f*7.f+u*6.f;k.in=f;}if(k.kind==RKind::Single){k.in=f*-1.f;k.seat.p=k.palmR+f*30.f+u*6.f;}}
  if(!k.rackOk){k.back=f*-1.f;k.rackRest=T{k.M,k.palmR+u*8.f+f*2.f,1};k.travel=4.5f;}}
inline RKind kindFrom(std::string n,bool cycled){for(char&c:n)c=(char)std::tolower((unsigned char)c);if(n.find("revolver")!=std::string::npos)return RKind::Cylinder;if(n.find("_gl_")!=std::string::npos||n.find("_rl_")!=std::string::npos||n.find("elephant")!=std::string::npos||n.find("sawn")!=std::string::npos)return RKind::Single;if(cycled)return RKind::Shell;if(n.find("launcher")!=std::string::npos||n.find("rpg")!=std::string::npos||n.find("rocket")!=std::string::npos)return RKind::Single;return RKind::Mag;}
// the slide, bolt or handle when it is worked by s (0 home, 1 all the way back). A bolt first lifts, then slides.
constexpr float kLift=.24f;
constexpr float kNotch=42.1f*DEG;
inline T rackAt(const Kit&k,float s,float notch=0){T t=k.rackRest;if(notch>0)t.r=norm(axisAngle(k.fwd(),-kNotch*notch)*t.r);if(len(k.turn)>.3f){float u=sstep(0,1,clampf(s/kLift,0,1));t.r=norm(axisAngle(unit(k.turn),len(k.turn)*u)*t.r);t.p+=k.back*(k.travel*clampf((s-kLift)/(1-kLift),0,1));}else t.p+=k.back*(k.travel*s);return t;}
// ---------------------------------------------------------------- files
inline void putT(FILE*f,const char*k,const T&t){fprintf(f,"%s %.5f %.5f %.5f %.7f %.7f %.7f %.7f %.5f\n",k,t.p.x,t.p.y,t.p.z,t.r.x,t.r.y,t.r.z,t.r.w,t.s);}
inline bool getT(const char*s,T&t){float v[8];if(sscanf(s,"%f %f %f %f %f %f %f %f",v,v+1,v+2,v+3,v+4,v+5,v+6,v+7)!=8)return false;for(float x:v)if(!std::isfinite(x))return false;t.p={v[0],v[1],v[2]};t.r=norm({v[3],v[4],v[5],v[6]});t.s=v[7]>1e-4f?v[7]:1;return true;}
inline bool saveKit(FILE*f,const Kit&k){if(!f)return false;fprintf(f,"epnvr-kit 1\nrounds %d\ntitle %s\nweapon %s\nkind %d\nlearned %d\nedited %d\nmagPart %s\nrackPart %s\n",k.rounds,k.title.empty()?"-":k.title.c_str(),k.weapon.c_str(),(int)k.kind,k.learned,k.edited?(k.stock?2:1):0,k.magPart.empty()?"-":k.magPart.c_str(),k.rackPart.empty()?"-":k.rackPart.c_str());
  putT(f,"M",T{k.M,k.palmR,1});putT(f,"seat",k.seat);fprintf(f,"in %.6f %.6f %.6f %.4f %d\n",k.in.x,k.in.y,k.in.z,k.depth,k.seatOk);putT(f,"rack",k.rackRest);fprintf(f,"back %.6f %.6f %.6f %.4f %d %d\n",k.back.x,k.back.y,k.back.z,k.travel,k.rackOk,k.rackRight);if(len(k.turn)>.05f)fprintf(f,"turn %.5f %.5f %.5f\n",k.turn.x,k.turn.y,k.turn.z);if(k.knobOk)fprintf(f,"knob %.4f %.4f %.4f\n",k.knob.x,k.knob.y,k.knob.z);if(k.openOk){fprintf(f,"openPart %s\n",k.openPart.c_str());putT(f,"openRest",k.openRest);putT(f,"openAt",k.openAt);}
  fprintf(f,"cycles %d\nrefined %d\n",k.cycles,k.refined);for(int i=0;i<ClipCount;i++)if(k.snd[i].ok())fprintf(f,"sound_%s %.3f %.3f %s\n",kClipName[i],k.snd[i].at,k.snd[i].len,k.snd[i].cue.c_str());
  for(int i=0;i<SlotCount;i++)if(k.pose[i].ok){char b[24];snprintf(b,24,"pose_%s",kSlotName[i]);putT(f,b,k.pose[i].hand);fprintf(f,"fingers_%s",kSlotName[i]);for(auto&q:k.pose[i].f)fprintf(f," %.6f %.6f %.6f %.6f",q.x,q.y,q.z,q.w);fprintf(f,"\n");}
  return !ferror(f);}
inline bool loadKit(FILE*f,Kit&k){if(!f)return false;static thread_local char l[4096];if(!fgets(l,4096,f)||strncmp(l,"epnvr-kit",9))return false;k=Kit{};auto word=[](const char*v){std::string s=v;while(!s.empty()&&(s.back()=='\n'||s.back()=='\r'||s.back()==' '))s.pop_back();return s=="-"?std::string():s;};
  while(fgets(l,4096,f)){char*v=strchr(l,' ');if(!v)continue;*v++=0;T t;int a,b;float x,y,z,w;if(!strcmp(l,"weapon"))k.weapon=word(v);else if(!strcmp(l,"rounds"))k.rounds=std::clamp(atoi(v),0,999);else if(!strcmp(l,"title"))k.title=word(v);else if(!strcmp(l,"kind")){int q=atoi(v);k.kind=(RKind)(q<0||q>3?0:q);}else if(!strcmp(l,"turn")){if(sscanf(v,"%f %f %f",&x,&y,&z)==3&&finite(V3{x,y,z}))k.turn=clampLen({x,y,z},2.6f);}else if(!strcmp(l,"knob")){if(sscanf(v,"%f %f %f",&x,&y,&z)==3&&finite(V3{x,y,z})){k.knob=clampLen({x,y,z},60);k.knobOk=true;}}else if(!strcmp(l,"cycles"))k.cycles=atoi(v)!=0;else if(!strncmp(l,"sound_",6)){for(int i=0;i<ClipCount;i++)if(!strcmp(l+6,kClipName[i])){int at=0;if(sscanf(v,"%f %f %n",&x,&y,&at)==2&&at>0&&std::isfinite(x)&&std::isfinite(y)){std::string c=word(v+at);if(c.compare(0,6,"/Game/")==0&&c.size()<300){k.snd[i].cue=c;k.snd[i].at=clampf(x,0,30);k.snd[i].len=clampf(y,.05f,4);}}}}else if(!strcmp(l,"refined"))k.refined=atoi(v)!=0;else if(!strcmp(l,"learned"))k.learned=atoi(v)!=0;else if(!strcmp(l,"edited")){k.edited=atoi(v)!=0;k.stock=atoi(v)==2;}else if(!strcmp(l,"magPart"))k.magPart=word(v);else if(!strcmp(l,"rackPart"))k.rackPart=word(v);else if(!strcmp(l,"openPart"))k.openPart=word(v);else if(!strcmp(l,"openRest"))getT(v,k.openRest);else if(!strcmp(l,"openAt"))k.openOk=getT(v,k.openAt)&&!k.openPart.empty();
    else if(!strcmp(l,"M")){if(getT(v,t)){k.M=t.r;k.palmR=t.p;}}else if(!strcmp(l,"seat"))getT(v,k.seat);else if(!strcmp(l,"rack"))getT(v,k.rackRest);
    else if(!strcmp(l,"in")){if(sscanf(v,"%f %f %f %f %d",&x,&y,&z,&w,&a)==5&&finite(V3{x,y,z})){k.in=unit({x,y,z},{0,0,1});k.depth=clampf(w,2,25);k.seatOk=a!=0;}}
    else if(!strcmp(l,"back")){if(sscanf(v,"%f %f %f %f %d %d",&x,&y,&z,&w,&a,&b)==6&&finite(V3{x,y,z})){k.back=unit({x,y,z},{-1,0,0});k.travel=clampf(w,1,25);k.rackOk=a!=0;k.rackRight=b!=0;}}
    else for(int i=0;i<SlotCount;i++){char n[32];snprintf(n,32,"pose_%s",kSlotName[i]);if(!strcmp(l,n))k.pose[i].ok=getT(v,k.pose[i].hand);snprintf(n,32,"fingers_%s",kSlotName[i]);if(!strcmp(l,n)){char*p=v;for(auto&q:k.pose[i].f){float c[4]={0,0,0,1};for(float&e:c){char*n2;e=strtof(p,&n2);if(n2==p){e=&e==c+3?1.f:0.f;}p=n2;}q=norm({c[0],c[1],c[2],c[3]});}}}}
  return !k.weapon.empty();}
// ---------------------------------------------------------------- a recorded reload
struct Part{std::string name;bool bone=false;V3 c,h;};           // box around it, for drawing
struct RecFrame{float t=0;std::vector<T> arm,part;};
struct Rec{std::string weapon;bool cycled=false;Q M;V3 palmR,muzzle;float scale=1;std::vector<std::string> bones;std::vector<int> parent;std::vector<T> ref;std::vector<Part> parts;std::vector<RecFrame> fr;
  int bone(const std::string&n)const{for(size_t i=0;i<bones.size();i++)if(bones[i]==n)return(int)i;return-1;}int part(const std::string&n)const{for(size_t i=0;i<parts.size();i++)if(parts[i].name==n)return(int)i;return-1;}};
struct Bin{FILE*f;bool w;bool ok=true;void raw(void*p,size_t n){if(!ok)return;ok=(w?fwrite(p,1,n,f):fread(p,1,n,f))==n;}
  void i(int&v){int32_t a=v;raw(&a,4);v=a;}void b(bool&v){uint8_t a=v;raw(&a,1);v=a;}void fl(float&v){raw(&v,4);}void v3(V3&v){raw(&v,12);}void q(Q&v){raw(&v,16);}void t(T&v){raw(&v,32);}
  void s(std::string&v){int n=(int)v.size();i(n);if(n<0||n>4096){ok=false;return;}v.resize(n);if(n)raw(&v[0],n);}
  template<class A,class F>void vec(std::vector<A>&v,F e,int mx=200000){int n=(int)v.size();i(n);if(n<0||n>mx){ok=false;return;}if(!w)v.resize(n);for(auto&x:v){if(!ok)return;e(x);}}};
inline bool ioRec(FILE*f,Rec&r,bool w){if(!f)return false;Bin b{f,w};int mg=0x43505245,ver=1;b.i(mg);b.i(ver);if(mg!=0x43505245||ver!=1)return false;b.s(r.weapon);b.b(r.cycled);b.q(r.M);b.v3(r.palmR);b.v3(r.muzzle);b.fl(r.scale);
  b.vec(r.bones,[&](std::string&s){b.s(s);},4096);b.vec(r.parent,[&](int&i){b.i(i);},4096);b.vec(r.ref,[&](T&t){b.t(t);},4096);b.vec(r.parts,[&](Part&p){b.s(p.name);b.b(p.bone);b.v3(p.c);b.v3(p.h);},4096);
  b.vec(r.fr,[&](RecFrame&x){b.fl(x.t);b.vec(x.arm,[&](T&t){b.t(t);},4096);b.vec(x.part,[&](T&t){b.t(t);},4096);},20000);if(!b.ok)return false;for(auto&x:r.fr)if(x.arm.size()!=r.bones.size()||x.part.size()!=r.parts.size())return false;return r.parent.size()==r.bones.size()&&r.ref.size()==r.bones.size();}
// ---------------------------------------------------------------- mesh taken from the running game, stays on this PC
struct Mesh{std::string name;std::vector<std::string> bones;std::vector<int> parent;std::vector<T> ref;std::vector<V3> pos;std::vector<uint32_t> tri;std::vector<uint16_t> bi;std::vector<uint8_t> bw;std::vector<uint32_t> col;};   // 4 influences per vertex, optional colours
inline bool ioMesh(FILE*f,Mesh&m,bool w){if(!f)return false;Bin b{f,w};int mg=0x4d505245,ver=m.col.empty()?1:2;b.i(mg);b.i(ver);if(mg!=0x4d505245||ver<1||ver>2)return false;b.s(m.name);b.vec(m.bones,[&](std::string&s){b.s(s);},4096);b.vec(m.parent,[&](int&i){b.i(i);},4096);b.vec(m.ref,[&](T&t){b.t(t);},4096);
  auto blk=[&](auto&v,int mx){int n=(int)v.size();b.i(n);if(n<0||n>mx){b.ok=false;return;}v.resize(n);if(n)b.raw(v.data(),n*sizeof(v[0]));};blk(m.pos,2000000);blk(m.tri,6000000);blk(m.bi,8000000);blk(m.bw,8000000);if(ver>1)blk(m.col,2000000);if(m.col.size()&&m.col.size()!=m.pos.size())return false;if(!b.ok||m.bi.size()!=m.pos.size()*4||m.bw.size()!=m.bi.size()||m.parent.size()!=m.bones.size()||m.ref.size()!=m.bones.size())return false;
  for(auto t:m.tri)if(t>=m.pos.size())return false;for(auto i:m.bi)if(i>=m.bones.size())return false;return true;}
// ---------------------------------------------------------------- learning
struct Learned;
inline bool has(std::string n,std::initializer_list<const char*> k){for(char&c:n)c=(char)std::tolower((unsigned char)c);for(auto*s:k)if(n.find(s)!=std::string::npos)return true;return false;}
inline HandPose poseAt(const Rec&r,int fr,int side,const T&anchor){HandPose p;const char*S=side?"_r":"_l";int h=r.bone(std::string("hand")+S);if(h<0||fr<0||fr>=(int)r.fr.size())return p;auto&F=r.fr[fr];p.hand=inv(anchor)*F.arm[h];p.ok=finite(p.hand.p);
  for(int i=0;i<15;i++){int b=r.bone(std::string(kFingers[i])+S);if(b<0)continue;int q=r.parent[b];Q l=q<0?F.arm[b].r:norm(inv(F.arm[q].r)*F.arm[b].r);p.f[i]=norm(l*inv(r.ref[b].r));}return p;}
struct Learned{int out=-1,in=-1,grab=-1,rack=-1;std::string note;float t[4]={-1,-1,-1,-1};};                 // frame numbers, for the timeline
inline Kit learn(const Rec&r_,V3 palmLlocal,V3 palmRlocal,Learned*L_=nullptr){
  Learned dummy,&L=L_?*L_:dummy;L=Learned{};
  // some recordings start with the round already out: put the finished gun first, so there is always a 'home' to measure from
  Rec fixed;const Rec*use=&r_;if(r_.fr.size()>20)for(size_t p=0;p<r_.parts.size();p++){int n_=(int)r_.fr.size();if(!has(r_.parts[p].name,{"mag","rocket","projectile","shell"})||has(r_.parts[p].name,{"socket","reserve","speedload"}))continue;V3 e=r_.fr[n_-1].part[p].p;if(len(e-r_.fr[0].part[p].p)>8&&len(e-r_.fr[n_-15].part[p].p)<.05f&&len(e)<60){fixed=r_;fixed.fr[0].part=r_.fr[n_-1].part;use=&fixed;break;}}const Rec&r=*use;Kit k;k.weapon=r.weapon;k.M=r.M;k.palmR=r.palmR;k.kind=kindFrom(r.weapon,r.cycled);int n=(int)r.fr.size(),hl=r.bone("hand_l"),hr=r.bone("hand_r");
  if(n<8||hl<0||hr<0){L.note="The recording is too short to learn from.";kitDefaults(k);return k;}
  k.pose[SlotMain]=poseAt(r,0,1,T{});k.pose[SlotFore]=poseAt(r,0,0,T{});V3 f=k.fwd(),u=k.up();
  auto palm=[&](int i,int side){return xf(r.fr[i].arm[side?hr:hl],side?palmRlocal:palmLlocal);};
  auto centre=[&](int i,int p){return xf(r.fr[i].part[p],r.parts[p].c);};auto moved=[&](int i,int p){return len(centre(i,p)-centre(0,p));};
  // --- the magazine: named like one, or the thing that travels furthest while staying near the left hand
  int mag=-1;float best=0;for(int p=0;p<(int)r.parts.size();p++){float mx=0,near_=1e9f;int close=0;for(int i=0;i<n;i++){float d=moved(i,p);if(d<200)mx=std::max(mx,d);if(d>3){float q=len(palm(i,0)-centre(i,p));near_=std::min(near_,q);close+=q<16;}}
    if(mx<4)continue;bool named=has(r.parts[p].name,{"mag","clip","speedload","shell","round","bullet","rocket","grenade"})&&!has(r.parts[p].name,{"image","muzzle"});float s=std::min(mx,40.f)*(named?6.f:1.f)*(near_<18?2.f:.4f)+close*.2f;if(!r.parts[p].bone)s*=1.6f;   // the object itself, not the bone it hangs from
    if(has(r.parts[p].name,{"socket","reserve"})&&r.parts[p].bone)s*=.3f;if(has(r.parts[p].name,{"root","casing","slide","bolt","trigger"}))s*=.2f;if(s>best){best=s;mag=p;}}
  if(mag>=0){k.magPart=r.parts[mag].name;k.seat=r.fr[0].part[mag];k.seatOk=true;int last=-1;for(int i=0;i<n;i++){float d=moved(i,mag);if(d>1.5f&&L.out<0)L.out=i;if(d>.8f)last=i;}
    if(last>=0&&last<n-1){L.in=last+1;   // the last stretch before it stops moving is the way into the well
      V3 dir{};float w=0;for(int i=last;i>=0&&last-i<n;i--){float d=moved(i,mag);if(d>5.5f&&w>0)break;if(d>.9f){V3 e=centre(0,mag)-centre(i,mag);dir+=unit(e);w++;}}
      if(w>0&&len(dir)>.5f){k.in=unit(dir);V3 a[4]={u,f,-f,-u};for(V3 q:a)if(dot(k.in,q)>.90f){k.in=unit(lerp(k.in,q,.6f));break;}}
      V3 e=r.parts[mag].h;V3 li=rot(inv(k.seat.r),k.in);float lenIn=2*(std::fabs(li.x)*e.x+std::fabs(li.y)*e.y+std::fabs(li.z)*e.z);k.depth=clampf(lenIn>1?lenIn*.55f:7,3.5f,12);
      // the grip on it: the stretch where hand and magazine move as one
      float bs=1e9f;for(int i=std::max(L.out,2);i<last-1;i++){if(moved(i,mag)<2.5f)continue;T a_=inv(r.fr[i-2].part[mag])*r.fr[i-2].arm[hl],b=inv(r.fr[i].part[mag])*r.fr[i].arm[hl],c=inv(r.fr[i+1].part[mag])*r.fr[i+1].arm[hl];float s=len(a_.p-c.p)+len(rotvec(a_.r*inv(c.r)))*8+.15f*len(palm(i,0)-centre(i,mag))+.02f*(last-i);if(len(palm(i,0)-centre(i,mag))<20&&s<bs){bs=s;L.grab=i;}(void)b;}
      if(L.grab>=0)k.pose[SlotMag]=poseAt(r,L.grab,0,r.fr[L.grab].part[mag]);}}
  // --- a cylinder or barrel that swings open: the way in is measured on it while it is open
  if(mag>=0&&k.kind!=RKind::Shell){int op=-1;auto turn=[&](int i,int p){return len(rotvec(r.fr[i].part[p].r*inv(r.fr[0].part[p].r)));};float mr=0;for(int p=0;p<(int)r.parts.size()&&op<0;p++){if(p==mag||!has(r.parts[p].name,{"barrel","cylinder","pivot"})||has(r.parts[p].name,{"socket"}))continue;float a=0,m=0;for(int i=0;i<n;i++){a=std::max(a,turn(i,p));m=std::max(m,len(r.fr[i].part[p].p-r.fr[0].part[p].p));}if(a>.35f&&m<3){op=p;mr=a;}}
    if(op>=0){std::vector<int> of;for(int i=0;i<n;i++)if(turn(i,op)>mr*.8f)of.push_back(i);auto rel=[&](int i){return inv(r.fr[i].part[op])*r.fr[i].part[mag];};int bs=-1,bl=0;for(size_t a=1;a<of.size();){size_t b=a;while(b<of.size()&&of[b]==of[b-1]+1&&len(rel(of[b]).p-rel(of[b-1]).p)<.12f)b++;V3 c=xf(rel(of[a]),r.parts[mag].c);if((int)(b-a)>bl&&len(c)<32&&of[a]>L.out+4){bl=(int)(b-a);bs=(int)a;}a=std::max(b,a+1);}
      if(bs>=0&&bl>=3){int s=of[bs];k.openPart=r.parts[op].name;k.openRest=r.fr[0].part[op];k.openAt=r.fr[of[of.size()/2]].part[op];k.openOk=true;T seatRel=rel(of[bs+bl/2]);k.seat=k.openAt*seatRel;if(k.kind==RKind::Mag)k.kind=RKind::Single;V3 c0=xf(seatRel,r.parts[mag].c),d{};float w=0;for(int i=s;i>=0;i--){V3 e=c0-xf(rel(i),r.parts[mag].c);float q=len(e);if(q>5.5f&&w>0)break;if(q>.9f&&q<9){d+=unit(e);w++;}}if(w>0)k.in=unit(rot(k.openAt.r,unit(d)),k.in);k.depth=clampf(k.depth,3.5f,6);L.in=s;
        float bs2=1e9f;L.grab=-1;for(int i=std::max(L.out,2);i<s;i++){T a=inv(r.fr[i-2].part[mag])*r.fr[i-2].arm[hl],b=inv(r.fr[i].part[mag])*r.fr[i].arm[hl];float q=len(palm(i,0)-centre(i,mag));if(q>20)continue;float v=len(a.p-b.p)+len(rotvec(a.r*inv(b.r)))*8+.15f*q+.02f*(s-i);if(v<bs2){bs2=v;L.grab=i;}}if(L.grab>=0)k.pose[SlotMag]=poseAt(r,L.grab,0,r.fr[L.grab].part[mag]);}}}
  // --- slide, bolt or charging handle: moves back along the barrel, not far
  // an empty gun starts with its slide back, so home is the frame where it is furthest forward
  auto homeOf=[&](int p){return dot(centre(n-1,p)-centre(0,p),f)>.6f?n-1:0;};
  int rk=-1;best=0;for(int p=0;p<(int)r.parts.size();p++){if(p==mag||k.openOk||has(r.parts[p].name,{"socket","magazine"}))continue;float mx=0;int at=-1;float side=0;const int hm=homeOf(p);for(int i=0;i<n;i++){V3 d=centre(i,p)-centre(hm,p);float b=dot(d,-f);if(b>mx){mx=b;at=i;side=len(d+f*b);}}
    if(mx<1.2f||mx>18||side>mx*.8f)continue;bool named=has(r.parts[p].name,{"slide","bolt","charg","handle","pump","forend","forestock","cock","rack","hammer"});if(hm&&at<=1){at=0;while(at<n-2&&dot(centre(at+1,p)-centre(hm,p),-f)>mx*.93f)at++;}float hand=std::min(len(palm(at,0)-centre(at,p)),len(palm(at,1)-centre(at,p)));float s=mx*(named?5.f:1.f)*(hand<14?3.f:.6f);if(has(r.parts[p].name,{"hammer","trigger"}))s*=.15f;if(s>best){best=s;rk=p;L.rack=at;k.travel=mx;}}
  if(rk>=0){k.rackPart=r.parts[rk].name;const int hm=homeOf(rk);k.rackRest=r.fr[hm].part[rk];k.back=unit(centre(L.rack,rk)-centre(hm,rk),-f);if(dot(k.back,-f)>.85f)k.back=-f;k.rackOk=true;int s0=L.rack;while(s0>0&&dot(centre(s0,rk)-centre(hm,rk),k.back)>.3f)s0--;float went[2];for(int h=0;h<2;h++)went[h]=dot(palm(L.rack,h)-palm(s0,h),k.back);   // whichever hand went back with it is the one that pulls
    k.rackRight=went[1]>k.travel*.5f&&went[1]>went[0];if(went[0]>k.travel*.45f&&len(palm(L.rack,0)-centre(L.rack,rk))<22)k.pose[SlotRack]=poseAt(r,L.rack,0,r.fr[L.rack].part[rk]);}
  if(rk<0&&!k.openOk&&k.kind!=RKind::Cylinder)for(auto*w:{"slide","charg","bolt","pump","forestock"}){for(int p=0;p<(int)r.parts.size()&&rk<0;p++)if(r.parts[p].bone&&has(r.parts[p].name,{w})&&!has(r.parts[p].name,{"release","socket","stop"})){rk=p;k.rackPart=r.parts[p].name;k.rackRest=r.fr[0].part[p];k.back=-f;k.travel=4;k.rackOk=true;}if(rk>=0)break;}   // it never moves in the animation: still the one to pull
  if(rk>=0){float ma=0;for(int i=0;i<n;i++){V3 q=rotvec(r.fr[i].part[rk].r*inv(k.rackRest.r));if(len(q)>ma&&std::fabs(dot(unit(q),f))>.9f){ma=len(q);k.turn=q;}}if(ma<(r.cycled?.35f:1.05f))k.turn={};
    V3 h=r.parts[rk].h,c=r.parts[rk].c;if(!k.knobOk&&h.x>.5f&&!has(k.rackPart,{"slide","fore","pump"})){V3 ax=rot(inv(k.rackRest.r),rot(k.M,{0,1,0}));float sd=std::fabs(c.x-h.x)>std::fabs(c.x+h.x)?-1.f:1.f;(void)ax;k.knob={c.x+sd*h.x*.85f,c.y,len(k.turn)>.3f?c.z-h.z*.7f:c.z};k.knobOk=true;}}
  k.learned=true;kitDefaults(k);char b[360];snprintf(b,360,"%s: magazine %s%s, slide %s%s",kKindName[(int)k.kind],mag>=0?k.magPart.c_str():"not found",k.pose[SlotMag].ok?" with its hand pose":"",rk>=0?k.rackPart.c_str():"not found",k.pose[SlotRack].ok?" with its hand pose":"");L.note=b;return k;}
// when in the recording each thing happens, in seconds: magazine out, in, slide back, slide home
inline void eventTimes(const Rec&r,const Kit&k,Learned&L){int n=(int)r.fr.size();if(n<8)return;if(L.out>=0)L.t[0]=r.fr[L.out].t;if(L.in>=0&&L.in<n)L.t[1]=r.fr[L.in].t;int p=r.part(k.rackPart);if(p<0)return;auto s=[&](int i){return dot(r.fr[i].part[p].p-k.rackRest.p,k.back);};float mx=0;int at=-1;for(int i=std::max(0,L.in>=0?L.in-20:0);i<n;i++)if(s(i)>mx){mx=s(i);at=i;}if(at<0||mx<.8f){mx=0;for(int i=0;i<n;i++)if(s(i)>mx){mx=s(i);at=i;}}if(at<0||mx<.8f)return;
  int a=at;while(a>0&&s(a-1)>mx*.25f)a--;int b=at;while(b<n-1&&s(b+1)>mx*.12f)b++;L.t[3]=r.fr[std::min(n-1,b+1)].t;if(a>3)L.t[2]=r.fr[a].t;}
}
