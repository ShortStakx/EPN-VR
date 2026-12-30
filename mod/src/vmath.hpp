// EPN-VR maths. UE conventions: X fwd, Y right, Z up, cm. Quaternions x,y,z,w; a*b applies b first (same as FQuat).
#pragma once
#include <cmath>
#include <algorithm>
namespace vr {
constexpr float PI=3.14159265358979f, DEG=PI/180.f, LN2=0.69314718056f;
inline float clampf(float x,float a,float b){return x<a?a:(x>b?b:x);}
inline float lerpf(float a,float b,float t){return a+(b-a)*t;}
inline float sstep(float a,float b,float x){float t=clampf((x-a)/(b-a),0,1);return t*t*(3-2*t);}
inline float wrapPi(float a){while(a>PI)a-=2*PI;while(a<=-PI)a+=2*PI;return a;}
inline float lerpAngle(float a,float b,float t){return a+wrapPi(b-a)*t;}
struct V3{float x=0,y=0,z=0;};
inline V3 operator+(V3 a,V3 b){return{a.x+b.x,a.y+b.y,a.z+b.z};}
inline V3 operator-(V3 a,V3 b){return{a.x-b.x,a.y-b.y,a.z-b.z};}
inline V3 operator-(V3 a){return{-a.x,-a.y,-a.z};}
inline V3 operator*(V3 a,float s){return{a.x*s,a.y*s,a.z*s};}
inline V3& operator+=(V3&a,V3 b){a=a+b;return a;}
inline V3& operator-=(V3&a,V3 b){a=a-b;return a;}
inline float dot(V3 a,V3 b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline V3 cross(V3 a,V3 b){return{a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline float len(V3 a){return std::sqrt(dot(a,a));}
inline V3 unit(V3 a,V3 fb={1,0,0}){float n=len(a);return n>1e-6f?a*(1/n):fb;}
inline V3 lerp(V3 a,V3 b,float t){return a+(b-a)*t;}
inline V3 perp(V3 v,V3 n){return v-n*dot(v,n);}          // n unit
inline V3 clampLen(V3 v,float m){float n=len(v);return n>m&&n>0?v*(m/n):v;}
inline bool finite(V3 a){return std::isfinite(a.x)&&std::isfinite(a.y)&&std::isfinite(a.z);}
struct Q{float x=0,y=0,z=0,w=1;};
inline Q operator*(Q a,Q b){return{a.w*b.x+a.x*b.w+a.y*b.z-a.z*b.y,a.w*b.y-a.x*b.z+a.y*b.w+a.z*b.x,
                                   a.w*b.z+a.x*b.y-a.y*b.x+a.z*b.w,a.w*b.w-a.x*b.x-a.y*b.y-a.z*b.z};}
inline Q inv(Q q){return{-q.x,-q.y,-q.z,q.w};}
inline float qdot(Q a,Q b){return a.x*b.x+a.y*b.y+a.z*b.z+a.w*b.w;}
inline Q norm(Q q){float n=std::sqrt(qdot(q,q));if(!(n>1e-8f))return{};n=1/n;return{q.x*n,q.y*n,q.z*n,q.w*n};}
inline V3 rot(Q q,V3 v){V3 u{q.x,q.y,q.z};V3 t=cross(u,v)*2;return v+t*q.w+cross(u,t);}
inline Q axisAngle(V3 n,float a){float s=std::sin(a/2);return{n.x*s,n.y*s,n.z*s,std::cos(a/2)};}
inline Q yawQ(float a){return axisAngle({0,0,1},a);}
inline V3 rotvec(Q q){if(q.w<0)q={-q.x,-q.y,-q.z,-q.w};V3 v{q.x,q.y,q.z};float s=len(v);if(s<1e-7f)return v*2;return v*(2*std::atan2(s,q.w)/s);}
inline Q fromRotvec(V3 r){float a=len(r);return a<1e-7f?Q{}:axisAngle(r*(1/a),a);}
inline Q slerp(Q a,Q b,float t){return norm(fromRotvec(rotvec(b*inv(a))*t)*a);}
inline Q fromTo(V3 a,V3 b){ // unit vectors, minimal rotation
  float c=dot(a,b);V3 x=cross(a,b);
  if(c<-0.99999f){V3 p=std::fabs(a.x)<.9f?V3{1,0,0}:V3{0,1,0};return axisAngle(unit(cross(a,p)),PI);}
  return norm({x.x,x.y,x.z,1+c});}
// rotation taking X->d and Z->u' (u made perpendicular). Left-handed UE axes: Y = Z x X.
inline Q basisXZ(V3 d,V3 u){d=unit(d);u=unit(perp(u,d),{0,0,1});V3 y=cross(u,d);
  float m00=d.x,m10=d.y,m20=d.z,m01=y.x,m11=y.y,m21=y.z,m02=u.x,m12=u.y,m22=u.z;float t=m00+m11+m22;Q q;
  if(t>0){float s=std::sqrt(t+1)*2;q={(m21-m12)/s,(m02-m20)/s,(m10-m01)/s,.25f*s};}
  else if(m00>m11&&m00>m22){float s=std::sqrt(1+m00-m11-m22)*2;q={.25f*s,(m01+m10)/s,(m02+m20)/s,(m21-m12)/s};}
  else if(m11>m22){float s=std::sqrt(1+m11-m00-m22)*2;q={(m01+m10)/s,.25f*s,(m12+m21)/s,(m02-m20)/s};}
  else{float s=std::sqrt(1+m22-m00-m11)*2;q={(m02+m20)/s,(m12+m21)/s,.25f*s,(m10-m01)/s};}
  return norm(q);}
// UE FRotator (degrees) <-> quat, matches FRotator::Quaternion
struct Rot{float pitch=0,yaw=0,roll=0;};
inline Q fromRot(Rot r){float p=r.pitch*DEG/2,y=r.yaw*DEG/2,o=r.roll*DEG/2;float SP=std::sin(p),CP=std::cos(p),SY=std::sin(y),CY=std::cos(y),SR=std::sin(o),CR=std::cos(o);
  return{CR*SP*SY-SR*CP*CY,-CR*SP*CY-SR*CP*SY,CR*CP*SY-SR*SP*CY,CR*CP*CY+SR*SP*SY};}
inline Rot toRot(Q q){float st=q.z*q.x-q.w*q.y;float yy=2*(q.w*q.z+q.x*q.y),yx=1-2*(q.y*q.y+q.z*q.z);const float R=1/DEG;Rot r;
  if(st<-.4999995f){r.pitch=-90;r.yaw=std::atan2(yy,yx)*R;r.roll=wrapPi(-r.yaw*DEG-2*std::atan2(q.x,q.w))*R;}
  else if(st>.4999995f){r.pitch=90;r.yaw=std::atan2(yy,yx)*R;r.roll=wrapPi(r.yaw*DEG-2*std::atan2(q.x,q.w))*R;}
  else{r.pitch=std::asin(clampf(2*st,-1,1))*R;r.yaw=std::atan2(yy,yx)*R;r.roll=std::atan2(-2*(q.w*q.x+q.y*q.z),1-2*(q.x*q.x+q.y*q.y))*R;}return r;}
// heading that does not jump when looking straight up/down
inline float headingYaw(Q q){V3 f=rot(q,{1,0,0}),u=rot(q,{0,0,1});V3 h=f-u*f.z;return std::atan2(h.y,h.x);}
struct T{Q r;V3 p;float s=1;};                            // uniform scale
inline V3 xf(const T&t,V3 v){return t.p+rot(t.r,v*t.s);}
inline V3 ixf(const T&t,V3 v){return rot(inv(t.r),v-t.p)*(1/t.s);}
inline T operator*(const T&a,const T&b){return{norm(a.r*b.r),xf(a,b.p),a.s*b.s};}   // b is child of a
inline T inv(const T&t){Q r=inv(t.r);float s=1/t.s;return{r,rot(r,-t.p)*s,s};}
// critically damped spring, exact for any dt
struct Spring1{float x=0,v=0;float step(float g,float hl,float dt){float y=2*LN2/hl,j0=x-g,j1=v+j0*y,e=std::exp(-y*dt);x=e*(j0+j1*dt)+g;v=e*(v-j1*y*dt);return x;}
  void kick(float peak,float hl){v+=peak*(2*LN2/hl)*2.718281828f;}};
struct SpringV{V3 x,v;V3 step(V3 g,float hl,float dt){float y=2*LN2/hl;V3 j0=x-g,j1=v+j0*y;float e=std::exp(-y*dt);x=(j0+j1*dt)*e+g;v=(v-j1*(y*dt))*e;return x;}
  void kick(V3 peak,float hl){v+=peak*((2*LN2/hl)*2.718281828f);}};
inline float damp(float hl,float dt){return 1-std::exp(-LN2*dt/hl);}
// twist of q about unit axis n; c = confidence (cos of half the swing)
inline float twist(Q q,V3 n,float&c){float p=q.x*n.x+q.y*n.y+q.z*n.z;c=std::sqrt(p*p+q.w*q.w);if(c<1e-6f)return 0;return wrapPi(2*std::atan2(p,q.w));}
inline float unwrap(float a,float prev){return a+2*PI*std::floor((prev-a)/(2*PI)+.5f);}
inline float softLimit(float a,float lim,float knee){float s=a<0?-1.f:1.f;a=std::fabs(a);float k=lim-knee;if(a>k)a=k+knee*(1-std::exp(-(a-k)/knee));return a*s;}
}
