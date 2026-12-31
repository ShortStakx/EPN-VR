// EPN-VR Fingers: reads each finger of Valve Index controllers from SteamVR and hands them to the mod. It runs beside the game, not inside it,
// because the game itself talks to the headset through OpenXR, which does not pass finger data on. Usage: "EPN-VR Fingers.exe" <game pid> <openvr_api.dll>
#include <windows.h>
#include <shellapi.h>
#include <cstdio>
#include <cstring>
#include <string>
#include "../third_party/openvr.h"
#include "../../mod/src/fingers_ipc.hpp"
typedef uint32_t(__cdecl*InitFn)(vr::EVRInitError*,vr::EVRApplicationType,const char*);typedef void(__cdecl*DownFn)();typedef void*(__cdecl*GetFn)(const char*,vr::EVRInitError*);
static std::string u8(const std::wstring&w){int n=WideCharToMultiByte(CP_UTF8,0,w.c_str(),-1,0,0,0,0);std::string s(n?n-1:0,0);if(n>1)WideCharToMultiByte(CP_UTF8,0,w.c_str(),-1,&s[0],n,0,0);return s;}
static bool put(const std::wstring&p,const char*t){FILE*f=_wfopen(p.c_str(),L"wb");if(!f)return false;size_t n=strlen(t);bool ok=fwrite(t,1,n,f)==n;return fclose(f)==0&&ok;}
static const char*kActions=R"({"default_bindings":[{"controller_type":"knuckles","binding_url":"epnvr_knuckles.json"}],"actions":[{"name":"/actions/main/in/left","type":"skeleton","skeleton":"/skeleton/hand/left"},{"name":"/actions/main/in/right","type":"skeleton","skeleton":"/skeleton/hand/right"}],"action_sets":[{"name":"/actions/main","usage":"leftright"}],"localization":[{"language_tag":"en_US","/actions/main":"EPN-VR fingers","/actions/main/in/left":"Left fingers","/actions/main/in/right":"Right fingers"}]})";
static const char*kKnuckles=R"({"bindings":{"/actions/main":{"skeleton":[{"output":"/actions/main/in/left","path":"/user/hand/left/input/skeleton/left"},{"output":"/actions/main/in/right","path":"/user/hand/right/input/skeleton/right"}]}},"controller_type":"knuckles","description":"Finger tracking for EPN-VR","name":"EPN-VR fingers"})";
static int side(vr::IVRSystem*s,int i){auto id=s->GetTrackedDeviceIndexForControllerRole(i?vr::TrackedControllerRole_RightHand:vr::TrackedControllerRole_LeftHand);return id==vr::k_unTrackedDeviceIndexInvalid?-1:(int)id;}
// Elbows: Vive trackers worn there, or what Virtual Desktop makes of the Quest 3's own cameras. Where they are, seen from the headset
static void elbows(vr::IVRSystem*s,FingerData*d,int tick){static int id[2]={-1,-1};
  if(tick%120==0){int f[2]={-1,-1};for(int i=0;i<64;i++){if(s->GetTrackedDeviceClass(i)!=vr::TrackedDeviceClass_GenericTracker||!s->IsTrackedDeviceConnected(i))continue;std::string n;char b[256];for(auto p:{vr::Prop_ControllerType_String,vr::Prop_SerialNumber_String,vr::Prop_RegisteredDeviceType_String}){b[0]=0;s->GetStringTrackedDeviceProperty(i,p,b,256);n+=b;n+=' ';}for(char&c:n)c=(char)tolower((unsigned char)c);if(n.find("elbow")==std::string::npos)continue;const int e=n.find("right")!=std::string::npos||n.find("r_elbow")!=std::string::npos||n.find("relbow")!=std::string::npos;f[e]=i;}id[0]=f[0];id[1]=f[1];}
  if(id[0]<0&&id[1]<0){d->elbowOk[0]=d->elbowOk[1]=0;return;}
  static vr::TrackedDevicePose_t p[64];s->GetDeviceToAbsoluteTrackingPose(vr::TrackingUniverseStanding,0.01f,p,64);const auto&h=p[0];for(int e=0;e<2;e++){bool ok=id[e]>=0&&h.bPoseIsValid&&p[id[e]].bPoseIsValid;if(ok){const auto&H=h.mDeviceToAbsoluteTracking.m;const auto&E=p[id[e]].mDeviceToAbsoluteTracking.m;float v[3];for(int i=0;i<3;i++)v[i]=E[i][3]-H[i][3];for(int c=0;c<3;c++)d->elbow[e][c]=H[0][c]*v[0]+H[1][c]*v[1]+H[2][c]*v[2];}d->elbowOk[e]=ok;}}
int WINAPI wWinMain(HINSTANCE,HINSTANCE,LPWSTR,int){
  int c=0;LPWSTR*v=CommandLineToArgvW(GetCommandLineW(),&c);if(c<3)return 2;HANDLE game=OpenProcess(SYNCHRONIZE,FALSE,wcstoul(v[1],0,10));if(!game)return 3;
  CreateMutexW(0,TRUE,L"Local\\EPNVR_Fingers_One");if(GetLastError()==ERROR_ALREADY_EXISTS)return 0;
  HANDLE m=CreateFileMappingW(INVALID_HANDLE_VALUE,0,PAGE_READWRITE,0,sizeof(FingerData),kFingerName);auto*d=m?(FingerData*)MapViewOfFile(m,FILE_MAP_ALL_ACCESS,0,0,sizeof(FingerData)):nullptr;if(!d)return 4;memset(d,0,sizeof*d);d->size=sizeof*d;d->magic=kFingerMagic;
  HMODULE h=LoadLibraryExW(v[2],0,LOAD_WITH_ALTERED_SEARCH_PATH);if(!h)return 5;auto init=(InitFn)GetProcAddress(h,"VR_InitInternal2");auto down=(DownFn)GetProcAddress(h,"VR_ShutdownInternal");auto get=(GetFn)GetProcAddress(h,"VR_GetGenericInterface");if(!init||!down||!get)return 6;
  wchar_t me[MAX_PATH];GetModuleFileNameW(0,me,MAX_PATH);std::wstring dir=me;dir.resize(dir.find_last_of(L'\\')+1);std::wstring man=dir+L"epnvr_actions.json";if(!put(man,kActions)||!put(dir+L"epnvr_knuckles.json",kKnuckles))return 7;
  int code=0;while(WaitForSingleObject(game,0)==WAIT_TIMEOUT&&!d->quit){
    vr::EVRInitError e=vr::VRInitError_None;init(&e,vr::VRApplication_Overlay,nullptr);if(e!=vr::VRInitError_None){if(WaitForSingleObject(game,3000)!=WAIT_TIMEOUT)break;continue;}
    auto*sys=(vr::IVRSystem*)get(vr::IVRSystem_Version,&e);auto*in=(vr::IVRInput*)get(vr::IVRInput_Version,&e);if(!sys||!in){code=8;down();break;}
    vr::VRActionSetHandle_t set=0;vr::VRActionHandle_t a[2]={0,0};bool bones=in->SetActionManifestPath(u8(man).c_str())==vr::VRInputError_None&&in->GetActionSetHandle("/actions/main",&set)==vr::VRInputError_None;in->GetActionHandle("/actions/main/in/left",&a[0]);in->GetActionHandle("/actions/main/in/right",&a[1]);
    bool gone=false;int tick=0;while(!gone&&!d->quit&&WaitForSingleObject(game,8)==WAIT_TIMEOUT){
      vr::VREvent_t ev;while(sys->PollNextEvent(&ev,sizeof ev))if(ev.eventType==vr::VREvent_Quit){sys->AcknowledgeQuit_Exiting();gone=true;}
      if(tick++%60==0){int ix=0;for(int s=0;s<2;s++){int id=side(sys,s);if(id<0)continue;char b[64]={0};sys->GetStringTrackedDeviceProperty(id,vr::Prop_ControllerType_String,b,64);if(!strcmp(b,"knuckles"))ix=1;}d->index=ix;}
      elbows(sys,d,tick-1);
      if(!d->index){d->ok[0]=d->ok[1]=0;d->beat=d->beat+1;continue;}
      if(bones){vr::VRActiveActionSet_t s{};s.ulActionSet=set;in->UpdateActionState(&s,sizeof s,1);}
      for(int s=0;s<2;s++){bool ok=false;
        if(bones){vr::VRSkeletalSummaryData_t q{};if(in->GetSkeletalSummaryData(a[s],vr::VRSummaryType_FromDevice,&q)==vr::VRInputError_None){for(int i=0;i<5;i++)d->curl[s][i]=q.flFingerCurl[i];for(int i=0;i<4;i++)d->splay[s][i]=q.flFingerSplay[i];ok=true;}}
        if(!ok){ // older route: the grip sensors show up as two extra axes
          int id=side(sys,s);vr::VRControllerState_t st{};if(id>=0&&sys->GetControllerState(id,&st,sizeof st)){d->curl[s][1]=st.rAxis[3].x;d->curl[s][2]=st.rAxis[3].y;d->curl[s][3]=st.rAxis[4].x;d->curl[s][4]=st.rAxis[4].y;
            uint64_t th=vr::ButtonMaskFromId(vr::k_EButton_SteamVR_Touchpad)|vr::ButtonMaskFromId(vr::k_EButton_A)|vr::ButtonMaskFromId(vr::k_EButton_IndexController_B);d->curl[s][0]=st.ulButtonTouched&th?1.f:.1f;ok=true;}}
        d->ok[s]=ok;}
      d->beat=d->beat+1;}
    down();if(gone)break;}
  d->ok[0]=d->ok[1]=0;d->elbowOk[0]=d->elbowOk[1]=0;d->index=0;return code;}
