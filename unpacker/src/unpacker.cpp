// EPN-VR Unpacker: the Workshop's import without the Workshop. Reads the guns from the player's own copy of the game, writes them for the mod, ends.
#define NOMINMAX
#include "import.hpp"
#include <shlobj.h>
namespace fs=std::filesystem;
int WINAPI wWinMain(HINSTANCE inst,HINSTANCE,LPWSTR,int){std::wstring cl=GetCommandLineW();auto arg=[&](const wchar_t*n,std::wstring&v){size_t i=cl.find(n);if(i==std::wstring::npos)return false;i+=wcslen(n);bool q=i<cl.size()&&cl[i]==L'"';if(q)i++;size_t e=cl.find(q?L'"':L' ',i);v=cl.substr(i,e==std::wstring::npos?e:e-i);return true;};
  std::wstring v;fs::path prof,hint;if(arg(L"--profile=",v))prof=v;else{wchar_t b[MAX_PATH]={0};SHGetFolderPathW(0,CSIDL_APPDATA,0,0,b);prof=fs::path(b)/L"UnrealVRMod"/L"Greylock-Win64-Shipping";}if(arg(L"--game=",v))hint=v;auto pk=importer::findPak(hint);if(!pk.empty()&&cl.find(L"--force")==std::wstring::npos&&importer::Job::current(prof,pk))return 0;importer::Job j;j.run(prof,pk);std::error_code e;fs::create_directories(prof/"workshop",e);if(FILE*f=_wfopen((prof/"workshop"/"import_log.txt").c_str(),L"w")){fprintf(f,"%s\n%d guns, %d shapes, %.1f s\n",j.error.empty()?"ok":j.error.c_str(),j.guns,j.shapes,j.secs);for(auto&n:j.notes)fprintf(f,"%s\n",n.c_str());fclose(f);}return j.error.empty()?0:1;}
