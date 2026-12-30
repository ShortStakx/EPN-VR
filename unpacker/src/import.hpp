// Finds the game, unpacks what the Workshop needs from it on a background thread, and writes the files the mod and the Workshop share.
#pragma once
#include "game.hpp"
#include "poses.hpp"
#include <windows.h>
#include <atomic>
#include <filesystem>
#include <mutex>
#include <thread>
namespace importer {
namespace fs=std::filesystem;constexpr int kImport=2;    // raise to have everyone import again
inline std::string u8(const fs::path&p){auto s=p.u8string();return{s.begin(),s.end()};}
inline fs::path pakIn(const fs::path&game){for(auto*n:{L"Greylock-WindowsNoEditor.pak"}){auto p=game/L"Greylock"/L"Content"/L"Paks"/n;std::error_code e;if(fs::exists(p,e))return p;}return{};}
inline fs::path findPak(const fs::path&hint){auto up=[&](fs::path p){for(int i=0;i<5&&!p.empty();i++){auto q=pakIn(p);if(!q.empty())return q;if(p==p.parent_path())break;p=p.parent_path();}return fs::path{};};if(!hint.empty()){auto p=up(hint);if(!p.empty())return p;}wchar_t b[MAX_PATH]={0};GetModuleFileNameW(0,b,MAX_PATH);auto p=up(fs::path(b).parent_path());if(!p.empty())return p;
  DWORD z=sizeof b;if(RegGetValueW(HKEY_CURRENT_USER,L"Software\\Valve\\Steam",L"SteamPath",RRF_RT_REG_SZ,0,b,&z))wcscpy(b,L"C:\\Program Files (x86)\\Steam");std::vector<fs::path> libs{b};if(FILE*f=_wfopen((fs::path(b)/L"steamapps"/L"libraryfolders.vdf").c_str(),L"rb")){char l[2048];while(fgets(l,2048,f)){char*q=strstr(l,"\"path\"");if(!q)continue;q=strchr(q+6,'"');if(!q)continue;std::string s;for(q++;*q&&*q!='"';q++){if(*q=='\\'&&q[1])q++;s+=*q;}libs.push_back(fs::path(std::u8string(s.begin(),s.end())));}fclose(f);}
  for(auto&l:libs){auto q=pakIn(l/L"steamapps"/L"common"/L"Greylock");if(!q.empty())return q;}return{};}
struct Job{std::thread th;std::atomic<bool> busy{false},done{false};std::atomic<float> at{0};std::mutex m;std::string what,error;std::vector<std::string> notes;int guns=0,shapes=0;double secs=0;
  ~Job(){if(th.joinable())th.join();}void say(const std::string&s,float f){std::lock_guard<std::mutex> g(m);what=s;at=f;}std::string now(){std::lock_guard<std::mutex> g(m);return what;}
  static std::string stamp(const fs::path&pak){std::error_code e;auto z=fs::file_size(pak,e);auto t=fs::last_write_time(pak,e).time_since_epoch().count();char b[96];snprintf(b,96,"%d %llu %lld %08x",kImport,(unsigned long long)z,(long long)t,poses::mark());return b;}
  static bool current(const fs::path&profile,const fs::path&pak){FILE*f=_wfopen((profile/"workshop"/"import.txt").c_str(),L"r");if(!f)return false;char b[96]={0};fgets(b,96,f);fclose(f);std::string s=b;while(!s.empty()&&(s.back()=='\n'||s.back()=='\r'))s.pop_back();return s==stamp(pak);}
  void start(const fs::path&profile,const fs::path&pak){if(busy)return;if(th.joinable())th.join();busy=true;done=false;error.clear();notes.clear();at=0;th=std::thread([=,this]{try{run(profile,pak);}catch(std::exception&e){error=e.what();}busy=false;done=true;});}
  void run(const fs::path&profile,const fs::path&pak){auto t0=GetTickCount64();if(pak.empty()){error="Echo Point Nova was not found on this PC.";return;}say("Opening the game's files",.02f);game::Src s;if(!s.pk.open(_wfopen(pak.c_str(),L"rb"))){error=s.pk.err;return;}
    std::error_code e;auto ws=profile/"workshop";for(auto*d:{"kits","captures","meshes"})fs::create_directories(ws/d,e);game::Import im(s);auto l=im.list();if(l.empty()){error="No weapons were found in the game's files. The game may have changed.";return;}guns=shapes=0;
    auto put=[&](const fs::path&p,auto fn){auto t=p;t+=L".tmp";FILE*f=_wfopen(t.c_str(),L"wb");bool ok=f&&fn(f);if(f)ok&=!fclose(f);if(ok)fs::rename(t,p,e);else fs::remove(t,e);return ok&&!e;};
    std::string er;say("The player's arms",.05f);if(!im.mesh(im.armsPath,nullptr,er))notes.push_back("Arms: "+er);
    std::vector<game::Weapon> all;for(size_t i=0;i<l.size();i++){std::string n=l[i].substr(l[i].rfind('/')+1);std::string sh=n;if(sh.rfind("BP_LPSP_WEP_",0)==0)sh=sh.substr(12);for(char&c:sh)if(c=='_')c=' ';say(sh,.08f+.8f*i/l.size());auto w=im.weapon(l[i]);if(!w.ok){notes.push_back(sh+": "+w.err);continue;}all.push_back(std::move(w));}
    game::Import::sounds(all);say("Saving weapons",.9f);
    for(auto&w:all){if(!put(ws/"captures"/(w.cls+".cap"),[&](FILE*f){return ioRec(f,w.rec,true);})){error="Could not write to "+u8(ws)+". Is the disk full?";return;}auto kp=ws/"kits"/(w.cls+".kit");bool mine=false;vr::Kit k;if(FILE*f=_wfopen(kp.c_str(),L"r")){mine=vr::loadKit(f,k)&&k.edited&&!k.stock;fclose(f);}
      if(mine){/* your own poses stay, only what is new comes in */for(int i=0;i<vr::ClipCount;i++)k.snd[i]=w.kit.snd[i];k.cycles=w.kit.cycles;put(kp,[&](FILE*f){return vr::saveKit(f,k);});}else{poses::apply(w.kit,w.cls);put(kp,[&](FILE*f){return vr::saveKit(f,w.kit);});}guns++;}
    say("Saving shapes",.95f);for(auto&m:im.meshes)shapes+=put(ws/"meshes"/(m.first+".mesh"),[&](FILE*f){return vr::ioMesh(f,m.second,true);});for(auto&n:im.notes)if(notes.size()<60)notes.push_back(n);
    put(ws/"import.txt",[&](FILE*f){return fprintf(f,"%s\n",stamp(pak).c_str())>0;});secs=(GetTickCount64()-t0)/1000.;at=1;}
};
}
