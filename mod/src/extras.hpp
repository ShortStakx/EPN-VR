// The engine side of everything around the hands: reload sounds, grab markers, the working scope, the grapple device, flips, culling and finger data.
// Included by plugin.cpp inside its namespace.
inline Class cGS{L"Class /Script/Engine.GameplayStatics"},cRen{L"Class /Script/Engine.KismetRenderingLibrary"},cMatLib{L"Class /Script/Engine.KismetMaterialLibrary"},cAudio{L"Class /Script/Engine.AudioComponent"},cCap{L"Class /Script/Engine.SceneCaptureComponent2D"},cMID{L"Class /Script/Engine.MaterialInstanceDynamic"},cAnimI{L"Class /Script/Engine.AnimInstance"},cSkelC{L"Class /Script/Engine.SkeletalMeshComponent"};
inline Fn fSound{&cGS,L"SpawnSoundAtLocation"},fFade{&cAudio,L"FadeOut"},fNewRT{&cRen,L"CreateRenderTarget2D"},fNewMID{&cMatLib,L"CreateDynamicMaterialInstance"},fTex{&cMID,L"SetTextureParameterValue"},fVecP{&cMID,L"SetVectorParameterValue"},fScaP{&cMID,L"SetScalarParameterValue"},fMatName{&cPrim,L"SetMaterialByName"},fCapture{&cCap,L"CaptureScene"},fHideActor{&cCap,L"HideActorComponents"},fMontage{&cAnimI,L"IsAnyMontagePlaying"},fAnimI{&cSkelC,L"GetAnimInstance"},fFlipNote{&cALS,L"Server_NotifyFlipChange"};
inline Prop pFOV{&cCap,L"FOVAngle",0x2b4},pRT{&cCap,L"TextureTarget",0x2c0},pCapSrc{&cCap,L"CaptureSource",0x1f9},pEmit{&cHuman,L"GrappleEmitter",0x1490};
Obj* cdo(Class&c){static std::unordered_map<Class*,Obj*> m;auto i=m.find(&c);if(i!=m.end())return i->second;Obj*k=c.get();Obj*o=k?P->sdk->uclass->get_class_default_object((UEVR_UClassHandle)k):nullptr;if(o)m[&c]=o;return o;}
void setB(Obj*o,const wchar_t*n,bool v){if(o&&P->sdk->uobject->set_bool_property)P->sdk->uobject->set_bool_property((UEVR_UObjectHandle)o,n,v);}
Obj* outerOf(Obj*o){return o&&P->sdk->uobject->get_outer?P->sdk->uobject->get_outer((UEVR_UObjectHandle)o):nullptr;}
// Things looked up by path. They are asked for once, between frames, one per frame; until then there is simply nothing. Searching every object in the
// game for something that is not there costs 20 ms each time, which is a stall you can feel, so that is never done during play.
struct Asset{Obj*o=nullptr;int st=0;};std::unordered_map<std::wstring,Asset> assets_;std::vector<std::wstring> toLoad;   // 0 new, 1 asked for, 2 here, 3 not in this game
Obj* asset(const std::wstring&n){auto&e=assets_[n];if(e.o){if(alive(e.o))return e.o;e.o=nullptr;e.st=0;}if(e.st==0){e.st=1;toLoad.push_back(n);}return nullptr;}
void loadOne(){if(toLoad.empty())return;std::wstring n=toLoad.front();toLoad.erase(toLoad.begin());auto&e=assets_[n];size_t cut_=n.find(L" /");std::wstring p=cut_==std::wstring::npos?n:n.substr(cut_+1),kind=n.substr(0,cut_==std::wstring::npos?0:cut_);Obj*lib=cdo(cKSL);if(!lib||!fLoad.get()){e.st=3;return;}struct alignas(8){int ix,serial;int tag;int pad;FName path;TArr sub;Obj*r;}a{-1,0,0,0,name(p.c_str()),{},nullptr};static_assert(offsetof(decltype(a),r)==40&&sizeof(a)==48);
  bool ok=fLoad.call(lib,&a)&&a.r;std::string k(kind.begin(),kind.end());if(ok&&!k.empty()&&nameOf(cls(a.r))!=k)ok=false;e.st=ok?2:3;if(ok){e.o=a.r;track(a.r);}else if(!a.r)log("not in this game: %ls",p.c_str());}
void prefetch(){for(auto*n:{L"StaticMesh /Engine/BasicShapes/Sphere.Sphere",L"StaticMesh /Engine/BasicShapes/Plane.Plane",L"Texture2D /Engine/EngineResources/WhiteSquareTexture.WhiteSquareTexture",L"StaticMesh /Game/Ents/SM_Pickaxe.SM_Pickaxe",L"StaticMesh /Game/LowPolyShooterPack/Art/Projectiles/SM_Grenade_Frag_01.SM_Grenade_Frag_01"})asset(n);}
Obj*ctxObj=nullptr;Obj*ctx(){return g.pawn?g.pawn:ctxObj;}   // something in the world to speak for us; in the main menu there is no player yet
Obj* newRT(int w,int h){Obj*lib=cdo(cRen);if(!lib)return nullptr;struct{Obj*w;int x,y;uint8_t f;uint8_t p0[3];float c[4];bool m;uint8_t p1[3];Obj*r;}a{ctx(),w,h,2,{},{0,0,0,1},false,{},nullptr};fNewRT.call(lib,&a);return a.r;}
void exec(const std::wstring&c){P->sdk->functions->execute_command(c.c_str());}

// ---------------------------------------------------------------- sounds: the game's own reload recordings, cut into their moments
struct Voice{Obj*c;double end;};std::vector<Voice> voices;int soundsPlayed=0;
struct Later{std::string path;V3 at;float start,len,vol,pitch;double till;};std::vector<Later> later;   // the game had thrown the recording out of memory: it is on its way back, and a frame or two late is better than silent
bool playCue(const std::string&path,V3 at,float start,float len_,float vol,float pitch=1,bool again=false){if(vol<=0||path.empty())return false;std::wstring w=std::wstring(path.begin(),path.end());Obj*s=asset(L"SoundCue "+w);if(!s)s=asset(L"SoundWave "+w);   // fetched when the gun is drawn, see fetchClips
  Obj*lib=cdo(cGS);if(!s&&!again&&g.pawn&&(assets_[L"SoundCue "+w].st<2||assets_[L"SoundWave "+w].st<2)){if(later.size()<12)later.push_back({path,at,start,len_,vol,pitch,now()+.35});return true;}if(!s||!lib||!g.pawn)return false;
  struct{Obj*w,*s;V3 at;Rot r;float v,p,st;float pad;Obj*att,*con;bool kill;uint8_t pad2[7];Obj*ret;}a{g.pawn,s,outV(at),{},vol,pitch,start,0,nullptr,nullptr,true,{},nullptr};static_assert(offsetof(decltype(a),att)==56&&offsetof(decltype(a),ret)==80);if(!fSound.call(lib,&a))return false;soundsPlayed++;if(a.ret){track(a.ret);voices.push_back({a.ret,now()+len_/std::max(.1f,pitch)});}return true;}
void tickSounds(double t){for(size_t i=0;i<later.size();){Later l=later[i];if(playCue(l.path,l.at,l.start,l.len,l.vol,l.pitch,true)||t>l.till){later.erase(later.begin()+i);continue;}i++;}for(size_t i=0;i<voices.size();){auto&v=voices[i];if(t<v.end){i++;continue;}if(alive(v.c)){struct{float d,l;uint8_t c;uint8_t pad[3];}a{.05f,0,0,{}};fFade.call(v.c,&a);}voices[i]=voices.back();voices.pop_back();}}
void playClip(const Kit&k,int i,V3 at,float vol,float pitch){float v=cfg.reload_sound*vol;if(v<=0)return;const Clip&c=k.snd[i];if(c.ok()&&playCue(c.cue,at,c.at,c.len,v,pitch))return;
  static const char*const fb[ClipCount]={"Weapons/SC_WEP_Unholster.SC_WEP_Unholster","Weapons/SC_WEP_Holster.SC_WEP_Holster","Weapons/SC_WEP_Click.SC_WEP_Click","Weapons/SC_WEP_Click.SC_WEP_Click","Weapons/SC_WEP_Click.SC_WEP_Click"};playCue(std::string("/Game/LowPolyShooterPack/Audio/Cues/")+fb[i],at,0,.4f,v,pitch);}   // nothing known for this gun: a plain handling sound the game always has loaded
void fetchClips(const Kit&k){auto want=[](const std::string&c){if(c.empty())return;std::wstring w(c.begin(),c.end());asset(L"SoundCue "+w);asset(L"SoundWave "+w);};for(auto&c:k.snd)want(c.cue);for(auto*c:{"SC_WEP_Unholster","SC_WEP_Holster","SC_WEP_Click","SC_WEP_Fire_Empty"})want(std::string("/Game/LowPolyShooterPack/Audio/Cues/Weapons/")+c+"."+c);}
// A pump that is part of the recording of the shot: you work the pump yourself, so in your hands the shot is only the shot. The recording itself is not touched, its volume in the mix is
struct Hush{Obj*o;float*v;float was;};std::vector<Hush> hushed;
void rackInShot(const Kit&k,bool on){static Obj*done=nullptr;static bool said=false;auto alive_=[](Hush&h){return alive(h.o);};
  if(!on||(done&&!alive(done))){for(auto&h:hushed)if(alive_(h))*h.v=h.was;hushed.clear();done=nullptr;if(!on)return;}
  if(k.weapon!="BP_LPSP_WEP_Shotgun_01_C"||done)return;Obj*cue=asset(L"SoundCue /Game/Warfare_SFX_Bundle/Gun_Sound_Essentials/Wavs/Shotgun_Shot_01__No_Sweep__Cue.Shotgun_Shot_01__No_Sweep__Cue");if(!cue)return;done=cue;
  auto at=[](Obj*o,const wchar_t*n)->void*{auto*p=(UEVR_FPropertyHandle)findUp(cls(o),n,false);return p?(uint8_t*)o+P->sdk->fproperty->get_offset(p):nullptr;};std::string all;
  auto walk=[&](auto&self,Obj*n,int deep)->int{if(!n||deep>12)return 0;int r=0;   // 1: only a pump down there, 2: something else as well
    if(void*w=at(n,L"SoundWave")){std::string q=nameOf(*(Obj**)w);all+=" "+(q.empty()?nameOf(n):q);r|=has(q,{"cock","pump","bolt","rack","slide","reload"})?1:2;}
    if(void*c=at(n,L"ChildNodes")){TArr a=*(TArr*)c;void*v=at(n,L"InputVolume");if(a.data&&a.num>0&&a.num<64)for(int i=0;i<a.num;i++){int q=self(self,((Obj**)a.data)[i],deep+1);TArr va=v?*(TArr*)v:TArr{};if(q==1&&va.data&&i<va.num){track(n);float*f=(float*)va.data+i;hushed.push_back({n,f,*f});*f=0;all+="(quiet)";}else r|=q;}}
    return r;};
  if(void*f=at(cue,L"FirstNode"))walk(walk,*(Obj**)f,0);if(!said){said=true;log("shotgun shot is made of:%s",all.empty()?" nothing readable":all.c_str());}}
// The recordings the game plays with its own reload animations. The table they were first read from is a leftover it does not use
void gameClips(Kit&k){struct Row{const char*gun,*out,*in,*back,*home,*shell;};
#define G870 "/Game/Sound/Guns/870/"
#define GBOLT "/Game/Sound/Guns/BoltAction/"
#define GSAWN "/Game/CustomWeps/Sawn/Sounds/"
#define CUE(d,n) d n "." n
  static const char*const open_=CUE(G870,"Remington_870_12GA_-_2_pump_slow_1_1_Cue"),*const close_=CUE(G870,"Remington_870_12GA_-_2_pump_slow_1_3_Cue"),*const shell_=CUE(G870,"Benelli_M4_-_load_shell_pump_series_Cue"),*const bo=CUE(GBOLT,"Tikka_Lite_-_bolt_actuation_2_1_Cue"),*const bc=CUE(GBOLT,"Tikka_Lite_-_bolt_actuation_2_Cue"),*const bs=CUE(GBOLT,"Tikka_Lite_-_bolt_action_load_shel_Cue"),*const so=CUE(GSAWN,"SawnOpen"),*const sc=CUE(GSAWN,"SawnClose"),*const sb=CUE(GSAWN,"SawnB_Cue");
  static const Row rows[]={{"BP_LPSP_WEP_Shotgun_01_C",open_,shell_,open_,close_,shell_},{"BP_LPSP_WEP_SawnOff_C",so,sb,so,sc,sb},{"BP_LPSP_WEP_Sniper_01_C",bo,bs,bo,bc,bs},{"BP_LPSP_WEP_Sniper_Explosive_C",bo,bs,bo,bc,bs}};
  for(auto&r:rows)if(k.weapon==r.gun){const char*c[ClipCount];c[ClipOut]=r.out;c[ClipIn]=r.in;c[ClipBack]=r.back;c[ClipHome]=r.home;c[ClipShell]=r.shell;for(int i=0;i<ClipCount;i++){k.snd[i].cue=c[i];k.snd[i].at=0;k.snd[i].len=1.2f;}}}
void playDry(const Kit&k,V3 at){float v=cfg.reload_sound;for(auto*s:{"Weapons/SC_WEP_Fire_Empty.SC_WEP_Fire_Empty","Weapons/SC_WEP_Click.SC_WEP_Click"})if(playCue(std::string("/Game/LowPolyShooterPack/Audio/Cues/")+s,at,0,.35f,v))return;(void)k;}

// ---------------------------------------------------------------- glowing markers
Obj* passMat(bool solid){static const wchar_t*const S[]={L"Widget3DPassThrough_Opaque",L"Widget3DPassThrough_Opaque_OneSided"},*const G_[]={L"Widget3DPassThrough_Translucent",L"Widget3DPassThrough_Translucent_OneSided",L"Widget3DPassThrough"};auto look=[](const wchar_t*n)->Obj*{for(auto*k:{L"MaterialInstanceConstant ",L"Material "}){std::wstring q=std::wstring(k)+L"/Engine/EngineMaterials/"+n+L"."+n;if(Obj*m=asset(q))return m;}return nullptr;};
  if(solid){for(auto*n:S)if(Obj*m=look(n))return m;}else for(auto*n:G_)if(Obj*m=look(n))return m;return nullptr;}
Obj* newMID(Obj*parent){Obj*lib=cdo(cMatLib);if(!parent||!lib)return nullptr;struct{Obj*w,*p;FName n;uint8_t f;uint8_t pad[7];Obj*r;}a{ctx(),parent,{},0,{},nullptr};fNewMID.call(lib,&a);if(a.r)track(a.r);return a.r;}
void tint(Obj*mid,float r,float gr,float b,float a){if(!alive(mid))return;static FName n=name(L"TintColorAndOpacity");struct{FName n;float c[4];}p{n,{r,gr,b,a}};fVecP.call(mid,&p);}
void texture(Obj*mid,Obj*tex){if(!mid||!tex)return;static FName n=name(L"SlateUI");struct{FName n;Obj*t;}p{n,tex};fTex.call(mid,&p);}
struct Marker{Obj*c=nullptr,*owner=nullptr,*mesh=nullptr,*mid=nullptr;bool tried=false;
  bool make(Obj*m){if(owner!=g.pawn||(c&&!alive(c))){*this=Marker{};owner=g.pawn;}if(!m)return false;if(!c){if(tried)return false;tried=true;c=addComp(g.pawn,cSMC);if(!c)return false;track(c);visNow.erase(c);bool1(fShadow,c,false);struct{uint8_t v;uint8_t pad[7];}nc{0,{}};fColl.call(c,&nc);}
    if(mesh!=m){mesh=m;struct{Obj*m;bool r;uint8_t pad[7];}a{m,false,{}};fSetSM.call(c,&a);mid=nullptr;}
    if(!alive(mid)){if(Obj*pm=passMat(false)){mid=newMID(pm);if(mid){texture(mid,asset(L"Texture2D /Engine/EngineResources/WhiteSquareTexture.WhiteSquareTexture"));struct{int n;}n{0};fNumMat.call(c,&n);for(int i=0;i<std::max(1,n.n)&&i<8;i++){struct{int i;int pad;Obj*m;}b{i,0,mid};fSetMat.call(c,&b);}}}}return true;}
  void at(const T&w,float r,float gr,float b,float a){if(!alive(c))return;setWT(c,w);tint(mid,r,gr,b,a);show(c,true);}
  void off(){if(c&&owner==g.pawn&&alive(c))show(c,false);}};
Marker mkMag,mkDot;
Obj* ballMesh(){for(auto*n:{L"StaticMesh /Engine/BasicShapes/Sphere.Sphere",L"StaticMesh /Engine/EngineMeshes/Sphere.Sphere",L"StaticMesh /Engine/EditorMeshes/EditorSphere.EditorSphere"})if(Obj*m=asset(n))return m;return nullptr;}
// mag: the magazine's own model, so the thing glowing in the pouch is the thing you are about to hold
void drawMarks(double t,V3 origin,Obj*magMesh,float magScale,const T&G){if(cfg.reload_marks<=0||ro.mark==Mark::None){mkMag.off();mkDot.off();return;}float pulse=.5f+.5f*std::sin((float)t*7.f);
  if(ro.mark==Mark::Pouch||ro.mark==Mark::Well){mkDot.off();bool pouch=ro.mark==Mark::Pouch;if(!pouch&&(ro.guide>.6f||rel.inWell)){mkMag.off();return;}if(!mkMag.make(magMesh)){if(!mkDot.make(ballMesh()))return;V3 p=origin+(pouch?pouchAt[0]:ro.markAt.p);mkDot.at(T{Q{},p,.035f},.2f,.85f,1,.35f+.3f*pulse);return;}
    T w=pouch?T{norm(yawQ(headingYaw(aim_.headQ))*basisXZ({0,1,0},{0,0,1})),pouchAt[0],magScale}:ro.markAt;w.p+=origin;float k=pouch&&ro.nearPouch?1.f:0.f;w.s*=1.02f+.10f*k+.03f*pulse;mkMag.at(w,lerpf(.15f,1,k),lerpf(.8f,1,k),1,(pouch?.30f:.16f)+.2f*pulse+.3f*k);return;}
  mkMag.off();if(!mkDot.make(ballMesh()))return;float reach=ro.mark==Mark::Rack?ro.reachRack:ro.reachMag;bool near_=reach<1;V3 p=ro.markAt.p;if(ro.mark==Mark::Magazine)p=xf(G,kit.seat.p-kit.in*(kit.depth*.6f));mkDot.at(T{Q{},origin+p,near_?.030f:.018f+.006f*pulse},near_?1.f:1.f,near_?1.f:.62f,near_?1.f:.12f,near_?.75f:.35f+.35f*pulse);}

// ---------------------------------------------------------------- the working scope: a second, zoomed camera whose picture is put on the glass
struct Scope_{Obj*tool=nullptr,*comp=nullptr,*cap=nullptr,*rt=nullptr,*mid=nullptr,*owner=nullptr;int res=0;float zoom=0,r=1.65f;V3 eye,front;bool looked=false,live=false,want=false;double matAt=0;float fade=0;}sc;
void scopeOff(){if(sc.live){sc.live=false;tint(sc.mid,.03f,.045f,.06f,1);}}
bool scopeSetup(){
  if(sc.owner!=g.pawn){sc=Scope_{};sc.owner=g.pawn;}
  if(sc.tool!=g.tool||(sc.comp&&!alive(sc.comp))){sc.tool=g.tool;sc.comp=nullptr;sc.looked=false;sc.live=false;}
  if(!sc.looked){sc.looked=true;for(auto*q:{"SM_ATT_Scope_05","SM_ATT_Scope_06","SM_ATT_Scope_07","SM_ATT_Scope_08"})for(size_t i=0;i<wp.parts.size();i++)if(wp.at[i].bone<0&&wp.parts[i].name.find(q)!=std::string::npos){int n=q[14]-'0';sc.comp=wp.at[i].comp;sc.zoom=n==5?4.f:n==6?8.f:6.f;sc.r=n==6?2.f:1.68f;static FName a=name(L"SOCKET_Aim");V3 s=hasSocket(sc.comp,a)?socket(sc.comp,a,2).p:V3{0,25,4};sc.front={s.x,s.y+2,s.z};sc.eye={s.x,-3.5f,s.z};sc.matAt=0;log("scope: %s, %.0f times",wp.parts[i].name.c_str(),sc.zoom);}}
  if(!sc.comp)return false;
  if(!alive(sc.cap)){sc.cap=addComp(g.pawn,cCap);if(!sc.cap)return false;track(sc.cap);setB(sc.cap,L"bCaptureEveryFrame",false);setB(sc.cap,L"bCaptureOnMovement",false);setB(sc.cap,L"bAlwaysPersistRenderingState",true);pCapSrc.set<uint8_t>(sc.cap,2);sc.rt=nullptr;struct{Obj*a;bool k;uint8_t pad[7];}h{g.pawn,true,{}};fHideActor.call(sc.cap,&h);}
  int res=(int)cfg.scope_res;if(!alive(sc.rt)||sc.res!=res){Obj*lib=cdo(cRen);if(!lib)return false;struct{Obj*w;int x,y;uint8_t f;uint8_t p0[3];float c[4];bool m;uint8_t p1[3];Obj*r;}a{g.pawn,res,res,2/* 8 bit, sRGB on read */,{},{0,0,0,1},false,{},nullptr};static_assert(offsetof(decltype(a),r)==40&&offsetof(decltype(a),c)==20);fNewRT.call(lib,&a);sc.rt=a.r;sc.res=res;if(!sc.rt)return false;track(sc.rt);pRT.set<Obj*>(sc.cap,sc.rt);if(alive(sc.mid))texture(sc.mid,sc.rt);}
  if(!alive(sc.mid)){sc.mid=newMID(passMat(true));if(!sc.mid)return false;texture(sc.mid,sc.rt);tint(sc.mid,.03f,.045f,.06f,1);sc.matAt=0;}
  if(now()-sc.matAt>.5){sc.matAt=now();static FName slot=name(L"Layer3");struct{FName n;Obj*m;}a{slot,sc.mid};fMatName.call(sc.comp,&a);struct{Obj*a;bool k;uint8_t pad[7];}h{g.tool,true,{}};fHideActor.call(sc.cap,&h);}return true;}
// gun: world transform of the weapon. aimAt: where the bullet will land. head: between the eyes, world
bool scopeStep(V3 head,Q headQ,V3 aimAt,V3 up){if(cfg.scope<=0||!g.tool||!gun.weapon||!scopeSetup()){scopeOff();return false;}T S=getWT(sc.comp);V3 lens=xf(S,sc.eye),fr=xf(S,sc.front);V3 ax=unit(fr-lens),r=rot(headQ,{0,1,0}),look=rot(headQ,{1,0,0});
  float best=0;for(float s:{-3.2f,3.2f}){V3 e=head+r*s-lens;float along=dot(e,ax*-1.f),off=len(perp(e,ax));if(along>-1&&along<28)best=std::max(best,(1-sstep(1.7f+along*.05f,4.6f+along*.06f,off))*(1-sstep(20,28,along)));}if(dot(look,ax)<.8f)best=0;
  if(best<=.01f){scopeOff();sc.fade=0;return false;}sc.live=true;sc.fade+=(best-sc.fade)*.35f;float f=sc.fade;tint(sc.mid,f,f,f,1);
  if(tickNo&1){V3 d=unit(aimAt-fr,ax);if(dot(d,ax)<.995f)d=ax;setWT(sc.cap,T{basisXZ(d,up),fr,1});pFOV.set<float>(sc.cap,clampf(2*std::atan(sc.r/9.f)/DEG/(sc.zoom*std::max(.2f,cfg.scope_zoom)),.8f,40));sc.want=true;}return f>.3f;}
void scopeTick(){if(sc.want){sc.want=false;if(sc.owner==g.pawn&&alive(sc.cap)&&alive(sc.rt))fCapture.call(sc.cap,nullptr);}}   // drawn at the start of the next frame, never in the middle of this one

// ---------------------------------------------------------------- the grapple device sits on your own forearm, wherever that is
struct Grap{Obj*pawn=nullptr,*c=nullptr;T rel;int bone=-1;bool ok=false;double look=0;}gd;
void grappleModel(const T&bodyW,V3 origin,V3 handW,Q handQ,int state){
  if(gd.pawn!=g.pawn){gd=Grap{};gd.pawn=g.pawn;}
  if(!gd.ok&&now()>gd.look&&bodyOk){gd.look=now()+2;struct{Obj*r;}a{nullptr};if(callInst(g.pawn,L"GetGrappleMeshComponent",&a)&&a.r&&isA(a.r,cScene.get())){track(a.r);FName so=pAttSocket.get<FName>(a.r);std::string s=str(so);for(char&c:s)c=(char)tolower((unsigned char)c);int b=rig.sk.find(s=="none"||s.empty()?"lowerarm_l":s);if(b<0)b=rig.sk.find("lowerarm_l");
      if(b>=0){T par=hasSocket(g.mesh,so)?socket(g.mesh,so,0):getWT(g.mesh)*socket(g.mesh,name(L"lowerarm_l"),2);T r=inv(par)*getWT(a.r);if(finite(r.p)&&len(r.p)<60){int tw=rig.sk.find("lowerarm_twist_01_l");if(tw>=0&&rig.sk.parent[tw]==b){r=inv(rig.sk.ref[tw])*r;b=tw;}/* the skin under it turns with this bone */gd={g.pawn,a.r,r,b,true,0};log("grapple device: on the forearm, %.1f cm from the elbow",len(r.p));}}}}
  if(gd.ok&&alive(gd.c)&&bodyOk&&gd.bone<(int)rig.cs.size()){setWT(gd.c,bodyW*inv(rig.comp)*rig.cs[gd.bone]*gd.rel);}
  (void)origin;if(state!=0){Obj*e=pEmit.get<Obj*>(g.pawn);if(e&&isA(e,cScene.get())){T t=getWT(e);t.p=handW;t.r=handQ;setWT(e,t);}}}
// the game keeps a second copy on its own first person arms, which are hidden while your body is shown
void hideArmExtras(bool hide){static Obj*for_=nullptr;static int was=-1;static double at=0;double t=now();if(for_==g.hands&&was==(int)hide&&t-at<1.5)return;for_=g.hands;was=hide;at=t;auto*k=(TArr*)((uint8_t*)g.hands+std::max(0,pAttKids.offset()));if(pAttKids.offset()<=0||k->num<=0||k->num>64||!readable(k->data,8*k->num))return;
  for(int i=0;i<k->num;i++){Obj*x=((Obj**)k->data)[i];if(!x||x==gun.root||!isA(x,cSMC.get()))continue;Obj*m=pStatic.get<Obj*>(x);std::string n=nameOf(m)+nameOf(x);if(has(n,{"grap"})){track(x);bool1(fMainPass,x,!hide);}}}

// ---------------------------------------------------------------- flips: the whole room turns over around you, and your hands and gun with it
struct Flip{bool on=false;float a=0,v=0,back=0;int cmd=0;V3 ax{0,1,0};Q base,last;double end=-9;bool told=false;
  Q turn()const{return on?axisAngle(ax,a):Q{};}}flip;
std::atomic<int> flipCmd{0};UEVR_Quaternionf toXr(Q q){return UEVR_Quaternionf{q.w,-q.y,-q.z,q.x};}   // inverse of xq; the struct is w first
void flipEnd(){if(!flip.on)return;auto q=toXr(flip.base);P->vr->set_rotation_offset(&q);flip.on=false;flip.a=flip.v=0;flip.end=now();}
void flipStep(float dt,bool air){int cmd=air&&cfg.flips>0?flipCmd.load():0;if(!flip.on){if(!cmd||!P->vr->set_rotation_offset)return;UEVR_Quaternionf ro_,hq;UEVR_Vector3f hp;P->vr->get_rotation_offset(&ro_);P->vr->get_pose(P->vr->get_hmd_index(),&hp,&hq);flip=Flip{};flip.on=true;flip.base=Q{ro_.z,-ro_.x,-ro_.y,ro_.w};flip.base=norm(flip.base);Q h=norm(flip.base*norm(Q{hq.z,-hq.x,-hq.y,hq.w}));flip.ax=rot(yawQ(headingYaw(h)),{0,1,0});}
  const float w=2*PI/.80f*cfg.flip_speed;float goal;if(cmd){flip.v+=clampf(cmd*w-flip.v,-w*dt/.12f,w*dt/.12f);}
  else{ // let go: carry on round if you are past the half, otherwise come back. Touching the ground gets you upright fast
    float n=std::round(flip.a/(2*PI)+(flip.v>0?.18f:flip.v<0?-.18f:0));goal=n*2*PI;float d=goal-flip.a,m=w*(air?1.f:2.2f);float want=clampf(d*9,-m,m);flip.v+=clampf(want-flip.v,-m*dt/.07f,m*dt/.07f);if(std::fabs(d)<.03f){flipEnd();return;}}
  flip.a+=flip.v*dt;auto q=toXr(norm(flip.turn()*flip.base));P->vr->set_rotation_offset(&q);}
void flipTell(){bool over=flip.on&&std::cos(flip.a)<.1f;if(over)setB(g.pawn,L"bIsInFlip",true);if(over!=flip.told){flip.told=over;struct{bool f;uint8_t pad[7];}a{over,{}};fFlipNote.call(g.pawn,&a);}}   // the game's flip bonuses look at this

// ---------------------------------------------------------------- culling and detail
// enemies outside your view keep fighting, but their skeletons are not worked out every frame
void foeSeen(Obj*,double);
void animCull(){if(cfg.anim_culling<=0&&cfg.enemy_touch<=0)return;static int at=0;auto arr=P->sdk->functions->get_uobject_array();if(!arr)return;int n=P->sdk->uobject_array->get_object_count(arr);static Obj*k=nullptr;if(!k)k=cSkelC.get();if(!k||n<=0)return;
  for(int i=0;i<500;i++){if(++at>=n)at=0;Obj*o=(Obj*)P->sdk->uobject_array->get_object(arr,at);if(!o||!isA(o,k)||o==g.hands||o==g.mesh)continue;Obj*w=outerOf(o);if(!w||w==g.pawn||w==g.pcm||!isA(w,cChar.get()))continue;if(cfg.enemy_touch>0)foeSeen(w,now());if(cfg.anim_culling<=0)continue;uint8_t v=pAnimOpt.get<uint8_t>(o,9);if(v<2&&nameOf(w).compare(0,9,"Default__"))pAnimOpt.set<uint8_t>(o,2);if(pilot.cpuLevel>1&&P->sdk->uobject->set_bool_property)P->sdk->uobject->set_bool_property((UEVR_UObjectHandle)o,L"bEnableUpdateRateOptimizations",true);/* small on screen: every other frame, blended between */}}

// ---------------------------------------------------------------- Index controllers
#include "fingers_ipc.hpp"
struct Fingers{FingerData*d=nullptr;HANDLE m=nullptr;double look=0,beatAt=-9;uint32_t beat=0;bool started=false,ok[2]={false,false};float c[2][5]={},s[2][4]={};bool elbowOk[2]={false,false};V3 elbow[2];   // elbow: seen from the headset, cm
  // only beside a SteamVR that already runs: asking for it would start it, next to whatever your headset really uses
  static bool steamVR(){HANDLE h=CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0);if(h==INVALID_HANDLE_VALUE)return false;PROCESSENTRY32W e{};e.dwSize=sizeof e;bool r=false;for(BOOL k=Process32FirstW(h,&e);k&&!r;k=Process32NextW(h,&e))r=!_wcsicmp(e.szExeFile,L"vrserver.exe");CloseHandle(h);return r;}
  void start(){if(started||(cfg.fingers<=0&&cfg.arm_tracking<=0)||!steamVR())return;started=true;HMODULE be=GetModuleHandleW(L"UEVRBackend.dll");wchar_t b[MAX_PATH]={0};if(!be||!GetModuleFileNameW(be,b,MAX_PATH))return;std::wstring api=b;api.resize(api.find_last_of(L"\\/")+1);api+=L"openvr_api.dll";std::wstring exe=dir+L"\\plugins\\EPN-VR Fingers.exe";
    if(GetFileAttributesW(api.c_str())==INVALID_FILE_ATTRIBUTES||GetFileAttributesW(exe.c_str())==INVALID_FILE_ATTRIBUTES){log("fingers: helper or openvr_api.dll not found, using grip and trigger");return;}
    std::wstring cmd=L"\""+exe+L"\" "+std::to_wstring(GetCurrentProcessId())+L" \""+api+L"\"";STARTUPINFOW si{};si.cb=sizeof si;PROCESS_INFORMATION pi{};if(CreateProcessW(exe.c_str(),&cmd[0],nullptr,nullptr,FALSE,CREATE_NO_WINDOW|BELOW_NORMAL_PRIORITY_CLASS,nullptr,nullptr,&si,&pi)){CloseHandle(pi.hThread);CloseHandle(pi.hProcess);log("fingers: helper started");}else log("fingers: helper could not start (%lu)",GetLastError());}
  void read(double t){ok[0]=ok[1]=elbowOk[0]=elbowOk[1]=false;if(cfg.fingers<=0&&cfg.arm_tracking<=0)return;if(!d){if(t<look)return;look=t+2;start();m=OpenFileMappingW(FILE_MAP_READ,FALSE,kFingerName);if(m)d=(FingerData*)MapViewOfFile(m,FILE_MAP_READ,0,0,sizeof(FingerData));if(!d)return;}
    if(d->magic!=kFingerMagic||d->size!=sizeof(FingerData))return;if(d->beat!=beat){beat=d->beat;beatAt=t;}if(t-beatAt>1)return;if(cfg.arm_tracking>0)for(int h=0;h<2;h++)if(d->elbowOk[h]){const float*e=d->elbow[h];V3 v=V3{-e[2],e[0],e[1]}*100;if(finite(v)&&len(v)<120){elbow[h]=v;elbowOk[h]=true;static bool told=false;if(!told){told=true;log("elbows: tracked through SteamVR");}}}if(!d->index||cfg.fingers<=0)return;static bool said=false;if(!said){said=true;log("fingers: Index controllers, following every finger");}for(int h=0;h<2;h++)if(d->ok[h]){ok[h]=true;for(int i=0;i<5;i++)c[h][i]=clampf(std::isfinite(d->curl[h][i])?d->curl[h][i]:0,0,1);for(int i=0;i<4;i++)s[h][i]=clampf(std::isfinite(d->splay[h][i])?d->splay[h][i]:0,0,1);}}
}fing;
