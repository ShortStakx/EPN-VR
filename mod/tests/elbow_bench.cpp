// Where are the elbows, in centimetres, doing what, and how much does it matter how the controllers sit in the hands?
//   g++ -std=c++20 -O2 -w -include algorithm tests/elbow_bench.cpp -o /tmp/elbow_bench && /tmp/elbow_bench [mocap folder]
// Reaching uses published measurements of people's arms (Soechting & Flanders 1989, as given in Asfour & Dillmann 2003, eq. 26). The rest is posed by hand.
#define main ik_bench_main
#include "ik_bench.cpp"
#undef main
#ifdef OLD_RIG
struct Dummy{};
#define SETHAND(L,i,q,sure)
#define LEARN(L,on)
#define FOREOF(L,i) V3{}
#else
#define SETHAND(L,i,q,sure) L.in.hand[i].ctrl=q;L.in.hand[i].foreSure=sure;
#define LEARN(L,i,g,sure) L.r.learn[i].begin(g,sure)
#endif
static const int kSeeds=getenv("FAST")?2:4;
struct Act{const char*n;std::vector<int> k;};
static const Act kAct[]={{"reaching (measured people)",{}},{"rifle and pistol",{2,3,4}},{"boxing",{12,13,13}},{"at the hip and behind",{8,9,0}},{"overhead",{5,6,7}},{"across the body",{10,14,17}},{"low and relaxed",{0,1,16}},{"wide and drinking",{11,15,1}},{"elbows held 25 deg further out",{1,2,3,4,13,14,15,16}}};
static ArmQ reachQ(float chi,float psi,float R){const float e=-4.f+1.10f*R+.90f*psi,b=39.4f+.54f*R-1.06f*psi,y=13.2f+.86f*chi+.11f*psi,a=-10.f+1.08f*chi-.35f*psi;ArmQ q;q.u=unit({std::sin(e*DEG)*std::cos(y*DEG),std::sin(e*DEG)*std::sin(y*DEG),-std::cos(e*DEG)});q.f=unit({std::sin(b*DEG)*std::cos(a*DEG),std::sin(b*DEG)*std::sin(a*DEG),std::cos(b*DEG)});return q;}
static Stat shE,swE;
struct Cal{const char*n;float err;int mode;};               // mode 0: told, 1: told nothing (a guess that is off by err), learns by itself, 2: like 1 but never learns
static float foreErr(Lab&L,int i){
#ifndef OLD_RIG
  return std::acos(clampf(dot(L.r.learn[i].f,L.foreRef[i]),-1,1))/DEG;
#else
  return 0;
#endif
}
static float run(const Act&A,const Cal&c,int seed,Stat&el,Stat*fe=nullptr,Stat*jk=nullptr){
  std::mt19937 g(seed);std::normal_distribution<float>N(0,1);std::uniform_real_distribution<float>U(0,1);Lab L;L.r.reset();const float hab=10+6*N(g),habd=4+4*N(g);V3 guess[2];
  for(int i=0;i<2;i++){V3 ax=unit(cross(L.foreRef[i],unit(V3{N(g),N(g),N(g)})));guess[i]=rot(axisAngle(ax,c.err*DEG),L.foreRef[i]);
#ifndef OLD_RIG
    if(c.mode!=2)LEARN(L,i,guess[i],c.mode==0?1.f:0.f);
#endif
  }
  auto pick=[&](){ArmQ q;if(A.k.empty())q=reachQ(-25+95*U(g),-55+90*U(g),36+20*U(g));else{q=poseQ(A.k[(int)(U(g)*A.k.size())%A.k.size()]);}q.u=unit(q.u+V3{N(g),N(g),N(g)}*.09f);q.f=unit(q.f+V3{N(g),N(g),N(g)}*.09f);if(A.k.size()==8){const Q t=axisAngle(unit(q.u*.53f+q.f*.47f),25*DEG);q.u=rot(t,q.u);q.f=rot(t,q.f);}q.roll+=18*N(g);q.wx=hab+13*N(g);q.wy=habd+8*N(g);return q;};
  ArmQ from[2]={poseQ(1),poseQ(1)},to[2]={pick(),pick()};float t[2]={0,.3f},T_[2]={.6f,.7f};Probe p(L);const int n=(int)((c.mode!=2?60:25)/L.dt);
  for(int k=0;k<n;k++){Body b;for(int i=0;i<2;i++){t[i]+=L.dt/T_[i];if(t[i]>1.5f){t[i]=0;from[i]=to[i];to[i]=pick();T_[i]=.3f+.7f*U(g);}b.arm[i]=mix(from[i],to[i],jerk(t[i]));}Truth tr=L.drive(b);
    for(int i=0;i<2;i++){const Q h=norm(L.in.hand[i].wrist.r*inv(L.ref[i]));SETHAND(L,i,h,c.mode==0?1:0);if(c.err>0)L.in.hand[i].fore=rot(h,guess[i]);}
    L.solve();if(k*L.dt>(c.mode!=2?30:1))for(int i=0;i<2;i++){el.add(len(L.P(L.r.lowerarm(i))-tr.el[i]));shE.add(len(L.P(L.r.upperarm(i))-tr.sh[i]));{V3 S=L.P(L.r.upperarm(i)),W=L.P(L.r.hand(i)),u=unit(W-S),e=perp(L.P(L.r.lowerarm(i))-S,u),q=perp(tr.el[i]-S,u);if(len(e)>4&&len(q)>4)swE.add(std::fabs(std::atan2(dot(cross(e,q),u),dot(e,q)))/DEG);}}if(jk){p.step(&tr);}}
  if(fe)for(int i=0;i<2;i++)fe->add(foreErr(L,i));if(jk)jk->add(p.pop.pct(.999f));return 0;}
int main(int c,char**v){static const Cal cal[]={{"T-pose taken",0,0},{"T-pose taken, 20 deg wrong",20,0},{"guess off by 20, learning",20,1},{"guess off by 35, learning",35,1}};Stat tot[4];
  printf("%-30s","elbow off, mean / 95%, cm");for(auto&q:cal)printf(" | %-26s",q.n);puts("");
  for(auto&A:kAct){printf("%-30s",A.n);for(int q=0;q<4;q++){if(getenv("FAST")&&(q==1||q==3)){printf(" | -");continue;}Stat e,f;for(int s=0;s<kSeeds;s++)run(A,cal[q],100+s*7,e,&f);tot[q].v.insert(tot[q].v.end(),e.v.begin(),e.v.end());printf(" | %5.1f %5.1f  (fore %4.1f)   ",e.mean(),e.pct(.95f),f.mean());}printf(" | shoulder %.1f cm, swivel %.0f deg",shE.mean(),swE.mean());shE=swE=Stat{};puts("");}
  printf("%-30s","ALL");for(auto&t:tot)printf(" | %5.1f %5.1f                 ",t.mean(),t.pct(.95f));puts("");return 0;}
