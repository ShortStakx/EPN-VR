// The engine side of dive.hpp: screens you wear, your shadow and mirror, measuring you, gestures, enemies in reach, where hits come from, the vest.
// Included by plugin.cpp inside its namespace, after feel.hpp.
inline Class cCanvas{L"Class /Script/Engine.Canvas"};
inline Fn fDrawOn{&cRen,L"BeginDrawCanvasToRenderTarget"},fDrawOff{&cRen,L"EndDrawCanvasToRenderTarget"},fDrawTex{&cCanvas,L"K2_DrawTexture"},fOwnerNoSee{&cPrim,L"SetOwnerNoSee"},fHidShadow{&cPrim,L"SetCastHiddenShadow"},fHideComp{&cCap,L"HideComponent"};
// a value found by name on whichever of the player's objects has it
struct Any{const wchar_t*n;int off=-1;int on=-1;bool tried=false;void*bp=nullptr;Obj*host(){return on==0?g.pawn:on==1?g.pcm:g.pc;}
  bool look(){if(!tried&&g.pawn&&g.pcm&&g.pc){tried=true;int k=0;for(Obj*o:{g.pawn,g.pcm,g.pc}){if(void*p=findUp(cls(o),n,false)){off=P->sdk->fproperty->get_offset((UEVR_FPropertyHandle)p);on=k;break;}k++;}if(on<0)log("note: %ls is not in this version of the game",n);}return on>=0&&host();}
  int num(int d){if(!look())return d;int v=*(int*)((uint8_t*)host()+off);if(v<0||v>100000){float f;memcpy(&f,&v,4);return std::isfinite(f)&&f>=0&&f<100000?(int)std::ceil(f):d;}return v;}
  int byte(int d){return look()?*((uint8_t*)host()+off):d;}
  Obj*obj(){if(!look())return nullptr;auto*p=(uint8_t*)host()+off;Obj*o=*(Obj**)p;if((uintptr_t)o>0x10000&&!((uintptr_t)o&7)&&readable(o,16)&&atSlot(*(int*)((uint8_t*)o+0xc))==o)return o;int ix=*(int*)p;o=ix>0?atSlot(ix):nullptr;return o;}   // a plain or a weak pointer
};
Any aShield{L"MyShield"},aMaxShield{L"MaxShield"},aPower{L"ActiveSuitPower"},aHitBy{L"GLLastHitBy"};
int powerNow=0;double tossUntil=-9,slowAt=-9;Q tossQ;std::atomic<int> tossAsk{0},slowAsk{0};std::atomic<bool> fitBlock{false},riding_{false};std::atomic<float> leanX{0};
bool tossNear=false;bool grabL=false;   // the left grip is busy with a gesture

// ---------------------------------------------------------------- screens
void lin(uint32_t c,float*o){for(int i=0;i<3;i++)o[i]=std::pow(((c>>(16-8*i))&255)/255.f,2.2f);o[3]=1;}
// words are set in the game's own menu font, Share Tech Mono, straight from the game
const wchar_t*const kGameFont=L"Font /Game/UI/Font/Sharetech/ShareTechMono-Regular_Font.ShareTechMono-Regular_Font";inline Fn fDrawWords{&cCanvas,L"K2_DrawText"},fWordSize{&cCanvas,L"K2_TextSize"};
int fontState(){static double since=-1;if(since<0)since=now();if(asset(kGameFont))return 1;auto i=assets_.find(kGameFont);return(i!=assets_.end()&&i->second.st==3)||now()-since>4?2:0;}   // 0 still coming, 1 here, 2 not to be had
bool words(Obj*canvas,const Box&x){Obj*f=asset(kGameFont);if(!f)return false;static float cell=0,high=0;std::wstring w(x.s.begin(),x.s.end());
  if(cell<=0){std::wstring m=L"MMMMMMMMMM";struct{Obj*f;TArr s;float sc[2];float r[2];}q{f,{(void*)m.c_str(),(int)m.size()+1,(int)m.size()+1},{1,1},{0,0}};static_assert(offsetof(decltype(q),r)==32);if(!fWordSize.call(canvas,&q)||!(q.r[0]>5&&q.r[0]<4000))return false;cell=q.r[0]/10;high=q.r[1];}
  // one letter is six dots wide, whatever size the font was made at
  float k=6*x.h/cell;struct{Obj*f;TArr s;float pos[2],sc[2],col[4],kern,sh[4],off[2];bool cx,cy,ol;uint8_t pad;float oc[4];}d{f,{(void*)w.c_str(),(int)w.size()+1,(int)w.size()+1},{x.x,x.y+3.5f*x.h-high*k*.5f+.3f*x.h},{k,k},{},0,{0,0,0,0},{0,0},false,false,false,0,{0,0,0,0}};static_assert(offsetof(decltype(d),kern)==56&&offsetof(decltype(d),cx)==84&&offsetof(decltype(d),oc)==88);lin(x.c,d.col);return fDrawWords.call(canvas,&d);}
inline Class cTex2D{L"Class /Script/Engine.Texture2D"};inline Fn fTexW{&cTex2D,L"Blueprint_GetSizeX"},fTexH{&cTex2D,L"Blueprint_GetSizeY"};
// one of the game's pictures keeps its own proportions inside the room it is given
void keepShape(Box&x,Obj*t){struct{int n;}w{0},h{0};if(!fTexW.call(t,&w)||!fTexH.call(t,&h)||w.n<1||h.n<1)return;float k=std::min(x.w/w.n,x.h/h.n),W=w.n*k,H=h.n*k;x.x+=(x.w-W)/2;x.y+=(x.h-H)/2;x.w=W;x.h=H;}
bool paintOn(Obj*rt,const std::vector<Box>&art){Obj*lib=cdo(cRen),*white=asset(L"Texture2D /Engine/EngineResources/WhiteSquareTexture.WhiteSquareTexture");if(!lib||!white||!ctx())return false;struct{Obj*w,*rt,*canvas;float size[2];Obj*crt;void*ev;}b{ctx(),rt,nullptr,{0,0},nullptr,nullptr};static_assert(sizeof b==48);if(!fDrawOn.call(lib,&b)||!b.canvas)return false;
  auto box=[&](const Box&x,Obj*t){struct{Obj*t;float pos[2],size[2],uv[2],uvs[2],col[4];uint8_t mode;uint8_t p0[3];float rot;float piv[2];}d{t,{x.x,x.y},{x.w,x.h},{0,0},{1,1},{},(uint8_t)(x.pic?2:0),{},0,{.5f,.5f}};static_assert(offsetof(decltype(d),mode)==56&&sizeof d==72);lin(x.c,d.col);fDrawTex.call(b.canvas,&d);};
  for(auto&x:art){if(x.pic){if(Obj*t=asset(x.pic)){Box q=x;if(x.keep)keepShape(q,t);box(q,t);}continue;}if(x.s.empty()){box(x,white);continue;}if(words(b.canvas,x))continue;std::vector<Box> l;letters(l,x);for(auto&q:l)box(q,white);}
  struct{Obj*w;Obj*crt;void*ev;}e{ctx(),b.crt,b.ev};fDrawOff.call(lib,&e);return true;}
// one of the game's own widgets, standing in the world
inline Class cWC{L"Class /Script/UMG.WidgetComponent"},cWBL{L"Class /Script/UMG.WidgetBlueprintLibrary"},cUW{L"Class /Script/UMG.UserWidget"},cWid{L"Class /Script/UMG.Widget"};inline Fn fNewWid{&cWBL,L"Create"},fWcSet{&cWC,L"SetWidget"},fWcSize{&cWC,L"SetDrawSize"},fWcTwo{&cWC,L"SetTwoSided"},fWcFit{&cWC,L"SetDrawAtDesiredSize"},fWcOff{&cWC,L"SetTickWhenOffscreen"};inline Prop pWcBlend{&cWC,L"BlendMode",0x4e4};
struct GameWidget{const wchar_t*path;float W,H;bool fit=false;Obj*c=nullptr,*w=nullptr,*owner=nullptr;bool bad=false;
  bool make(){if(owner!=g.pawn){c=w=nullptr;bad=false;owner=g.pawn;}if(bad)return false;Obj*k=asset(path);if(!k){auto i=assets_.find(path);if(i!=assets_.end()&&i->second.st==3)bad=true;return false;}
    if(!alive(w)){Obj*lib=cdo(cWBL);struct{Obj*w,*k,*pc,*r;}a{g.pc,k,g.pc,nullptr};if(!lib||!fNewWid.call(lib,&a)||!a.r){bad=true;return false;}w=a.r;track(w);c=nullptr;}
    if(!alive(c)){c=addComp(g.pawn,cWC);if(!c){bad=true;log("the game's widgets cannot be placed in the world");return false;}track(c);visNow.erase(c);bool1(fShadow,c,false);struct{uint8_t v;uint8_t pad[7];}nc{0,{}};fColl.call(c,&nc);if(pWcBlend.offset()>0)pWcBlend.set<uint8_t>(c,2);bool1(fWcTwo,c,true);bool1(fWcOff,c,true);struct{float x,y;}d{W,H};fWcSize.call(c,&d);if(fit)bool1(fWcFit,c,true);struct{Obj*w;}s{w};fWcSet.call(c,&s);show(c,false);}
    return true;}
  void place(V3 p,V3 toward,V3 up,float s){setWT(c,T{basisXZ(toward,up),p,s});show(c,true);}   // its face looks along X
  void hide(){if(c&&owner==g.pawn&&alive(c))show(c,false);}};
struct Panel{int w,h;Obj*c=nullptr,*rt=nullptr,*mid=nullptr,*owner=nullptr;std::vector<Box> art;bool dirty=false,drawn=false,failed=false;int font=0;
  bool make(){if(owner!=g.pawn){Panel n{w,h};n.art=std::move(art);*this=n;owner=g.pawn;dirty=true;}if(failed)return false;
    if(!alive(rt)){rt=newRT(w,h);if(!rt){failed=true;log("screens: could not make a picture to draw on");return false;}track(rt);dirty=true;drawn=false;mid=nullptr;}
    if(!alive(c)){Obj*m=asset(L"StaticMesh /Engine/BasicShapes/Plane.Plane");if(!m)return false;c=addComp(g.pawn,cSMC);if(!c)return false;track(c);visNow.erase(c);struct{Obj*m;bool r;uint8_t pad[7];}a{m,false,{}};fSetSM.call(c,&a);bool1(fShadow,c,false);struct{uint8_t v;uint8_t pad[7];}nc{0,{}};fColl.call(c,&nc);show(c,false);mid=nullptr;}
    if(!alive(mid)){Obj*pm=passMat(true);if(!pm)return false;mid=newMID(pm);if(!mid)return false;texture(mid,rt);tint(mid,1,1,1,1);struct{int i;int pad;Obj*m;}b{0,0,mid};fSetMat.call(c,&b);}
    return drawn;}
  void set(std::vector<Box> a){art=std::move(a);dirty=true;}
  void paint(){int f_=fontState();if(!f_)return;if(f_!=font){font=f_;dirty=true;}if(!dirty||failed||owner!=g.pawn||!alive(rt)||!asset(L"Texture2D /Engine/EngineResources/WhiteSquareTexture.WhiteSquareTexture"))return;if(!paintOn(rt,art)){failed=true;log("screens: drawing is not available");return;}dirty=false;drawn=true;}
  // right: the way text runs. toward: at the reader. width in cm
  void place(V3 p,V3 right,V3 toward,float width){struct alignas(16){FTransform t;bool sweep;uint8_t pad[3];Hit h;bool tele;uint8_t pad2[3];}q{};q.t=fromT(T{basisXZ(right,toward),p,1});q.t.s={width/100,width/100*h/w,1};q.t=outF(q.t);q.tele=true;fSetWT.call(c,&q);show(c,true);}
  void hide(){if(alive(c)&&owner==g.pawn)show(c,false);}};
Panel pMag{kMagW,kMagH},pMsg{kMsgW,kMsgH};bool hudHidden=false;
void hud(bool hide){if(hide==hudHidden)return;hudHidden=hide;exec(hide?L"GL.HideHUD 1":L"GL.HideHUD 0");}
void magStep(V3 origin,const T&G,V3 headP,Q headQ,bool have){int mi=have&&gun.weapon&&manualOn&&kitReady()&&!recording?partIx(kit.magPart):-1;if(cfg.mag_count<=0||mi<0||rel.mag!=Reload::Seated){pMag.hide();return;}V3 m=xf(G,kit.seat.p-kit.in*(kit.depth*.5f)),eye=headP-m,look=rot(headQ,{1,0,0});float side=dot(unit(eye),rot(norm(G.r*gun.M),{0,1,0}));static bool on=false;float ang=dot(look,unit(m-headP)),d=len(eye);on=d<62&&ang>(on?.90f:.945f)&&std::fabs(side)>(on?.42f:.56f)&&!rel.busy();if(!on){pMag.hide();return;}
  static int was=-1,wm=-1;static bool wr=false;static Obj*for_=nullptr;if(roundsNow!=was||maxNow!=wm||blockFire!=wr||for_!=g.pawn){was=roundsNow;wm=maxNow;wr=blockFire;for_=g.pawn;pMag.set(drawCount(roundsNow,maxNow,!blockFire));}if(!pMag.make())return;V3 to=unit(eye),r=unit(cross({0,0,1},to*-1.f),{0,1,0});r=unit(perp(rot(headQ,{0,1,0}),to),r);pMag.place(origin+m+to*5.f-rot(headQ,{0,0,1})*1.f,r,to,6.5f);}

// ---------------------------------------------------------------- your shadow, and a mirror. A second copy of the body that still has its head, never drawn in your own view
Poser twin;double twinRetry=0;Obj*twinMesh=nullptr;bool gameShadow=true;
struct Mirror{Obj*cap=nullptr,*rt=nullptr,*mid=nullptr,*c=nullptr,*owner=nullptr;bool on=false,want=false;V3 p;V3 n,r;}mir;
void twinOff(){if(twin.good||twin.c){twin.drop(true);}twinMesh=nullptr;if(!gameShadow&&alive(g.mesh)){bool1(fShadow,g.mesh,true);gameShadow=true;}}
void twinStep(double t){bool want=bodyOk&&(cfg.body_shadow>0||cfg.mirror>0)&&cfg.hide_head>0;if(!want){if(twin.c)twinOff();return;}if(twin.good&&(!alive(twin.c)||twin.owner!=g.pawn||twin.mesh!=body.mesh)){twin=Poser{};twinMesh=nullptr;}if(twin.good||t<twinRetry)return;twinRetry=t+5;
  if(!twin.create(g.pawn,body.mesh,g.mesh,"shadow body")){twin.drop(true);return;}bool1(fMainPass,twin.c,false);bool1(fOwnerNoSee,twin.c,true);bool1(fHidShadow,twin.c,true);bool1(fShadow,twin.c,cfg.body_shadow>0);bool1(fShadow,body.c,false);bool1(fShadow,g.mesh,false);gameShadow=false;twinMesh=body.mesh;
  struct{int n;}nm{0};fNumMat.call(g.mesh,&nm);for(int i=0;i<nm.n&&i<32;i++){struct{int i;int pad;Obj*m;}a{i,0,nullptr};fGetMat.call(g.mesh,&a);struct{int i;int pad;Obj*m;}b{i,0,a.m};if(a.m)fSetMat.call(twin.c,&b);}}
void twinPose(const std::vector<T>&loc,const T&w){if(!twin.good||!alive(twin.c))return;static std::vector<T> l;static bool sh=true;l=loc;int h=rig.headBone();if(h>=0)l[h].s=1;setWT(twin.c,w);twin.write(l,rig.cs);bool s=cfg.body_shadow>0;if(s!=sh){sh=s;bool1(fShadow,twin.c,s);}}
void mirrorOff(){if(!mir.on)return;mir.on=mir.want=false;if(alive(mir.c)&&mir.owner==g.pawn)show(mir.c,false);if(alive(twin.c))bool1(fMainPass,twin.c,false);}
void mirrorStep(V3 origin,V3 headP,Q headQ){if(cfg.mirror<=0||!bodyOk||!twin.good){mirrorOff();return;}constexpr int W=512,H=896;constexpr float WW=100,HH=175;
  if(mir.owner!=g.pawn){mir=Mirror{};mir.owner=g.pawn;}V3 f=rot(yawQ(headingYaw(headQ)),{1,0,0}),me=origin+headP;
  if(!mir.on||len(me-mir.p)>450){V3 q=me+f*135;q.z=origin.z+HH/2+4;mir.p=q;mir.n=f*-1.f;mir.r=rot(yawQ(headingYaw(headQ)),{0,1,0});mir.on=true;bool1(fMainPass,twin.c,true);}
  if(!alive(mir.cap)){mir.cap=addComp(g.pawn,cCap);if(!mir.cap)return;track(mir.cap);setB(mir.cap,L"bCaptureEveryFrame",false);setB(mir.cap,L"bCaptureOnMovement",false);setB(mir.cap,L"bAlwaysPersistRenderingState",true);pCapSrc.set<uint8_t>(mir.cap,2);struct{Obj*c;}h{body.c};fHideComp.call(mir.cap,&h);mir.rt=nullptr;}
  if(!alive(mir.rt)){mir.rt=newRT(W,H);if(!mir.rt)return;track(mir.rt);pRT.set<Obj*>(mir.cap,mir.rt);mir.mid=nullptr;}
  if(!alive(mir.c)){Obj*m=asset(L"StaticMesh /Engine/BasicShapes/Plane.Plane");if(!m)return;mir.c=addComp(g.pawn,cSMC);if(!mir.c)return;track(mir.c);visNow.erase(mir.c);struct{Obj*m;bool r;uint8_t pad[7];}a{m,false,{}};fSetSM.call(mir.c,&a);bool1(fShadow,mir.c,false);struct{uint8_t v;uint8_t pad[7];}nc{0,{}};fColl.call(mir.c,&nc);struct{Obj*c;}h{mir.c};fHideComp.call(mir.cap,&h);mir.mid=nullptr;}
  if(!alive(mir.mid)){Obj*pm=passMat(true);if(!pm)return;mir.mid=newMID(pm);if(!mir.mid)return;texture(mir.mid,mir.rt);tint(mir.mid,1,1,1,1);struct{int i;int pad;Obj*m;}b{0,0,mir.mid};fSetMat.call(mir.c,&b);}
  // the picture is taken from the mirror towards you and shown flipped left to right, which is what a mirror does
  {struct alignas(16){FTransform t;bool sweep;uint8_t pad[3];Hit h;bool tele;uint8_t pad2[3];}q{};q.t=fromT(T{basisXZ(mir.r,mir.n),mir.p,1});q.t.s={-WW/100,HH/100,1};q.t=outF(q.t);q.tele=true;fSetWT.call(mir.c,&q);show(mir.c,true);}
  if(tickNo&1){V3 eye=mir.p;eye.z=origin.z+std::min(headP.z*.62f,HH*.65f);float D=std::max(60.f,dot(me-eye,mir.n));pFOV.set<float>(mir.cap,clampf(2*std::atan(WW*.62f/D)/DEG,24,80));setWT(mir.cap,T{basisXZ(mir.n,{0,0,1}),eye,1});mir.want=true;}}

// ---------------------------------------------------------------- measuring you
bool menuUp();void mod(const char*k,const char*v);
Fit fit;bool fitOwed=false;EyeWatch eyes;ScaleSet shape;Shape shapeNow;float shapeKey[4]={-1,-1,-1,-1};std::string msgA,msgB;double msgUntil=-9;float msgBar=0;
void say(const std::string&a,const std::string&b,double until,float bar=0){if(a!=msgA||b!=msgB||std::fabs(bar-msgBar)>.045f||(bar==0)!=(msgBar==0)){msgA=a;msgB=b;msgBar=bar;pMsg.set(drawMessage(a,b,bar));}msgUntil=until;}
// your arm and shoulders in the game's centimetres. Never measured: what somebody whose eyes are that high usually has
float bodyArm(){if(cfg.fit_arm>0){const float pl=len(hArms[R].palm),a=(cfg.fit_arm+kPalm)*worldScale-(pl>4?pl:kPalm)/* your palm to your wrist, the body's wrist to its palm */,back=cfg.eye_forward+cfg.body_back+5.5f-9*worldScale;return std::hypot(a,back)*1.015f;}/* the drawn shoulders sit further behind the eyes than yours */return cfg.fit_height>0?cfg.fit_height*kArmOf*worldScale:std::max(cfg.seen_arm*worldScale,cfg.game_eye/kEyeOf*kArmOf);}
float bodyWidth(){return cfg.fit_shoulder>0?cfg.fit_shoulder*worldScale:0;}
bool shapeChanged(){const float k[4]={bodyArm(),bodyWidth(),cfg.game_eye,cfg.eye_up};for(int i=0;i<4;i++)if(std::fabs(k[i]-shapeKey[i])>.35f)return true;return false;}
void shapeApply(){shapeKey[0]=bodyArm();shapeKey[1]=bodyWidth();shapeKey[2]=cfg.game_eye;shapeKey[3]=cfg.eye_up;shape=ScaleSet{};shapeNow=Shape{};if(cfg.game_eye>0){shape=shapeBody(rig.sk,shapeKey[0],shapeKey[1],shapeKey[2],shapeKey[3],shapeNow);log("body shaped to you: arms x%.2f, shoulders x%.2f, back x%.2f, legs x%.2f (eyes at %.0f cm, world x%.3f)",shapeNow.arm,shapeNow.width,shapeNow.torso,shapeNow.leg,cfg.game_eye,big);}}
// how the controllers sit in your hands: told by the T-pose, or worked out while you play
ForeLearn foreKept[2];bool foreNew=false;
V3 foreGuess(){return rot(fromRot({-cfg.hand_pitch,0,0}),{1,0,0});}
V3 foreNow(int i){V3 f=i?V3{cfg.fore_rx,cfg.fore_ry,cfg.fore_rz}:V3{cfg.fore_lx,cfg.fore_ly,cfg.fore_lz};return len(f)<.5f?foreGuess():unit(f);}
void foreSet(int i,V3 f){(i?cfg.fore_rx:cfg.fore_lx)=f.x;(i?cfg.fore_ry:cfg.fore_ly)=f.y;(i?cfg.fore_rz:cfg.fore_lz)=f.z;}
void foreKeep(double t){static double at=0;for(int i=0;i<2;i++){auto&l=rig.learn[i];if(foreNew||(!l.on&&!foreKept[i].on))l.begin(foreNow(i),cfg.fore_sure);else if(!l.on)l=foreKept[i];foreKept[i]=l;}foreNew=false;
  if(t-at>45){at=t;bool ch=false;for(int i=0;i<2;i++){auto&l=rig.learn[i];if(l.seen>15&&dot(l.f,foreNow(i))<std::cos(2.5f*DEG)){foreSet(i,l.f);ch=true;}}if(ch){static int told=0;if(told++<6)log("controllers in your hands: forearms %.0f and %.0f degrees from the usual",std::acos(clampf(dot(foreNow(0),foreGuess()),-1,1))/DEG,std::acos(clampf(dot(foreNow(1),foreGuess()),-1,1))/DEG);cfg.fore_sure=std::max(cfg.fore_sure,.5f);cfgDirty=true;}}}
// a straight wrist of yours is a straight wrist of the body's
Q handInGrip(int i){if(cfg.fore_sure<.9f)return Q{};return fromRotvec(clampLen(rotvec(fromTo(foreGuess(),foreNow(i))),40*DEG));}
// ---- eyes and world. The world is life size (see ue.hpp). In it the game holds its camera 147 cm above the ground, the height of a child of eleven:
// your eyes go where they are when you stand up straight, so an enemy of your height looks you in the eye
float eyeLift=0;constexpr float kGameEye=270;   // the game's own numbers: half its capsule, 140, and its eyes 130 above the middle
float myEye(){const float e=cfg.fit_height*kEyeOf;if(cfg.seen_eye>0&&(e<=0||std::fabs(cfg.seen_eye/e-1)<.06f)&&cfg.seen_eye>135)return cfg.seen_eye;return e>0?e:eyes.ok()&&eyes.at>140&&eyes.at<200?eyes.at:160;}
void eyeInGame(float cam,bool busy,float raw,Q hq,bool useful,float dt){static float hold=0,cand=0,base=0,of=0;static bool known=false;if(of!=big){of=big;known=false;base=kGameEye/big;hold=0;}
  if(!busy&&cam>95&&cam<200){if(std::fabs(cam-cand)<.6f)hold+=dt;else{cand=cam;hold=0;}if(hold>1.f&&std::fabs(cand-base)>1.f&&(!known||cand>base||hold>60)){base=cand;log("the game holds its camera %.0f cm above the ground",base);}if(hold>1.f)known=true;}
  eyes.step(raw,hq,!busy&&useful&&!menuUp(),dt);
  {static float was=-99;const float l=cfg.fit_world>0?clampf(myEye()-base,-15,28):0;if(std::fabs(l-eyeLift)>1.5f||was==-99||(l==0)!=(eyeLift==0))eyeLift=l;const float ge=std::round((base+eyeLift)*2)/2;if(std::fabs(ge-cfg.game_eye)>.4f){cfg.game_eye=ge;cfgDirty=true;}if(std::fabs(eyeLift-was)>1&&P->vr->set_standing_origin){was=eyeLift;log("your eyes in the game: %.0f cm up (%.0f from the game, %+.0f to match you), world 1:%.2f",base+eyeLift,base,eyeLift,big);}}
  // the height you stand at is the height the game thinks of. Somebody who leaned or sat when the game started would otherwise be too tall or too short all evening
  if(eyes.ok()&&!menuUp()&&!flip.on&&P->vr->set_standing_origin){const float mine=cfg.seen_eye>0&&std::fabs(eyes.at-cfg.seen_eye)<9?cfg.seen_eye:eyes.at,want=mine-eyeLift;UEVR_Vector3f o;P->vr->get_standing_origin(&o);static float to=0,for_=0;static bool go=false;static int told=0;float d=want-o.y*100;if(!go&&std::fabs(d)>(mine==cfg.seen_eye||for_!=eyeLift?.6f:3.f)&&eyes.calm>1.5f){go=true;for_=eyeLift;if(told++<8)log("your eyes: %.0f cm above your floor, the game had %.0f",mine,o.y*100+eyeLift);}to=want;if(go){o.y+=clampf(to-o.y*100,-60*dt,60*dt)/100;if(std::fabs(to-o.y*100)<.05f)go=false;P->vr->set_standing_origin(&o);}}}
void fitAsk(){fit.asked=25;fit.cool=0;log("asked to hold the arms out");}
void fitStep(double t,const V3*hand,const bool*okH,V3 head,Q headQ,float dt,const Q*aim){const bool can=cfg.fit_pose>0&&okH[0]&&okH[1]&&!flip.on&&!two.held&&!rel.busy()&&!menuUp();V3 a=rot(yawQ(-headingYaw(headQ)),hand[0]-head),b=rot(yawQ(-headingYaw(headQ)),hand[1]-head);fitBlock=can&&(fit.st!=Fit::Idle||(a.y<-48&&b.y>48&&std::fabs(a.z-b.z)<20));
  // asks by itself, as soon as you have looked round for a few seconds and stand still; twice at most, then it waits for you
  static float idle=0;static int asks=0;static double next=0;if(cfg.fit_again>0){cfg.fit_again=0;cfg.fit_arm=cfg.fit_shoulder=cfg.fit_height=0;cfg.fore_sure=0;cfg.elbow_l0=cfg.elbow_l1=cfg.elbow_l2=cfg.elbow_r0=cfg.elbow_r1=cfg.elbow_r2=0;asks=0;next=0;idle=5;cfgDirty=true;}
  if(cfg.fit_arm<=0&&can&&fit.st==Fit::Idle&&fit.asked<=0&&asks<2&&t>next){idle=speedNow<60&&t-lastShot>6?idle+dt:0;if(idle>5){idle=0;asks++;next=t+240;fitAsk();}}
  auto both=[&](float f,float amp,float d){for(int i=0;i<2;i++)haptic(i,d,f,amp);};auto o=fit.step(hand,can,head,headQ,aim,kPalm,dt);
  if(o.started)both(120,.4f,.03f);if(o.tick)both(170,.3f,.015f);
  if(fit.st==Fit::Tee)say("ARMS OUT, WRISTS STRAIGHT","HOLD STILL",t+.3,fit.bar());else if(fit.st==Fit::Ahead)say("NOW STRAIGHT AHEAD",fit.hold>0?"HOLD STILL":"OR LOWER THEM TO FINISH",t+.3,fit.bar());else if(fit.asked>0&&!o.done&&!o.failed)say("HOLD YOUR ARMS OUT TO THE SIDES","STAND UP STRAIGHT, SO THE BODY FITS YOU",t+.3,0);
  auto take=[&]{const Person&m=fit.me;cfg.fit_arm=std::round(m.arm*4)/4;cfg.fit_shoulder=std::round(m.shoulder*4)/4;cfg.fit_height=std::round(m.height*2)/2;cfgDirty=true;};
  if(o.tee){fit.asked=0;const Person&m=fit.me;both(80,.8f,.10f);fitOwed=true;cfg.seen_eye=std::round(m.eye*2)/2;eyes.at=m.eye;eyes.lowFor=0;for(int i=0;i<2;i++)foreSet(i,m.fore[i]);cfg.fore_sure=1;foreNew=true;cfgDirty=true;log("measured: %.0f cm tall, eyes %.0f above the floor%s, span %.0f, arm %.1f, shoulders %.1f, forearms %.0f and %.0f degrees from the usual",m.height,m.eye,m.floorWrong?" (sitting, or the floor is set wrong)":"",m.span,m.arm,m.shoulder,std::acos(clampf(dot(m.fore[0],foreGuess()),-1,1))/DEG,std::acos(clampf(dot(m.fore[1],foreGuess()),-1,1))/DEG);}
  if(fitOwed&&(o.done||fit.st==Fit::Idle)){fitOwed=false;take();}
  if(o.done){both(60,.9f,.16f);log("the body fits: arm %.1f, shoulders %.1f",fit.me.arm,fit.me.shoulder);say("THIS BODY FITS YOU","HOLD YOUR ARMS OUT ANY TIME TO REDO IT",t+3);}
  if(o.failed){both(45,.6f,.2f);say(fit.shortArms?"STRETCH YOUR ARMS RIGHT OUT":"THAT DID NOT WORK","AND HOLD STILL",t+2.5);if(fit.asked<=0)fit.asked=8;}
  // never asked, never told: the longest you ever stretch still says how long your arms are. Used from the next time on
  if(cfg.fit_arm<=0&&bodyOk&&okH[0]&&okH[1]){static float far_=0,sum=0;const float sp=len(hand[1]-hand[0]),est=(sp-35)*.5f-kPalm;if(a.y<-40&&b.y>40&&est>44&&est<74){sum+=dt;if(sum>.25f&&est>far_){far_+=std::min(est-far_,20*dt+(far_<=0?est:0));if(far_>cfg.seen_arm+1){cfg.seen_arm=std::round(far_);cfgDirty=true;}}}else sum=0;}}
void msgStep(double t,V3 origin,V3 headP,Q headQ,float dt){static V3 p;static bool on=false;if(t>msgUntil||!pMsg.make()){if(on)pMsg.hide();on=false;return;}V3 f=rot(yawQ(headingYaw(headQ)),{1,0,0});V3 want=headP+f*85+V3{0,0,-12};if(!on||len(p-want)>60)p=want;p=lerp(p,want,damp(.12f,dt));on=true;V3 to=unit(headP-p);V3 r=unit(cross(to,{0,0,1})*-1.f,{0,1,0});if(dot(r,rot(headQ,{0,1,0}))<0)r=r*-1.f;pMsg.place(origin+p,r,unit(perp(to,r)),52);}

// ---------------------------------------------------------------- gestures
std::atomic<int> giveAsk{0};float itemCurl[5]={.45f,.50f,.55f,.60f,.64f};void itemHand(V3 at,Q r,double t);
Toss toss;RaisedFist fistUp;Lean lean;struct PropMesh{Obj*c=nullptr,*owner=nullptr;bool tried=false;Obj*mesh=nullptr;}nade;
bool gestures(double t,const V3*hand,V3 head,Q headQ,Q S,bool gripL,bool free_,float dt){bool can=free_&&!phys.hand[L].grip&&!carry[L].on&&!flip.on;bool th=cfg.throw_hand>0&&can&&thrown(powerNow);
  if(giveAsk.exchange(0)&&cfg.throw_hand>0&&thrown(powerNow)&&!rel.busy()&&!flip.on&&!fitBlock){if(toss.held){toss.held=toss.given=false;haptic(L,.02f,70,.3f);}else{toss.give();two.letGo();haptic(L,.05f,95,.8f);log("%s in your hand",kPowerName[std::clamp(powerNow,0,17)]);}}
  if(toss.held&&!thrown(powerNow))toss.held=toss.given=false;auto e=toss.step(hand[L],head,headQ,gripL,th,dt);bool taken=toss.held;
  static bool inZone=false;tossNear=th&&Toss::zone(hand[L],head,headQ);bool z=th&&!gripL&&Toss::zone(hand[L],head,headQ);if(z&&!inZone&&!toss.held)haptic(L,.012f,150,.28f);inZone=z;if(e==Toss::Took){haptic(L,.04f,90,.7f);}
  if(e==Toss::Threw){V3 d=rot(S,toss.dir);tossQ=basisXZ(d,{0,0,1});tossUntil=t+.9;tossAsk=1;haptic(L,.03f,140,.6f);log("threw %s by hand",kPowerName[std::clamp(powerNow,0,17)]);}else if(e==Toss::Dropped)haptic(L,.02f,70,.3f);
  if(cfg.fist_slow>0&&fistUp.step(hand[L],head,headQ,gripL,can&&!taken&&!phys.hand[L].touch&&!reach[L].in)){slowAsk=1;slowAt=t;haptic(L,.10f,48,.8f);}
  static bool latch=false;if(taken||t-slowAt<.02)latch=true;if(!gripL)latch=false;return latch;}
void nadeStep(V3 at,Q r,double t){itemHand(at,r,t);}

// ---------------------------------------------------------------- enemies in reach
struct Foe{Obj*o;double seen;};std::vector<Foe> foes;bool foeNear=false;struct FoeHold{Obj*o=nullptr;double since=0,free=-9;V3 rel;}foeHold[2];Shove shove[2];Prop pCapR{&cCapsule,L"CapsuleRadius",0},pCapH{&cCapsule,L"CapsuleHalfHeight",0};inline Fn fIsDead2{&cHuman,L"GetIsDead"};
void foeSeen(Obj*o,double t){static void*bp=nullptr;static bool tried=false;if(!isA(o,cHuman.get()))return;if(!tried){tried=true;bp=findUp(cHuman.get(),L"bIsEnemyNPC",false);if(!bp)log("enemy contact: the game does not mark its enemies any more, off");}if(!bp||!P->sdk->fboolproperty->get_value_from_object((UEVR_FBoolPropertyHandle)bp,o))return;for(auto&f:foes)if(f.o==o){f.seen=t;return;}if(foes.size()<128){static int told=0;if(told<6){Obj*r=pRoot.get<Obj*>(o),*m=pCharMesh.get<Obj*>(o);if(r&&m){told++;log("enemy: %s, body drawn at %.2f, %.0f cm tall for you",nameOf(o).c_str(),getWT(m).s*big,2*pCapH.get<float>(r,88*big)*getWT(r).s);}}track(o);foes.push_back({o,t});}}
void foeStep(double t,V3 origin,V3*hp,V3 vel,bool have,const bool*grip,const bool*okH,float dt){if(cfg.enemy_touch<=0||!authority||flip.on){foeHold[0]=foeHold[1]=FoeHold{};return;}
  static std::vector<Foe> near_;static double at=0;if(t-at>.12){at=t;near_.clear();for(size_t i=0;i<foes.size();){if(!alive(foes[i].o)){foes[i]=foes.back();foes.pop_back();continue;}Obj*r=pRoot.get<Obj*>(foes[i].o);if(r&&len(getWT(r).p-origin)<330){struct{bool d;uint8_t pad[7];}dd{};fIsDead2.call(foes[i].o,&dd);if(!dd.d)near_.push_back(foes[i]);}i++;}}
  for(int i=0;i<2;i++){V3 q=origin+hp[i];const Foe*hit=nullptr;Bodyish b,hb;V3 out;float deep=0,sc=1;for(auto&f:near_){if(!alive(f.o))continue;Obj*r=pRoot.get<Obj*>(f.o);if(!r)continue;T w=getWT(r);b.p=w.p;b.r=clampf(pCapR.get<float>(r,34*big),15,160)*w.s;b.half=clampf(pCapH.get<float>(r,88*big),30,300)*w.s;V3 o_;float d=inside(b,q,2,o_);if(d>deep||(foeHold[i].o==f.o)){hit=&f;hb=b;out=o_;deep=std::max(d,.01f);sc=b.half/88;if(foeHold[i].o==f.o)break;}}
    auto&H=foeHold[i];if(!okH[i])hit=nullptr;if(i==L)foeNear=hit!=nullptr;const bool hands=i==L?!two.held&&!rel.busy()&&!toss.held:!have;
    if(H.o){Obj*r=alive(H.o)?pRoot.get<Obj*>(H.o):nullptr;bool ok=r&&grip[i]&&t-H.since<2.6&&hit&&hit->o==H.o;V3 p;if(ok){p=getWT(r).p;V3 to=q+H.rel-p;to.z*=.4f;ok=len(to)<95;if(ok){pVel.set(pMove.get<Obj*>(H.o),outV(clampLen(to*9,520)+V3{vel.x,vel.y,0}));buzz(i,Touch::Pull,clampf(len(to)/90,.06f,.4f),50);hp[i]-=clampLen(to*.12f,5);}}if(!ok){haptic(i,.05f,60,.5f);if(t-H.since>=2.6)log("enemy broke loose");H=FoeHold{};H.free=t;}continue;}
    V3 push;float hard=0;if(shove[i].step(hit?&hb:nullptr,q,vel,dt,sc*sc,push,hard)&&hit){launch(hit->o,outV(push));haptic(i,.07f,70,.35f+.6f*hard);if(have&&i==R&&two.held)haptic(L,.06f,60,.3f*hard);vest.hit(false,.5f,.4f,.35f,.3f*hard,.12f);}
    static bool was[2]={false,false};if(hit&&grip[i]&&!was[i]&&hands&&t-H.free>.8&&sc<1.6f){H.o=hit->o;H.since=t;H.rel=hb.p-q;haptic(i,.05f,110,.7f);}was[i]=grip[i];
    if(hit&&hands&&!H.o&&deep>0){float k=1-clampf(len(shove[i].vel)/260,0,1);hp[i]+=out*std::min(deep,16.f)*k;if(k>.3f)buzz(i,Touch::Edge,.10f*k,64);}}}   // a hand rests on them instead of going through

// ---------------------------------------------------------------- hits: how hard, and from where
void hitStep(double t,V3 me,Q headQ,float dt){static Obj*for_=nullptr;static int was=0;static double from=0;int m=aMaxShield.num(0),h=aShield.num(-1);if(h<0||m<=0){return;}if(for_!=g.pawn){for_=g.pawn;was=h;from=t;}int lost=was-h;was=h;health=clampf((float)h/m,0,1);if(lost<=0||t-from<1)return;float f=(float)lost/m,k=clampf(.40f+f*1.6f,0,1);hurt=std::max(hurt,k);HitSide s;bool known=false;if(cfg.hit_side>0)if(Obj*o=aHitBy.obj()){Obj*r=isA(o,cActor.get())?pRoot.get<Obj*>(o):isA(o,cScene.get())?o:nullptr;if(o!=g.pawn&&r&&isA(r,cScene.get())){V3 p=getWT(r).p;if(finite(p)&&len(p-me)<40000){s=sideOf(p,me,headQ);known=true;}}}
  float w[2]={s.l,s.r};for(int i=0;i<2;i++){touch.hit(i,(.25f+.75f*w[i])*k,62,.16f);touch.hit(i,.6f*k*w[i],150,.02f);shKick[i].kick({(s.front>.5f?-5.f:4.f)*k*w[i],3.f*k*w[i],0},.06f);}
  for(int b=0;b<2;b++){float a=b?1-s.front:s.front;if(!known)a=.6f;if(a>.25f)vest.hit(b,.5f+.38f*(s.r-s.l),.35f,.42f,k*a,.20f);}}
void vestStep(float dt){if(cfg.vest<=0)return;vestOut.start();if(vestOut.state!=1)return;static bool said=false;if(!said){said=true;log("vest: bHaptics Player connected");}uint8_t m[2][20];if(vest.step(dt,m)){float k=std::min(1.f,cfg.haptics);if(k<1)for(auto&r:m)for(auto&x:r)x=(uint8_t)(x*k);vestOut.put(m);}}

// ---------------------------------------------------------------- "press this to use that"
// The flat HUD is hidden while you play, and the game's own prompts live on it. So the mod says it itself, and near a scanner the HUD comes back as well.
inline Prop pVis{&cScene,L"bVisible",0};inline Class cKTL{L"Class /Script/Engine.KismetTextLibrary"},cValuable{L"Class /Script/Greylock.Valuable"},cInput{L"Class /Script/Engine.InputSettings"};inline Fn fTextStr{&cKTL,L"Conv_TextToString"};inline Prop pLook{&cGLPCM,L"LookingAtActor",0x28e0},pPickR{&cGLPCM,L"PickupRadius",0x28c4},pActMap{&cInput,L"ActionMappings",0x80},pValStatus{&cValuable,L"MyStatus",0x560};
GameWidget askW{L"WidgetBlueprintGeneratedClass /Game/UI/WBP_InteractPrompt.WBP_InteractPrompt_C",500,120,true};inline Fn fStrText{&cKTL,L"Conv_StringToText"};
struct Prompt{std::string shown,line;std::atomic<bool> on{false};std::atomic<int> bits{0x4000};Obj*what=nullptr;double hudUntil=-9,pressed=-9;std::string text;bool keyed=false;}prompt;
// which pad button the game listens to for this, from its own settings
void promptKey(){if(prompt.keyed)return;prompt.keyed=true;Obj*d=cdo(cInput);int o=pActMap.offset();if(!d||o<=0)return;struct M{FName act;uint8_t mods;uint8_t pad[7];FName key;void*x[2];};static_assert(sizeof(M)==40);auto*a=(TArr*)((uint8_t*)d+o);if(a->num<=0||a->num>1000||!readable(a->data,sizeof(M)*a->num))return;static const struct{const char*n;int b;}K[]={{"Gamepad_FaceButton_Bottom",PA},{"Gamepad_FaceButton_Right",PB},{"Gamepad_FaceButton_Left",PX},{"Gamepad_FaceButton_Top",PY},{"Gamepad_LeftShoulder",PLB},{"Gamepad_RightShoulder",PRB},{"Gamepad_LeftThumbstick",PL3},{"Gamepad_RightThumbstick",PR3},{"Gamepad_DPad_Up",PUp},{"Gamepad_DPad_Down",PDown},{"Gamepad_DPad_Left",PLeft},{"Gamepad_DPad_Right",PRight}};
  FName want=name(L"InteractAction");for(int i=0;i<a->num;i++){auto&m=((M*)a->data)[i];if(!(m.act==want))continue;std::string k=str(m.key);for(auto&q:K)if(k==q.n){prompt.bits=q.b;log("using things: the game listens to %s",k.c_str());return;}}log("using things: no pad button in the game's settings, trying X");}
std::string shout(std::string s,size_t n){std::string o;for(char c:s){c=(char)toupper((unsigned char)c);if((c>='A'&&c<='Z')||(c>='0'&&c<='9')||c==' ')o+=c;}while(!o.empty()&&o.back()==' ')o.pop_back();if(o.size()>n)o.resize(n);return o;}
std::string askText(Obj*o){struct{uint8_t text[24];FName bind;bool r;uint8_t pad[7];}a{};static_assert(sizeof a==40);if(!callInst(o,L"GetCanBeInteracted",&a)&&!callInst(o,L"BPGetCanBeInteracted",&a))return "";if(!a.r||!*(void**)a.text)return "";Obj*l=cdo(cKTL);if(!l)return "";struct{uint8_t text[24];TArr s;}b{};memcpy(b.text,a.text,24);if(!fTextStr.call(l,&b)||b.s.num<2||b.s.num>200||!readable(b.s.data,2*b.s.num))return "";std::string r;for(int i=0;i<b.s.num-1;i++){wchar_t c=((wchar_t*)b.s.data)[i];r+=c<128?(char)c:' ';}return r;}
Obj* nearScanner(V3 me,float&dist){static Obj*gi=nullptr;static int off=-2,gio=-1;static std::vector<Obj*> all;static double at=-9;dist=1e9f;if(off==-2){off=-1;if(auto*e=P->sdk->functions->get_uengine?(Obj*)P->sdk->functions->get_uengine():nullptr)if(void*p=findUp(cls(e),L"GameInstance",false)){gio=P->sdk->fproperty->get_offset((UEVR_FPropertyHandle)p);gi=*(Obj**)((uint8_t*)e+gio);if(gi&&readable(gi,16))if(void*q=findUp(cls(gi),L"RegisteredValuables",false))off=P->sdk->fproperty->get_offset((UEVR_FPropertyHandle)q);}if(off<0)log("scanners: the game's list was not found");}
  if(off<0)return nullptr;if(now()-at>2){at=now();all.clear();auto*a=(TArr*)((uint8_t*)gi+off);if(a->num>0&&a->num<4000&&readable(a->data,8*a->num))for(int i=0;i<a->num;i++)if(Obj*x=((Obj**)a->data)[i]){track(x);all.push_back(x);}static bool said=false;if(!said&&!all.empty()){said=true;log("scanners: %d known",(int)all.size());}}
  Obj*best=nullptr;for(Obj*x:all){if(!alive(x))continue;Obj*r=pRoot.get<Obj*>(x);if(!r)continue;float d=len(getWT(r).p-me);if(d<dist){dist=d;best=x;}}return dist<900?best:nullptr;}
void promptStep(double t,V3 me,const char*button){static double at=-9;if(t-at<.1)return;at=t;if(cfg.prompts<=0){prompt.on=false;return;}promptKey();
  static Obj*for_=nullptr;if(for_!=g.pcm){for_=g.pcm;float r=pPickR.get<float>(g.pcm,0);if(r>0&&r<22)pPickR.set(g.pcm,22.f);}   // a head is not a mouse: looking roughly at a thing is looking at it
  Obj*o=pLook.get<Obj*>(g.pcm);if(o&&!alive(o))track(o);if(o&&!alive(o))o=nullptr;float d=0;Obj*sc_=nearScanner(me,d);bool scan=o&&isA(o,cValuable.get());if(o!=prompt.what){prompt.what=o;prompt.text=o?shout(askText(o),22):"";if(o)log("looking at %s%s%s",weaponName(o).c_str(),prompt.text.empty()?"":": ",prompt.text.c_str());if(scan)log("scanner: state %d",(int)pValStatus.get<uint8_t>(o));}
  prompt.on=o!=nullptr;prompt.line=o?std::string("[")+button+"] "+(prompt.text.empty()?(scan?"SCANNER":"USE"):prompt.text):sc_&&d<450&&t-lastShot>4?"SCANNER":"";if(!prompt.line.empty()&&askW.bad&&(o||t-msgUntil>-.3))say(prompt.line,"",t+.25);
  if(sc_&&d<900)prompt.hudUntil=t+1.5;}
// the prompt stands at the thing it is about, close enough to read, and turns to you
void promptShow(double t,V3 origin,V3 headP,Q headQ,float dt){static V3 p;static bool on=false;if(prompt.line.empty()||cfg.prompts<=0||!askW.make()){if(on)askW.hide();on=false;return;}if(prompt.shown!=prompt.line){prompt.shown=prompt.line;std::wstring w(prompt.line.begin(),prompt.line.end());Obj*l=cdo(cKTL);struct{TArr s;uint8_t text[24];}a{{(void*)w.c_str(),(int)w.size()+1,(int)w.size()+1},{}};static_assert(sizeof a==40);if(l&&fStrText.call(l,&a)){uint8_t q[24];memcpy(q,a.text,24);if(!callInst(askW.w,L"SetText",q)){askW.bad=true;log("the game's prompt takes no text, using our own");return;}}}
  V3 f=rot(headQ,{1,0,0}),at=headP+f*110;if(alive(prompt.what))if(Obj*r=pRoot.get<Obj*>(prompt.what)){V3 q=getWT(r).p-origin-headP;float d=len(q);if(d>30&&dot(unit(q),f)>.5f)at=headP+unit(q)*std::min(d*.8f,130.f);}at.z-=9;if(!on||len(p-at)>70)p=at;p=lerp(p,at,damp(.10f,dt));on=true;V3 to=unit(headP-p);askW.place(origin+p,to,unit(perp({0,0,1},to),{0,0,1}),.075f*len(headP-p)/110);(void)t;}

// ---------------------------------------------------------------- where the rope will land
// The flat game draws its reticle on the screen. In VR that is a sticker on your eyes. Here the same reticle lies on the rock, wall or island it means: at
// that distance, tilted like that surface. The line is the one the game itself will use, from your left hand.
GameWidget hookW{L"WidgetBlueprintGeneratedClass /Game/Ents/Human/WBP_GrappleLockWidge.WBP_GrappleLockWidge_C",102,102};inline Prop pGrapMark{&cGLPCM,L"GrapplePointWidgetComponent",0x2970};bool flatDotOff=false;
void flatDot(bool hide){Obj*o=g.pcm?pGrapMark.get<Obj*>(g.pcm):nullptr;if(!o)return;if(!alive(o))track(o);if(!alive(o)||(!hide&&!flatDotOff))return;flatDotOff=hide;if(hide==pHidGame.b(o))return;struct{bool h,k;uint8_t pad[6];}a{hide,false,{}};fHidGame.call(o,&a);}
// Two things in the game pull the hook away from the line you point along:
//  1. It sweeps a ball (60 cm) along the line, so the hook lands on whatever is that close to it.
//  2. When the sweep finds nothing, it keeps the last hold as long as that is within 53 degrees of where your HEAD looks, up to 10 m past the rope's length.
// Thin tube, no memory: it goes where you point, or not at all. The slider brings both back
constexpr float kThinTube=10;
struct Tube{Obj*pawn=nullptr;float was=0,keep=2;
  void step(){if(!g.pawn||pGrapR.offset()<=0)return;if(pawn!=g.pawn){static float r0=0,k0=2;pawn=g.pawn;was=pGrapR.get<float>(pawn);if(!(was>1&&was<5000))was=0;if(r0>0&&was<=kThinTube)was=r0;r0=was;keep=pGrapKeep.get<float>(pawn,2.f);if(keep>1&&k0<=1)keep=k0;if(!(keep>-1&&keep<=1))keep=2;k0=keep;   // our own values, still there from before, are not the game's
      log("grapple: the game reaches %.0f cm to each side of your aim and remembers a hold for %.0f degrees around your view, now %.0f cm and %.0f degrees",was,keep<=1?std::acos(keep)/DEG:0.f,was>0?want():0.f,wantKeep()<=1?std::acos(wantKeep())/DEG:0.f);}
    if(was>0)pGrapR.set(pawn,want());if(keep<=1)pGrapKeep.set(pawn,wantKeep());}
  float a()const{return clampf(cfg.grapple_assist,0,1);}float want()const{return lerpf(std::min(was,kThinTube),was,a());}float wantKeep()const{return a()<=0||keep>1?2.f:lerpf(1,keep,a());}
  void off(){if(pawn&&pawn==g.pawn&&alive(pawn)){if(was>0)pGrapR.set(pawn,was);if(keep<=1)pGrapKeep.set(pawn,keep);}pawn=nullptr;}}tube;
// The game searches for a hold once per tick and writes down what it found. This is what the button will use, so this is what the reticle shows
struct Hold{bool known=false,ok=false;V3 at,n;};
Hold gameHold(V3 from,float reach){Hold h;int o=pGrapPot.offset();if(!g.pawn||o<=0)return h;auto*p=(uint8_t*)g.pawn+o;if(p[0]>1)return h;if(!p[0]){h.known=true;return h;}   // valid, where, ..., the surface's normal at 0x34
  memcpy(&h.at,p+4,12);h.at=inV(h.at);memcpy(&h.n,p+0x34,12);float d=len(h.at-from);if(!finite(h.at)||d>reach+1500)return h;h.known=h.ok=true;if(!finite(h.n)||std::fabs(len(h.n)-1)>.05f)h.n=unit(from-h.at,{0,0,1});return h;}
// the game's own hook picture, laid on the surface
const wchar_t*const kHookPic=L"Texture2D /Game/UI/AdamHUD/XHair_HookVar01.XHair_HookVar01";
struct HookMark{Marker m;Obj*tex=nullptr;bool said=false;bool make(){Obj*x=asset(kHookPic);if(!x)return false;Obj*was=m.owner==g.pawn&&alive(m.mid)?m.mid:nullptr;if(!m.make(asset(L"StaticMesh /Engine/BasicShapes/Plane.Plane"))||!alive(m.mid))return false;
    if(was!=m.mid||tex!=x){tex=x;texture(m.mid,x);static FName n=name(L"OpacityFromTexture");struct{FName n;float v;}o{n,1};fScaP.call(m.mid,&o);}return true;}
  bool lost(){auto i=assets_.find(kHookPic);return i!=assets_.end()&&i->second.st==3;}
  void place(V3 p,V3 f,V3 up,float cm){m.at(T{basisXZ(unit(cross(up,f*-1.f),{0,1,0}),f),p,cm/100},1,1,1,1);if(!said){said=true;log("grapple reticle: on");}}void off(){m.off();}}hookP;
// Bumpy ground would cut into a flat picture, so it stands a little in front of the hold, on the line from your eye: that does not move it for you
void hookStep(V3 eye,V3 from,Q aim,bool want,float dt,Obj**ign,int ni,const V3*anchor=nullptr){static V3 n{0,0,1};static bool on=false;const bool pic=cfg.hook_mark>0&&hookP.make(),own=!pic&&cfg.hook_mark>0&&hookP.lost()&&hookW.make(),have=pic||own;flatDot(have);
  auto hide=[&]{hookP.off();hookW.hide();on=false;};auto put=[&](V3 p,V3 f,V3 up,float share){V3 e=unit(eye-p,f*1.f);float D=len(eye-p),lift=std::min(D*.35f,3+std::max(9.f,D*share)*.5f);p+=e*lift;float cm=std::max(9.f,D*share)*(D-lift)/std::max(1.f,D);up=unit(perp(up,f),unit(perp({1,0,0},f),{0,1,0}));if(pic){hookW.hide();hookP.place(p,f,up,cm);}else hookW.place(p,f,up,cm/102);};
  if(have&&anchor){V3 e=unit(eye-*anchor,{0,0,1});put(*anchor,e,{0,0,1},.045f);on=false;return;}   // hooked: it stays on the hold
  if(!have||!want){hide();return;}
  // the classic rope is 70 m long, the other one 20. The longer one, where the game does not tell
  float L_=std::max(pGrapL.get<float>(g.pawn,0.f),pGrapHL.get<float>(g.pawn,0.f));if(!(L_>500&&L_<60000))L_=6000;L_/=big;Hold gh=gameHold(from,L_);if(gh.known&&!gh.ok){hide();return;}   // nothing there, or no rope left: the button would do nothing
  V3 d=rot(aim,{1,0,0});Hit h{};queries++;bool hit=sphere(g.pawn,from,from+d*L_,clampf(pGrapR.get<float>(g.pawn,kThinTube),2,60)/big,ign,ni,h)&&(h.flags&1)&&!(h.flags&2);V3 p=hit?h.impact:V3{},m=hit?h.inormal:d*-1.f;
  // the game looked with your hand of a frame ago. Same hold: where your hand points now is what it will use next. Another one: the game is right
  if(gh.ok&&(!hit||len(gh.at-p)>std::max(80.f,len(p-from)*.06f))){p=gh.at;m=gh.n;hit=true;}
  if(!hit){hide();return;}m=unit(m,d*-1.f);n=on?unit(lerp(n,m,damp(.045f,dt)),m):m;on=true;V3 e=unit(eye-p,m);if(dot(n,e)<0)n=n*-1.f;V3 f=unit(n+e*.8f,e);put(p,f,std::fabs(f.z)>.92f?unit(perp(d,f),{1,0,0}):V3{0,0,1},.062f);}
