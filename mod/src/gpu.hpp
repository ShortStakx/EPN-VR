#pragma once
// What the graphics card and the threads really spend, asked from Windows. Nothing in the game is hooked or changed for this.
// The card's working time per process is what Task Manager shows (D3DKMTQueryStatistics); memory comes from DXGI.
#include <atomic>
#include <string>
#ifndef EPN_TEST_CLOCK
#include <thread>
#include <initguid.h>
#include <dxgi1_4.h>
#include <d3d12.h>
#endif
namespace vr {
enum{ThGame,ThRender,ThRhi,ThCount};
#ifdef EPN_TEST_CLOCK
inline struct FakeGpu{std::string name="NVIDIA GeForce RTX 3050";int mb=8018;double gpu=-1,other=.1,cpu=4;int vrs=2;}fakeGpu;
struct Nv{bool ok=false;float load=0;std::atomic<int> clock{0},maxClock{0},hot{0};std::atomic<unsigned> why{0};void end(){}};
struct Probe{std::string name;int mb=0,vrs=0;bool timing=false;Nv nv;void open(void*){name=fakeGpu.name;mb=fakeGpu.mb;vrs=fakeGpu.vrs;timing=fakeGpu.gpu>=0;}void mark(int){}
  void sample(double,int,double&g,double&o,double(&th)[ThCount]){g=fakeGpu.gpu;o=fakeGpu.other;for(auto&x:th)x=fakeGpu.cpu;}bool memory(int&u,int&b){u=4000;b=7000;return true;}};
#else
// How busy the card really is. Windows counts a drawing job as "running" from the moment it waits in line, so its number is simply the time between two frames.
// NVIDIA's driver tells the truth: the share of time the card was doing anything, for everybody together, the headset's own work included
struct Nv{std::atomic<bool> ok{false},stop{false};std::atomic<float> load{0};std::atomic<int> clock{0},maxClock{0},hot{0};std::atomic<unsigned> why{0};std::thread th;
  struct Util{unsigned gpu,mem;};
  void start(){static bool once=false;if(once)return;once=true;th=std::thread([this]{SetThreadPriority(GetCurrentThread(),THREAD_PRIORITY_BELOW_NORMAL);HMODULE m=LoadLibraryExW(L"nvml.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);if(!m)return;auto f=[&](const char*n){return(void*)GetProcAddress(m,n);};
      auto init=(int(*)())f("nvmlInit_v2");auto get=(int(*)(unsigned,void**))f("nvmlDeviceGetHandleByIndex_v2");auto util=(int(*)(void*,Util*))f("nvmlDeviceGetUtilizationRates");auto clk=(int(*)(void*,int,unsigned*))f("nvmlDeviceGetClockInfo"),top=(int(*)(void*,int,unsigned*))f("nvmlDeviceGetMaxClockInfo");auto tmp=(int(*)(void*,int,unsigned*))f("nvmlDeviceGetTemperature");auto why_=(int(*)(void*,unsigned long long*))f("nvmlDeviceGetCurrentClocksThrottleReasons");
      void*d=nullptr;if(!init||!get||!util||init()||get(0,&d)||!d)return;unsigned v=0;if(top&&!top(d,0,&v))maxClock=(int)v;float a=-1;int n=0;
      while(!stop){Util u{};if(!util(d,&u)){a=a<0?u.gpu/100.f:a+(u.gpu/100.f-a)*.35f;load=a;ok=true;}else if(!ok&&++n>20)return;if(n++%10==0){if(clk&&!clk(d,0,&v))clock=(int)v;if(tmp&&!tmp(d,0,&v))hot=(int)v;unsigned long long w=0;if(why_&&!why_(d,&w))why=(unsigned)w;}Sleep(90);}});}
  void end(){stop=true;if(th.joinable())th.detach();}};
struct Probe{std::string name;int mb=0,vrs=0;bool timing=false;Nv nv;
  struct Stat{UINT type;LUID luid;UINT pad;HANDLE proc;union{struct{LONGLONG run;}n;struct{ULONG segs,nodes;}a;uint8_t raw[776];}res;ULONG node;ULONG pad2;};static_assert(sizeof(Stat)==808&&offsetof(Stat,res)==24&&offsetof(Stat,node)==800);
  using Query=LONG(WINAPI*)(Stat*);Query q=nullptr;LUID luid{};HANDLE self=nullptr;int nodes=0,node=-1,looks=0;LONGLONG base[32]={};LONGLONG mine=0,all=0;IDXGIFactory1*fac=nullptr;IDXGIAdapter3*ad=nullptr;
  std::atomic<DWORD> ids[ThCount]={};DWORD opened[ThCount]={};HANDLE th[ThCount]={};ULONG64 cyc[ThCount]={};uint64_t tsc=0;double tscAt=0,tscMs=0;
  static double clk(){static auto t0=std::chrono::steady_clock::now();return std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count();}
  void mark(int i){ids[i].store(GetCurrentThreadId(),std::memory_order_relaxed);}
  LONGLONG run(UINT type,int n){Stat s{};s.type=type;s.luid=luid;s.proc=self;s.node=(ULONG)n;return q&&q(&s)>=0?s.res.n.run:-1;}   // 5 the whole card, 6 this game
  // the adapter this game draws on: the one holding most of its memory, or the biggest real card while there is nothing on it yet
  void pick(){IDXGIAdapter1*a=nullptr;UINT64 best=0;for(UINT i=0;fac->EnumAdapters1(i,&a)==S_OK;i++){DXGI_ADAPTER_DESC1 d{};IDXGIAdapter3*a3=nullptr;if(a->GetDesc1(&d)==S_OK&&!(d.Flags&DXGI_ADAPTER_FLAG_SOFTWARE)&&a->QueryInterface(IID_IDXGIAdapter3,(void**)&a3)==S_OK){DXGI_QUERY_VIDEO_MEMORY_INFO m{};a3->QueryVideoMemoryInfo(0,DXGI_MEMORY_SEGMENT_GROUP_LOCAL,&m);UINT64 w=(m.CurrentUsage>>20<<24)+(d.DedicatedVideoMemory>>20)+1;
      if(w>best){best=w;if(ad)ad->Release();ad=a3;a3=nullptr;luid=d.AdapterLuid;mb=(int)(d.DedicatedVideoMemory>>20);char b[128]={0};WideCharToMultiByte(CP_UTF8,0,d.Description,-1,b,127,nullptr,nullptr);name=b;}if(a3)a3->Release();}a->Release();}}
  void open(void*dev12){if(!fac){using Mk=HRESULT(WINAPI*)(REFIID,void**);HMODULE m=GetModuleHandleW(L"dxgi.dll");if(!m)m=LoadLibraryW(L"dxgi.dll");auto mk=m?(Mk)(void*)GetProcAddress(m,"CreateDXGIFactory1"):nullptr;if(!mk||mk(IID_IDXGIFactory1,(void**)&fac)!=S_OK||!fac){fac=nullptr;return;}}
    pick();if(dev12&&!vrs){D3D12_FEATURE_DATA_D3D12_OPTIONS6 o{};if(((ID3D12Device*)dev12)->CheckFeatureSupport(D3D12_FEATURE_D3D12_OPTIONS6,&o,sizeof o)==S_OK)vrs=(int)o.VariableShadingRateTier;}
    if(!q){HMODULE g=GetModuleHandleW(L"gdi32.dll");if(!g)g=LoadLibraryW(L"gdi32.dll");q=g?(Query)(void*)GetProcAddress(g,"D3DKMTQueryStatistics"):nullptr;self=OpenProcess(PROCESS_QUERY_INFORMATION,FALSE,GetCurrentProcessId());}
    Stat s{};s.type=0;s.luid=luid;nodes=q&&q(&s)>=0?(int)std::min<ULONG>(s.res.a.nodes,32):0;node=-1;looks=0;timing=false;for(int i=0;i<nodes;i++)base[i]=run(6,i);if(name.find("NVIDIA")!=std::string::npos)nv.start();}
  // ms per frame of the card and of each thread since the last call; g is -1 when Windows does not tell
  void sample(double sec,int frames,double&g,double&o,double(&t)[ThCount]){g=-1;o=0;for(auto&x:t)x=-1;
    if(node<0||looks<20){int b=-1;LONGLONG m=0;for(int i=0;i<nodes;i++){LONGLONG x=run(6,i);if(x>=0&&base[i]>=0&&x-base[i]>m){m=x-base[i];b=i;}}looks++;if(b!=node){node=b;if(b>=0){mine=run(6,b);all=run(5,b);}return;}}   // the drawing engine is the one that is busy
    if(node>=0&&frames>0&&sec>0){LONGLONG m=run(6,node),a=run(5,node);if(m>=mine&&mine>0){double x=(m-mine)/1e4,y=a>=0&&all>=0?(a-all)/1e4:x;if(x>0&&x<sec*1150){g=x/frames;o=std::clamp((y-x)/(sec*1000),0.,1.);timing=true;}}mine=m;all=a;}
    if(nv.ok&&frames>0){g=nv.load*sec*1000/frames;o=0;timing=true;}
    uint64_t c=__builtin_ia32_rdtsc();double now=clk();if(tsc&&now>tscAt)tscMs=(double)(c-tsc)/((now-tscAt)*1000);tsc=c;tscAt=now;
    for(int i=0;i<ThCount;i++){DWORD id=ids[i];if(id!=opened[i]){if(th[i])CloseHandle(th[i]);th[i]=id?OpenThread(THREAD_QUERY_INFORMATION,FALSE,id):nullptr;opened[i]=id;cyc[i]=0;}ULONG64 v=0;if(!th[i]||!QueryThreadCycleTime(th[i],&v))continue;if(cyc[i]&&tscMs>0&&frames>0)t[i]=(double)(v-cyc[i])/tscMs/frames;cyc[i]=v;}}
  bool memory(int&u,int&b){DXGI_QUERY_VIDEO_MEMORY_INFO m{};if(!ad||ad->QueryVideoMemoryInfo(0,DXGI_MEMORY_SEGMENT_GROUP_LOCAL,&m)!=S_OK)return false;u=(int)(m.CurrentUsage>>20);b=(int)(m.Budget>>20);return true;}};
#endif
}
