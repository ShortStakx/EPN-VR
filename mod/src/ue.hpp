// Thin layer over UEVR's C API. Everything is looked up by reflected name.
#pragma once
#ifdef _WIN32
#include <winsock2.h>
#endif
#include <windows.h>
#include <tlhelp32.h>
#include <string>
#include <vector>
#include <unordered_map>
#include <cstdio>
#include <cstdarg>
extern "C" {
#include "uevr/API.h"
}
#include "vmath.hpp"
namespace ue {
using namespace vr;
using Obj=void;
inline const UEVR_PluginInitializeParam*P=nullptr;inline FILE*logf_=nullptr;
inline void log(const char*f,...){char b[2048];va_list a;va_start(a,f);vsnprintf(b,sizeof b,f,a);va_end(a);if(logf_){SYSTEMTIME t;GetLocalTime(&t);fprintf(logf_,"%02d:%02d:%02d.%03d %s\n",t.wHour,t.wMinute,t.wSecond,t.wMilliseconds,b);fflush(logf_);}if(P)P->functions->log_info("[EPN-VR] %s",b);}
inline bool readable(const void*p,size_t n=8){if((uintptr_t)p<0x10000)return false;MEMORY_BASIC_INFORMATION m;if(!VirtualQuery(p,&m,sizeof m)||m.State!=MEM_COMMIT||(m.Protect&(PAGE_NOACCESS|PAGE_GUARD)))return false;return (uintptr_t)p+n<=(uintptr_t)m.BaseAddress+m.RegionSize;}
struct FName{int32_t a=0,b=0;bool operator==(const FName&o)const{return a==o.a&&b==o.b;}};
struct alignas(16) FTransform{Q r;V3 t;float p0=0;V3 s{1,1,1};float p1=0;};
struct TArr{void*data;int32_t num,max;};
struct Hit{int32_t face;float time,dist;V3 loc,impact,normal,inormal,start,end;float pen;int32_t item;uint8_t elem,flags,pad[2];uint8_t rest[40];};
static_assert(sizeof(FTransform)==48);static_assert(sizeof(Hit)==136);
inline T toT(const FTransform&f){return{norm(f.r),f.t,std::fabs(f.s.x)>1e-5f?f.s.x:1e-5f};}
inline FTransform fromT(const T&t){FTransform f;f.r=t.r;f.t=t.p;f.s={t.s,t.s,t.s};return f;}
inline FName name(const wchar_t*s){FName n;P->sdk->fname->constructor((UEVR_FNameHandle)&n,s,1);return n;}
inline std::string str(const FName&n){wchar_t b[256]={0};unsigned k=P->sdk->fname->to_string((UEVR_FNameHandle)&n,nullptr,0);if(!k||k>250)return"";P->sdk->fname->to_string((UEVR_FNameHandle)&n,b,k+1);std::string r;for(unsigned i=0;i<k&&b[i];i++)r+=(char)b[i];return r;}
inline Obj* find(const wchar_t*n){return P->sdk->uobject_array->find_uobject(n);}
inline Obj* cls(Obj*o){return P->sdk->uobject->get_class((UEVR_UObjectHandle)o);}
inline std::string nameOf(Obj*o){if(!o)return"null";auto*n=(FName*)P->sdk->uobject->get_fname((UEVR_UObjectHandle)o);return n?str(*n):"";}
inline bool isA(Obj*o,Obj*c){return o&&c&&P->sdk->uobject->is_a((UEVR_UObjectHandle)o,(UEVR_UClassHandle)c);}
// Liveness without UEVR's UObjectHook (which taxes every object the game creates): remember the object's slot in the
// engine's object array while it is alive, then compare the slot later. Never touches the object's own memory again.
inline std::unordered_map<Obj*,int> slots;
inline Obj* atSlot(int i){static auto arr=P->sdk->functions->get_uobject_array();return arr&&i>=0&&i<P->sdk->uobject_array->get_object_count(arr)?(Obj*)P->sdk->uobject_array->get_object(arr,i):nullptr;}
inline void track(Obj*o){if(!o)return;int i=*(int*)((uint8_t*)o+0xc);if(atSlot(i)==o)slots[o]=i;}
inline bool alive(Obj*o){if(!o)return false;auto it=slots.find(o);if(it==slots.end())return false;if(atSlot(it->second)==o)return true;slots.erase(it);return false;}
struct Class{const wchar_t*path;Obj*c=nullptr;unsigned miss=0;Obj*get(){if(!c&&miss++%900==0)c=find(path);return c;}};   // looking through every object in the game takes 20 ms, so a miss is not repeated every frame
inline Class cScene{L"Class /Script/Engine.SceneComponent"},cPrim{L"Class /Script/Engine.PrimitiveComponent"},cSkin{L"Class /Script/Engine.SkinnedMeshComponent"},cPose{L"Class /Script/Engine.PoseableMeshComponent"},
  cActor{L"Class /Script/Engine.Actor"},cPCM{L"Class /Script/Engine.PlayerCameraManager"},cKSL{L"Class /Script/Engine.KismetSystemLibrary"},cSMC{L"Class /Script/Engine.StaticMeshComponent"},cPC{L"Class /Script/Engine.PlayerController"},
  cHuman{L"Class /Script/Greylock.Human"},cWeapon{L"Class /Script/Greylock.Weapon"},cGLPCM{L"Class /Script/Greylock.GLPlayerCameraManager"},cHandTool{L"Class /Script/Greylock.HandTool"},cALS{L"Class /Script/ALSV4_CPP.ALSBaseCharacter"},cProj{L"Class /Script/Greylock.Projectile"},cChar{L"Class /Script/Engine.Character"},cCMC{L"Class /Script/Engine.CharacterMovementComponent"},cCapsule{L"Class /Script/Engine.CapsuleComponent"};
inline void* findUp(Obj*k,const wchar_t*n,bool fn){for(int i=0;k&&i<40;i++){void*r=fn?(void*)P->sdk->ustruct->find_function((UEVR_UStructHandle)k,n):(void*)P->sdk->ustruct->find_property((UEVR_UStructHandle)k,n);if(r)return r;k=P->sdk->ustruct->get_super_struct((UEVR_UStructHandle)k);}return nullptr;}
struct Fn{Class*c;const wchar_t*n;void*f=nullptr;bool tried=false;
  void* get(){if(!f&&!tried){if(auto*k=c->get()){f=findUp(k,n,true);tried=true;if(!f)log("missing function %ls.%ls",c->path,n);}}return f;}
  bool call(Obj*o,void*params){auto*x=get();if(!x||!o)return false;P->sdk->uobject->process_event((UEVR_UObjectHandle)o,(UEVR_UFunctionHandle)x,params);return true;}};
struct Prop{Class*c;const wchar_t*n;int fallback;int off=-1;void*bp=nullptr;bool tried=false;
  void look(){if(tried)return;auto*k=c->get();if(!k)return;tried=true;auto*p=(UEVR_FPropertyHandle)findUp(k,n,false);if(p){off=P->sdk->fproperty->get_offset(p);bp=p;if(fallback>0&&off!=fallback)log("note: %ls moved 0x%x -> 0x%x (game was updated)",n,fallback,off);}else log("missing property %ls",n);}
  int offset(){look();return off;}
  template<class A>A get(Obj*o,A d={}){look();if(!o||off<0)return d;return *(A*)((uint8_t*)o+off);}
  template<class A>void set(Obj*o,A v){look();if(o&&off>=0)*(A*)((uint8_t*)o+off)=v;}
  bool b(Obj*o){look();if(!o||!bp)return false;return P->sdk->fboolproperty->get_value_from_object((UEVR_FBoolPropertyHandle)bp,o);}
};
inline Fn fSetWT{&cScene,L"K2_SetWorldTransform"},fGetWT{&cScene,L"K2_GetComponentToWorld"},fSock{&cScene,L"GetSocketTransform"},fHasSock{&cScene,L"DoesSocketExist"},fVis{&cScene,L"SetVisibility"},
  fMainPass{&cPrim,L"SetRenderInMainPass"},fShadow{&cPrim,L"SetCastShadow"},fColl{&cPrim,L"SetCollisionEnabled"},fNumMat{&cPrim,L"GetNumMaterials"},fGetMat{&cPrim,L"GetMaterial"},fSetMat{&cPrim,L"SetMaterial"},fBounds{&cPrim,L"SetBoundsScale"},
  fSetMesh{&cSkin,L"SetSkeletalMesh"},fMaster{&cSkin,L"SetMasterPoseComponent"},fNumBones{&cSkin,L"GetNumBones"},fBoneName{&cSkin,L"GetBoneName"},fParent{&cSkin,L"GetParentBone"},
  fCopy{&cPose,L"CopyPoseFromSkeletalComponent"},fSetBone{&cPose,L"SetBoneTransformByName"},fDestroy{&cActor,L"K2_DestroyComponent"},fEyes{&cActor,L"GetActorEyesViewPoint"},
  fCamLoc{&cPCM,L"GetCameraLocation"},fCamRot{&cPCM,L"GetCameraRotation"},fTrace{&cKSL,L"SphereTraceSingle"},fSetSM{&cSMC,L"SetStaticMesh"},fDead{&cHuman,L"GetIsDead"},fSockBone{&cSkin,L"GetSocketBoneName"},fLaunch{&cChar,L"LaunchCharacter"},fSim{&cScene,L"IsSimulatingPhysics"},fMass{&cPrim,L"GetMass"},
  fSetLin{&cPrim,L"SetPhysicsLinearVelocity"},fGetLin{&cPrim,L"GetPhysicsLinearVelocityAtPoint"},fSetAng{&cPrim,L"SetPhysicsAngularVelocityInRadians"},fImpulse{&cPrim,L"AddImpulseAtLocation"},fAuth{&cActor,L"HasAuthority"},fLoad{&cKSL,L"LoadAsset_Blocking"};
inline Prop pAttParent{&cScene,L"AttachParent",0xc0},pAttSocket{&cScene,L"AttachSocketName",0xc8},pRoot{&cActor,L"RootComponent",0x130},pEquip{&cHuman,L"EquipmentActors",0xf68},pEquipIx{&cHuman,L"EquippedIndex",0x1318},pPCM{&cPC,L"PlayerCameraManager",0x2b8},
  pSkelMesh{&cSkin,L"SkeletalMesh",0x480},pAnimOpt{&cSkin,L"VisibilityBasedAnimTickOption",0x604},pCharMesh{&cALS,L"Mesh",0x280},pMove{&cALS,L"CharacterMovement",0x288},pAimRot{&cALS,L"AimingRotation",0x740},pSliding{&cALS,L"bIsSliding",0},
  pHands{&cGLPCM,L"FPHands",0x28d0},pCamState{&cGLPCM,L"CamState",0x29c1},pProxy{&cGLPCM,L"ProxyHandTool",0x2a70},pFPBoard{&cGLPCM,L"HoverboardComp",0x2940},pFPLegs{&cGLPCM,L"HoverboardLegs",0x2948},pThrow{&cGLPCM,L"ThrowingClass",0x2a78},
  pCurTool{&cHuman,L"CurrentHandTool",0x1350},pReloading{&cHuman,L"bIsReloading",0},pGrapState{&cHuman,L"GrappleState",0x1838},pWallDist{&cHuman,L"SurfWallCheckDist",0xcc8},pWallSpeed{&cHuman,L"MinimumWallGrindSpeed",0x2204},pWallAir{&cHuman,L"MinAirtimeToGrind",0x2214},pSolidRope{&cHuman,L"bRepUseSolidRopeGrapple",0},pGrapRes{&cHuman,L"CurrentGrappleResult",0x15e0},pBoard{&cHuman,L"HoverboardMesh",0x19a0},pWallrun{&cHuman,L"bWasWallrunLastFrame",0},
  pAA1{&cHuman,L"AutoAimRadius",0x2100},pAA2{&cHuman,L"AutoAimRadiusNew",0x2104},pGrapR{&cHuman,L"GrappleHookRadius",0x1500},pGrapL{&cHuman,L"GrappleHookLength",0x14f4},pGrapHL{&cHuman,L"HaloGrappleHookLength",0x14f8},pGrapPot{&cHuman,L"PotentialGrappleResult",0x1638},pGrapKeep{&cHuman,L"PreserveGrappleDot",0x1820},pGrapDot{&cHuman,L"GrappleDotProductToKillHook",0x15dc},
  pHolder{&cHandTool,L"Holder",0x358},pBurst{&cWeapon,L"CurrentBurstCounter",0x544};
inline Class cMove{L"Class /Script/Engine.MovementComponent"};inline Prop pVel{&cMove,L"Velocity",0xc4},pCursor{&cPC,L"bShowMouseCursor",0},pMode{&cCMC,L"MovementMode",0x168};
// --- how big the world is. The game builds everybody 1.84 times life size (its player is 3.3 m tall), so in a headset the plain truth is a world of giants.
// All of the mod's own rules are in real centimetres. Every place, size and speed that comes from the engine is divided by kBig on the way in and
// multiplied by it on the way out, here and nowhere else. What is attached to something (a relative place) needs no change
inline float big=1;
inline V3 inV(V3 v){return v*(1/big);}inline V3 outV(V3 v){return v*big;}
inline T inT(T t){t.p=inV(t.p);t.s/=big;return t;}inline T outT(T t){t.p=outV(t.p);t.s*=big;return t;}
inline FTransform outF(FTransform f){f.t=outV(f.t);f.s=outV(f.s);return f;}
// --- typed calls
inline int fastWT=0;   // reads the cached world transform straight from the component once proven identical to the engine's answer
inline T getWT(Obj*c){auto*d=(FTransform*)((uint8_t*)c+0x1c0);if(fastWT>0)return inT(toT(*d));struct alignas(16){FTransform r;}p;fGetWT.call(c,&p);if(fastWT<=0&&fastWT>-3){bool same=std::fabs(d->t.x-p.r.t.x)+std::fabs(d->t.y-p.r.t.y)+std::fabs(d->t.z-p.r.t.z)<.01f&&std::fabs(std::fabs(qdot(d->r,p.r.r))-1)<1e-4f&&std::fabs(d->s.x-p.r.s.x)<1e-4f;static int good=0;if(!same)fastWT--;else if(++good>=8){fastWT=1;log("fast path: component transforms");}}return inT(toT(p.r));}
inline void setWT(Obj*c,const T&t){struct alignas(16){FTransform t;bool sweep;uint8_t pad[3];Hit h;bool tele;uint8_t pad2[3];}p{};static_assert(offsetof(decltype(p),h)==52&&offsetof(decltype(p),tele)==188);p.t=fromT(outT(t));p.tele=true;fSetWT.call(c,&p);}
inline T socket(Obj*c,FName n,int space){struct alignas(16){FName n;uint8_t s;uint8_t pad[7];FTransform r;}p{};p.n=n;p.s=(uint8_t)space;fSock.call(c,&p);return space?toT(p.r):inT(toT(p.r));}   // 0 world, 2 component
inline bool hasSocket(Obj*c,FName n){struct{FName n;bool r;}p{n,false};fHasSock.call(c,&p);return p.r;}
inline void bool1(Fn&f,Obj*c,bool v){struct{bool v;uint8_t pad[7];}p{v,{}};f.call(c,&p);}
inline void visible(Obj*c,bool v,bool kids=false){struct{bool v,k;uint8_t pad[6];}p{v,kids,{}};fVis.call(c,&p);}
inline Obj* addComp(Obj*actor,Class&c){auto*k=c.get();return k&&actor?P->sdk->functions->add_component_by_class((UEVR_UObjectHandle)actor,(UEVR_UClassHandle)k,false):nullptr;}
inline void destroy(Obj*actor,Obj*comp){struct{Obj*c;}p{comp};fDestroy.call(actor,&p);}
inline bool sphere(Obj*world,V3 a,V3 b,float r,Obj**ignore,int n,Hit&h,bool exact=false/* the drawn triangles, not the simple shape */){struct alignas(8){Obj*w;V3 s,e;float r;uint8_t ch;bool cx;uint8_t pad[2];TArr ig;uint8_t dbg;uint8_t pad2[3];Hit h;bool self;uint8_t pad3[3];float c1[4],c2[4];float t;bool ret;uint8_t pad4[3];}p{};
  static_assert(offsetof(decltype(p),ig)==40&&offsetof(decltype(p),h)==60&&offsetof(decltype(p),self)==196&&offsetof(decltype(p),t)==232&&offsetof(decltype(p),ret)==236);
  static Obj*cdo=nullptr;if(!cdo&&cKSL.get())cdo=P->sdk->uclass->get_class_default_object((UEVR_UClassHandle)cKSL.c);p.w=world;p.s=outV(a);p.e=outV(b);p.r=r*big;p.ch=0;p.cx=exact;p.ig={ignore,n,n};p.self=true;if(!fTrace.call(cdo,&p))return false;h=p.h;h.loc=inV(h.loc);h.impact=inV(h.impact);h.start=inV(h.start);h.end=inV(h.end);h.dist/=big;h.pen/=big;return p.ret;}
inline bool simulating(Obj*c,FName b){struct{FName b;bool r;uint8_t pad[3];}p{b,false,{}};fSim.call(c,&p);return p.r;}
inline float massOf(Obj*c){struct{float m;}p{0};fMass.call(c,&p);return p.m;}
inline V3 velAt(Obj*c,V3 at,FName b){struct{V3 at;FName b;V3 r;}p{outV(at),b,{}};fGetLin.call(c,&p);return inV(p.r);}
inline void setVel(Fn&f,Obj*c,V3 v,FName b){struct{V3 v;bool add;uint8_t pad[3];FName b;}p{&f==&fSetLin?outV(v):v,false,{},b};static_assert(offsetof(decltype(p),b)==16);f.call(c,&p);}
inline void impulse(Obj*c,V3 i,V3 at,FName b){struct{V3 i,at;FName b;}p{outV(i),outV(at),b};fImpulse.call(c,&p);}
inline void launch(Obj*pawn,V3 v){struct{V3 v;bool xy,z;uint8_t pad[2];}p{v,true,true,{}};fLaunch.call(pawn,&p);}
}
