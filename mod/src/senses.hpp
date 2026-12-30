// What your body feels: touch, breath, pulse, the weight in your hands and the small life in your fingers.
// Pure logic, no engine calls. Reasons and sources: research/07_senses.md
#pragma once
#include "weapon.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>
namespace vr {
// ---------------------------------------------------------------- materials, from the name of the game's own physical material
enum class Mat{Plain,Metal,Wood,Stone,Soft,Glass,Flesh};constexpr int kMatCount=7;
inline Mat matOf(const char*name){ // case-insensitive: names in the game are not consistent
  char b[96];size_t n=0;for(;name&&name[n]&&n<95;n++)b[n]=(char)(name[n]>='A'&&name[n]<='Z'?name[n]+32:name[n]);b[n]=0;auto has=[&](std::initializer_list<const char*>l){for(auto*s:l)if(strstr(b,s))return true;return false;};
  if(has({"street","pavement","road","rock","stone","concrete","brick","gravel","cliff","asphalt","tile","wall_","_wall","building"}))return Mat::Stone;   // before "tree" and "steel" can match inside other words
  if(has({"metal","steel","robot","mech","copper","alumin","chain"}))return Mat::Metal;if(has({"wood","plank","tree","trunk"}))return Mat::Wood;if(has({"glass","_ice","ice_","crystal","plastic","ceramic"}))return Mat::Glass;
  if(has({"flesh","blood","skin_","human","enemy"}))return Mat::Flesh;if(has({"grass","dirt","sand","snow","mud","ground","landscape","terrain","carpet","cloth","leaf","leaves","foliage","soil"}))return Mat::Soft;return Mat::Plain;}
struct Grit{float spacing,amp,freq;};   // cm between the bumps a sliding hand meets, how strong, how sharp
inline Grit gritOf(Mat m){switch(m){case Mat::Metal:return{1.6f,.16f,210};case Mat::Wood:return{1.1f,.24f,140};case Mat::Stone:return{.75f,.34f,110};case Mat::Soft:return{1.4f,.17f,60};case Mat::Glass:return{2.6f,.08f,260};case Mat::Flesh:return{1.8f,.14f,70};default:return{1.0f,.24f,120};}}

// ---------------------------------------------------------------- touch: many small vibrations laid over each other instead of one buzz replacing the last
struct Buzz_{bool send=false;float amp=0,freq=0,dur=0;};
class Touch{
  struct V{bool on=false;float t=0,dur=0,f=0,a=0;bool fade=true;};static constexpr int kV=20,kC=6;V v[2][kV];struct C{float a=0,f=0,age=9;}c[2][kC];float tired[2]={0,0};
public:
  enum Channel{Weight,Rope,Board,Pull,Hold,Edge};
  void clear(){*this=Touch{};}
  // a knock: starts after `delay`, dies away over `dur`
  void hit(int s,float amp,float freq,float dur,float delay=0,bool fade=true){if(amp<=.01f||dur<=0)return;int k=0;float low=9;for(int i=0;i<kV;i++){if(!v[s][i].on){k=i;low=-1;break;}float left=v[s][i].a*(1-v[s][i].t/v[s][i].dur);if(left<low){low=left;k=i;}}if(low>amp)return;v[s][k]={true,-delay,dur,freq,clampf(amp,0,1),fade};}
  // something that lasts: call it every frame while it is true
  void hold(int s,Channel ch,float amp,float freq){c[s][ch]={clampf(amp,0,1),freq,0};}
  Buzz_ step(int s,float dt){Buzz_ o;float knock=0,wf=0,w=0,left=0;
    for(auto&x:v[s])if(x.on){const float a0=x.t,a1=x.t+dt;x.t=a1;if(a1<=0)continue;if(a0>=x.dur){x.on=false;continue;}float u=std::max(0.f,a0)/x.dur,a=x.a*(x.fade?(1-u)*(1-u):1);knock=1-(1-knock)*(1-a);wf+=x.f*a;w+=a;left=std::max(left,x.dur-std::max(0.f,a0));if(a1>=x.dur)x.on=false;}
    // steady buzzing is what makes hands go numb: it steps aside for knocks and fades the longer it goes on
    float steady=0,sf=0,sw=0;for(auto&x:c[s]){x.age+=dt;if(x.age>.06f)continue;float a=x.a;steady=1-(1-steady)*(1-a);sf+=x.f*a;sw+=a;}
    tired[s]+=(steady-tired[s])*damp(steady>tired[s]?2.5f:1.2f,dt);steady*=1-.45f*clampf(tired[s]*2.2f,0,1);steady*=1-.8f*clampf(knock*2,0,1);if(sw>0){wf+=sf/sw*steady;w+=steady;}
    o.amp=clampf(1-(1-knock)*(1-steady),0,1);if(o.amp<.015f||w<=0)return o;o.send=true;o.freq=clampf(wf/w,20,320);o.dur=std::max(.011f,steady>.01f||left>dt*1.6f?dt*1.7f:std::max(left,.008f));return o;}
};
// Every shot is three things: the crack, the shove, and the action slamming back and forward again
struct Kick{float crackA,crackF,shoveA,shoveF,shoveT,backAt,foreAt,actA;};
inline Kick kickOf(WClass c){switch(c){case WClass::Pistol:return{.75f,190,.45f,85,.055f,.028f,.062f,.28f};case WClass::SMG:return{.55f,200,.32f,95,.040f,.022f,.046f,.20f};case WClass::Rifle:return{.80f,170,.55f,70,.060f,.026f,.058f,.24f};case WClass::Shotgun:return{1,120,1,42,.150f,0,0,0};
  case WClass::Sniper:return{1,140,1,38,.190f,0,0,0};case WClass::Heavy:return{.9f,90,1,32,.230f,0,0,0};case WClass::LMG:return{.95f,130,.78f,52,.075f,.030f,.066f,.34f};case WClass::Melee:return{.6f,90,.5f,60,.06f,0,0,0};}return{.8f,170,.5f,70,.06f,0,0,0};}
inline void feelShot(Touch&t,WClass c,float power,bool twoHands,bool shouldered,bool works){const Kick k=kickOf(c);t.hit(1,k.crackA*power,k.crackF,.014f);t.hit(1,k.shoveA*power,k.shoveF,k.shoveT,.004f);if(works&&k.actA>0){t.hit(1,k.actA*power,230,.010f,k.backAt);t.hit(1,k.actA*.85f*power,260,.009f,k.foreAt);}
  if(twoHands){t.hit(0,k.crackA*.40f*power,k.crackF*.8f,.012f,.003f);t.hit(0,k.shoveA*.62f*power,k.shoveF*.85f,k.shoveT*.9f,.006f);}if(shouldered)t.hit(0,k.shoveA*.25f*power,36,k.shoveT*1.2f,.008f);}
// A hand dragged over something: one bump for every few millimetres, so it speeds up and stops exactly when you do
struct Drag{V3 last;bool init=false;float run=0,next=1,speed=0;unsigned seed=7;float rnd(){seed=seed*1664525u+1013904223u;return ((seed>>8)&0xffff)/65535.f;}
  bool step(bool touching,V3 p,V3 n,float force,Mat m,float dt,float&amp,float&freq){if(!touching){init=false;speed=0;return false;}if(!init){init=true;last=p;run=0;next=1;return false;}V3 d=perp(p-last,n);last=p;float s=len(d);if(s>12){speed=0;return false;}speed+=(s/dt-speed)*damp(.03f,dt);run+=s;const Grit g=gritOf(m);if(run<g.spacing*next)return false;run=std::fmod(run,g.spacing*next);next=.6f+.8f*rnd();amp=g.amp*(.45f+.55f*clampf(force/500,0,1))*(.55f+.45f*clampf(speed/60,0,1))*(.7f+.5f*rnd());freq=g.freq*(.85f+.3f*rnd());return true;}};

// ---------------------------------------------------------------- weight in the hand: a heavy thing falls a little behind when you lift or swing it, then settles back.
// Study values: visible offsets of 5 to 10 cm are accepted, vertical counts fully, sideways about two thirds. Kept far smaller here because you have to aim.
struct Lag{V3 last,off;bool init=false;void reset(){init=false;off={};}
  V3 step(V3 p,float gain,float cap,float dt){if(!init||len(p-last)>40){init=true;last=p;off={};return off;}V3 d=p-last;last=p;off-=V3{d.x*.65f,d.y*.65f,d.z}*gain;off=clampLen(off*(1-damp(.13f,dt)),cap);return off;}};

// ---------------------------------------------------------------- breath and pulse
// Reads your real breathing from the headset. Standing still, the head nods and rises by a hair with each breath. The nod carries the rate best (see
// research/07), but which way it goes differs between people, so only the rise is trusted to say whether you are breathing in or out.
class BreathSense{
  static constexpr int N=72;static constexpr float H=.2f;struct Ch{float buf[N]={},sum=0;double y[N]={},tot=0;float lo,hi;bool use=false;}z{{},0,{},0,.0004f,.6f},p{{},0,{},0,.0003f,1.2f};int n=0,at=0,cnt=0;float acc=0;V3 lastP;bool init=false;float moving=0;
  void clean(Ch&c){double mx=(n-1)/2.0,my=0,sxy=0,sxx=0;for(int i=0;i<n;i++){c.y[i]=c.buf[(at-n+i+N)%N];my+=c.y[i];}my/=n;for(int i=0;i<n;i++){sxy+=(i-mx)*(c.y[i]-my);sxx+=(i-mx)*(i-mx);}double k=sxy/sxx;c.tot=0;for(int i=0;i<n;i++){c.y[i]-=my+k*(i-mx);c.tot+=c.y[i]*c.y[i];}c.use=c.tot/n>c.lo&&c.tot/n<c.hi;}
  double fit(const Ch&ch,double f,double&A,double&B)const{double c=0,s=0,cc=0,ss=0,cs=0;for(int i=0;i<n;i++){double a=2*PI*f*H*(i-(n-1)),C=std::cos(a),S=std::sin(a);c+=ch.y[i]*C;s+=ch.y[i]*S;cc+=C*C;ss+=S*S;cs+=C*S;}double D=cc*ss-cs*cs;A=(c*ss-s*cs)/D;B=(s*cc-c*cs)/D;return (A*c+B*s)/ch.tot;}
  void clear(){n=at=cnt=0;acc=z.sum=p.sum=0;}
public:
  float rate=0,phase=0,sure=0,sureRate=0;   // Hz, 0..2pi with 0 = start of breathing in, 0..1 for the moment, 0..1 for the rate
  void reset(){clear();init=false;}
  bool step(V3 head,float pitchDeg,float dt){ // true when a new estimate came out
    if(!init){init=true;lastP=head;}float v=len(head-lastP)/dt;lastP=head;moving+=(v-moving)*damp(.25f,dt);if(moving>5.5f){clear();float k=1-damp(3,dt);sure*=k;sureRate*=k;return false;}
    z.sum+=head.z;p.sum+=pitchDeg;cnt++;acc+=dt;if(acc<H)return false;acc-=H;z.buf[at]=z.sum/cnt;p.buf[at]=p.sum/cnt;at=(at+1)%N;n=std::min(n+1,N);z.sum=p.sum=0;cnt=0;if(n<45)return false;   // nine seconds of standing still
    clean(z);clean(p);double best=0,bf=0,A,B;for(double f=.13;f<.56;f+=.015){double qz=z.use?fit(z,f,A,B):0,qp=p.use?fit(p,f,A,B):0,q=std::max(qz,qp)*.8+std::min(qz,qp)*.2;if(z.use!=p.use)q=std::max(qz,qp);if(q>best){best=q;bf=f;}}
    float wr=sstep(.50f,.78f,(float)best);sureRate+=(wr-sureRate)*.35f;if(wr>.05f)rate=(float)bf;float wz=0;if(z.use&&wr>.05f){wz=sstep(.40f,.70f,(float)fit(z,bf,A,B))*wr;if(wz>.05f){phase=(float)std::atan2(A,B)+PI/2;while(phase<0)phase+=2*PI;while(phase>=2*PI)phase-=2*PI;}}sure+=(wz-sure)*.35f;return true;}
};
struct Body{ // effort drives breathing and heart
  float effort=0,phase=0,rate=.24f,depth=.6f,v=0,own=0,ownRate=0;float beatPhase=0,bpm=64;bool beat=false,in=true;float hush=0;BreathSense sense;
  // work: 0..1 how hard you are going right now. hurt: 0..1. steady: lining up a shot, breath is held for a moment
  void step(float work,float hurt,bool steady,bool useSense,V3 head,float pitch,float dt){
    float want=clampf(std::max(work,hurt*.75f),0,1);effort+=(want-effort)*damp(want>effort?5.f:14.f,dt);hush+=((steady&&effort<.6f?1.f:0.f)-hush)*damp(.35f,dt);
    float r=lerpf(.23f,.62f,effort),dep=lerpf(.55f,1.25f,effort);bool fresh=useSense&&sense.step(head,pitch,dt);if(!useSense)sense.sure=sense.sureRate=0;own=effort<.35f?sense.sure:0;ownRate=effort<.35f?sense.sureRate:0;if(ownRate>.3f)r=lerpf(r,sense.rate,ownRate);
    rate+=(r-rate)*damp(.8f,dt);depth+=(dep-depth)*damp(1.2f,dt);phase+=2*PI*rate*dt*(1-.85f*hush);if(fresh&&own>.3f){float e=wrapPi(sense.phase-phase);phase+=clampf(e,-1.1f,1.1f)*.30f*own;}
    phase=std::fmod(phase,2*PI);if(phase<0)phase+=2*PI;const float br=own>.3f?PI:PI*.84f;/* in is shorter than out */float u=phase<br?phase/br:1-(phase-br)/(2*PI-br);in=phase<br;float w=.5f-.5f*std::cos(PI*u);v=(w-.4f)*depth*(1-.6f*hush);
    bpm+=(lerpf(62,152,clampf(std::max(effort,hurt),0,1))-bpm)*damp(4,dt);beatPhase+=bpm/60*dt;beat=beatPhase>=1;if(beat)beatPhase-=1;}
};
// how hard you are really working: arms swinging, knees bending, holding yourself up
struct Work{V3 h[2],hd;bool init=false;float w=0;void reset(){init=false;}
  float step(const V3*hand,V3 head,float climb,float landing,float dt){if(!init){init=true;h[0]=hand[0];h[1]=hand[1];hd=head;return w;}float a=0;for(int i=0;i<2;i++){float s=len(hand[i]-h[i])/dt;h[i]=hand[i];if(s<1500)a+=s;}float b=len(head-hd)/dt;hd=head;if(b>600)b=0;float now=clampf((a*.5f-35)/230,0,1)*.7f+clampf((b-15)/110,0,1)*.5f+climb*.6f;w+=(clampf(now,0,1)-w)*damp(2.2f,dt);w=std::min(1.f,w+landing*.10f);return w;}};

// ---------------------------------------------------------------- fingers: never all at once, never quite still, and flat against what you lean on
struct FingerLife{float cur[2][5]={{.3f,.3f,.3f,.3f,.3f},{.3f,.3f,.3f,.3f,.3f}},vel[2][5]={};float t=0;
  // want: 0 open, 1 closed. Closing starts at the little finger, opening at the index, as in a real hand
  float step(int s,int f,float want,bool tracked,bool life,float effort,float dt){float&x=cur[s][f];if(tracked||!life){x+=(want-x)*damp(tracked?.012f:.035f,dt);vel[s][f]=0;return x;}
    static const float shut[5]={.052f,.046f,.038f,.032f,.027f},open[5]={.040f,.028f,.032f,.038f,.045f};float T=want>x?shut[f]:open[f];float idle=(std::sin(t*(.9f+.23f*f)+f*1.7f+s*2.1f)+.6f*std::sin(t*(2.3f+.31f*f)+f*.6f+s))*.012f*(1+effort);float g=clampf(want+idle,0,1.02f);
    const float w0=1/T;float k=1+2*w0*dt+w0*w0*dt*dt;vel[s][f]=(vel[s][f]+w0*w0*(g-x)*dt)/k;x+=vel[s][f]*dt;return x;}
  void tick(float dt){t+=dt;if(t>10000)t=0;}};

// ---------------------------------------------------------------- over the shoulder: reach behind it and squeeze to take the next gun
struct ShoulderReach{bool in=false,was=false;bool step(V3 hand,V3 head,float yaw,int side,bool grip,bool&enter){V3 r=rot(yawQ(-yaw),hand-head);float s=side?1.f:-1.f;float y=r.y*s;bool now=in?(r.x<2&&r.z>-34&&r.z<22&&y>-2&&y<42):(r.x<-3&&r.z>-27&&r.z<16&&y>3&&y<36);enter=now&&!in;in=now;bool go=in&&grip&&!was;was=grip;return go;}};
}
