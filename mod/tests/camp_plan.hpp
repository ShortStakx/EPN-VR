// The place you stand in while a menu is open: a small camp on a floating island, made of the game's own models. This file is only the plan:
// what stands where, how big, and how it moves. No engine in here, so the tests and the preview tool (tests/camp_view.cpp) use the same plan as the game.
// Measures are centimetres. Forward (x) is towards the menu, y is to the right, z is up, 0 is the ground under your feet.
#pragma once
#include "../src/vmath.hpp"
#include <vector>
#include <cstdint>
namespace camp {
using namespace vr;
// The game's models. The first that exists is used; a model with none is simply not there
enum M{Rock,Hearth,Flame,Flame2,Tent,Pine,PineB,Cherry,Birch,Board,Cloud,Map,Grass,Flowers,Tuft,MCount};
struct Model{const wchar_t*path[4];};
inline const Model kModel[MCount]={
  {{L"/Game/RockFall/StaticMeshes/Rock2/SM_Rock2B.SM_Rock2B",L"/Game/sA_Megapack_v1/sA_StylizedAttacksPack/Models/SM_DebrisRock_1.SM_DebrisRock_1",L"/Game/sA_Megapack_v1/sA_StylizedAttacksPack/Models/SM_Meteor.SM_Meteor",L"/Engine/BasicShapes/Cylinder.Cylinder"}},
  {{L"/Game/StylizedFirePlace/Meshes/SM_Fireplace.SM_Fireplace"}},
  {{L"/Game/StylizedFirePlace/Meshes/SM_Fire.SM_Fire"}},{{L"/Game/StylizedFirePlace/Meshes/SM_Fire.SM_Fire"}}/* the second one, inside the first: SM_Fire_2 is the blue one of the powers */,
  {{L"/Game/Polygon-MegaSurvivalKit/Models/SM_Tent_A_01.SM_Tent_A_01"}},
  {{L"/Game/StylizedForestPackV2/Assets/PineTreeTall-1.PineTreeTall-1",L"/Game/StylizedForestPackV2/Assets/PineTreeTall-2.PineTreeTall-2"}},
  {{L"/Game/StylizedForestPackV2/Assets/PineTreeTall-2.PineTreeTall-2",L"/Game/StylizedForestPackV2/Assets/PineTreeTall-1.PineTreeTall-1"}},
  {{L"/Game/StylizedForestPackV2/Assets/CherryTree-1.CherryTree-1",L"/Game/PolyStyleNature/Meshes/Trees/sm_tree_08.sm_tree_08"}},
  {{L"/Game/PolyStyleNature/Meshes/Trees/sm_tree_01.sm_tree_01",L"/Game/PolyStyleNature/Meshes/Trees/sm_tree_08.sm_tree_08"}},
  {{L"/Game/HoverBoard/Models/SM_HoverBoard.SM_HoverBoard"}},
  {{L"/Game/Meshes/SM_Merged_Cloud.SM_Merged_Cloud"}},
  {{L"/Game/Camping/Meshes/SM_Map.SM_Map"}},
  {{L"/Game/DynamicGrassSystem/Meshes/grassMesh1_SM.grassMesh1_SM",L"/Game/DynamicGrassSystem/Meshes/grassMesh2_SM.grassMesh2_SM"}},
  {{L"/Game/DynamicGrassSystem/Meshes/grassMesh1_SM_Flowers.grassMesh1_SM_Flowers",L"/Game/DynamicGrassSystem/Meshes/grassMesh1_SM_FlowersY.grassMesh1_SM_FlowersY"}},
  {{L"/Game/DynamicGrassSystem/Meshes/grassMesh3_SM.grassMesh3_SM",L"/Game/DynamicGrassSystem/Meshes/grassMesh2_SM.grassMesh2_SM"}}};
// what the top of the ground wears, so that it reads as the game's islands and not as a boulder
// The rock's own finish is a dark brown tint made for flying gravel, so stones wear the plain grey one it is made from
inline const wchar_t*const kStone[]={L"/Game/RockFall/StaticMeshes/Rock2/Materials/M_Rock2.M_Rock2"};
inline const wchar_t*const kTurf[]={L"/Game/Earth/Mats/Grass/M_Grass2_Inst.M_Grass2_Inst",L"/Game/Earth/Mats/Grass/M_Grass2.M_Grass2"};
constexpr V3 kGrassColour{.045186f,.090842f,.030713f};          // the game's first ground colour (MPC_Earth, Index0); the finish on its own is a loud green

enum Flag:unsigned{OnGround=1,/* stands on whatever the ground does there */ Root=2,/* placed by its foot, not by the middle of its outline: trees */ Stretch=4,/* all three sizes are given */ Shadow=8,Turf=16,Flip=32,/* upside down */ Floats=64/* not part of the island you stand on */};
enum Life{Still,Burns,Hovers,Drifts};
// want: x,y,z in cm. Without Stretch only the first that is not 0 counts, and the model keeps its shape
struct Part{int model;V3 at;V3 want;float yaw=0,pitch=0,roll=0;unsigned flags=0;int life=Still;float sink=0;};
constexpr float kGroundX=2700,kGroundY=2600,kGroundZ=170;      // the island's top
constexpr float kEdge=1130;                                    // as far out as anything stands
inline V3 polar(float az,float d,float z=0){return{std::cos(az*DEG)*d,std::sin(az*DEG)*d,z};}
// The game's cloud model is three crossed sheets of its EasyFog material. What that looks like on its own has not been seen, and as plain sheets it
// would spoil everything, so the clouds are left to the game's sky, which has its own. true brings six of them back
constexpr bool kClouds=false;
constexpr float kFireAz=49,kFireD=715,kTentAz=-55,kTentD=800;
inline const std::vector<Part>& plan(){static const std::vector<Part> all=[]{std::vector<Part> v;const unsigned S=Shadow,G=OnGround|Shadow,W=OnGround|Shadow|Root;
  // the island: part 0 is what you stand on. The rest of it hangs below
  v.push_back({Rock,{0,0,0},{kGroundX,kGroundY,kGroundZ},0,0,0,Stretch|Turf|S});
  v.push_back({Rock,{40,-30,-95},{2380,2260,900},35,0,0,Stretch|Flip|S});
  v.push_back({Rock,{-140,110,-520},{1450,1320,1300},110,0,0,Stretch|Flip});
  // the fire, to the right of the menu, as big as the game builds it (1.5 times the model): logs you could sit on, two flames one in the other
  v.push_back({Hearth,polar(kFireAz,kFireD),{478,0,0},20,0,0,G,Still,38});
  v.push_back({Flame,polar(kFireAz,kFireD,22),{0,0,215},0,0,0,OnGround,Burns});
  v.push_back({Flame2,polar(kFireAz,kFireD,22),{0,0,150},140,0,0,OnGround,Burns});
  // the tent, to the left, twice the model as in the game's camps, its opening (+x) towards you and the fire
  v.push_back({Tent,polar(kTentAz,kTentD),{606,0,0},108,0,0,G,Still,6});
  v.push_back({Map,polar(-27,520),{70,0,0},-20,0,0,G,Still,0});
  // your board, waiting beside the fire
  v.push_back({Board,polar(83,470,62),{237,0,0},150,-6,16,OnGround|S,Hovers});
  // trees frame the view and never stand behind the menu. The sun is always at -140 (sunYaw), and they leave a gap there: light on you, the tent and the fire
  v.push_back({Pine,polar(-44,1110),{0,0,1290},25,0,0,W,Still,14});
  v.push_back({PineB,polar(-67,1190),{0,0,1150},130,0,0,W,Still,14});
  v.push_back({Pine,polar(43,1125),{0,0,1180},200,0,0,W,Still,14});
  v.push_back({Cherry,polar(66,1060),{0,0,790},80,0,0,W,Still,12});
  v.push_back({Birch,polar(-117,940),{0,0,960},10,0,0,W,Still,10});
  v.push_back({PineB,polar(112,1030),{0,0,1120},300,0,0,W,Still,14});
  v.push_back({Pine,polar(150,1070),{0,0,1220},75,0,0,W,Still,14});
  v.push_back({PineB,polar(-172,1080),{0,0,1080},210,0,0,W,Still,14});
  // stones: some along the edge, two by the board, two small ones near your feet
  v.push_back({Rock,polar(29,840),{120,0,0},70,0,0,G,Still,18});
  v.push_back({Rock,polar(78,760),{95,0,0},160,0,0,G,Still,16});
  v.push_back({Rock,polar(-17,1010),{190,0,0},15,0,0,G,Still,45});
  v.push_back({Rock,polar(19,1060),{230,0,0},240,0,0,G,Still,60});
  v.push_back({Rock,polar(97,820),{210,0,0},320,0,0,G,Still,45});
  v.push_back({Rock,polar(-84,720),{140,0,0},100,0,0,G,Still,30});
  v.push_back({Rock,polar(-160,700),{170,0,0},190,0,0,G,Still,36});
  v.push_back({Rock,polar(-31,230),{38,0,0},45,0,0,G,Still,8});
  v.push_back({Rock,polar(24,265),{27,0,0},300,0,0,G,Still,6});
  // islets, far off and away from the middle
  struct I{float az,d,z,s;int tree;};for(auto&i:{I{-44,6200,-700,.62f,Pine},I{50,8800,500,.95f,PineB},I{-19,14500,-2600,1.1f,Cherry},I{104,7600,-300,.8f,Birch},I{-122,9500,900,1.2f,Pine}}){V3 c=polar(i.az,i.d,i.z);float s=i.s;
    v.push_back({Rock,c,{1900*s,1600*s,150*s},i.az*3,0,0,Stretch|Turf|Floats});v.push_back({Rock,c+V3{0,0,-60*s},{1650*s,1400*s,1500*s},i.az*3+40,0,0,Stretch|Flip|Floats});v.push_back({i.tree,c+V3{120*s,-90*s,-20*s},{0,0,1000*s},i.az,0,0,Root|Floats});}
  // clouds, their tops below the ground you stand on, and none under the menu
  if(kClouds){struct C{float az,d,w;};for(auto&c:{C{-47,5200,2600},C{41,7000,3400},C{-84,4600,2300},C{88,5800,3000},C{146,6400,3300},C{-128,5600,2700}})v.push_back({Cloud,polar(c.az,c.d,-c.w-500),{c.w,0,0},c.az*2,0,0,Floats,Drifts});}
  return v;}();return all;}

struct Box3{V3 lo,hi;V3 size()const{return hi-lo;}bool ok()const{V3 s=hi-lo;return finite(lo)&&finite(hi)&&s.x>.01f&&s.y>.01f&&s.z>.001f&&len(s)<1e6f;}};
struct Put{Q r;V3 p,s{1,1,1};};
inline V3 mul(V3 a,V3 b){return{a.x*b.x,a.y*b.y,a.z*b.z};}
inline V3 put(const Put&t,V3 v){return t.p+rot(t.r,mul(v,t.s));}
// where a model goes, given its own outline. ground: height of the ground there. k: how far the camp is spread out
inline Put fit(const Part&a,const Box3&b,float ground,float k){V3 z=b.size(),w=a.want;Put t;const bool full=a.flags&Stretch,own=!(a.flags&Floats);if(full){float e=own?k:1;t.s={w.x*e/z.x,w.y*e/z.y,w.z/z.z};}else{float s=w.x>0?w.x/std::max(z.x,z.y):w.z>0?w.z/z.z:1;t.s={s,s,s};}
  Q q=yawQ(a.yaw*DEG);if(a.flags&Flip)q=norm(q*axisAngle({1,0,0},PI));if(a.pitch||a.roll)q=norm(q*fromRot({a.pitch,0,a.roll}));t.r=q;
  V3 at=a.at;if(own){at.x*=k;at.y*=k;}at.z+=(a.flags&OnGround?ground:0)-a.sink;if(a.flags&Root){t.p=at;return t;}
  V3 foot{(b.lo.x+b.hi.x)/2,(b.lo.y+b.hi.y)/2,full&&!(a.flags&Flip)?b.hi.z:b.lo.z};/* the pieces of an island hang from the height given, everything else stands on it */t.p=at-rot(q,mul(foot,t.s));return t;}
// the outline once placed
inline Box3 outline(const Put&t,const Box3&b){Box3 o{{1e9f,1e9f,1e9f},{-1e9f,-1e9f,-1e9f}};for(int i=0;i<8;i++){V3 v=put(t,{i&1?b.hi.x:b.lo.x,i&2?b.hi.y:b.lo.y,i&4?b.hi.z:b.lo.z});o.lo={std::min(o.lo.x,v.x),std::min(o.lo.y,v.y),std::min(o.lo.z,v.z)};o.hi={std::max(o.hi.x,v.x),std::max(o.hi.y,v.y),std::max(o.hi.z,v.z)};}return o;}

// The menu glides round to wherever you turn, so a whole ring has to stay free, not just the place it hangs at first
constexpr float kRing=315;                                     // what the plan above leaves free
inline float ring(float distance,float height,float aspect){return std::hypot(distance*100,height*aspect*50)+45;}
inline float spread(float distance,float height,float aspect){return clampf(ring(distance,height,aspect)/kRing,1,2.4f);}

// The ground's own shape, measured once: a grid of heights, with holes where the island has ended
struct Heights{static constexpr int N=25;float z[N*N]={};bool hit[N*N]={};bool ready=false;float zero=0;
  static V3 spot(int i){return{((i%N)/(N-1.f)-.5f)*kGroundX,((i/N)/(N-1.f)-.5f)*kGroundY,0};}
  bool at(V3 p,float&h)const{float x=(p.x/kGroundX+.5f)*(N-1),y=(p.y/kGroundY+.5f)*(N-1);if(!ready||!(x>=0&&y>=0&&x<=N-1&&y<=N-1))return false;int a=std::min((int)x,N-2),b=std::min((int)y,N-2);float u=x-a,v=y-b;const int i=b*N+a;if(!hit[i]||!hit[i+1]||!hit[i+N]||!hit[i+N+1])return false;h=lerpf(lerpf(z[i],z[i+1],u),lerpf(z[i+N],z[i+N+1],u),v);return true;}
  // your feet are on the highest thing within a step, and that is zero
  bool settle(){float top=-1e9f;for(int i=0;i<N*N;i++)if(hit[i]&&len(spot(i))<130)top=std::max(top,z[i]);if(top<-1e8f)return false;zero=top;for(int i=0;i<N*N;i++)z[i]-=top;ready=true;return true;}
  // SM_Rock2B's own top, read from the model, for when it cannot be measured in the game
  void guess(){for(int i=0;i<N*N;i++){V3 p=spot(i);float e=std::hypot(p.x/(kGroundX/2),p.y/(kGroundY/2));hit[i]=e<.93f;z[i]=-62*std::pow(e,3.5f);}zero=0;ready=true;}};
// something that would stand over the edge comes in until there is ground under it
inline Part settled(Part a,const Heights&h,float&ground){ground=0;if(!(a.flags&OnGround)||!h.ready)return a;Part b=a;for(int i=0;i<12;i++){float z;if(h.at(b.at,z)){ground=z;return b;}b.at.x*=.96f;b.at.y*=.96f;}return a;}

// Grass and flowers: thicker towards the edge, short and thin where you stand. The same every time
struct Blade{int model;V3 at;float yaw,high;};
inline std::vector<Blade> meadow(const Heights&h){std::vector<Blade> o;constexpr int C=80;constexpr float cell=kGroundX/C;std::vector<int16_t> at(C*C,-1);/* one plant to a cell of 34 cm, so that looking for neighbours is cheap */uint32_t s=20817;auto r=[&]{s^=s<<13;s^=s>>17;s^=s<<5;return(s&0xffffff)/16777216.f;};
  for(int i=0;i<16000&&o.size()<900;i++){V3 p{(r()-.5f)*kGroundX*.97f,(r()-.5f)*kGroundY*.97f,0};float d=len(p),yaw=r()*360,pick=r(),keep=r(),tall=r();if(d<85||d>kEdge+130)continue;
    // it grows in patches, with bare ground between them
    float patch=.5f+.25f*std::sin(p.x*.0113f+1.3f)*std::cos(p.y*.0097f)+.25f*std::sin(p.x*.0061f-p.y*.0149f+.7f);if(keep>(d<220?.6f:d<450?.8f:1.f)*sstep(.22f,.55f,patch+(d<420?.16f:0)+.3f*sstep(800,1150,d)))continue;
    if(len(p-polar(kFireAz,kFireD))<225/* not in the fire */||len(p-polar(kTentAz,kTentD))<265/* nor in the tent */)continue;int cx=std::clamp((int)(p.x/cell+C/2),0,C-1),cy=std::clamp((int)(p.y/cell+C/2),0,C-1);bool bad=false;for(int y=std::max(0,cy-1);y<=std::min(C-1,cy+1)&&!bad;y++)for(int x=std::max(0,cx-1);x<=std::min(C-1,cx+1);x++){int n=at[y*C+x];if(n>=0&&std::hypot(o[n].at.x-p.x,o[n].at.y-p.y)<29)bad=true;}if(bad)continue;float z=0;if(h.ready&&!h.at(p,z))continue;
    bool flower=pick<.12f&&d>230;at[cy*C+cx]=(int16_t)o.size();o.push_back({flower?Flowers:pick<.55f?Grass:Tuft,{p.x,p.y,z-3},yaw,lerpf(24,68,sstep(160,1000,d))*(.75f+.5f*tall)});}
  return o;}

// ---- life. t is our own clock: the game's stands still in the pause menu
inline float flicker(double t){float a=(float)std::fmod(t,1000.);return .5f+.5f*(.45f*std::sin(a*9.7f)+.30f*std::sin(a*17.3f+1.7f)+.25f*std::sin(a*29.1f+.6f));}   // 0..1
struct Stir{V3 move,grow{1,1,1};float turn=0;};
inline Stir stir(const Part&a,int seed,double t){Stir o;float s=(float)std::fmod(t,3600.);if(a.life==Burns){float f=flicker(t+seed*.37),g=flicker(t*.8+seed*1.9+5);o.grow={.94f+.10f*g,.94f+.10f*g,.84f+.26f*f};o.turn=6*std::sin(s*1.9f+seed);}
  else if(a.life==Hovers){o.move.z=3.2f*std::sin(s*1.05f);o.turn=1.4f*std::sin(s*.6f);}
  else if(a.life==Drifts){const float span=2600;float u=std::fmod(s*(9+seed%5*2.f)+seed*977.f,span*2);u=(u<span?u:span*2-u)/span;/* there and back, too slow to see it turn */o.move={0,(u*u*(3-2*u)-.5f)*span,18*std::sin(s*.09f+seed)};}return o;}
inline Put stirred(Put t,const Stir&s){t.p+=s.move;t.s=mul(t.s,s.grow);if(s.turn)t.r=norm(yawQ(s.turn*DEG)*t.r);return t;}
}
