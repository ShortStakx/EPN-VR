// The game's own flat HUD on your left forearm: its hearts and its weapon corner, the same widgets the game puts on a monitor.
//
// How the game feeds them (read from BP_GLPC and the exe): the camera manager keeps the HUD in GameplayHUD, and the controller calls into its parts by
// member: HUD.w_hearts_template.SetMaxHealth / SetCurrentHealth(int), HUD.WBP_CornerWeapons2.LoadoutUpdated(loadout) and .WBP_AmmoCounter2.Update(mag, spare).
// The mana and energy bars beside the hearts read their values themselves. GL.HideHUD only sets the HUD's opacity to nothing: it keeps running.
// So a second copy of each part is made here and, while the flat HUD is out of sight, put into those members. Every call the game makes then reaches the copy
// on your arm. The game's own parts stay where they are in the HUD, untouched; putting the members back is all it takes to undo it.
// Included by plugin.cpp inside its namespace, after deep.hpp.
inline Prop pHudWidget{&cGLPCM,L"GameplayHUD",0x2988},pWidVis{&cWid,L"Visibility",0xc3},pWcRedraw{&cWC,L"RedrawTime",0};
inline Fn fWcRT{&cWC,L"GetRenderTarget"},fWcMI{&cWC,L"GetMaterialInstance"},fPixel{&cRen,L"ReadRenderTargetPixel"},fArmVis{&cWid,L"SetVisibility"};
// an object together with its place in the engine's list, so it can be asked later whether it still exists, also after the player changed
struct Held{Obj*o=nullptr;int ix=-1;void set(Obj*x){o=x;ix=x?*(int*)((uint8_t*)x+0xc):-1;}bool ok()const{return o&&atSlot(ix)==o;}};
// where a forearm screen may be: flat on the inside of the left forearm, tilted along the sleeve, which gets thicker towards the elbow (measured on the game's
// body: 3.8 cm from the bone at the wrist, 4.9 at 14 cm, 5.9 at 18). a: cm from the wrist to the middle
struct ForeArm{V3 p,right,up,n;};
inline ForeArm foreArm(V3 wrist,V3 elbow,V3 palmN,float a){constexpr float k=.135f;V3 d=unit(wrist-elbow),n=unit(perp(palmN,d),{0,0,1});ForeArm f;f.p=wrist-d*a+n*(4.45f+k*(a-4));f.right=unit(d-n*k);f.n=unit(n+d*k);f.up=cross(f.right,f.n);return f;}

// fed: the game writes into this member of the HUD, so the copy takes its place there. The two bars read their own values
struct ArmPart{const wchar_t*prop;const char*say;bool fed;float W,H,k,cm,tall;   // its own size, how many dots are drawn for each of its own, and the most room it gets on the arm, cm
  enum St{New,Warm,Good,Bad}st=New;Held orig,w;Obj*c=nullptr;int off=-1,shot=0,tries=0;double at=0;bool told=false,shown=true;};
struct ArmHud{static constexpr int N=4;Panel plate{64,64};   // the HUD is light grey and the sleeve is white: it needs something dark behind it. Solid, so it can never end up in front
  ArmPart p[N]={{L"w_hearts_template","hearts",true,199,54,1.5f,9.5f,1.5f},{L"WBP_ManaBar","mana",false,344,33,1.5f,8.4f,.65f},{L"WBP_EnergyBar","energy",false,344,33,1.5f,8.4f,.65f},{L"WBP_CornerWeapons2","weapons",true,214,84,2,9.5f,3.2f}};
  Held hud,pc;Obj*owner=nullptr;bool swapped=false,failed=false,filled=false;double since=-1,feedAt=-9,lookAt=-9;int was[5]={-1,-1,-1,-1,-1};Obj*wasTool=nullptr;bool up=false,near_=false;
  bool ready()const{return p[0].st==ArmPart::Good&&p[3].st==ArmPart::Good;}
  Obj**member(ArmPart&a){return hud.ok()&&a.off>0?(Obj**)((uint8_t*)hud.o+a.off):nullptr;}
  void hide(){for(auto&a:p)if(a.c&&owner==g.pawn&&alive(a.c)&&a.st==ArmPart::Good)show(a.c,false);plate.hide();up=near_=false;}
  void point(bool ours){for(auto&a:p){Obj**m=a.fed?member(a):nullptr;if(!m)continue;if(ours&&(a.st==ArmPart::Good||a.st==ArmPart::Warm)&&a.w.ok()&&*m==a.orig.o)*m=a.w.o;else if(!ours&&a.w.o&&*m==a.w.o)*m=a.orig.ok()?a.orig.o:nullptr;}}
  // the hearts wrap to the width they are given: one row up to nine, two above that
  void room(){ArmPart&a=p[0];int n=std::clamp(aMaxShield.num(0),0,60);float W=54+29.f*std::max(5,n<=9?n:(n+1)/2)+2;if(W==a.W&&n>0)return;a.W=W;if(alive(a.c))size(a);}
  void size(ArmPart&a){struct{float x,y;}d{std::round(a.W*a.k),std::round(a.H*a.k)};fWcSize.call(a.c,&d);}
  // have the game write everything again into whatever the members point at now
  void fill(bool loadout){if(!pc.ok()||!hud.ok())return;if(Obj**m=member(p[0]))if(*m){int hi=aMaxShield.num(0),n=std::clamp(aShield.num(0),0,std::max(0,hi));if(hi>0){room();alignas(8) int a[4]={hi},b[4]={n};callInst(*m,L"SetMaxHealth",a);callInst(*m,L"SetCurrentHealth",b);}}if(loadout)callInst(pc.o,L"UpdateLoadoutBP",nullptr);callInst(pc.o,L"RefreshAmmoBP",nullptr);}
  void energy(){if(!p[2].w.ok())return;alignas(8) float e[4]={};callInst(p[2].w.o,L"OfferVizChance",nullptr);callInst(p[2].w.o,L"OnEnergyChange_Event_0",e);}   // seen only once you can slow time, like in the game
  void swap(bool on){on=on&&ready()&&hud.ok();if(on==swapped)return;swapped=on;point(on);fill(true);if(on)energy();}
  void leave(){swap(false);hide();}
  void drop(){leave();static const ArmHud fresh;for(int i=0;i<N;i++){if(p[i].c&&owner==g.pawn&&alive(p[i].c)){visNow.erase(p[i].c);destroy(g.pawn,p[i].c);}p[i]=fresh.p[i];}failed=filled=false;since=-1;was[0]=-1;owner=g.pawn;}
  void lose(ArmPart&a,const char*why){a.st=ArmPart::Bad;if(alive(a.c))show(a.c,false);if(!a.fed){log("arm hud: no %s (%s)",a.say,why);return;}failed=true;log("arm hud: the game's %s cannot be shown (%s), drawing it instead",a.say,why);swap(false);for(auto&x:p)if(x.c&&alive(x.c))show(x.c,false);}
  // The game lays its HUD out small. A scale box around everything in the copy has letters and pictures made at the size they are drawn, instead of blown up
  bool enlarge(Obj*w,float k){static Class cSB{L"Class /Script/UMG.ScaleBox"},cPan{L"Class /Script/UMG.PanelWidget"},cTree{L"Class /Script/UMG.WidgetTree"},cGS{L"Class /Script/Engine.GameplayStatics"};static Fn fSpawn{&cGS,L"SpawnObject"},fAdd{&cPan,L"AddChild"},fStretch{&cSB,L"SetStretch"},fScale{&cSB,L"SetUserSpecifiedScale"};static Prop pTree{&cUW,L"WidgetTree",0},pTop{&cTree,L"RootWidget",0};
    Obj*tree=pTree.offset()>0?pTree.get<Obj*>(w):nullptr,*top=tree&&pTop.offset()>0?pTop.get<Obj*>(tree):nullptr,*lib=cdo(cGS);if(!top||!lib||!cSB.get()||!fAdd.get()||!fStretch.get()||!fScale.get())return false;
    struct{Obj*k,*in,*r;}q{cSB.c,tree,nullptr};if(!fSpawn.call(lib,&q)||!q.r)return false;alignas(8) uint8_t st[8]={7};alignas(8) float sc[2]={k};fStretch.call(q.r,st);fScale.call(q.r,sc);struct{Obj*c,*slot;}a{top,nullptr};if(!fAdd.call(q.r,&a)||!a.slot)return false;alignas(8) uint8_t fillIt[8]={0};callInst(a.slot,L"SetHorizontalAlignment",fillIt);callInst(a.slot,L"SetVerticalAlignment",fillIt);pTop.set<Obj*>(tree,q.r);return true;}
  bool build(ArmPart&a,double t){Obj*k=cls(hud.o);auto*f=(UEVR_FPropertyHandle)findUp(k,a.prop,false);if(!f){lose(a,"no such part in this version");return false;}a.off=P->sdk->fproperty->get_offset(f);Obj*o=*member(a);if(!o){if(t-since>6)lose(a,"the HUD has none");return false;}
    a.orig.set(o);Obj*lib=cdo(cWBL);struct{Obj*w,*k,*pc,*r;}q{g.pc,cls(o),g.pc,nullptr};if(!lib||!fNewWid.call(lib,&q)||!q.r){lose(a,"no copy could be made");return false;}a.w.set(q.r);track(q.r);
    // what the HUD's designer changed on its own hearts
    if(&a==&p[0])for(auto*n:{L"HeartWidth",L"HeartHeight",L"DebugMax",L"bUseHalfs"})if(auto*x=(UEVR_FPropertyHandle)findUp(cls(o),n,false)){int at_=P->sdk->fproperty->get_offset(x);if(at_>0)memcpy((uint8_t*)q.r+at_,(uint8_t*)o+at_,n[0]=='b'?1:4);}
    if(!enlarge(q.r,a.k)){a.k=1;log("arm hud: %s cannot be drawn larger",a.say);}
    a.c=addComp(g.pawn,cWC);if(!a.c){lose(a,"it cannot be placed in the world");return false;}track(a.c);visNow.erase(a.c);bool1(fShadow,a.c,false);struct{uint8_t v;uint8_t pad[7];}nc{0,{}};fColl.call(a.c,&nc);if(pWcBlend.offset()>0)pWcBlend.set<uint8_t>(a.c,2);if(pWcRedraw.offset()>0)pWcRedraw.set<float>(a.c,1/40.f);
    bool1(fWcTwo,a.c,true);bool1(fWcOff,a.c,true);size(a);struct{Obj*w;}s{q.r};fWcSet.call(a.c,&s);a.st=ArmPart::Warm;a.at=t;a.shot=a.tries=0;log("arm hud: %s is %s in %s",a.say,nameOf(cls(o)).c_str(),nameOf(k).c_str());return true;}
  // Reading a dot back makes the whole renderer wait: 230 ms the first time. Once seen in this version of the game, it is not asked again
  static float gameStamp(){static float v=0;if(!v){auto*b=(const uint8_t*)GetModuleHandleW(nullptr);uint32_t s=0;if(b)memcpy(&s,b+PEView::u32(b+0x3c)+8,4);v=1+(float)(s%999983);}return v;}
  // out of sight, but drawn: is there really a picture? The hearts always have something in them, so a few single dots of theirs are read back, one every few frames, only this once
  void warm(ArmPart&a,double t){if(!alive(a.c)||!a.w.ok()){lose(a,"it went away");return;}{T q{Q{},getWT(g.mesh).p,.0004f};setWT(a.c,q);show(a.c,true);}double d=t-a.at;if(d<.6)return;struct{Obj*r;}rt{nullptr};fWcRT.call(a.c,&rt);struct{Obj*m;}mi{nullptr};bool mat=!fWcMI.get()||(fWcMI.call(a.c,&mi)&&mi.m);
    if(!rt.r||!mat){if(d>4)lose(a,!rt.r?"it is never drawn":"it has no material");return;}
    if(&a==&p[0]&&fPixel.get()&&cfg.hud_seen!=gameStamp()){if(tickNo%7)return;constexpr int X=9,Y=6;if(a.shot<X*Y){int i=(a.shot++*23)%(X*Y);struct{Obj*w,*rt;int x,y;uint8_t c[4];uint8_t pad[4];}q{ctx(),rt.r,(int)(a.W*a.k*(i%X+.5f)/X),(int)(a.H*a.k*(i/X+.5f)/Y),{},{}};static_assert(offsetof(decltype(q),c)==24);if(fPixel.call(cdo(cRen),&q)&&!q.c[3])return;cfg.hud_seen=gameStamp();cfgDirty=true;}
      else{if(a.tries++<1){a.shot=0;a.at=t+2;filled=false;log("arm hud: %s look empty, trying again",a.say);return;}lose(a,"it stays empty");return;}}
    a.st=ArmPart::Good;show(a.c,false);log("arm hud: %s ready, %.0f x %.0f, %.1f dots to one",a.say,a.W,a.H,a.k);}
  // once per tick, on the game's own time
  void tick(double t){if(cfg.wrist<=0||!bodyOk){leave();return;}Obj*h=pHudWidget.get<Obj*>(g.pcm);if(h&&(!readable(h,16)||atSlot(*(int*)((uint8_t*)h+0xc))!=h))h=nullptr;if(owner!=g.pawn||(h&&h!=hud.o)){drop();hud.set(h);if(h)log("arm hud: found %s",nameOf(cls(h)).c_str());}
    if(pc.o!=g.pc)pc.set(g.pc);if(since<0)since=t;if(failed)return;if(!h){if(t-since>8){failed=true;log("arm hud: the game has no HUD here, drawing it instead");}return;}if(t-since<1)return;   // let the game fill its HUD first
    for(auto&a:p){if(a.st==ArmPart::New){build(a,t);return;}if(a.st==ArmPart::Good&&(!alive(a.c)||!a.w.ok())){log("arm hud: %s went away",a.say);drop();return;}}
    if(!filled){filled=true;point(true);fill(true);point(false);energy();}   // an empty screen proves nothing
    for(auto&a:p)if(a.st==ArmPart::Warm){warm(a,t);if(failed)return;}
    if(plate.art.empty())plate.set({{0,0,64,64,0x34363b}});plate.make();plate.paint();
    if(!ready()||t-feedAt<.1)return;feedAt=t;
    // the magazine is ours to change, and with the flat HUD in view the arm has to be told everything
    int now_[5]={roundsNow,poolNow,aShield.num(0),aMaxShield.num(0),pEquipIx.get<int>(g.pawn)*64+powerNow};bool ammo=now_[0]!=was[0]||now_[1]!=was[1],all=was[2]!=now_[2]||was[3]!=now_[3]||was[4]!=now_[4]||wasTool!=g.tool;
    if(swapped){if(was[3]!=now_[3])fill(false);else if(ammo)callInst(pc.o,L"RefreshAmmoBP",nullptr);}else if(ammo||all){point(true);fill(was[4]!=now_[4]||wasTool!=g.tool);point(false);}memcpy(was,now_,sizeof was);wasTool=g.tool;
    // the HUD hides its parts for cutscenes and the like (HideHumanStuff)
    if(t-lookAt>.5){lookAt=t;for(auto&a:p){if(a.st!=ArmPart::Good)continue;int v=pWidVis.offset()>0?pWidVis.get<uint8_t>(a.w.o):3;a.shown=a.fed||(v!=1&&v!=2);if(a.fed&&(v==1||v==2)){alignas(8) uint8_t q[8]={3};fArmVis.call(a.w.o,q);if(!a.told){a.told=true;log("arm hud: the game had hidden the %s",a.say);}}}if(!p[2].shown)energy();}}
  void place(V3 origin,V3 headP){if(!ready()){hide();return;}int hb=rig.hand(0),lo=rig.lowerarm(0);ForeArm f=foreArm(rig.cs[hb].p,rig.cs[lo].p,rot(norm(rig.cs[hb].r*hBody[L].B),{0,1,0}),7.6f);V3 eye=headP-f.p;float d=len(eye),fc=dot(unit(eye),f.n),gz=dot(rot(headR,{1,0,0}),unit(eye)*-1.f);bool ok=d<80&&!relPoseBusy();
    near_=ok&&fc>(near_?.30f:.40f)&&gz>(near_?.52f:.64f);up=ok&&fc>(up?.48f:.60f)&&gz>(up?.60f:.72f);   // hearts need less of a look than numbers do
    float s[N],h[N],all=0;constexpr float gap=.2f;for(int i=0;i<N;i++){bool in=p[i].st==ArmPart::Good&&p[i].shown;s[i]=std::min(p[i].cm/p[i].W,p[i].tall/p[i].H);h[i]=in?s[i]*p[i].H:0;if(in)all+=h[i]+gap;}float y=(all-gap)*.5f;
    float x1=0,y0=0,y1=0;bool any=false;
    for(int i=0;i<N;i++){if(p[i].st!=ArmPart::Good)continue;if(h[i]<=0||!(i==3?up:near_||up)){show(p[i].c,false);if(h[i]>0)y-=h[i]+gap;continue;}float w=s[i]*p[i].W;setWT(p[i].c,T{basisXZ(f.n,f.up),origin+f.p+f.up*(y-h[i]*.5f)+f.right*(w*.5f-4.75f),s[i]/p[i].k});show(p[i].c,true);if(!any)y1=y;any=true;y0=y-h[i];x1=std::max(x1,w);y-=h[i]+gap;}
    if(!any||!plate.drawn||!alive(plate.c)||plate.owner!=g.pawn){plate.hide();return;}constexpr float rim=.3f;x1+=2*rim;float H=y1-y0+2*rim;plate.w=1000;plate.h=(int)(1000*H/x1);plate.place(origin+f.p+f.up*((y0+y1)*.5f)+f.right*(x1*.5f-rim-4.75f)-f.n*.15f,f.right,f.n,x1);plate.w=plate.h=64;}
}arm;

// ---------------------------------------------------------------- when the widgets cannot be had: the same pictures, put together by us
Panel pWrist{kWristW,kWristH};WristInfo wristWas;
bool picsHere(const std::vector<Box>&art){bool all=true;for(auto&x:art)if(x.pic&&!asset(x.pic)){auto i=assets_.find(x.pic);all&=i!=assets_.end()&&i->second.st==3;}return all;}
void wristDraw(double t){static double at=0;static Obj*for_=nullptr;if(!arm.failed||cfg.wrist<=0||!bodyOk||t-at<.1)return;at=t;WristInfo i;i.maxHearts=aMaxShield.num(0);i.hearts=std::clamp(aShield.num(0),0,std::max(0,i.maxHearts));if(gun.weapon&&g.tool){i.mag=roundsNow;i.magMax=maxNow;i.spare=poolNow;i.gun=gunPic(gun.key);}i.power=powerNow>0&&powerNow<(int)(sizeof kPowerName/sizeof*kPowerName)?kPowerName[powerNow]:"";i.powerPic=powerPic(powerNow);
  if(i==wristWas&&for_==g.pawn)return;auto art=drawWrist(i);if(!picsHere(art))return;for_=g.pawn;wristWas=i;pWrist.set(std::move(art));}
void wristStep(double,V3 origin,V3 headP){if(cfg.wrist<=0||!bodyOk){arm.hide();pWrist.hide();return;}if(!arm.failed){pWrist.hide();arm.place(origin,headP);return;}if(!pWrist.make()){return;}
  int hb=rig.hand(0),lo=rig.lowerarm(0);ForeArm f=foreArm(rig.cs[hb].p,rig.cs[lo].p,rot(norm(rig.cs[hb].r*hBody[L].B),{0,1,0}),8.6f);V3 eye=headP-f.p;static bool up=false;float fc=dot(unit(eye),f.n),gz=dot(rot(headR,{1,0,0}),unit(eye)*-1.f);up=len(eye)<80&&fc>(up?.48f:.60f)&&gz>(up?.60f:.72f)&&!relPoseBusy();if(up)pWrist.place(origin+f.p,f.right,f.n,12);else pWrist.hide();}
bool armShown(){return bodyOk&&cfg.wrist>0&&(arm.ready()||(arm.failed&&pWrist.drawn&&!pWrist.failed));}
void screensOff(){arm.leave();pWrist.hide();pMag.hide();pMsg.hide();}
