// EPN-VR Launcher: window, input and command handling.
#define NOMINMAX
#define STB_TRUETYPE_IMPLEMENTATION
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#define STBI_ONLY_JPEG
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "ui.hpp"
#include "starter.hpp"
#include "update.hpp"
inline bool core::loadedInGame(){return starter::vrLoaded();}inline bool core::helperWaiting(){return starter::waiting();}
#include "../assets/stb_image_write.h"
#include <dwmapi.h>
#include <windowsx.h>
#include <chrono>
#include <mutex>
using namespace ui;
static App*A;static HWND H;static float K=1;static bool motion=true;static std::thread worker;static std::atomic<bool> rescan{false};
static void fonts(App&a){auto L=[](Font&f,int id){auto r=core::res(id);f.load((const u8*)r.p,r.n);};L(a.head,201);L(a.med,202);L(a.body,203);L(a.bold,204);}
static void savePng(Canvas&c,const wchar_t*p){auto v=c.px;for(auto&q:v)q=(q&0xff00ff00)|(q>>16&255)|(q&255)<<16;int n=0;auto*d=stbi_write_png_to_mem((u8*)v.data(),c.w*4,c.w,c.h,4,&n);core::spit(p,d,n);}
static void run(std::function<bool()> f,const std::string&good){if(A->job.busy)return;if(worker.joinable())worker.join();auto&j=A->job;j.failed=j.done=j.cancel=false;j.progress=0;j.busy=true;A->page=Play;worker=std::thread([=]{bool ok=f();auto&j=A->job;j.done=ok;if(ok)Sleep(900);j.busy=false;if(!ok)j.failed=true;rescan=true;(void)good;});}
static void refresh(){if(!A->st.gameRunning&&A->st.toolOk)if(HANDLE h=core::unpack(A->st))CloseHandle(h);}   // the game may have been updated since the guns were unpacked
static update::Updater upd;static bool byHand=false;
static void command(Cmd c){auto&a=*A;std::string e;switch(c){
  case DoClose:if(a.job.busy){a.say("Still working. Cancel first, or wait a moment.",true);break;}DestroyWindow(H);break;case DoMin:ShowWindow(H,SW_MINIMIZE);break;
  case DoInstall:if(a.st.gameRunning){a.say("Echo Point Nova is running. Close it, then try again.",true);break;}{auto o=a.opt;run([o]{return core::install(o,A->job);},"");}break;case DoCancel:a.job.cancel=true;break;case DoCheck:byHand=true;upd.start();break;
  case DoRemove:{auto o=a.opt;bool all=a.delUevr,keep=a.keepPoses;run([o,all,keep]{return core::uninstall(o,A->job,all,keep);},"");}break;
  case DoPlay:refresh();if(!starter::play(a.opt,a.st,!a.opt.manual,true,false,e))a.say(e,true);else a.say(a.opt.manual?"Steam is opening the game.":"Steam is opening the game. VR starts by itself.");rescan=true;break;
  case DoInject:if(!starter::play(a.opt,a.st,true,false,false,e))a.say(e,true);else a.say("Starting VR in the running game.");rescan=true;break;
  case DoDesktop:refresh();if(!starter::play(a.opt,a.st,true,true,true,e))a.say(e,true);else a.say(a.st.gameRunning?"Opening the test window over the running game.":"Steam is opening the game. The test window opens over it.");rescan=true;break;
  case DoStopWait:starter::stop();a.say("Stopped waiting. The game will open without VR.");rescan=true;break;case DoWorkshop:{auto f=a.st.own/core::kWorkshop;if(!core::have(f)){a.say("The Workshop is missing. Choose Repair on the Fix page.",true);break;}std::wstring g=L"--game=\""+a.st.game.wstring()+L"\"";if((INT_PTR)ShellExecuteW(0,L"open",f.c_str(),g.c_str(),a.st.own.c_str(),SW_SHOWNORMAL)<=32)a.say("Windows would not open the Workshop.",true);else a.say("Opening the Workshop.");}break;case DoPictures:core::openUrl((a.st.own/L"Desktop test").c_str());break;
  case DoPickGame:{auto w=core::pickFolder(H,L"Choose the Echo Point Nova folder (named Greylock)");if(!w.empty()){auto g=core::gameFromPick(w);if(g.empty())a.say("Echo Point Nova is not in that folder. In Steam: right-click the game, Manage, Browse local files.",true);else{a.opt.game=g;core::saveOpts(a.opt);rescan=true;}}}break;
  case DoPickUevr:{auto w=core::pickFolder(H,L"Choose the folder that contains UEVRInjector.exe");if(!w.empty()){if(!core::uevrAt(w))a.say("That folder does not have UEVRInjector.exe in it.",true);else{a.opt.uevr=w;core::saveOpts(a.opt);rescan=true;}}}break;
  case DoCopyLog:a.say(core::copyText(H,core::slurp(core::profileDir()/L"epnvr_log.txt"))?"Log copied. Paste it wherever you need it.":"Could not reach the clipboard.");break;
  case DoOpenProfile:core::openUrl(core::profileDir().c_str());break;case DoOpenGame:if(a.st.found)core::openUrl(a.st.game.c_str());break;
  case DoSaveOpts:core::saveOpts(a.opt);break;case DoRescan:rescan=true;break;default:;}}
static LRESULT CALLBACK proc(HWND h,UINT m,WPARAM w,LPARAM l){auto&in=A->in;switch(m){
  case WM_MOUSEMOVE:{in.x=GET_X_LPARAM(l)/K;in.y=GET_Y_LPARAM(l)/K;TRACKMOUSEEVENT t{sizeof t,TME_LEAVE,h,0};TrackMouseEvent(&t);return 0;}case WM_MOUSELEAVE:in.x=in.y=-1;return 0;
  case WM_LBUTTONDOWN:in.x=GET_X_LPARAM(l)/K;in.y=GET_Y_LPARAM(l)/K;in.down=in.press=true;SetCapture(h);return 0;case WM_LBUTTONUP:in.down=false;in.release=true;ReleaseCapture();return 0;
  case WM_MOUSEWHEEL:in.wheel+=GET_WHEEL_DELTA_WPARAM(w)/120.f;return 0;
  case WM_KEYDOWN:if(w==VK_TAB){in.tab=true;in.back=GetKeyState(VK_SHIFT)<0;}if(w==VK_RETURN||w==VK_SPACE)in.enter=true;if(w==VK_LEFT)in.left=true;if(w==VK_RIGHT)in.right=true;return 0;
  case WM_NCHITTEST:{POINT p{GET_X_LPARAM(l),GET_Y_LPARAM(l)};ScreenToClient(h,&p);float x=p.x/K,y=p.y/K;if(y<76&&x<560)return HTCAPTION;return HTCLIENT;}
  case WM_SETCURSOR:if(LOWORD(l)==HTCLIENT){SetCursor(LoadCursor(0,A->hand?IDC_HAND:IDC_ARROW));return 1;}break;
  case WM_ERASEBKGND:return 1;case WM_CLOSE:command(DoClose);return 0;case WM_DESTROY:PostQuitMessage(0);return 0;case WM_ACTIVATE:if(LOWORD(w))rescan=true;return 0;}
  return DefWindowProcW(h,m,w,l);}
// Looking at the installation reads and checks files, and asking Windows what is running takes a while. Neither may hold up the window.
struct Watch{std::mutex m;core::State st;core::Opts opt;bool fresh=false,busy=false;std::atomic<bool> want{false},quit{false};std::thread th;
  void start(){th=std::thread([this]{double t=0;bool r0=false,i0=false,w0=false;while(!quit){bool go=want.exchange(false);if(!go&&t>=2){t=0;bool r=core::running(core::kExe),i=r&&core::loadedInGame(),w=core::helperWaiting();go=r!=r0||i!=i0||w!=w0;}if(go){core::Opts o;{std::lock_guard<std::mutex> l(m);o=opt;}auto s=core::scan(o);r0=s.gameRunning;i0=s.injector;w0=s.waiting;std::lock_guard<std::mutex> l(m);st=std::move(s);fresh=true;}Sleep(60);t+=.06;}});}
  bool take(core::State&s){std::lock_guard<std::mutex> l(m);if(!fresh)return false;fresh=false;s=st;return true;}void ask(const core::Opts&o){{std::lock_guard<std::mutex> l(m);opt=o;}want=true;}void stop(){quit=true;if(th.joinable())th.join();}};
static bool arg(const std::wstring&c,const wchar_t*n,std::wstring*v=nullptr){size_t i=c.find(n);if(i==std::wstring::npos)return false;if(v){i+=wcslen(n);bool q=i<c.size()&&c[i]==L'"';if(q)i++;size_t e=c.find(q?L'"':L' ',i);*v=c.substr(i,e==std::wstring::npos?e:e-i);}return true;}
int WINAPI wWinMain(HINSTANCE inst,HINSTANCE,LPWSTR,int){
  std::wstring cl=GetCommandLineW(),v;App*app=new App;A=app;auto&a=*A;fonts(a);a.opt=core::loadOpts();if(arg(cl,L"--game=",&v))a.opt.game=v;
  // unattended use: EPN-VR Launcher.exe --install | --uninstall [--game="..."]   exit code 0 = done
  if(arg(cl,L"--install")||arg(cl,L"--uninstall")){bool ok=arg(cl,L"--install")?core::install(a.opt,a.job):core::uninstall(a.opt,a.job,arg(cl,L"--all"),!arg(cl,L"--no-poses"));std::string s=ok?"ok "+a.job.get():"failed "+a.job.err();if(arg(cl,L"--report=",&v))core::spit(v,s.data(),s.size());return ok?0:1;}
  if(arg(cl,L"--attach"))return starter::run(a.opt,arg(cl,L"--desktop"),arg(cl,L"--quiet"));
  a.st=core::scan(a.opt);a.cfg=core::readCfg();
  if(arg(cl,L"--shot=",&v)){std::wstring p;int pg=0;if(arg(cl,L"--page=",&p))pg=_wtoi(p.c_str());a.page=(Page)pg;a.log=core::readLog();if(arg(cl,L"--group=",&p))a.group=_wtoi(p.c_str());a.c.size(1120,700,1);a.bg.make(a.st.steam,a.sc,1120,700,1);if(arg(cl,L"--progress=",&p)){a.job.busy=true;a.job.say("Downloading UEVR, 21 of 39 MB",_wtoi(p.c_str())/100.f);a.shownP=a.job.progress;}if(arg(cl,L"--ask")){a.askDel=true;a.hasPoses=core::ownPoses();}if(arg(cl,L"--error"))a.say("Echo Point Nova is running. Close it, then try again.",true);bool mv=arg(cl,L"--motion");for(int i=0;i<40;i++){a.t=3+i*.02f;a.dt=.05f;a.frame(mv);}if(arg(cl,L"--bench=",&p)){auto b0=std::chrono::steady_clock::now();for(int i=0;i<300;i++){a.dt=.016f;a.frame(true);}char b[64];snprintf(b,64,"%.2f ms per frame",std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-b0).count()/300);core::spit(p,b,strlen(b));}savePng(a.c,v.c_str());return 0;}
  const bool updated=arg(cl,L"--updated");if(updated)update::afterSwap(arg(cl,L"--after=",&v)?(DWORD)_wtoi(v.c_str()):0);
  HANDLE mx=CreateMutexW(0,1,L"EPN-VR-Launcher");if(GetLastError()==ERROR_ALREADY_EXISTS){HWND o=FindWindowW(L"EPNVR",0);if(o){ShowWindow(o,SW_RESTORE);SetForegroundWindow(o);return 0;}}(void)mx;
  BOOL an=TRUE;SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION,0,&an,0);motion=an;
  WNDCLASSEXW wc{sizeof wc};wc.lpfnWndProc=proc;wc.hInstance=inst;wc.lpszClassName=L"EPNVR";wc.hIcon=LoadIconW(inst,MAKEINTRESOURCEW(1));wc.hIconSm=wc.hIcon;wc.hCursor=LoadCursor(0,IDC_ARROW);RegisterClassExW(&wc);
  HDC sd=GetDC(0);float dpi=GetDeviceCaps(sd,LOGPIXELSX)/96.f;ReleaseDC(0,sd);RECT wa;SystemParametersInfoW(SPI_GETWORKAREA,0,&wa,0);K=std::min({dpi,(wa.right-wa.left)*.96f/WW,(wa.bottom-wa.top)*.96f/HH});int W_=(int)(WW*K),H_=(int)(HH*K);
  H=CreateWindowExW(WS_EX_APPWINDOW,L"EPNVR",core::kDev?L"EPN-VR Developer Launcher":L"EPN-VR Launcher",WS_POPUP|WS_MINIMIZEBOX|WS_SYSMENU,wa.left+(wa.right-wa.left-W_)/2,wa.top+(wa.bottom-wa.top-H_)/2,W_,H_,0,0,inst,0);if(!H)return 2;MARGINS mg{0,0,0,1};DwmExtendFrameIntoClientArea(H,&mg);
  a.c.size(W_,H_,K);a.bg.make(a.st.steam,a.sc,W_,H_,K);BITMAPINFO bi{};bi.bmiHeader={sizeof(BITMAPINFOHEADER),W_,-H_,1,32,BI_RGB};bool shown=false;auto last=std::chrono::steady_clock::now();Watch watch;watch.opt=a.opt;watch.start();auto lastInput=last;timeBeginPeriod(1);MSG m;bool quit=false;bool wasBusy=false;
  update::tidy();double lastLook=0;if(!core::kDev&&a.opt.update&&!updated)upd.start();double swapAt=-1;const auto t0=last;bool fresh=updated;if(updated)a.say(std::string("Updated to ")+core::kModVersion+".");
  while(!quit){auto f0=std::chrono::steady_clock::now();while(PeekMessageW(&m,0,0,0,PM_REMOVE)){if(m.message==WM_QUIT)quit=true;if((m.message>=WM_MOUSEFIRST&&m.message<=WM_MOUSELAST)||(m.message>=WM_KEYFIRST&&m.message<=WM_KEYLAST))lastInput=f0;TranslateMessage(&m);DispatchMessageW(&m);}if(quit)break;
    if(IsIconic(H)){Sleep(120);last=std::chrono::steady_clock::now();continue;}
    a.dt=std::min(.1f,std::chrono::duration<float>(f0-last).count());last=f0;if(motion)a.t+=a.dt;
    if(wasBusy&&!a.job.busy){if(a.job.failed)a.say(a.job.err(),true);else a.say(a.job.get()=="Deleted"?"EPN-VR is deleted.":fresh?std::string("Updated to ")+core::kModVersion+".":"Installed. Put your headset on and press Play in VR.");fresh=false;a.cfg=core::readCfg();}wasBusy=a.job.busy;
    if(!a.job.busy&&rescan.exchange(false))watch.ask(a.opt);if(!a.job.busy)watch.take(a.st);
    // the launcher was just renewed: bring the mod along
    if(fresh&&!a.job.busy&&!wasBusy){if(a.st.installed&&(a.st.outdated||a.st.damaged)&&!a.st.gameRunning)command(DoInstall);else fresh=false;}
    // asked for: say how it went. Left open: look again every ten minutes
    a.checking=upd.busy;static bool told=false;if(!byHand)told=false;if(byHand&&!upd.busy){int f=upd.found;if(f==update::Updater::Newest)a.say(std::string("You have the newest version, ")+core::kModVersion+".");else if(f==update::Updater::NoSite)a.say("Could not reach the website. Check your connection.",true);else if(f==update::Updater::BadFile)a.say("The update did not arrive in one piece. Try again.",true);else if(f==update::Updater::Got&&a.st.gameRunning&&!told)told=true,a.say("Version "+upd.ver+" is ready. It goes on when you close the game.");if(f!=update::Updater::Got)byHand=false;}
    if(double t=std::chrono::duration<double>(f0-t0).count();!core::kDev&&a.opt.update&&!a.job.busy&&t-lastLook>600){lastLook=t;upd.start();}
    if(upd.ready&&(a.opt.update||byHand)&&!a.job.busy&&!a.st.gameRunning&&!a.st.waiting&&!a.askDel&&a.pick<0&&!a.cfgDirty&&!a.in.down){double t=std::chrono::duration<double>(f0-t0).count();if(swapAt<0){swapAt=t+1.6;a.say("Updating to "+upd.ver);}else if(t>swapAt){upd.ready=false;if(upd.swap()){DestroyWindow(H);continue;}a.say("Version "+upd.ver+" is on the website. This folder can't be written to.",true);}}
    Cmd c=a.frame(motion);if(a.cfgDirty&&!a.in.down){a.cfgDirty=false;if(!core::writeCfg(a.cfg))a.say("Could not save the settings file.",true);}
    HDC dc=GetDC(H);SetDIBitsToDevice(dc,0,0,W_,H_,0,0,0,H_,a.c.px.data(),&bi,DIB_RGB_COLORS);ReleaseDC(H,dc);if(!shown){ShowWindow(H,SW_SHOW);SetForegroundWindow(H);shown=true;}
    if(c)command(c);
    // in step with the screen while you use it, half as often when you only look, hardly ever behind another window
    bool front=GetForegroundWindow()==H;float still=std::chrono::duration<float>(f0-lastInput).count();if(!front&&!a.job.busy)MsgWaitForMultipleObjects(0,nullptr,FALSE,250,QS_ALLINPUT);else{if(DwmFlush()!=S_OK)Sleep(12);else if(std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-f0).count()<3.5)Sleep(8);if(!a.job.busy&&still>4)MsgWaitForMultipleObjects(0,nullptr,FALSE,motion?14:200,QS_ALLINPUT);}}
  timeEndPeriod(1);upd.end();watch.stop();  if(worker.joinable())worker.join();return 0;}
