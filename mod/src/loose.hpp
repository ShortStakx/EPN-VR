#pragma once
// Small things that were let go of: pure motion, no engine. The caller says what is in the way
#include "vmath.hpp"
#include <cmath>
#include <algorithm>
namespace vr{
struct LooseThing{bool on=false,rest=false,moved=true;T at;/* of the model */V3 mid,half{1.5f,1.5f,6};V3 v,w;float age=0,calm=0,look=0;size_t kind=0;
  static constexpr float kLife=45;
  V3 centre()const{return at.p+rot(at.r,mid*at.s);}
  float r()const{return std::max(.4f,std::min({half.x,half.y,half.z})*at.s);}
  float shrink()const{return age>kLife-.4f?std::max(.01f,(kLife-age)/.4f):1.f;}
  V3 thin()const{return half.x<=half.y&&half.x<=half.z?V3{1,0,0}:half.y<=half.z?V3{0,1,0}:V3{0,0,1};}
  // cast(from,to,radius,where the ball stops,which way the surface faces) -> something was hit
  template<class F>void step(float dt,F&&cast){age+=dt;moved=false;if(age>kLife){on=false;moved=true;return;}if(age>kLife-.45f)moved=true;const float R=r();V3 c=centre();
    if(rest){look+=dt;if(look<.5f)return;look=0;V3 a,n;if(cast(c,c+V3{0,0,-3},R*.9f,a,n))return;rest=false;calm=0;}   // still something under it?
    moved=true;const float gone=std::min(dt,.05f);v.z-=980*gone;v=clampLen(v,6000);V3 left=v*gone;bool hit=false;V3 n{0,0,1};
    for(int k=0;k<3&&len(left)>1e-4f;k++){V3 to=c+left,a,m;if(!cast(c,to,R,a,m)){c=to;break;}hit=true;n=unit(m,{0,0,1});const float L=len(left),u=clampf(dot(a-c,left)/(L*L),0,1);c=a+n*.05f;const float into=dot(v,n);
      if(into<0){V3 side=v-n*into;const float keep=into<-110?.32f:0.f;side=side*(into<-60?.72f:std::exp(-gone*7));v=side-n*(into*keep);if(into<-60)w=lerp(w,cross(n,side)*(1/std::max(R*2,1.f)),.55f)+cross(n,rot(at.r,thin()))*(into*-.012f);}
      left=v*(gone*(1-u));}
    w=clampLen(w*std::exp(-gone*(hit?9.f:.25f)),30);at.r=norm(fromRotvec(w*gone)*at.r);
    if(hit&&n.z>.35f){V3 t=rot(at.r,thin());if(dot(t,n)<0)t=t*-1.f;at.r=norm(slerp(at.r,norm(fromTo(t,n)*at.r),1-std::exp(-gone*(len(v)<140?16.f:5.f))));}   // it comes to lie on its flat side
    at.p=c-rot(at.r,mid*at.s);const bool still=hit&&len(v)<16&&n.z>.6f;calm=still?calm+gone:std::max(0.f,calm-gone*.5f);if(calm>.30f){rest=true;look=0;v=w={};}}};
struct LooseSet{static constexpr int N=10;LooseThing a[N];
  int add(LooseThing x){int b=0;for(int i=0;i<N;i++){if(!a[i].on){b=i;break;}if(a[i].age>a[b].age)b=i;}x.on=true;x.moved=true;a[b]=x;return b;}
  int closest(V3 p,float r,size_t kind)const{int b=-1;for(int i=0;i<N;i++)if(a[i].on&&a[i].kind==kind&&a[i].age>.35f){float d=len(a[i].centre()-p)-std::max({a[i].half.x,a[i].half.y,a[i].half.z})*a[i].at.s*.5f;if(d<r){r=d;b=i;}}return b;}
  template<class F>void step(float dt,V3 you,F&&cast){for(auto&x:a)if(x.on){if(len(x.at.p-you)>6000){x.on=false;continue;}x.step(dt,cast);}}};
}
