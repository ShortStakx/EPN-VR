// Talks to bHaptics Player on this PC (ws://127.0.0.1:15881/v2/feedbacks), on its own thread. Does nothing when the Player is not running.
#pragma once
#include "dive.hpp"
#include <atomic>
#ifndef EPN_TEST_CLOCK
#include <winsock2.h>
#include <windows.h>
#endif
namespace vr {
struct VestOut{
  std::atomic<int> state{0};   // 0 not started, 1 connected, 2 no Player
  std::atomic<unsigned> sent{0};
  void put(const uint8_t m[2][20]){for(int s=0;s<2;s++)for(int i=0;i<20;i++){uint8_t was=level[s][i].load(std::memory_order_relaxed);while(m[s][i]>was&&!level[s][i].compare_exchange_weak(was,m[s][i])){}}}   // the strongest since the last send
#ifdef EPN_TEST_CLOCK
  void start(){state=2;}void stop(){}
  std::atomic<uint8_t> level[2][20]={};
#else
  void start(){if(th)return;quit=CreateEventW(nullptr,TRUE,FALSE,nullptr);done=CreateEventW(nullptr,TRUE,FALSE,nullptr);th=CreateThread(nullptr,0,[](void*p)->DWORD{((VestOut*)p)->run();return 0;},this,0,nullptr);}
  void stop(){if(!th)return;SetEvent(quit);if(WaitForSingleObject(done,1500)!=WAIT_OBJECT_0)TerminateThread(th,0);else Sleep(20);th=nullptr;}
private:
  std::atomic<uint8_t> level[2][20]={};HANDLE th=nullptr,quit=nullptr,done=nullptr;
  [[noreturn]] void leave(SOCKET s){if(s!=INVALID_SOCKET)closesocket(s);SetEvent(done);ExitThread(0);}
  static bool all(SOCKET s,const char*p,int n){while(n>0){int k=::send(s,p,n,0);if(k<=0)return false;p+=k;n-=k;}return true;}
  static bool frame(SOCKET s,int op,const std::string&t){std::string f;f+=(char)(0x80|op);size_t n=t.size();if(n<126)f+=(char)(0x80|n);else{f+=(char)(0x80|126);f+=(char)(n>>8);f+=(char)n;}const char k[4]={0x37,0x5a,0x11,0x6e};f.append(k,4);for(size_t i=0;i<n;i++)f+=(char)(t[i]^k[i&3]);return all(s,f.data(),(int)f.size());}
  SOCKET open(){SOCKET s=socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);if(s==INVALID_SOCKET)return s;sockaddr_in a{};a.sin_family=AF_INET;a.sin_port=htons(15881);a.sin_addr.s_addr=htonl(INADDR_LOOPBACK);DWORD ms=1500;setsockopt(s,SOL_SOCKET,SO_RCVTIMEO,(const char*)&ms,sizeof ms);setsockopt(s,SOL_SOCKET,SO_SNDTIMEO,(const char*)&ms,sizeof ms);int one=1;setsockopt(s,IPPROTO_TCP,TCP_NODELAY,(const char*)&one,sizeof one);
    if(connect(s,(sockaddr*)&a,sizeof a)){closesocket(s);return INVALID_SOCKET;}std::string r="GET /v2/feedbacks?app_id=com.stakcreations.epnvr&app_name=EPN-VR HTTP/1.1\r\nHost: 127.0.0.1:15881\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Key: ZXBudnItaGFwdGljcy0wNw==\r\nSec-WebSocket-Version: 13\r\n\r\n";char b[1024];int n=0;if(all(s,r.data(),(int)r.size()))while(n<1023){int k=recv(s,b+n,1,0);if(k<=0)break;n+=k;if(n>=4&&!memcmp(b+n-4,"\r\n\r\n",4))break;}b[n]=0;if(n<12||strncmp(b+9,"101",3)){closesocket(s);return INVALID_SOCKET;}u_long nb=1;ioctlsocket(s,FIONBIO,&nb);return s;}
  void run(){WSADATA w;if(WSAStartup(MAKEWORD(2,2),&w)){state=2;WaitForSingleObject(quit,INFINITE);leave(INVALID_SOCKET);}
    for(;;){SOCKET s=open();if(s==INVALID_SOCKET){state=2;if(WaitForSingleObject(quit,10000)==WAIT_OBJECT_0)leave(s);continue;}state=1;bool ok=true;while(ok){if(WaitForSingleObject(quit,40)==WAIT_OBJECT_0)leave(s);uint8_t m[2][20];bool any=false;for(int k=0;k<2;k++)for(int i=0;i<20;i++){m[k][i]=level[k][i].exchange(0);any|=m[k][i]>2;}
        if(any){ok=frame(s,1,vestJson(m,70));sent++;}unsigned char b[2048];for(;;){int k=recv(s,(char*)b,sizeof b,0);if(k==0){ok=false;break;}if(k<0){ok=ok&&WSAGetLastError()==WSAEWOULDBLOCK;break;}if((b[0]&15)==8)ok=false;else if((b[0]&15)==9)ok=frame(s,10,"");}}
      closesocket(s);}}
#endif
};
}
