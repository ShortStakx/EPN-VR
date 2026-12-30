// Which physical button does what. Pure logic: the plugin feeds in what the controllers report as a gamepad and gets back the gamepad the game should see.
#pragma once
#include <cstdint>
#include <cstdlib>
#include <cstring>
namespace vr {
enum Src{SrcNone,SrcA,SrcB,SrcX,SrcY,SrcLTrig,SrcRTrig,SrcLGrip,SrcRGrip,SrcLClick,SrcRClick,SrcRUp,SrcRDown,SrcMenu,SrcHoldA,SrcHoldB,SrcHoldX,SrcHoldY,SrcHoldLClick,SrcHoldRClick,SrcCount};
static const char*const kSrcName[SrcCount]={"Not used","A (right, lower)","B (right, upper)","X (left, lower)","Y (left, upper)","Left trigger","Right trigger","Left grip","Right grip","Left stick press","Right stick press","Right stick up","Right stick down","Menu button","Hold A","Hold B","Hold X","Hold Y","Hold left stick press","Hold right stick press"};
enum Act{ActFire,ActGrapple,ActJump,ActReload,ActSlow,ActPower,ActNextPower,ActMelee,ActBoard,ActNextGun,ActPrevGun,ActAim,ActMenu,ActLoadout,ActUp,ActDown,ActFlip,ActCount};
struct Pad{uint16_t b=0;uint8_t lt=0,rt=0;int16_t lx=0,ly=0,rx=0,ry=0;};
enum PadBit:uint16_t{PUp=1,PDown=2,PLeft=4,PRight=8,PStart=16,PBack=32,PL3=64,PR3=128,PLB=256,PRB=512,PA=0x1000,PB=0x2000,PX=0x4000,PY=0x8000};
struct Bound{Pad out;bool act[ActCount]={};float fire=0;};
class Binder{
  double down[SrcCount]={},up_[SrcCount]={};bool was[SrcCount]={},held[SrcCount]={};int stick=0;double stickAt=0;
  static int baseOf(int s){switch(s){case SrcHoldA:return SrcA;case SrcHoldB:return SrcB;case SrcHoldX:return SrcX;case SrcHoldY:return SrcY;case SrcHoldLClick:return SrcLClick;case SrcHoldRClick:return SrcRClick;}return 0;}
public:
  static constexpr double kHold=.35,kTap=.09;
  // use: binding per action. stickTaken: the right stick is busy (turning a flip), so it does not change weapons
  Bound step(const Pad&in,const int*use,double t,bool stickTaken){
    Bound r;bool p[SrcCount]={};p[SrcA]=in.b&PA;p[SrcB]=in.b&PX;p[SrcX]=in.b&PB;p[SrcY]=in.b&PY;p[SrcLTrig]=in.lt>(was[SrcLTrig]?45:110);p[SrcRTrig]=in.rt>(was[SrcRTrig]?20:34);/* a finger resting on a trigger must not press it twice */p[SrcLGrip]=in.b&PLB;p[SrcRGrip]=in.b&PRB;p[SrcLClick]=in.b&PL3;p[SrcRClick]=in.b&PR3;p[SrcMenu]=in.b&PStart;
    bool stickUsed=false,holdUsed[SrcCount]={};for(int a=0;a<ActCount;a++){int s=use[a];stickUsed|=s==SrcRUp||s==SrcRDown;if(s>=SrcHoldA&&s<SrcCount)holdUsed[baseOf(s)]=true;}
    int want=stickUsed&&!stickTaken&&std::abs((int)in.rx)<14000?(in.ry>24000?1:in.ry<-24000?-1:0):0;if(want!=stick){stick=want;stickAt=t;}bool tick=stick&&t-stickAt<.10;p[SrcRUp]=tick&&stick>0;p[SrcRDown]=tick&&stick<0;
    bool now[SrcCount]={};for(int s=1;s<SrcHoldA;s++){if(p[s]&&!was[s]){down[s]=t;held[s]=false;}if(!holdUsed[s]){now[s]=p[s];}
      else{ // the same button has a second job when held: the short press then happens on release
        if(p[s]&&t-down[s]>=kHold)held[s]=true;if(!p[s]&&was[s]&&!held[s])up_[s]=t;now[s]=!p[s]&&up_[s]>0&&t-up_[s]<kTap;}
      was[s]=p[s];}
    for(int s=SrcHoldA;s<SrcCount;s++){int b=baseOf(s);now[s]=p[b]&&held[b];}
    for(int a=0;a<ActCount;a++){int s=use[a];r.act[a]=s>0&&s<SrcCount&&now[s];}
    if(use[ActFlip]>0&&use[ActFlip]<SrcHoldA)r.act[ActFlip]=p[use[ActFlip]];       // a modifier: looks at the button itself, whatever else it does
    r.out.lx=in.lx;r.out.ly=in.ly;r.out.rx=in.rx;r.out.ry=stickUsed||stickTaken?0:in.ry;
    static const uint16_t bit[ActCount]={0,PLB,PA,PX,PB,PRB,PY,PR3,PL3,PRight,PLeft,0,PStart,PBack,PUp,PDown,0};for(int a=0;a<ActCount;a++)if(r.act[a])r.out.b|=bit[a];
    r.fire=use[ActFire]==SrcRTrig?in.rt/255.f:use[ActFire]==SrcLTrig?in.lt/255.f:r.act[ActFire]?1.f:0.f;r.out.rt=(uint8_t)(r.fire*255);r.out.lt=r.act[ActAim]?255:0;
    if(p[SrcMenu]){bool other=false;for(int a=0;a<ActCount;a++)other|=use[a]==SrcMenu;if(!other)r.out.b|=PStart;}                                                              // a real menu button always opens the menu
    if(in.b&PBack)r.out.b|=PBack;return r;}
};
}
