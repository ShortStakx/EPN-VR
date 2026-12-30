#pragma once
#include "vmath.hpp"
#include <algorithm>
#include <array>
#include <chrono>
namespace vr {
struct Meter{double acc=0,peak=0,avg=0,worst=0;int n=0;using C=std::chrono::steady_clock;C::time_point t;void begin(){t=C::now();}void end(){double u=std::chrono::duration<double,std::micro>(C::now()-t).count();acc+=u;peak=std::max(peak,u);if(++n>=180){avg=acc/n;worst=peak;acc=peak=0;n=0;}}};
// Which step of a frame took long. A stall you can feel is 5 ms or more, and a name beats a guess
struct Steps{using C=std::chrono::steady_clock;C::time_point t;const char*worst="";double ms=0;void begin(){t=C::now();ms=0;worst="";}void at(const char*n){auto q=C::now();double d=std::chrono::duration<double,std::milli>(q-t).count();t=q;if(d>ms){ms=d;worst=n;}}};
// Every change of render scale makes the engine rebuild its buffers, which is itself a small stall: change seldom, and by enough to matter.
// Lowers render scale when frames are missed and creeps back up, waiting longer after each failed attempt
struct AdaptiveRes{float scale=100,hz=72,lo=70,hi=100;int frames=0,missed=0;float calm=0,wait=12,since=0,fail=999;
  // returns true when scale changed
  bool step(float dt){if(dt<=0||dt>.25f){frames=missed=0;return false;}since+=dt;if(dt<.93f/hz)fastFrames++;if(++total>600){if(fastFrames>540&&hz<119)hz=hz<79?80:hz<89?90:120;total=fastFrames=0;}
    frames++;if(dt>1.35f/hz)missed++;if(frames<60)return false;float r=(float)missed/frames;frames=missed=0;
    if(r>.12f&&since>1.2f){float drop=r>.5f?15.f:10.f;if(calm<8&&raised){wait=std::min(wait*2,120.f);fail=scale;}raised=false;calm=0;since=0;float s=std::max(lo,scale-drop);if(s!=scale){scale=s;return true;}return false;}
    if(r<.02f){calm+=60/hz;if(calm>wait&&scale<hi){calm=0;raised=true;since=0;scale=std::min(hi,scale+5);return true;}if(calm>60)wait=std::max(12.f,wait*.5f);}else calm=0;return false;}
  int total=0,fastFrames=0;bool raised=false;};
}
