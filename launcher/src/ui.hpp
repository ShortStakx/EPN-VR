// Screens. Immediate mode: every frame draws itself and reports what was pressed.
#pragma once
#include "art.hpp"
#include "../../mod/src/bindings.hpp"
namespace ui {
using namespace gfx;
enum Page{Play,Settings,Controls,Fix};
enum Cmd{NoCmd,DoInstall,DoPlay,DoInject,DoPickGame,DoPickUevr,DoDesktop,DoStopWait,DoWorkshop,DoPictures,DoClose,DoMin,DoCopyLog,DoOpenProfile,DoOpenGame,DoRemove,DoCancel,DoSaveOpts,DoSaveCfg,DoRescan,DoCheck};
struct Input{float x=-1,y=-1,wheel=0;bool down=false,press=false,release=false,tab=false,back=false,enter=false,left=false,right=false;};
constexpr float WW=1120,HH=700;
// every colour is picked from the key art: the night of the ridges, the paper sun, the sky behind the peak, the red under the board
const Col ink=hex(0x0a1015),white=hex(0xfaf6e9),sun=hex(0xf0e6c0),sunHot=hex(0xfffbe8),ember=hex(0xf2563a),emberHot=hex(0xffb562),visor=hex(0x7fd0e2),soft=hex(0xc3d3d6),poppy=hex(0xff6f55);
struct App{
  Canvas c;scene::Renderer sc;art::Backdrop bg;art::Shade shade;art::Sparks sparks;Font head,med,body,bold;core::State st;core::Opts opt;Config cfg;core::Job job;Page page=Play;Input in;float t=0,dt=.016f;
  std::string toast;float toastT=0;bool toastBad=false;int group=0;float scroll=0,scrollTo=0;int drag=-1;int focus=-1,count=0;bool keyNav=false;std::unordered_map<int,float> hot;float pageIn=1;float readyT=0;bool askDel=false,hasPoses=false,keepPoses=true,delUevr=false;float askIn=0;std::vector<core::Finding> log;bool cfgDirty=false;float shownP=0;
  bool checking=false;bool hand=false;int pick=-1;float pickIn=0;
  void say(const std::string&s,bool bad=false){toast=s;toastBad=bad;toastT=bad?9:4.5f;}
  bool over(float x,float y,float w,float h){return in.x>=x&&in.x<x+w&&in.y>=y&&in.y<y+h;}
  // shared press logic: mouse or keyboard
  bool hit(float x,float y,float w,float h,float&glow,bool on=true){int id=count++;bool o=on&&over(x,y,w,h)&&drag<0,f=keyNav&&focus==id&&on;auto&g=hot[page*1000+id];g+=((o||f?1.f:0.f)-g)*std::min(1.f,dt*16);glow=g;if(o)hand=true;if(f)c.outline(Canvas::cut(x-4,y-4,w+8,h+8,8),2,visor);if((o&&in.press)||(f&&in.enter)){if(o)keyNav=false;return true;}return false;}
  void tick(float x,float y,float s,Col k){c.line({x,y+s*.52f},{x+s*.36f,y+s*.86f},s*.17f,k);c.line({x+s*.33f,y+s*.88f},{x+s,y+s*.12f},s*.17f,k);}
  bool button(float x,float y,float w,float h,const std::string&s,bool on=true,float px=24){float g;bool r=hit(x,y,w,h,g,on);Col a=on?mix(sun,sunHot,g):hex(0x46565f,.75f);c.slab(x,y+5,w,h,14,hex(0x000000,.35f));c.slab(x,y-(on?g*2:0),w,h,14,a);float tw=c.width(head,s,px);c.text(head,x+(w-tw)/2,y+h/2+px*.30f-(on?g*2:0),s,px,on?ink:hex(0xdfe6e6,.8f));return r;}
  bool second(float x,float y,float w,float h,const std::string&s,float px=19){float g;bool r=hit(x,y,w,h,g);c.slab(x,y+5,w,h,14,hex(0x000000,.35f));c.slab(x,y-g*2,w,h,14,mix(hex(0x17323f),hex(0x28566a),g));float tw=c.width(head,s,px);c.text(head,x+(w-tw)/2,y+h/2+px*.30f-g*2,s,px,white);return r;}
  bool danger(float x,float y,float w,float h,const std::string&s,float px=18){float g;bool r=hit(x,y,w,h,g);c.slab(x,y,w,h,12,mix(poppy,hex(0xff927c),g));float tw=c.width(head,s,px);c.text(head,x+(w-tw)/2,y+h/2+px*.32f,s,px,ink);return r;}
  bool quiet(float x,float y,const std::string&s,float px=17,Col k=white){float w=c.width(bold,s,px),g;bool r=hit(x-6,y-px-3,w+12,px+13,g);c.text(bold,x,y,s,px,mix(k,visor,g));c.rect(x,y+4,w,1.5f,fade(mix(k,visor,g),.45f+.55f*g));return r;}
  float quietW(const std::string&s,float px=17){return c.width(bold,s,px);}
  bool toggle(float x,float y,bool v){float g;bool r=hit(x,y,52,26,g);auto&a=hot[90000+(int)(y*7+x)+page*20000];a+=((v?1.f:0.f)-a)*std::min(1.f,dt*18);c.slab(x,y,52,26,7,mix(hex(0xbfe0ea,.20f),fade(ember,1),a));c.slab(x+3+26*a,y+3,20,20,5,mix(soft,white,g));return r;}
  bool slider(int id,float x,float y,float w,float&v,float lo,float hi,float def,bool whole){float g;hit(x-8,y-12,w+16,24,g);int me=count-1;if(over(x-8,y-12,w+16,24)&&in.press)drag=id;bool ch=false;float step=whole?1:(hi-lo)/40;if(keyNav&&focus==me&&(in.left||in.right)){v=std::min(hi,std::max(lo,v+(in.right?step:-step)));ch=true;}
    if(drag==id){float u=sat((in.x-x)/w),n=lo+(hi-lo)*u;if(whole)n=std::round(n);if(std::fabs(n-def)<(hi-lo)*.018f)n=def;if(n!=v){v=n;ch=true;}hand=true;}
    float u=(v-lo)/(hi-lo),d=(def-lo)/(hi-lo);c.rect(x,y-2,w,4,hex(0xbfe0ea,.20f));c.rect(x,y-2,w*u,4,ember);c.rect(x+w*d-1,y-7,2,14,hex(0xffffff,.45f));float k=9+g*1.5f+(drag==id?1.5f:0);c.slab(x+w*u-k,y-k,2*k,2*k,5,white);return ch;}
  Cmd navBar(){Cmd r=NoCmd;bg.panel(c,598,14,WW-598-14,50,14);const char*n[4]={"Play","Settings","Controls","Fix"};float x=WW-56-64;float px=19;float w[4];for(int i=3;i>=0;i--){w[i]=c.width(med,n[i],px);}float tot=0;for(float q:w)tot+=q+34;x=WW-150-tot;for(int i=0;i<4;i++){float g;if(hit(x-10,20,w[i]+20,38,g)&&!(job.busy)){page=(Page)i;pageIn=0;focus=-1;scroll=scrollTo=0;askDel=false;pick=-1;if(i==Settings||i==Controls)cfg=core::readCfg();if(i==Fix){log=core::readLog();r=DoRescan;}if(i==Play)r=DoRescan;}bool on=page==i;c.text(med,x,46,n[i],px,on?white:mix(soft,white,g));if(on)c.slab(x,55,w[i],4,2,ember);else if(g>.02f)c.rect(x,56,w[i]*g,2,fade(white,.6f));x+=w[i]+34;}
    float g;if(hit(WW-100,18,38,38,g))r=DoMin;c.rect(WW-89,38,16,2.2f,mix(soft,white,g));if(hit(WW-58,18,38,38,g))r=DoClose;if(g>.02f)c.slab(WW-58,18,38,38,9,fade(poppy,g));c.line({WW-46,30},{WW-32,44},2.2f,white);c.line({WW-32,30},{WW-46,44},2.2f,white);return r;}
  void title(){if(bg.logoBig.ok()){art::Backdrop::image(c,bg.logoBig,58,58);float y=58+bg.logoBig.h/c.s+47;c.text(head,56,y,"EPN-VR",44,sun,-.5f);}else{c.text(head,52,176,"EPN-VR",104,white,-2);}}
  Cmd playPage(){Cmd r=NoCmd;title();
    if(job.busy||shownP>0&&!job.done&&!job.failed){float y=330;c.text(med,58,y,job.get(),24,white);float w=400;c.rect(58,y+22,w,6,hex(0xbfe0ea,.20f));c.rect(58,y+22,w*shownP,6,ember);if(shownP>.005f)c.slab(58+w*shownP-6,y+16,14,18,4,white);char b[16];snprintf(b,16,"%d%%",(int)(shownP*100+.5f));c.text(med,58+w+18,y+33,b,20,soft);if(quiet(58,y+80,"Cancel"))r=DoCancel;return r;}
    float y=284;for(auto&k:st.checks){bool good=k.ok&&!k.warn;Col m=good?visor:k.todo?hex(0x9ccfdd):k.ok||k.warn?emberHot:poppy;c.slab(58,y-18,24,24,6,m);if(good)tick(64,y-12,12,ink);else if(k.todo){c.rect(68.7f,y-13,2.8f,9,ink);c.poly({{64.6f,y-6.5f},{75.6f,y-6.5f},{70.1f,y+.5f}},ink);}else{c.rect(68.6f,y-13,3,8.5f,ink);c.rect(68.6f,y-2.4f,3,3,ink);}
      c.text(bold,96,y-3,k.title,18,white);if(good){y+=42;continue;}std::string d=c.fit(body,k.detail,16,k.action.empty()||k.ok?440:330);c.text(body,96,y+18,d,16,soft);if(!k.action.empty()&&!k.ok&&quiet(96+c.width(body,d,16)+20,y+18,k.action,16)){r=k.act==core::PickGame?DoPickGame:k.act==core::PickUevr?DoPickUevr:r;}y+=52;}
    y=std::max(y+10,460.f);std::string big;Cmd c1;bool on=true;bool needs=!st.installed||st.damaged||st.outdated||!st.uevrOk;
    if(!st.found){big="Choose game folder";c1=DoPickGame;}else if(st.gameRunning&&needs){big="Close the game to install";c1=NoCmd;on=false;}else if(needs){big=st.damaged?"Repair":st.outdated?"Update":"Install";c1=DoInstall;}else if(st.gameRunning){big=st.injector?"VR is running":"Start VR now";on=!st.injector;c1=DoInject;}else if(st.waiting&&!opt.manual){big="Waiting for the game";c1=NoCmd;on=false;}else{big=opt.manual?"Open the game":"Play in VR";c1=DoPlay;}
    if(button(58,y,268,62,big,on))r=c1;
    if(!needs&&on){if(second(342,y,206,62,"Test on this screen"))r=DoDesktop;}else if(st.waiting&&!needs&&!st.gameRunning){if(second(342,y,160,62,"Stop waiting"))r=DoStopWait;}
    if(core::kDev&&!needs&&second(st.waiting&&!st.gameRunning&&!opt.manual?518:on?564:342,y,140,62,"Workshop"))r=DoWorkshop;
    if(!needs&&!st.gameRunning&&opt.manual)c.text(body,58,y+92,"Press Start VR now once you are in the world.",16,soft);
    return r;}
  void slabBg(float w){bg.panel(c,36,88,w,HH-88-30,26);c.rect(62,88,w-26,1.2f,hex(0xffffff,.13f));}
  struct Choice{const char*key;std::vector<const char*> n;};
  Cmd settingsPage(){Cmd r=NoCmd;const float W=1048;slabBg(W);c.text(head,66,138,"Settings",38,white);if(!st.installed){c.text(body,66,176,"Not installed yet",18,soft);return r;}
    static const std::vector<Choice> ch={{"body_mode",{"Full body","Arms only","Hidden"}},{"menu_follow",{"Off","Drift","Locked"}},{"two_hand",{"Off","Hold grip","Automatic"}},{"perf_preset",{"Automatic","None","Balanced","Fast"}},{"upscaler",{"Game","Temporal","DLSS"}},{"manual_reload",{"The game's","Simple","Full"}},{"empty_hand",{"Relaxed","Always a fist"}},};
    std::vector<std::string> gs;for(auto&d:kDefs){bool h=!strcmp(d.group,"Hidden");for(auto&g:gs)h|=g==d.group;if(!h)gs.push_back(d.group);}{auto i=std::find(gs.begin(),gs.end(),"Buttons");if(i!=gs.end())gs.erase(i);gs.insert(gs.begin(),"Buttons");}
    if(group>=(int)gs.size())group=0;Input real=in;if(pick>=0){in.x=-1;in.press=in.enter=in.tab=false;in.wheel=0;}
    for(size_t i=0;i<gs.size();i++){float y=190+i*37.f,g;bool on=group==(int)i;if(hit(58,y-21,150,31,g)){group=(int)i;scroll=scrollTo=0;}if(on)c.slab(58,y-21,150,31,8,ember);else if(g>.02f)c.slab(58,y-21,150,31,8,fade(hex(0x2a5a6d),.8f*g));c.text(med,72,y,gs[i],17,on?ink:mix(soft,white,g));}
    const float X0=240,X1=1052;c.rect(222,172,1.5f,HH-88-30-100,hex(0xffffff,.16f));
    float top=166,bot=HH-92;int n=0;for(auto&d:kDefs)if(gs[group]==d.group)n++;float step=44.f;float max_=std::max(0.f,n*step-(bot-top)+10);if(over(222,top,X1-200,bot-top))scrollTo-=in.wheel*70;scrollTo=std::min(max_,std::max(0.f,scrollTo));scroll+=(scrollTo-scroll)*std::min(1.f,dt*18);
    c.clip(222,top-4,X1-200,bot-top+8);float y=top+24-scroll;int id=0;Input keep=in;if(!over(222,top,X1-200,bot-top)&&drag<0){in.x=-1;in.press=false;}
    for(auto&d:kDefs){id++;if(gs[group]!=d.group)continue;float&v=cfg.*d.ptr;std::string lab=d.label;const Choice*q=nullptr;for(auto&k:ch)if(!strcmp(k.key,d.key))q=&k;if(q){size_t p=lab.find(':');if(p!=std::string::npos)lab=lab.substr(0,p);p=lab.find(" (");if(p!=std::string::npos)lab=lab.substr(0,p);}
      if(y>top-30&&y<bot+30){c.text(body,X0,y+5,lab,17,white);if(d.type=='b'){if(toggle(980,y-13,v>0)){v=v>0?0:1;cfgDirty=true;}}
        else if(d.type=='k'){int s_=std::clamp((int)(v+.5f),0,(int)vr::SrcCount-1);std::string also;if(s_&&strcmp(d.key,"bind_flip"))for(auto&o:kDefs)if(o.type=='k'&&&o!=&d&&strcmp(o.key,"bind_flip")&&(int)(cfg.*o.ptr+.5f)==s_)also=o.label;float g;if(hit(772,y-16,260,32,g)){pick=id-1;pickIn=0;}c.slab(772,y-16,260,32,8,mix(hex(0xbfe0ea,.13f),hex(0x2a5a6d,.95f),g));c.text(bold,788,y+5,vr::kSrcName[s_],16,s_?white:hex(0x8aa5ae));c.poly({{1010,y-3},{1020,y-3},{1015,y+4}},soft);if(!also.empty())c.text(body,772-14-c.width(body,"Also: "+also,15),y+5,"Also: "+also,15,emberHot);}
        else if(q){float X=1032;for(int i=(int)q->n.size()-1;i>=0;i--){float w=c.width(bold,q->n[i],15)+22,g;X-=w;bool on=(int)std::lround(v-d.lo)==i;if(hit(X,y-14,w-3,28,g)){v=i+d.lo;cfgDirty=true;}c.slab(X,y-14,w-3,28,7,on?ember:mix(hex(0xbfe0ea,.20f),hex(0x2a5a6d,.9f),g));c.text(bold,X+9.5f,y+5,q->n[i],15,on?ink:soft);}}
        else{char b[24];snprintf(b,24,d.type=='i'?"%.0f":std::fabs(d.hi)>=100?"%.0f":"%.2f",v);if(const auto*br=bodyRange(d.key)){ // your own measurements: all the way left is automatic, everything else is a size people have
            const float a=br->lo-(br->hi-br->lo)*.12f,m=(a+br->lo)*.5f;float u=v<=0?a:std::max(v,br->lo);if(slider(id,752,y,210,u,a,br->hi,a,true)){v=keyNav?(v<=0?(u>a?br->lo:0):u<br->lo?0:u):u<m?0:std::max(u,br->lo);cfgDirty=true;}if(v<=0)snprintf(b,24,"Auto");else snprintf(b,24,"%.0f cm",v);c.text(med,972,y+6,b,16,white);}
          else{if(slider(id,752,y,210,v,d.lo,d.hi,d.def,d.type=='i'))cfgDirty=true;if(!strcmp(d.key,"eye_res")){if(v<30&&cfgDirty&&!keyNav)v=0;if(v<=0)snprintf(b,24,"Auto");}if(!strcmp(d.key,"world_size")){if(v<.9f&&cfgDirty&&!keyNav)v=0;if(v<=0)snprintf(b,24,"Auto");}c.text(med,982,y+6,b,16,white);}}}
      y+=step;}
    in=keep;c.noclip();if(max_>0){float h=(bot-top)*(bot-top)/(n*step);c.rect(1062,top,4,bot-top,hex(0xbfe0ea,.13f));c.rect(1062,top+(bot-top-h)*(max_>0?scroll/max_:0),4,h,soft);}
    y=HH-52;float x=X0;if(gs[group]=="Buttons"){if(quiet(x,y,"Reset buttons",16)){Config d_;for(auto&d:kDefs)if(d.type=='k')cfg.*d.ptr=d_.*d.ptr;cfgDirty=true;say("Buttons reset");}}
    else{c.text(body,x,y,"Feel:",16,soft);x+=50;struct P3{const char*n;float w,in,re,arm,grip,ti;};for(auto&p:{P3{"Exact",0,0,.6f,1300,3600,1},P3{"Balanced",.5f,.15f,1,950,2700,.9f},P3{"Heavy",.85f,.5f,1.35f,700,2100,.75f}}){if(quiet(x,y,p.n,16)){cfg.weight=p.w;cfg.tight=p.ti;cfg.inertia=p.in;cfg.recoil=p.re;cfg.arm_force=p.arm;cfg.grip_force=p.grip;cfgDirty=true;say(p.n);}x+=quietW(p.n,16)+22;}}
    std::string rs="Reset all";if(quiet(1052-quietW(rs,16),y,rs,16)){cfg=Config{};cfgDirty=true;say("Settings reset");}
    if(pick>=0){if(pickIn==0)real.press=false;in=real;pickIn=std::min(1.f,pickIn+dt*9);const auto&d=kDefs[pick];float&v=cfg.*d.ptr;c.rect(0,0,WW,HH,hex(0x000000,.62f*pickIn));float px=250,py=128,pw=620,ph=426;c.slab(px,py+6,pw,ph,20,hex(0x000000,.5f));c.slab(px,py,pw,ph,20,hex(0x111e27));c.text(med,px+30,py+42,d.label,23,white);bool done=false;
      for(int i=0;i<(int)vr::SrcCount;i++){int col=i/10,row=i%10;float bx=px+24+col*290,by=py+66+row*34,g;bool on=(int)(v+.5f)==i;if(hit(bx,by,280,30,g)){v=(float)i;cfgDirty=true;done=true;}c.slab(bx,by,280,30,7,on?ember:mix(hex(0x0b141b,.0f),hex(0x275164),g));c.text(bold,bx+14,by+20,vr::kSrcName[i],16,on?ink:white);}
      if(!done&&in.press&&!over(px,py,pw,ph))done=true;if(done){pick=-1;}}
    return r;}
  std::string srcOf(int act){int k=0;for(auto&d:kDefs)if(d.type=='k'){if(k==act)return vr::kSrcName[std::clamp((int)(cfg.*d.ptr+.5f),0,(int)vr::SrcCount-1)];k++;}return "";}
  Cmd controlsPage(){Cmd r=NoCmd;slabBg(1048);c.text(head,66,138,"Controls",38,white);struct R_{std::string a,b;};using namespace vr;
    std::vector<R_> l={{"Left grip, front of gun","Two hands"},{"Left grip, belt","Take ammo"},{"Left grip, slide or bolt","Rack"},{"Left grip, right chest","Throwable"},{"Left grip, ledge or object","Climb, grab"},{"Left grip, enemy","Hold"},{"Left grip, open air","Grapple"},{"Pull the rope","Launch"},{"Right grip, hip or shoulder","Draw gun"},{"Lean on the board","Steer"},{"Crouch on the board","Faster"},{"Left wrist, inside","Health, ammo, power"},{"Tip the gun","Rounds left"},{"Arms out, 3 seconds","Fit body"}};
    std::vector<R_> q;auto add=[&](int a,const char*t){auto s=srcOf(a);if(s!="Not used")q.push_back({s,t});};add(ActFire,"Fire");add(ActGrapple,"Grapple");add(ActJump,"Jump");add(ActFlip,"Flip");add(ActReload,"Drop magazine, use");add(ActSlow,"Slow motion");add(ActPower,"Power");add(ActNextPower,"Next power");add(ActBoard,"Hoverboard");add(ActNextGun,"Next weapon, flip in the air");add(ActPrevGun,"Previous weapon, flip in the air");add(ActMelee,"Pickaxe");add(ActLoadout,"Inventory");add(ActMenu,"Menu");
    auto col=[&](float x,float dx,const char*h,const std::vector<R_>&r){c.text(med,x,190,h,20,visor);float y=228;for(auto&e:r){c.text(bold,x,y,e.a,16,white);c.text(body,x+dx,y,e.b,16,soft);y+=27;}return y;};col(66,250,"Hands",l);
    col(590,230,"Buttons",q);if(quiet(66,HH-62,"Change buttons",16)){page=Settings;pageIn=0;group=0;scroll=scrollTo=0;}return r;}
  Cmd fixPage(){Cmd r=NoCmd;Input real=in;if(askDel){in.x=-1;in.press=in.enter=in.tab=false;in.wheel=0;}slabBg(1048);c.text(head,66,138,"Fix",38,white);float x=66,y=182;c.text(med,x,y,"Last session",20,visor);y+=30;
    if(log.empty())y=c.wrap(body,x,y,460,"No session yet",16,22,soft);for(auto&f:log){Col k=f.level==0?visor:f.level==1?emberHot:poppy;c.slab(x,y-11,12,12,3,k);y=c.wrap(body,x+24,y,440,f.text,16,21,white)+7;if(y>560)break;}
    y=std::max(y+14,300.f);if(!log.empty()){if(quiet(x,y,"Copy full log",16))r=DoCopyLog;}
    x=590;y=182;c.text(med,x,y,"Start options",20,visor);y+=36;auto opt_=[&](const char*a,bool&v){c.text(bold,x,y+5,a,17,white);if(toggle(1002,y-13,v)){v=!v;r=DoSaveOpts;}y+=42;};
    opt_("Use DirectX 11",opt.dx11);opt_("Start VR manually",opt.manual);opt_("Desktop shortcut",opt.shortcut);if(!core::kDev){opt_("Automatic updates",opt.update);if(checking)c.text(bold,x,y+3,"Checking",16,soft);else if(quiet(x,y+3,"Check for updates",16))r=DoCheck;c.text(body,x+190,y+3,std::string("Version ")+core::kModVersion,16,soft);y+=42;}
    y+=10;c.text(med,x,y,"Files",20,visor);y+=34;if(quiet(x,y,st.installed?"Repair":"Install",16))r=DoInstall;y+=34;if(quiet(x,y,"Settings folder",16))r=DoOpenProfile;if(quiet(x+190,y,"Game folder",16))r=DoOpenGame;if(st.desktopOk&&quiet(x+340,y,"Test folder",16))r=DoPictures;y+=34;if(quiet(x,y,"Change game folder",16))r=DoPickGame;if(quiet(x+240,y,"Change UEVR",16))r=DoPickUevr;y+=50;
    if(st.installed&&danger(x,y-6,200,46,"Delete the mod")){askDel=true;askIn=0;hasPoses=core::ownPoses();keepPoses=true;delUevr=false;}
    if(askDel){if(askIn==0)real.press=false;in=real;askIn=std::min(1.f,askIn+dt*9);c.rect(0,0,WW,HH,hex(0x000000,.62f*askIn));const float pw=520,ph=270,px=(WW-pw)/2,py=(HH-ph)/2;c.slab(px,py+6,pw,ph,20,hex(0x000000,.5f));c.slab(px,py,pw,ph,20,hex(0x111e27));c.text(head,px+34,py+54,"Delete EPN-VR?",28,white);
      if(hasPoses){c.text(bold,px+34,py+104,"Keep my hand poses",18,white);if(toggle(px+pw-86,py+85,keepPoses))keepPoses=!keepPoses;}const float uy=py+(hasPoses?148:126);c.text(bold,px+34,uy,"Delete UEVR too",18,white);if(toggle(px+pw-86,uy-19,delUevr))delUevr=!delUevr;
      if(danger(px+34,py+190,150,48,"Delete")){askDel=false;r=DoRemove;}if(second(px+200,py+190,130,48,"Cancel",18))askDel=false;if(in.press&&!over(px,py,pw,ph))askDel=false;}
    return r;}
  Cmd frame(bool motion){count=0;hand=false;if(in.tab){keyNav=true;focus+=in.back?-1:1;}pageIn=std::min(1.f,pageIn+dt*5);
    float pr=-1;shownP+=((job.busy?job.progress.load():0)-shownP)*std::min(1.f,dt*(job.busy?5.f:30.f));if(job.busy)pr=std::max(.001f,shownP);bool ready=st.installed&&st.uevrOk&&!st.damaged&&!job.busy;readyT+=((ready?1.f:0.f)-readyT)*std::min(1.f,dt*2);
    float px=motion&&in.x>=0?(in.x/WW-.5f):0,py=motion&&in.y>=0?(in.y/HH-.5f):0;static float sx=0,sy=0;sx+=(px-sx)*std::min(1.f,dt*4);sy+=(py-sy)*std::min(1.f,dt*4);
    // the painting is twice as wide as the window. Each page stands at its own place in it, and an install walks from the ridge to the surfer
    {float to=page==Play?(job.busy?bg.put(.503f,1090-(1090-802)*ease(shownP),c.w):bg.put(.503f,802,c.w)):page==Settings?bg.put(.74f,560,c.w):page==Controls?bg.put(.95f,1040,c.w):bg.put(.0f,0,c.w);if(bg.x<0||!motion)bg.x=to;bg.x+=(to-bg.x)*(1-std::exp(-dt*5.5f));if(std::fabs(to-bg.x)<.4f)bg.x=to;}
    bg.draw(c,sx,-sy);static float sh=1;sh+=((page==Play?1.f:0.f)-sh)*std::min(1.f,dt*9);if(!motion)sh=page==Play;shade.draw(c,800,.90f*std::round(sh*16)/16);
    if(bg.game&&motion&&page==Play)sparks.draw(c,dt,(bg.ox-bg.put(.503f,802,c.w))/c.s,ready?readyT:0,true);else sparks.v.clear();
    if(page!=Play&&bg.logoSmall.ok()){bg.panel(c,36,14,136,54,14);art::Backdrop::image(c,bg.logoSmall,52,14+(54-bg.logoSmall.h/c.s)/2,.95f);}Cmd r=navBar();Cmd q=NoCmd;if(page==Play)q=playPage();if(page==Settings)q=settingsPage();if(page==Controls)q=controlsPage();if(page==Fix)q=fixPage();if(q)r=q;
    if(page==Play){c.text(body,58,HH-26,"Stak Creations. Unofficial fan mod.",14,hex(0xffffff,.9f));}
    if(toastT>0){toastT-=dt;float a=sat(toastT*3);float w=page==Play?520:page==Fix?460:320;std::vector<P> dumb;float h=54;{Canvas m;(void)m;}float tw=c.width(bold,toast,16);int lines=(int)(tw/(w-60))+1;h=30+lines*21;float x=page==Play?52:page==Fix?62:WW-w-40,y=page==Play?590:HH-44-h;if(page!=Play&&page!=Fix)x=WW-w-18;c.slab(x,y,w,h,12,fade(toastBad?hex(0x8e1f16):hex(0x0b2550),.96f*a));c.rect(x,y+12,4,h-12,fade(toastBad?hex(0xffb09e):visor,a));c.wrap(bold,x+22,y+26,w-44,toast,16,21,fade(white,a));}
    if(count&&focus>=count)focus=0;if(focus<-1)focus=count-1;if(!in.down)drag=-1;in.press=in.release=in.tab=in.back=in.enter=in.left=in.right=false;in.wheel=0;return r;}
};
}
