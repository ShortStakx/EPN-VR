// The pretend player: mouse and keyboard in, head, hands and Touch buttons out. No Windows or OpenXR types, so it can be tested alone.
#pragma once
#include <cmath>
#include <algorithm>
namespace sim {
constexpr float PI=3.14159265f,DEG=PI/180;
struct V3{float x=0,y=0,z=0;V3 operator+(V3 b)const{return{x+b.x,y+b.y,z+b.z};}V3 operator-(V3 b)const{return{x-b.x,y-b.y,z-b.z};}V3 operator*(float s)const{return{x*s,y*s,z*s};}};
inline float dot(V3 a,V3 b){return a.x*b.x+a.y*b.y+a.z*b.z;}inline V3 cross(V3 a,V3 b){return{a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}inline float len(V3 a){return std::sqrt(dot(a,a));}
struct Q{float x=0,y=0,z=0,w=1;};inline Q operator*(Q a,Q b){return{a.w*b.x+a.x*b.w+a.y*b.z-a.z*b.y,a.w*b.y-a.x*b.z+a.y*b.w+a.z*b.x,a.w*b.z+a.x*b.y-a.y*b.x+a.z*b.w,a.w*b.w-a.x*b.x-a.y*b.y-a.z*b.z};}
inline Q conj(Q q){return{-q.x,-q.y,-q.z,q.w};}inline Q norm(Q q){float l=std::sqrt(q.x*q.x+q.y*q.y+q.z*q.z+q.w*q.w);if(!(l>1e-6f))return{};return{q.x/l,q.y/l,q.z/l,q.w/l};}
inline V3 rot(Q q,V3 v){V3 u{q.x,q.y,q.z},t=cross(u,v)*2;return v+t*q.w+cross(u,t);}
inline Q axis(V3 a,float r){float s=std::sin(r/2);return{a.x*s,a.y*s,a.z*s,std::cos(r/2)};}
inline Q yaw(float r){return axis({0,1,0},r);}inline Q pitch(float r){return axis({1,0,0},r);}inline Q roll(float r){return axis({0,0,1},r);}
struct Pose{Q q;V3 p;};inline Pose operator*(Pose a,Pose b){return{norm(a.q*b.q),a.p+rot(a.q,b.p)};}inline Pose inv(Pose a){Q c=conj(a.q);return{c,rot(c,a.p)*-1};}
// OpenXR space: metres, y up, -z ahead
struct Keys{bool w=0,a=0,s=0,d=0,shift=0,alt=0,ctrl=0,space=0,r=0,e=0,q=0,f=0,c=0,v=0,m=0,left=0,right=0,up=0,down=0,lmb=0,rmb=0,mmb=0;float dx=0,dy=0,wheel=0;};
struct Pad{float trigger[2]={0,0},squeeze[2]={0,0},sx[2]={0,0},sy[2]={0,0};bool click[2]={0,0},a=0,b=0,x=0,y=0,menu=0;};
enum Mode{Look,Right,Left,Both};
struct Player{
  float yawR=0,pitchR=0,crouch=0,sens=.0021f;V3 room;Mode mode=Look;bool stay=false;Pose held[2];V3 off[2];float oy[2]={0,0},op[2]={0,0},oroll[2]={0,0};float swing=1,wheelT=0;int wheelQ=0;bool vWas=false;float aimDist=18;
  Pose head,aim[2],grip[2];Pad pad;
  static constexpr V3 base(int i){return i?V3{.15f,-.20f,-.38f}:V3{-.17f,-.22f,-.42f};}
  void resetHands(){for(int i=0;i<2;i++){off[i]={};oy[i]=op[i]=oroll[i]=0;}stay=false;}
  void resetAll(){resetHands();room={};yawR=pitchR=crouch=0;mode=Look;}
  Pose ready(int i)const{V3 o=base(i)+off[i];Pose r;r.p=head.p+rot(head.q,o);V3 t=rot(conj(head.q),head.p+rot(head.q,{0,0,-aimDist})-r.p);   // both hands point at whatever is in the middle of the view
    Q q=yaw(std::atan2(-t.x,-t.z))*pitch(std::atan2(t.y,std::sqrt(t.x*t.x+t.z*t.z)));r.q=norm(head.q*(q*yaw(oy[i])*pitch(op[i])*roll(oroll[i])));return r;}
  void step(const Keys&k,float dt){dt=std::clamp(dt,0.f,.1f);
    if(mode==Look){yawR-=k.dx*sens;pitchR=std::clamp(pitchR-k.dy*sens,-89*DEG,89*DEG);yawR=std::remainder(yawR,2*PI);}
    else for(int i=0;i<2;i++)if(mode==Both||(i==1)==(mode==Right)){if(k.mmb){oy[i]-=k.dx*sens*1.6f;op[i]=std::clamp(op[i]-k.dy*sens*1.6f,-150*DEG,150*DEG);}else{off[i].x+=k.dx*.0011f;off[i].y-=k.dy*.0011f;}if(k.mmb)oroll[i]-=k.wheel*8*DEG;else off[i].z-=k.wheel*.035f;V3 o=base(i)+off[i];float l=len(o);if(l>.95f)off[i]=o*(.95f/l)-base(i);}
    crouch+=((k.ctrl?.55f:0)-crouch)*std::min(1.f,dt*9);float mx=(float)k.d-k.a,my=(float)k.w-k.s;if(k.alt&&(mx||my)){room=room+rot(yaw(yawR),{mx,0,-my})*(dt*1.1f);float l=std::sqrt(room.x*room.x+room.z*room.z);if(l>1.5f)room=room*(1.5f/l);}
    head.q=norm(yaw(yawR)*pitch(pitchR));head.p=room+V3{0,-crouch,0}+rot(yaw(yawR),{0,.0f,-.0f});
    if(k.v&&!vWas&&swing>=1)swing=0;vWas=k.v;if(swing<1)swing=std::min(1.f,swing+dt/.34f);
    for(int i=0;i<2;i++){Pose r=stay?held[i]:ready(i);if(!stay)held[i]=r;if(i==1&&swing<1){float u=swing<.25f?-swing/.25f*.5f:swing<.6f?-.5f+(swing-.25f)/.35f*1.5f:1-(swing-.6f)/.4f;r.p=r.p+rot(head.q,V3{-.22f*u,-.12f*u,-.40f*u});r.q=norm(r.q*yaw(35*DEG*u)*pitch(-30*DEG*u));}aim[i]=r;grip[i]=r*Pose{pitch(35*DEG),{0,-.01f,.045f}};}
    Pad p;if(!k.alt){p.sx[0]=mx;p.sy[0]=my;float l=std::sqrt(mx*mx+my*my);if(l>1){p.sx[0]/=l;p.sy[0]/=l;}}p.click[0]=k.shift;p.trigger[1]=k.lmb;p.trigger[0]=k.rmb;p.squeeze[1]=k.f;p.squeeze[0]=k.q;p.a=k.space;p.b=k.r;p.x=k.c;p.y=k.e;p.menu=k.m;   // B is reload, X is slow motion once UEVR has turned them into gamepad buttons
    p.sx[1]=(float)k.right-k.left;p.sy[1]=(float)k.up-k.down;if(mode==Look&&k.wheel!=0)wheelQ=std::clamp(wheelQ+(k.wheel>0?1:-1),-4,4);
    if(wheelQ){wheelT+=dt;if(wheelT<.09f)p.sy[1]=wheelQ>0?1.f:-1.f;else if(wheelT>.17f){wheelT=0;wheelQ+=wheelQ>0?-1:1;}}pad=p;}
};
// where a point of a flat panel lands in the view, solved the other way round: view pixel -> panel texel. false if the panel faces away or sits behind the eye
struct Homo{double m[9];};
inline bool panel(Pose eye,float l,float r,float u,float d,int W,int H,Pose quad,float qw,float qh,Homo&h){Pose e=inv(quad)*eye;   // eye in panel space, panel is z=0 facing +z
  V3 X=rot(e.q,{(r-l)/W,0,0}),Y=rot(e.q,{0,(d-u)/H,0}),C=rot(e.q,{l+(r-l)*.5f/W,u+(d-u)*.5f/H,-1});V3 o=e.p;if(o.z<=1e-4f)return false;
  // point = o + t*dir, t=-o.z/dir.z ; u=(px/qw+.5), v=(.5-py/qh)
  auto row=[&](double a,double b,double c,double*out){out[0]=a;out[1]=b;out[2]=c;};double D[3]={-X.z,-Y.z,-C.z};double px[3]={o.x*D[0]+o.z*X.x,o.x*D[1]+o.z*Y.x,o.x*D[2]+o.z*C.x},py[3]={o.y*D[0]+o.z*X.y,o.y*D[1]+o.z*Y.y,o.y*D[2]+o.z*C.y};
  row(px[0]/qw+.5*D[0],px[1]/qw+.5*D[1],px[2]/qw+.5*D[2],h.m);row(.5*D[0]-py[0]/qh,.5*D[1]-py[1]/qh,.5*D[2]-py[2]/qh,h.m+3);row(D[0],D[1],D[2],h.m+6);return true;}
}
