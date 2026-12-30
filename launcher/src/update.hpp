// Keeps the launcher current. When it opens it reads latest.json from the website; if that names a newer version it fetches the launcher from the same place,
// checks it against the fingerprint given there, and swaps itself at a quiet moment. Nothing about you or your PC is sent.
#pragma once
#include "core.hpp"
#include <atomic>
#include <thread>
#ifndef UPDATE_SITE
#define UPDATE_SITE L"https://epn-vr.netlify.app"
#endif
namespace update {
using core::S;using core::W;namespace fs=std::filesystem;
inline bool get(const wchar_t*url,size_t max,S&out,std::atomic<bool>&stop){
  URL_COMPONENTSW u{sizeof u};wchar_t host[256],path[1024];u.lpszHostName=host;u.dwHostNameLength=256;u.lpszUrlPath=path;u.dwUrlPathLength=1024;if(!WinHttpCrackUrl(url,0,0,&u))return false;W ua=L"EPN-VR-Launcher/"+core::w16(core::kModVersion);
  HINTERNET s=WinHttpOpen(ua.c_str(),WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,0,0,0);if(!s)s=WinHttpOpen(ua.c_str(),WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,0,0,0);HINTERNET c=s?WinHttpConnect(s,host,u.nPort,0):0,r=c?WinHttpOpenRequest(c,L"GET",path,0,0,0,WINHTTP_FLAG_REFRESH|(u.nScheme==INTERNET_SCHEME_HTTPS?WINHTTP_FLAG_SECURE:0)):0;bool ok=false;
  if(r){WinHttpSetTimeouts(r,8000,8000,10000,15000);if(WinHttpSendRequest(r,0,0,0,0,0,0)&&WinHttpReceiveResponse(r,0)){DWORD code=0,n=4;WinHttpQueryHeaders(r,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,0,&code,&n,0);if(code==200){out.clear();std::vector<char> b(1<<16);for(ok=true;;){DWORD g=0;if(stop||!WinHttpReadData(r,b.data(),(DWORD)b.size(),&g)){ok=false;break;}if(!g)break;out.append(b.data(),g);if(out.size()>max){ok=false;break;}}}}}
  if(r)WinHttpCloseHandle(r);if(c)WinHttpCloseHandle(c);if(s)WinHttpCloseHandle(s);return ok;}
inline S field(const S&j,const S&k){size_t i=j.find("\""+k+"\"");if(i==S::npos)return "";i=j.find(':',i);if(i==S::npos)return "";while(++i<j.size()&&(j[i]==' '||j[i]=='"')){}size_t e=i;while(e<j.size()&&j[e]!='"'&&j[e]!=','&&j[e]!='}'&&(unsigned char)j[e]>32)e++;return j.substr(i,e-i);}
inline bool plain(const S&v){if(v.empty()||v.size()>16)return false;for(char c:v)if(c!='.'&&(c<'0'||c>'9'))return false;return true;}
inline bool newer(const S&a,const S&b){int x[4]={},y[4]={};sscanf(a.c_str(),"%d.%d.%d.%d",x,x+1,x+2,x+3);sscanf(b.c_str(),"%d.%d.%d.%d",y,y+1,y+2,y+3);for(int i=0;i<4;i++)if(x[i]!=y[i])return x[i]>y[i];return false;}
inline fs::path beside(const wchar_t*x){fs::path p=core::selfPath();p+=x;return p;}
struct Updater{enum Found{Looking,Newest,Fetching,Got,NoSite,BadFile};std::atomic<bool> ready{false},stop{false},busy{false};std::atomic<int> found{Newest};S ver;std::thread th;
  // can be asked again at any time. While one look is under way, or a new version already waits, nothing happens
  bool start(){if(busy||ready)return false;if(th.joinable())th.join();busy=true;found=Looking;th=std::thread([this]{look();busy=false;});return true;}
  void look(){S j;found=NoSite;if(!get(UPDATE_SITE L"/latest.json",4096,j,stop))return;S v=field(j,"version"),h=field(j,"sha256");size_t n=(size_t)strtoull(field(j,"size").c_str(),0,10);if(!plain(v)||h.size()!=64||n<500000||n>100000000)return;if(!newer(v,core::kModVersion)){found=Newest;return;}found=Fetching;
      fs::path f=beside(L".download");std::error_code e;if(!(core::have(f)&&core::sha(core::slurp(f))==h)){S d;if(!get(UPDATE_SITE L"/download/EPN-VR-Launcher.exe",n,d,stop)||d.size()!=n||core::sha(d)!=h||d.compare(0,2,"MZ")!=0||!core::spit(f,d.data(),d.size())){found=BadFile;return;}}ver=v;found=Got;ready=true;}
  // a running program cannot be overwritten, but it can be renamed out of the way
  bool swap(){fs::path me=core::selfPath(),old=beside(L".old"),neu=beside(L".download");std::error_code e;fs::remove(old,e);fs::rename(me,old,e);if(e)return false;fs::rename(neu,me,e);if(e){std::error_code e2;fs::rename(old,me,e2);return false;}
    W c=L"\""+me.wstring()+L"\" --updated --after="+std::to_wstring(GetCurrentProcessId());std::vector<wchar_t> b(c.begin(),c.end());b.push_back(0);STARTUPINFOW si{sizeof si};PROCESS_INFORMATION pi{};if(!CreateProcessW(me.c_str(),b.data(),0,0,FALSE,0,0,me.parent_path().c_str(),&si,&pi)){std::error_code e2;fs::rename(me,neu,e2);fs::rename(old,me,e2);return false;}CloseHandle(pi.hProcess);CloseHandle(pi.hThread);return true;}
  void end(){stop=true;if(th.joinable())th.join();}};
inline void afterSwap(DWORD pid){if(HANDLE h=pid?OpenProcess(SYNCHRONIZE,FALSE,pid):0){WaitForSingleObject(h,20000);CloseHandle(h);}}
inline void tidy(){std::error_code e;fs::path o=beside(L".old");for(int i=0;i<10&&core::have(o);i++){fs::remove(o,e);if(core::have(o))Sleep(100);}}
}
