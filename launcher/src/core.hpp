// Everything the launcher does to the PC. Windows only. Nothing here needs administrator rights.
#pragma once
#include <windows.h>
#include <winhttp.h>
#include <shlobj.h>
#include <shellapi.h>
#include <tlhelp32.h>
#include <filesystem>
#include <fstream>
#include <atomic>
#include <mutex>
#include <thread>
#include <map>
#include <set>
#include <string>
#include <vector>
#include "sha256.hpp"
#include "../../mod/src/config.hpp"
#include "../assets/stb_image.h"
namespace core {
namespace fs=std::filesystem;using S=std::string;using W=std::wstring;
constexpr const char*kModVersion="1.6.1";constexpr const wchar_t*kExe=L"Greylock-Win64-Shipping.exe";constexpr const wchar_t*kProfile=L"Greylock-Win64-Shipping";constexpr int kApp=1836730;constexpr uint64_t kTestedSize=95904768;
#ifndef UEVR_URL
#define UEVR_URL L"https://github.com/praydog/UEVR-nightly/releases/download/nightly-01143-4ee5c6b6162dee2291fc75f9dfc57667f6d45a2d/uevr.zip"
#endif
constexpr const char*kUevrSha="4cd6932d1d01168178aef70499d40b101ea6f19868cf76099d8e0087ef8dc6d8";constexpr const char*kUevrRev="4ee5c6b6162dee2291fc75f9dfc57667f6d45a2d";constexpr uint64_t kUevrSize=38974809;
inline S n8(const W&w){if(w.empty())return"";int n=WideCharToMultiByte(CP_UTF8,0,w.data(),(int)w.size(),0,0,0,0);S s(n,0);WideCharToMultiByte(CP_UTF8,0,w.data(),(int)w.size(),s.data(),n,0,0);return s;}
inline W w16(const S&s){if(s.empty())return L"";int n=MultiByteToWideChar(CP_UTF8,0,s.data(),(int)s.size(),0,0);W w(n,0);MultiByteToWideChar(CP_UTF8,0,s.data(),(int)s.size(),w.data(),n);return w;}
inline bool have(const fs::path&p){std::error_code e;return fs::exists(p,e);}
inline S slurp(const fs::path&p){std::ifstream f(p,std::ios::binary);return S(std::istreambuf_iterator<char>(f),{});}
inline bool spit(const fs::path&p,const void*d,size_t n){std::error_code e;fs::create_directories(p.parent_path(),e);fs::path t=p;t+=L".new";{std::ofstream f(t,std::ios::binary);if(!f)return false;f.write((const char*)d,n);if(!f)return false;}
  if(!MoveFileExW(t.c_str(),p.c_str(),MOVEFILE_REPLACE_EXISTING)){fs::remove(t,e);return false;}return true;}
inline S sha(const S&d){return sha256hex(d.data(),d.size());}
inline W env(const wchar_t*n){wchar_t b[1024];DWORD k=GetEnvironmentVariableW(n,b,1024);return k&&k<1024?W(b,k):L"";}
inline W reg(HKEY r,const wchar_t*k,const wchar_t*v,REGSAM extra=0){HKEY h;if(RegOpenKeyExW(r,k,0,KEY_READ|extra,&h))return L"";wchar_t b[1024];DWORD n=sizeof b-2,t=0;LONG e=RegQueryValueExW(h,v,0,&t,(BYTE*)b,&n);RegCloseKey(h);if(e||(t!=REG_SZ&&t!=REG_EXPAND_SZ))return L"";b[n/2]=0;return b;}
inline fs::path selfPath(){wchar_t b[MAX_PATH*4];DWORD n=GetModuleFileNameW(0,b,MAX_PATH*4);return W(b,n);}
struct Res{const void*p=nullptr;size_t n=0;};inline Res res(int id){HRSRC r=FindResourceW(0,MAKEINTRESOURCEW(id),MAKEINTRESOURCEW(10));if(!r)return{};return{LockResource(LoadResource(0,r)),SizeofResource(0,r)};}
struct Item{int id;const wchar_t*rel;bool user;};                 // user: people edit these, so their version wins on update
constexpr bool kDev=false;constexpr const wchar_t*kTool=L"EPN-VR Unpacker.exe",*kMe=L"EPN-VR Launcher.exe",*kLink=L"EPN-VR.lnk";
constexpr const wchar_t*kWorkshop=L"EPN-VR Workshop.exe";
inline const Item kFiles[]={{101,L"plugins\\epnvr.dll",false},{102,L"scripts\\epnvr_menu.lua",false},{103,L"config.txt",true},{104,L"user_script.txt",true},{105,L"README.md",false},{106,L"plugins\\EPN-VR Fingers.exe",false}};
inline fs::path profileDir(){return fs::path(env(L"APPDATA"))/L"UnrealVRMod"/kProfile;}
inline bool gameAt(const fs::path&root){return have(root/L"Greylock"/L"Binaries"/L"Win64"/kExe);}
inline bool running(const wchar_t*exe){HANDLE s=CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0);if(s==INVALID_HANDLE_VALUE)return false;PROCESSENTRY32W e{sizeof e};bool r=false;if(Process32FirstW(s,&e))do if(!_wcsicmp(e.szExeFile,exe)){r=true;break;}while(Process32NextW(s,&e));CloseHandle(s);return r;}
inline bool writable(const fs::path&d){std::error_code e;fs::create_directories(d,e);fs::path t=d/L".write-test";{std::ofstream f(t);if(!f)return false;}fs::remove(t,e);return true;}
struct Check{bool ok=false,warn=false,todo=false;S title,detail,action;int act=0;};
enum Act{None,PickGame,OpenSteamPage,PickUevr};
struct State{fs::path game,own,uevr;bool found=false,tested=false,uevrOk=false,installed=false,damaged=false,outdated=false,gameRunning=false,injector=false,waiting=false,desktopOk=false,toolOk=false,fromSteam=false,fallback=false;W steam;S runtime,gpu;std::vector<Check> checks;};
inline bool loadedInGame();inline bool helperWaiting();
struct Opts{W game,uevr;bool dx11=false,manual=false,shortcut=true,update=true;};
inline fs::path optPath(){return fs::path(env(L"LOCALAPPDATA"))/L"EPN-VR"/L"launcher.ini";}
inline Opts loadOpts(){Opts o;std::ifstream f(optPath());S l;while(std::getline(f,l)){if(!l.empty()&&l.back()=='\r')l.pop_back();auto e=l.find('=');if(e==S::npos)continue;S k=l.substr(0,e),v=l.substr(e+1);if(k=="game")o.game=w16(v);if(k=="uevr")o.uevr=w16(v);if(k=="dx11")o.dx11=v=="1";if(k=="manual")o.manual=v=="1";if(k=="shortcut")o.shortcut=v=="1";if(k=="update")o.update=v=="1";}return o;}
inline void saveOpts(const Opts&o){S s="game="+n8(o.game)+"\nuevr="+n8(o.uevr)+"\ndx11="+(o.dx11?"1":"0")+"\nmanual="+(o.manual?"1":"0")+"\nshortcut="+(o.shortcut?"1":"0")+"\nupdate="+(o.update?"1":"0")+"\n";spit(optPath(),s.data(),s.size());}
// ---------------------------------------------------------------- finding things
inline W steamDir(){W s=reg(HKEY_CURRENT_USER,L"Software\\Valve\\Steam",L"SteamPath");if(s.empty())s=reg(HKEY_LOCAL_MACHINE,L"SOFTWARE\\WOW6432Node\\Valve\\Steam",L"InstallPath");if(s.empty())s=reg(HKEY_LOCAL_MACHINE,L"SOFTWARE\\Valve\\Steam",L"InstallPath");if(s.empty()&&have(L"C:\\Program Files (x86)\\Steam"))s=L"C:\\Program Files (x86)\\Steam";for(auto&c:s)if(c==L'/')c=L'\\';return s;}
inline std::vector<fs::path> libraries(const W&steam){std::vector<fs::path> v;if(steam.empty())return v;v.push_back(steam);S t=slurp(fs::path(steam)/L"steamapps"/L"libraryfolders.vdf");size_t i=0;while((i=t.find("\"path\"",i))!=S::npos){i+=6;size_t a=t.find('"',i);if(a==S::npos)break;S p;size_t b=a+1;for(;b<t.size()&&t[b]!='"';b++){if(t[b]=='\\'&&b+1<t.size())b++;p+=t[b];}i=b;fs::path q=w16(p);bool dup=false;for(auto&x:v)if(!_wcsicmp(x.c_str(),q.c_str()))dup=true;if(!dup)v.push_back(q);}return v;}
inline fs::path findGame(const W&steam,const W&saved){if(!saved.empty()&&gameAt(saved))return saved;for(auto&l:libraries(steam)){fs::path m=l/L"steamapps"/(L"appmanifest_"+std::to_wstring(kApp)+L".acf"),r=l/L"steamapps"/L"common";S a=slurp(m);size_t i=a.find("\"installdir\"");if(i!=S::npos){size_t x=a.find('"',i+12),y=x==S::npos?x:a.find('"',x+1);if(y!=S::npos){fs::path d=w16(a.substr(x+1,y-x-1));if(!d.has_parent_path()&&d!=L".."&&gameAt(r/d))return r/d;}}if(gameAt(r/L"Greylock"))return r/L"Greylock";}return{};}
inline bool uevrAt(const fs::path&d){return !d.empty()&&have(d/L"UEVRInjector.exe")&&have(d/L"UEVRBackend.dll")&&have(d/L"openxr_loader.dll")&&have(d/L"LuaVR.dll");}
inline bool uevrRight(const fs::path&d){return uevrAt(d)&&slurp(d/L"revision.txt").find(S(kUevrRev).substr(0,40))!=S::npos;}
inline S xrRuntime(){W r=reg(HKEY_LOCAL_MACHINE,L"SOFTWARE\\Khronos\\OpenXR\\1",L"ActiveRuntime",KEY_WOW64_64KEY);if(r.empty())return"";W l=r;for(auto&c:l)c=towlower(c);if(l.find(L"steam")!=W::npos)return"SteamVR";if(l.find(L"oculus")!=W::npos||l.find(L"meta")!=W::npos)return"Meta Quest Link";if(l.find(L"virtualdesktop")!=W::npos||l.find(L"virtual desktop")!=W::npos)return"Virtual Desktop";if(l.find(L"pico")!=W::npos)return"Pico";if(l.find(L"windows")!=W::npos)return"Windows Mixed Reality";return n8(fs::path(r).stem().wstring());}
inline S gpuName(){DISPLAY_DEVICEW d{sizeof d};for(int i=0;EnumDisplayDevicesW(0,i,&d,0);i++)if(d.StateFlags&DISPLAY_DEVICE_PRIMARY_DEVICE)return n8(d.DeviceString);return"";}
inline bool lowEnd(const S&g){for(auto*k:{"GTX 9","GTX 10","GTX 16","RTX 2050","RTX 3050","RX 4","RX 5","RX 64","RX 65","Intel","Arc A3"})if(g.find(k)!=S::npos){if(!strcmp(k,"GTX 10")&&g.find("1080")!=S::npos)return false;return true;}return false;}
// manifest: "sha path" per installed file
inline std::map<W,S> manifest(const fs::path&own){std::map<W,S> m;std::ifstream f(own/L"installed.txt");S l;while(std::getline(f,l)){if(!l.empty()&&l.back()=='\r')l.pop_back();if(l.size()>65&&l[64]==' ')m[w16(l.substr(65))]=l.substr(0,64);}return m;}
inline State scan(const Opts&o){
  State s;s.steam=steamDir();s.game=findGame(s.steam,o.game);s.found=!s.game.empty();
  if(s.found){std::error_code e;s.tested=fs::file_size(s.game/L"Greylock"/L"Binaries"/L"Win64"/kExe,e)==kTestedSize;s.own=s.game/L"EPN-VR";if(!have(s.own/L"installed.txt")&&!writable(s.own)){s.own=fs::path(env(L"LOCALAPPDATA"))/L"EPN-VR";s.fallback=true;}}
  else s.own=fs::path(env(L"LOCALAPPDATA"))/L"EPN-VR";
  if(uevrAt(o.uevr))s.uevr=o.uevr;else if(uevrAt(s.own/L"UEVR"))s.uevr=s.own/L"UEVR";s.uevrOk=!s.uevr.empty();s.runtime=xrRuntime();s.gpu=gpuName();
  auto m=manifest(s.own);if(!m.empty()){s.installed=true;for(auto&f:kFiles){auto r=res(f.id);S want=sha256hex(r.p,r.n);fs::path p=profileDir()/f.rel;if(!have(p)){(m.count(f.rel)?s.damaged:s.outdated)=true;continue;}if(!f.user){S h=sha(slurp(p));if(h!=want){auto i=m.find(f.rel);if(i!=m.end()&&i->second==h)s.outdated=true;else s.damaged=true;}}}}
  s.desktopOk=have(s.own/L"Desktop test"/L"openxr_loader.dll");if(s.installed){auto r=res(111);S h=s.desktopOk?sha(slurp(s.own/L"Desktop test"/L"openxr_loader.dll")):"";if(h!=sha256hex(r.p,r.n))s.outdated=true;}
  s.toolOk=have(s.own/kTool);if(s.installed){auto r=res(112);S h=s.toolOk?sha(slurp(s.own/kTool)):"";if(h!=sha256hex(r.p,r.n))s.outdated=true;}
  s.gameRunning=running(kExe);s.injector=s.gameRunning&&loadedInGame();s.waiting=helperWaiting();
  auto add=[&](bool ok,bool warn,S t,S d,S a="",int act=0){s.checks.push_back({ok,warn,false,t,d,a,act});};
  if(s.found)add(true,!s.tested,"Echo Point Nova",s.tested?n8(s.game.wstring()):"Untested game version");else add(false,false,"Echo Point Nova","Not found in your Steam libraries","Choose folder",PickGame);
  if(s.uevrOk)add(true,!uevrRight(s.uevr),"UEVR",uevrRight(s.uevr)?"Right version, ready":"A different build than the mod targets");else add(false,true,"UEVR","Will be downloaded from GitHub, 39 MB","Use mine",PickUevr),s.checks.back().todo=true;
  if(s.installed)add(!s.damaged,s.damaged||s.outdated,"EPN-VR mod",s.damaged?"Files are missing or changed. Repair will fix it":s.outdated?S("Version ")+kModVersion+" is ready to install":S("Version ")+kModVersion+" installed");else add(false,true,"EPN-VR mod",S("Version ")+kModVersion+" is ready to install"),s.checks.back().todo=true;
  if(!s.runtime.empty())add(true,false,"Headset",s.runtime+" will run it");else add(false,true,"Headset","No VR runtime set. Open SteamVR, Quest Link or Virtual Desktop once");
  return s;}
// ---------------------------------------------------------------- work
struct Job{std::atomic<bool> busy{false},done{false},failed{false},cancel{false};std::atomic<float> progress{0};std::mutex m;S text,error;void say(const S&t,float p){{std::lock_guard<std::mutex> l(m);text=t;}progress=p;}S get(){std::lock_guard<std::mutex> l(m);return text;}S err(){std::lock_guard<std::mutex> l(m);return error;}bool fail(const S&e){std::lock_guard<std::mutex> l(m);error=e;failed=true;return false;}};
inline bool download(const wchar_t*url,uint64_t expect,S&out,Job&j,float a,float b){
  URL_COMPONENTSW u{sizeof u};wchar_t host[256],path[1024];u.lpszHostName=host;u.dwHostNameLength=256;u.lpszUrlPath=path;u.dwUrlPathLength=1024;if(!WinHttpCrackUrl(url,0,0,&u))return j.fail("The download address is not valid.");
  HINTERNET s=WinHttpOpen(L"EPN-VR-Launcher",WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,0,0,0);if(!s)s=WinHttpOpen(L"EPN-VR-Launcher",WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,0,0,0);HINTERNET c=s?WinHttpConnect(s,host,u.nPort,0):0;HINTERNET r=c?WinHttpOpenRequest(c,L"GET",path,0,0,0,u.nScheme==INTERNET_SCHEME_HTTPS?WINHTTP_FLAG_SECURE:0):0;bool ok=false;
  if(r){WinHttpSetTimeouts(r,15000,15000,30000,30000);if(WinHttpSendRequest(r,0,0,0,0,0,0)&&WinHttpReceiveResponse(r,0)){DWORD code=0,n=4;WinHttpQueryHeaders(r,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,0,&code,&n,0);if(code==200){out.clear();out.reserve(expect);ok=true;std::vector<char> buf(1<<16);for(;;){DWORD g=0;if(j.cancel){ok=false;break;}if(!WinHttpReadData(r,buf.data(),(DWORD)buf.size(),&g)){ok=false;break;}if(!g)break;out.append(buf.data(),g);if(out.size()>expect*2){ok=false;break;}char t[80];snprintf(t,80,"Downloading UEVR, %.0f of %.0f MB",out.size()/1e6,expect/1e6);j.say(t,a+(b-a)*std::min(1.f,(float)((double)out.size()/expect)));}}}}
  if(r)WinHttpCloseHandle(r);if(c)WinHttpCloseHandle(c);if(s)WinHttpCloseHandle(s);if(!ok)j.fail(j.cancel?"Cancelled. Nothing was changed.":"Could not download UEVR. Check your connection and try again, or choose a UEVR folder you already have.");return ok;}
inline bool unzip(const S&z,const fs::path&to,Job&j){auto u16=[&](size_t i){return (unsigned)(uint8_t)z[i]|(unsigned)(uint8_t)z[i+1]<<8;};auto u32_=[&](size_t i){return u16(i)|u16(i+2)<<16;};if(z.size()<22)return false;size_t e=z.size()-22;while(e>0&&u32_(e)!=0x06054b50)e--;if(u32_(e)!=0x06054b50)return false;int n=u16(e+10);size_t p=u32_(e+16);
  for(int i=0;i<n;i++){if(p+46>z.size()||u32_(p)!=0x02014b50)return false;unsigned m=u16(p+10),cs=u32_(p+20),us=u32_(p+24),nl=u16(p+28),xl=u16(p+30),cl=u16(p+32),lo=u32_(p+42);if(p+46+nl>z.size())return false;S name=z.substr(p+46,nl);p+=46+nl+xl+cl;if(name.empty()||name.back()=='/')continue;if(name.find("..")!=S::npos||name.find(':')!=S::npos||name[0]=='/'||name[0]=='\\')return false;if(name.size()>4&&name.substr(name.size()-4)==".pdb")continue;   // 149 MB of debug data nobody needs
    if(lo+30>z.size())return false;size_t d=lo+30+u16(lo+26)+u16(lo+28);if(d+cs>z.size())return false;S o;if(m==0)o=z.substr(d,cs);else if(m==8){int len=0;std::vector<char> b(us+1);len=stbi_zlib_decode_noheader_buffer(b.data(),(int)us,z.data()+d,(int)cs);if(len!=(int)us)return false;o.assign(b.data(),us);}else return false;for(auto&c:name)if(c=='/')c='\\';if(!spit(to/w16(name),o.data(),o.size()))return j.fail("Could not write to "+n8(to.wstring())+". Close UEVR if it is open and try again."),false;}return true;}
inline void shortcut(const fs::path&lnk,const fs::path&target){CoInitializeEx(0,COINIT_APARTMENTTHREADED);IShellLinkW*l=0;if(SUCCEEDED(CoCreateInstance(CLSID_ShellLink,0,CLSCTX_INPROC_SERVER,IID_IShellLinkW,(void**)&l))){l->SetPath(target.c_str());l->SetWorkingDirectory(target.parent_path().c_str());l->SetDescription(L"Play Echo Point Nova in VR");IPersistFile*f=0;if(SUCCEEDED(l->QueryInterface(IID_IPersistFile,(void**)&f))){f->Save(lnk.c_str(),TRUE);f->Release();}l->Release();}CoUninitialize();}
inline fs::path desktopLink(){wchar_t b[MAX_PATH]={0};SHGetFolderPathW(0,CSIDL_DESKTOPDIRECTORY,0,0,b);return fs::path(b)/kLink;}
// unpacks the guns from the player's own copy of the game. It ends at once when nothing changed since last time
inline HANDLE unpack(const State&s){fs::path f=s.own/kTool;W c=L"\""+f.wstring()+L"\" --import --game=\""+s.game.wstring()+L"\" --profile=\""+profileDir().wstring()+L"\"";STARTUPINFOW si{sizeof si};PROCESS_INFORMATION pi{};std::vector<wchar_t> cb(c.begin(),c.end());cb.push_back(0);if(!CreateProcessW(f.c_str(),cb.data(),0,0,FALSE,CREATE_NO_WINDOW,0,s.own.c_str(),&si,&pi))return 0;CloseHandle(pi.hThread);return pi.hProcess;}
inline S setKey(S t,const S&k,const S&v){size_t i=0;while(i<t.size()){size_t e=t.find('\n',i);if(e==S::npos)e=t.size();if(t.compare(i,k.size()+1,k+"=")==0){t.replace(i,e-i,k+"="+v);return t;}i=e+1;}if(!t.empty()&&t.back()!='\n')t+='\n';return t+k+"="+v+"\n";}
inline fs::path iniPath(){return profileDir()/L"epnvr.ini";}
inline Config readCfg(){Config c;int ver=0;bool any=false;std::ifstream f(iniPath());S l;while(std::getline(f,l)){if(l.empty()||l[0]==';')continue;if(l.compare(0,8,"cfg_ver=")==0)ver=atoi(l.c_str()+8);auto e=l.find('=');if(e==S::npos)continue;S k=l.substr(0,e);for(auto&d:kDefs)if(k==d.key){float v=(float)atof(l.c_str()+e+1);if(v==v)c.*d.ptr=std::min(d.hi,std::max(d.lo,v)),any=true;}}carryOver(c,ver,any,true);return c;}
inline bool writeCfg(const Config&c){S s="; EPN-VR settings. Changes made here are picked up while the game runs.\n";S g;char b[320];for(auto&d:kDefs){if(g!=d.group){g=d.group;s+="\n; --- "+g+"\n";}snprintf(b,320,"; %s (%g to %g, default %g)\n%s=%g\n",d.label,d.lo,d.hi,d.def,d.key,c.*d.ptr);s+=b;}return spit(iniPath(),s.data(),s.size());}
inline bool install(const Opts&o,Job&j){
  j.say("Checking your PC",.02f);State s=scan(o);if(!s.found)return j.fail("Echo Point Nova was not found. Choose its folder first.");if(s.gameRunning)return j.fail("Echo Point Nova is running. Close it, then install.");
  std::error_code e;fs::create_directories(s.own,e);if(!writable(s.own))return j.fail("Windows will not let the launcher write to "+n8(s.own.wstring())+".");
  if(!s.uevrOk){if(running(L"UEVRInjector.exe"))return j.fail("UEVR is open. Close it, then install.");S z;if(!download(UEVR_URL,kUevrSize,z,j,.05f,.66f))return false;j.say("Checking the download",.68f);if(sha(z)!=kUevrSha)return j.fail("The UEVR download did not match its published fingerprint, so it was thrown away. Try again later.");j.say("Unpacking UEVR",.72f);if(!unzip(z,s.own/L"UEVR",j))return j.failed?false:j.fail("The UEVR download could not be unpacked. Try again.");if(!uevrAt(s.own/L"UEVR"))return j.fail("UEVR files went missing after unpacking. Your antivirus may have removed them: allow "+n8((s.own/L"UEVR").wstring())+" and try again.");}
  // someone else's profile for this game is kept, never overwritten blindly
  auto old=manifest(s.own);fs::path prof=profileDir(),bak=s.own/L"backup";if(old.empty()&&have(prof)&&!fs::is_empty(prof,e)){j.say("Backing up your existing UEVR profile",.84f);if(!have(bak)){fs::create_directories(bak,e);fs::copy(prof,bak,fs::copy_options::recursive|fs::copy_options::overwrite_existing,e);if(e)return j.fail("Your existing UEVR profile could not be backed up, so nothing was changed.");
      if(have(prof/L"plugins"/L"epnvr.dll")){for(auto&f:kFiles)fs::remove(bak/f.rel,e);for(auto*n:{L"epnvr.ini",L"epnvr_log.txt",L"log.txt",L"cameras.txt",L"imgui.ini"})fs::remove(bak/n,e);for(auto*d:{L"plugins",L"scripts"})if(have(bak/d)&&fs::is_empty(bak/d,e))fs::remove(bak/d,e);if(fs::is_empty(bak,e))fs::remove(bak,e);}e.clear();}   // an earlier hand-made install of this mod is not someone else's profile
    for(auto*d:{L"plugins",L"scripts",L"uobjecthook"})fs::remove_all(prof/d,e);fs::remove(prof/L"config.txt",e);}
  j.say("Installing EPN-VR",.88f);S man;bool first=old.empty();
  for(auto&f:kFiles){auto r=res(f.id);if(!r.p)return j.fail("This launcher file is damaged. Download it again.");S data((const char*)r.p,r.n);fs::path p=prof/f.rel;S want=sha(data);bool keep=false;if(f.user&&have(p)&&!old.empty()){auto i=old.find(f.rel);keep=i==old.end()||sha(slurp(p))!=i->second;}
    if(!wcscmp(f.rel,L"config.txt")&&!keep){if(lowEnd(s.gpu))data=setKey(data,"OpenXR_ResolutionScale","0.800000");want=sha(data);}
    if(!keep&&!spit(p,data.data(),data.size()))return j.fail("Could not write "+n8(p.wstring())+".");spit(s.own/L"mod"/f.rel,data.data(),data.size());if(!keep&&sha(slurp(p))!=want)return j.fail(n8(fs::path(f.rel).filename().wstring())+" vanished right after installing. Your antivirus probably removed it: allow "+n8(prof.wstring())+" and choose Repair.");
    man+=want+" "+n8(f.rel)+"\n";}
  if(first&&!have(iniPath())){Config c;if(lowEnd(s.gpu))c.perf_preset=2;writeCfg(c);}
  {auto r=res(111);if(!r.p)return j.fail("This launcher file is damaged. Download it again.");fs::path d=s.own/L"Desktop test",f=d/L"openxr_loader.dll";S want=sha256hex(r.p,r.n);if(!spit(f,r.p,r.n)||sha(slurp(f))!=want)return j.fail("The desktop test files could not be written. Your antivirus may have removed them: allow "+n8(d.wstring())+" and choose Repair.");
   if(!have(d/L"desktop.ini")){bool low=lowEnd(s.gpu);S i=S("; Desktop test window. Read when the game starts.\r\n[desktop]\r\n; window size\r\nwidth=1600\r\nheight=900\r\n; picture size for each eye, before UEVR's own resolution scale\r\neye_width=")+(low?"960":"1280")+"\r\neye_height="+(low?"540":"720")+"\r\n; how wide you see, in degrees\r\nfov=100\r\n; pretend headset refresh rate\r\nhz=72\r\n; 1 opens with both eyes side by side, F2 switches while playing\r\nboth_eyes=0\r\n; mouse speed in percent\r\nmouse=100\r\n";spit(d/L"desktop.ini",i.data(),i.size());}}
  // the Workshop or the unpacker, and one quiet run of it that unpacks the guns from the player's own copy of the game
  {auto r=res(112);if(!r.p)return j.fail("This launcher file is damaged. Download it again.");if(running(kWorkshop))return j.fail("The Workshop is open. Close it, then install.");fs::path f=s.own/kTool;if(!spit(f,r.p,r.n)||sha(slurp(f))!=sha256hex(r.p,r.n))return j.fail(n8(kTool)+" could not be written. Your antivirus may have removed it: allow "+n8(s.own.wstring())+" and choose Repair.");
   j.say("Unpacking the guns from your game",.92f);if(HANDLE h=unpack(s)){if(WaitForSingleObject(h,120000)!=WAIT_OBJECT_0)TerminateProcess(h,1);CloseHandle(h);}}   // if this fails the mod still learns each gun from its first reload
  j.say("Finishing",.96f);{auto l=res(110);if(l.p)spit(s.own/L"Licences.txt",l.p,l.n);}if(!spit(s.own/L"installed.txt",man.data(),man.size()))return j.fail("Could not save the install record.");
  fs::path me=selfPath(),dst=s.own/kMe;if(!fs::equivalent(me,dst,e)){fs::copy_file(me,dst,fs::copy_options::overwrite_existing,e);}if(o.shortcut&&have(dst))shortcut(desktopLink(),dst);
  // the developer launcher takes the place of the ordinary one. The ordinary one clears away a Workshop left by 1.3, unless a developer launcher lives here
  if(kDev){if(!fs::equivalent(me,s.own/L"EPN-VR Launcher.exe",e))fs::remove(s.own/L"EPN-VR Launcher.exe",e);fs::remove(desktopLink().parent_path()/L"EPN-VR.lnk",e);}else if(!have(s.own/L"EPN-VR Developer.exe"))fs::remove(s.own/kWorkshop,e);
  Opts k=o;k.game=s.game.wstring();saveOpts(k);j.say("Ready",1);return true;}
inline bool ownPoses(){std::error_code e;fs::path w=profileDir()/L"workshop";if(have(w/L"scenes"/L"menus.place")||have(w/L"scenes"/L"main.place")||have(w/L"hands.txt"))return true;for(auto&x:fs::directory_iterator(w/L"kits",e))if(slurp(x.path()).find("\nedited 1")!=S::npos)return true;return false;}
// all: UEVR goes too. poses: guns and hands you edited in the Workshop stay
inline bool uninstall(const Opts&o,Job&j,bool all,bool poses){
  State s=scan(o);if(s.gameRunning)return j.fail("Echo Point Nova is running. Close it, then delete the mod.");if(running(kWorkshop))return j.fail("The Workshop is open. Close it, then delete the mod.");if(running(L"UEVRInjector.exe")&&all)return j.fail("UEVR is open. Close it, then delete the mod.");std::error_code e;fs::path prof=profileDir();
  j.say("Deleting EPN-VR",.2f);for(auto&f:kFiles)fs::remove(prof/f.rel,e);for(auto*f:{L"epnvr.ini",L"epnvr_log.txt",L"workshop_layout.ini",L"workshop_layout5.ini",L"plugins\\epnvr_actions.json",L"plugins\\epnvr_knuckles.json"})fs::remove(prof/f,e);
  {fs::path w=prof/L"workshop";if(have(w)){for(auto*d:{L"captures",L"meshes",L"game"})fs::remove_all(w/d,e);for(auto*n:{L"import.txt",L"import_log.txt"})fs::remove(w/n,e);if(!poses){fs::remove(w/L"hands.txt",e);fs::remove_all(w/L"scenes",e);}else if(have(w/L"scenes")&&fs::is_empty(w/L"scenes",e))fs::remove(w/L"scenes",e);std::vector<fs::path> k;for(auto&x:fs::directory_iterator(w/L"kits",e))if(!poses||slurp(x.path()).find("\nedited 1")==S::npos)k.push_back(x.path());for(auto&x:k)fs::remove(x,e);if(have(w/L"kits")&&fs::is_empty(w/L"kits",e))fs::remove(w/L"kits",e);if(fs::is_empty(w,e))fs::remove(w,e);e.clear();}}
  for(auto*d:{L"plugins",L"scripts"})if(have(prof/d)&&fs::is_empty(prof/d,e))fs::remove(prof/d,e);
  fs::path bak=s.own/L"backup";if(have(bak)){j.say("Putting your old UEVR profile back",.6f);fs::remove_all(bak/L"workshop",e);e.clear();/* that folder is ours: an old copy must never replace, or bring back, your hand poses */fs::copy(bak,prof,fs::copy_options::recursive|fs::copy_options::overwrite_existing,e);if(e)return j.fail("Your old profile is safe in "+n8(bak.wstring())+", but it could not be copied back.");fs::remove_all(bak,e);}else if(have(prof)){std::error_code e2;for(auto*n:{L"log.txt",L"imgui.ini",L"cameras.txt",L"cvars_standard.txt",L"cvars_data.txt"})fs::remove(prof/n,e2);if(fs::is_empty(prof,e2))fs::remove(prof,e2);}
  fs::remove(s.own/L"installed.txt",e);fs::remove(s.own/L"Licences.txt",e);fs::remove_all(s.own/L"mod",e);{fs::path d=s.own/L"Desktop test";for(auto*n:{L"openxr_loader.dll",L"desktop.ini",L"desktop.json",L"desktop_log.txt"})fs::remove(d/n,e);if(have(d)&&fs::is_empty(d,e))fs::remove(d,e);}for(auto*n:{kWorkshop,L"EPN-VR Unpacker.exe"})fs::remove(s.own/n,e);if(all)fs::remove_all(s.own/L"UEVR",e);for(auto*n:{L"EPN-VR.lnk",L"EPN-VR Developer.lnk"})fs::remove(desktopLink().parent_path()/n,e);{fs::path me=selfPath();for(auto*n:{L"EPN-VR Launcher.exe",L"EPN-VR Developer.exe"}){fs::path dst=s.own/n;if(have(dst)&&!fs::equivalent(me,dst,e))fs::remove(dst,e);}if(have(s.own)&&fs::is_empty(s.own,e))fs::remove(s.own,e);}j.say("Deleted",1);return true;}
// ---------------------------------------------------------------- what happened last session, in plain words
struct Finding{int level;S text;};                                // 0 good, 1 note, 2 problem
inline std::vector<Finding> readLog(){std::vector<Finding> v;S t=slurp(profileDir()/L"epnvr_log.txt");if(t.empty())return v;if(t.find("EPN-VR 1.6")==S::npos)v.push_back({1,"Log is from an older version"});auto has=[&](const char*k){return t.find(k)!=S::npos;};auto lastLine=[&](const char*k){size_t i=t.rfind(k);if(i==S::npos)return S();size_t e=t.find('\n',i);S l=t.substr(i,e-i);if(!l.empty()&&l.back()=='\r')l.pop_back();return l;};
  if(has("this is not Echo Point Nova")){v.push_back({2,"Loaded into a different game"});return v;}
  if(!has("VR rig on")){v.push_back({1,"Loaded, but never reached gameplay"});return v;}v.push_back({0,"VR body"});
  if(has("weapon tick OK"))v.push_back({0,"Barrel aiming"});else if(has("weapon tick NOT"))v.push_back({2,"Barrel aiming failed: shots follow your head"});
  if(has("eye view point OK"))v.push_back({0,"Hand grapple"});else if(has("eye view point NOT"))v.push_back({2,"Hand grapple failed: it follows your head"});if(has("camera getters NOT"))v.push_back({2,"Hand aiming failed"});
  S b=lastLine("full body ready");if(!b.empty()){v.push_back({0,S("Full body")});}else v.push_back({2,"Full body failed: using the game's arms"});
  if(has("manual reload: the game's reload is under our control"))v.push_back({0,"Manual reloading"});else if(has("manual reload: could not"))v.push_back({2,"Manual reloading failed"});if(has("kit for "))v.push_back({0,"Weapon data"});else if(has("learned "))v.push_back({1,kDev?"No weapon data: open the Workshop once":"No weapon data: choose Repair"});if(has("weapon parts: could not"))v.push_back({1,"Some gun parts did not move"});
  if(has("fast path: arm pose"))v.push_back({0,"Fast paths"});if(has("aim dot: no sphere"))v.push_back({1,"Aim dot failed"});if(has("co-op guest"))v.push_back({1,"Co-op guest: climbing was off"});
  S p=lastLine("perf: tick");if(!p.empty()){double a=0,c=0,w=0,q=0;int r=0;double hz=0;if(sscanf(p.c_str(),"perf: tick %lf us, view %lf us, worst %lf us, %lf world queries per frame, resolution %d%%, headset %lf",&a,&c,&w,&q,&r,&hz)>=5){char o[200];snprintf(o,200,"%.2f ms per frame, worst %.2f. %d%% resolution, %.0f Hz",(a+c)/1000,w/1000,r,hz);v.push_back({(a+c)>2000?1:0,o});}}
  {int n=0;for(size_t i=t.find("slow: ");i!=S::npos;i=t.find("slow: ",i+1))n++;if(n>3)v.push_back({1,std::to_string(n)+" short stalls"});}
  if(has("bad pose"))v.push_back({1,"Body reset during play"});return v;}
inline void openUrl(const wchar_t*u){ShellExecuteW(0,L"open",u,0,0,SW_SHOWNORMAL);}
inline bool copyText(HWND h,const S&t){W w=w16(t);if(!OpenClipboard(h))return false;EmptyClipboard();HGLOBAL g=GlobalAlloc(GMEM_MOVEABLE,(w.size()+1)*2);if(g){memcpy(GlobalLock(g),w.c_str(),(w.size()+1)*2);GlobalUnlock(g);SetClipboardData(CF_UNICODETEXT,g);}CloseClipboard();return g!=0;}
inline W pickFolder(HWND h,const wchar_t*title){W out;CoInitializeEx(0,COINIT_APARTMENTTHREADED);IFileOpenDialog*d=0;if(SUCCEEDED(CoCreateInstance(CLSID_FileOpenDialog,0,CLSCTX_INPROC_SERVER,IID_IFileOpenDialog,(void**)&d))){DWORD f;d->GetOptions(&f);d->SetOptions(f|FOS_PICKFOLDERS|FOS_FORCEFILESYSTEM);d->SetTitle(title);if(SUCCEEDED(d->Show(h))){IShellItem*i=0;if(SUCCEEDED(d->GetResult(&i))){PWSTR p=0;if(SUCCEEDED(i->GetDisplayName(SIGDN_FILESYSPATH,&p))){out=p;CoTaskMemFree(p);}i->Release();}}d->Release();}CoUninitialize();return out;}
// people pick all sorts of folders: accept anything at or above/below the right one
inline W gameFromPick(fs::path p){for(int i=0;i<6&&!p.empty();i++){if(gameAt(p))return p;if(gameAt(p/L"Greylock"))return p/L"Greylock";if(p==p.parent_path())break;p=p.parent_path();}return L"";}
}
