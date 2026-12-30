// What the plugin shows the Workshop while the game runs. One block of shared memory, written once per frame, only while the Workshop is open.
#pragma once
#include "vmath.hpp"
#include <cstdint>
namespace vr {
constexpr uint32_t kLiveMagic=0x31564c45;constexpr const wchar_t*kLiveName=L"Local\\EPNVR_Workshop_1";
struct LiveData{
  uint32_t magic,size;volatile uint32_t seq;uint32_t frame;          // seq is odd while being written
  volatile uint32_t beat;                                       // the Workshop counts this up
  volatile uint32_t cmdLearn;                                   // the Workshop raises this to ask for the next reload to be recorded again
  uint32_t learnSeen;
  char weapon[96],mesh[96],state[48],note[200];
  int32_t active,bones,rounds,maxRounds,reloadOn,learning;
  T cs[160],gun,seated,held,drop,head,handRaw[2],handOut[2];V3 pouch[2];
  int32_t gunOn,seatedOn,heldOn,dropOn,twoHand,block,nearPouch;
  float slide,guide,along,lagCm[2],msTick,msView,fps,speed;
};
}
