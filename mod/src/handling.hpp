// Everything between the reload rules (reload.hpp) and the running game: which parts a weapon has, recording the game's reload to learn from,
// moving the real magazine and slide, rounds, and the live view for the Workshop. Included by plugin.cpp inside its namespace.
inline Prop pAttKids{&cScene,L"AttachChildren",0xd0},pStatic{&cSMC,L"StaticMesh",0x488};inline Class cSM_{L"Class /Script/Engine.StaticMesh"};inline Prop pBounds{&cSM_,L"ExtendedBounds",0x110};
inline Fn fRounds{&cWeapon,L"GetRoundsInMag"},fPool{&cWeapon,L"GetAmmoCount"},fSetRounds{&cWeapon,L"Local_SetRoundsInMag"},fSrvRounds{&cWeapon,L"Server_SetRoundsInMag"},fRefill{&cWeapon,L"LocalRefillMagazine"},fSrvRefill{&cWeapon,L"Server_RefillMagazine"},fReloadDone{&cGLPCM,L"ReloadComplete"};
// functions a Blueprint fills in have to be looked up on the object's own class
std::unordered_map<Obj*,std::unordered_map<std::wstring,void*>> instFns;
void* instFn(Obj*o,const wchar_t*n){Obj*k=cls(o);auto&m=instFns[k];auto i=m.find(n);if(i!=m.end())return i->second;void*f=findUp(k,n,true);m[n]=f;return f;}
bool callInst(Obj*o,const wchar_t*n,void*p){void*f=o?instFn(o,n):nullptr;if(!f)return false;P->sdk->uobject->process_event((UEVR_UObjectHandle)o,(UEVR_UFunctionHandle)f,p);return true;}
struct Piece{Obj*comp=nullptr;int bone=-1;T root0;int on=-1;};                                    // a component, or a bone inside a skinned component
struct WeaponParts{Obj*tool=nullptr,*root=nullptr;std::vector<Part> parts;std::vector<Piece> at;Obj*skin=nullptr;int skinBones=0;std::vector<std::string> boneNames;std::string tree;}wp;
Reload rel;Kit kit;std::string kitFor;bool kitFromFile=false;FILETIME kitTime{};double kitPoll=0;ReloadOut ro;bool blockFire=false;std::atomic<bool> blockTrigger{false};bool manualOn=false,hookedReload=false,hookFail=false,allowGame=false;std::atomic<int> gameWants{0};
int poolNow=0;bool cycleAsked=false;int shotsNow=0;V3 lastPalm;Rec cap;bool recording=false,sawReload=false;double recT0=0,quiet=0;int roundsNow=0,maxNow=30;bool spareNow=true;double roundsAt=0;bool relearn=false;Obj*wasTool=nullptr;V3 pouchAt[2];bool reloadNear=false;std::string note;
float slideKick=0;
Poser skinPose;std::unordered_map<Obj*,Poser> skinCache;   // one drawn copy per gun model, kept for the whole life: making one takes a noticeable moment
void stashSkin(){if(skinPose.good&&alive(skinPose.c)&&skinPose.owner==g.pawn){visible(skinPose.c,false);skinCache[skinPose.mesh]=skinPose;}skinPose=Poser{};}
std::vector<int> ammoIn,ammoOut;T ammoRest;   // the rounds you can see: in the gun, and on a speedloader
struct GunMem{T rel,relHand;bool sock=false,have=false,grip=false,rest=false,rl=false;T hR,hL;V3 pL;int rounds=-1;Reload reload;std::vector<std::pair<std::string,T>> root0;};std::unordered_map<std::string,GunMem> mem;   // each gun as you left it
Obj*skinHid=nullptr;int magBone=-1,rackBone=-1,openBone=-1;std::vector<T> skinLoc,skinCS;bool partsMoved=false;
LiveData*live_=nullptr;HANDLE liveMap=nullptr;uint32_t beatWas=0;double beatAt=-9;bool kitReady(){return kitFromFile||cfg.auto_learn<=0;}
bool workshopOpen(){return live_&&now()-beatAt<2;}
int fingerIx(const std::string&n){for(int i=0;i<15;i++)if(n.compare(0,strlen(kFingers[i]),kFingers[i])==0)return i;return-1;}
std::wstring wide(const std::string&s){return std::wstring(s.begin(),s.end());}
std::string cleanName(std::string s){size_t i=s.rfind('_');if(i!=std::string::npos&&s.size()-i>7&&s.find_first_not_of("0123456789",i+1)==std::string::npos)s.resize(i);for(char&c:s)if(c==' ')c='_';return s;}
std::string weaponName(Obj*t){return t?nameOf(cls(t)):"";}
std::wstring wsDir(const wchar_t*sub){static bool made=false;std::wstring b=dir+L"\\workshop";if(!made){made=true;CreateDirectoryW(b.c_str(),0);for(auto*x:{L"\\kits",L"\\captures",L"\\meshes",L"\\scenes",L"\\game"})CreateDirectoryW((b+x).c_str(),0);}return b+L"\\"+sub+L"\\";}
// the finished pose the engine keeps for a skinned component, component space
bool skinnedPose(Obj*c,int n,std::vector<T>&cs){auto*b=(uint8_t*)c;int ix=*(int*)(b+0x4f4);if(ix!=0&&ix!=1)return false;auto*t=(TArr*)(b+0x4b0+16*ix);if(t->num!=n||!t->data||!readable(t->data,48*(size_t)n))return false;auto*f=(FTransform*)t->data;cs.resize(n);for(int i=0;i<n;i++){cs[i]=toT(f[i]);if(!finite(cs[i].p))return false;}return true;}
float pouchR_=17;bool restSeen=false;void restParts(){if(partsMoved||!alive(wp.root))return;T W=getWT(wp.root);std::vector<T> c;Obj*cd=nullptr;for(auto&a:wp.at){T n;Piece q=a;if(!alive(q.comp))continue;T rl=inv(W)*getWT(q.comp);if(q.bone<0)n=rl;else{if(cd!=q.comp){if(!skinnedPose(q.comp,wp.skinBones,c))continue;cd=q.comp;}n=rl*c[q.bone];}a.root0=n;}restSeen=true;auto&m=mem[gun.key];m.rest=true;m.root0.clear();for(size_t i=0;i<wp.at.size();i++)m.root0.push_back({wp.parts[i].name,wp.at[i].root0});}
// a gun that was measured before does not need to be measured again
bool knownRest(){auto i=mem.find(gun.key);if(i==mem.end()||!i->second.rest||i->second.root0.size()!=wp.at.size())return false;for(size_t k=0;k<wp.at.size();k++)if(i->second.root0[k].first!=wp.parts[k].name)return false;for(size_t k=0;k<wp.at.size();k++)wp.at[k].root0=i->second.root0[k].second;return restSeen=true;}
void scanParts(Obj*tool,Obj*root){restSeen=false;
  wp=WeaponParts{};wp.tool=tool;wp.root=root;std::vector<std::pair<Obj*,int>> q{{root,0}};std::vector<int> via{-1};T W=getWT(root);char b[400];
  for(size_t i=0;i<q.size()&&i<90;i++){auto[c,d]=q[i];track(c);bool skin=isA(c,cSkin.get()),stat=isA(c,cSMC.get());std::string nm=cleanName(nameOf(c)),so=str(pAttSocket.get<FName>(c)),mesh;Part pt;
    if(stat){Obj*m=pStatic.get<Obj*>(c);if(m){mesh=nameOf(m);auto*e=(V3*)((uint8_t*)m+std::max(0,pBounds.offset()));if(pBounds.offset()>0&&finite(e[0])&&finite(e[1])&&len(e[1])<500){pt.c=e[0];pt.h=e[1];}}}
    if(skin)if(Obj*m=pSkelMesh.get<Obj*>(c))mesh=nameOf(m);
    T rl=inv(W)*getWT(c);snprintf(b,400,"  %*s%s [%s] mesh %s, socket %s, at (%.1f %.1f %.1f)\n",d*2,"",nm.c_str(),nameOf(cls(c)).c_str(),mesh.empty()?"-":mesh.c_str(),so.c_str(),rl.p.x,rl.p.y,rl.p.z);wp.tree+=b;
    if((stat||skin)&&!mesh.empty()){pt.name=nm+"/"+mesh+(so!="None"&&!so.empty()?"@"+so:"");wp.parts.push_back(pt);wp.at.push_back({c,-1,rl,via[i]});}
    if(skin&&!mesh.empty()){struct{int n;}n{0};fNumBones.call(c,&n);std::vector<T> cs;if(n.n>1&&n.n<=120&&skinnedPose(c,n.n,cs)){if(!wp.skin){wp.skin=c;wp.skinBones=n.n;}wp.tree+="    bones:";for(int k=0;k<n.n;k++){struct{int i;FName r;}g_{k,{}};fBoneName.call(c,&g_);std::string s=str(g_.r);if(c==wp.skin)wp.boneNames.push_back(s);wp.tree+=" "+s;if(c==wp.skin){Part p;p.bone=true;p.name="bone:"+s;wp.parts.push_back(p);wp.at.push_back({c,k,rl*cs[k]});}}wp.tree+="\n";}}
    auto*k=(TArr*)((uint8_t*)c+std::max(0,pAttKids.offset()));if(d<6&&pAttKids.offset()>0&&k->num>0&&k->num<64&&readable(k->data,8*k->num))for(int j=0;j<k->num;j++)if(Obj*x=((Obj**)k->data)[j]){int b=via[i];if(c==wp.skin){std::string sk=str(pAttSocket.get<FName>(x));for(size_t n=0;n<wp.boneNames.size();n++)if(wp.boneNames[n]==sk)b=(int)n;}q.push_back({x,d+1});via.push_back(b);}}
  static std::unordered_map<std::string,bool> said;std::string wn=weaponName(tool);if(!said[wn]){said[wn]=true;size_t at=0;log("parts of %s:",wn.c_str());while(at<wp.tree.size()){size_t e=std::min(wp.tree.size(),wp.tree.find('\n',at));log("%s",wp.tree.substr(at,e-at).c_str());at=e+1;}}
}
bool partNow(const Piece&p,const T&W,T&out,std::vector<T>&cache,Obj*&cached){if(!alive(p.comp))return false;T rl=inv(W)*getWT(p.comp);if(p.bone<0){out=rl;return true;}if(cached!=p.comp){if(!skinnedPose(p.comp,wp.skinBones,cache))return false;cached=p.comp;}out=rl*cache[p.bone];return true;}
std::string lowOf(std::string s){for(char&c:s)c=(char)tolower((unsigned char)c);return s;}
// the engine keeps one spelling per name, whichever it met first: "bolt" in a file is "Bolt" in the running game
int partIx(const std::string&n_){std::string n=lowOf(n_);static thread_local std::vector<std::string> nm;nm.resize(wp.parts.size());for(size_t i=0;i<nm.size();i++)nm[i]=lowOf(wp.parts[i].name);for(size_t i=0;i<nm.size();i++)if(nm[i]==n)return(int)i;auto cut=[](std::string s){return s.substr(0,s.find('@'));};for(size_t i=0;i<wp.parts.size();i++)if(!n.empty()&&cut(nm[i])==cut(n))return(int)i;
  if(n.compare(0,5,"bone:")){std::string c=n.substr(0,n.find('/'));for(size_t i=0;i<wp.parts.size();i++)if(!c.empty()&&wp.at[i].bone<0&&nm[i].substr(0,nm[i].find('/'))==c)return(int)i;}return-1;}   // same slot, other model (a bigger magazine)
// ---------------------------------------------------------------- muzzle: not every weapon has the socket on its own root
bool findMuzzle(Obj*tool,const T&W,V3&m){auto good=[&](V3 v){return finite(v)&&len(v)>2&&len(v)<200;};if(hasSocket(gun.root,nMuzzle)){T s=socket(gun.root,nMuzzle,0);m=ixf(W,s.p);if(good(m))return true;}
  struct{Obj*c;}mc{nullptr};if(callInst(tool,L"GetMuzzleComp",&mc)&&mc.c&&isA(mc.c,cScene.get())){T s=hasSocket(mc.c,nMuzzle)?socket(mc.c,nMuzzle,0):getWT(mc.c);m=ixf(W,s.p);if(good(m))return true;}
  struct{V3 v;}mv{};if(callInst(tool,L"GetMuzzleLocation",&mv)){m=ixf(W,inV(mv.v));if(good(m))return true;}
  for(size_t i=0;i<wp.at.size();i++)if(wp.at[i].bone<0&&hasSocket(wp.at[i].comp,nMuzzle)){T s=socket(wp.at[i].comp,nMuzzle,0);m=ixf(W,s.p);if(good(m))return true;}
  for(size_t i=0;i<wp.parts.size();i++)if(has(wp.parts[i].name,{"muzzle","barrel"})){m=wp.at[i].root0.p;if(good(m))return true;}return false;}
// ---------------------------------------------------------------- kits on disk
std::wstring kitPath(const std::string&w){return wsDir(L"kits")+wide(w)+L".kit";}
void useKit(){kit_M=kitFromFile&&kit.learned?&kit.M:nullptr;if(kit_M&&gun.ready){gun.M=kit.M;gun.g=rot(inv(gun.M),gun.palmL-gun.palmR)*gun.scale;}magBone=rackBone=openBone=-1;auto bone=[&](const std::string&n){int i=partIx(n);return i>=0?wp.at[i].bone:-1;};magBone=bone(kit.magPart);rackBone=bone(kit.rackPart);openBone=kit.openOk?bone(kit.openPart):-1;gameClips(kit);fetchClips(kit);
  // break-open guns and revolvers: the bones that move have no shape of their own, the rounds are separate little models riding on them
  ammoIn.clear();ammoOut.clear();int mi=partIx(kit.magPart);ammoRest=mi>=0?wp.at[mi].root0:T{};if(!kit.openOk)return;for(size_t i=0;i<wp.at.size();i++){auto&a=wp.at[i];if((int)i==mi||a.bone>=0||a.on<0||a.on>=(int)wp.boneNames.size())continue;std::string b=wp.boneNames[a.on];if(has(b,{"speedload"}))ammoOut.push_back((int)i);else if(has(b,{"shell","bullet","round"}))ammoIn.push_back((int)i);}if(magBone>=0&&!ammoIn.empty())magBone=-1;}
bool isAmmo(int i){return std::find(ammoIn.begin(),ammoIn.end(),i)!=ammoIn.end()||std::find(ammoOut.begin(),ammoOut.end(),i)!=ammoOut.end();}
void loadKitFor(const std::string&w,bool force){WIN32_FILE_ATTRIBUTE_DATA a;auto p=kitPath(w);bool there=GetFileAttributesExW(p.c_str(),GetFileExInfoStandard,&a);if(!force&&(!there||!CompareFileTime(&a.ftLastWriteTime,&kitTime)))return;
  Kit k;bool ok=false;if(there){kitTime=a.ftLastWriteTime;FILE*f=_wfopen(p.c_str(),L"r");ok=loadKit(f,k);if(f)fclose(f);}
  if(ok){if(arms.good)refineKit(k,arms.sk,hArms[L]);kit=k;kitFromFile=true;}else if(force){kit=Kit{};kit.weapon=w;kitFromFile=false;struct{bool r;uint8_t pad[7];}cy{false,{}};callInst(g.tool,L"HasCycledReload",&cy);kit.kind=kindFrom(w,cy.r);kit.M=gun.M;kit.palmR=gun.palmR;kitDefaults(kit);}
  kitFor=w;useKit();static std::unordered_map<std::string,FILETIME> told;bool new_=ok&&(!told.count(w)||CompareFileTime(&told[w],&kitTime));if(new_)told[w]=kitTime;if(new_)log("kit for %s: %s, %s%s",w.c_str(),kKindName[(int)kit.kind],kit.magPart.empty()?"no magazine part":kit.magPart.c_str(),kit.stock?", hand poses from the mod":kit.edited?", edited in the Workshop":"");}
void storeKit(const Kit&k){auto p=kitPath(k.weapon);FILE*f=_wfopen(p.c_str(),L"w");bool ok=saveKit(f,k);if(f)fclose(f);WIN32_FILE_ATTRIBUTE_DATA a;if(ok&&GetFileAttributesExW(p.c_str(),GetFileExInfoStandard,&a))kitTime=a.ftLastWriteTime;}
// ---------------------------------------------------------------- the game's own reload: let through while learning, otherwise ours
bool preReload(UEVR_UFunctionHandle,UEVR_UObjectHandle o,void*,void*ret){if(!manualOn||allowGame||((Obj*)o!=g.pawn&&(Obj*)o!=g.pcm))return true;gameWants++;if(ret&&(Obj*)o==g.pawn)*(uint8_t*)ret=0;return false;}
// the game wants to work the bolt after a shot: that is your job now
bool preBolt(UEVR_UFunctionHandle,UEVR_UObjectHandle o,void*,void*ret){if(!manualOn||cfg.manual_reload<2||(Obj*)o!=g.pawn||!kitReady()||recording||kit.boltGun())return true;cycleAsked=true;if(ret)*(uint8_t*)ret=0;return false;}
void freeBolt(bool ask=true){struct{uint8_t v;uint8_t pad[7];}a{0,{}};if(!callInst(g.tool,L"Get Bolt State",&a)||!a.v)return;struct{uint8_t v;uint8_t pad[7];}b{0,{}};callInst(g.tool,L"On Set Bolt State",&b);if(ask)cycleAsked=true;}
// a sniper's bolt is the game's own business after a shot. Only when it is left hanging (the magazine ran dry, then you loaded and racked it yourself) is it let go
void idleBolt(){static int was=0;static double at=0,nx=0;double t=now();if(roundsNow!=was){at=roundsNow>was?t-2:t;was=roundsNow;}if(roundsNow>0&&t-at>2&&t>nx){nx=t+.25;freeBolt(false);}}
// After a shot the game pumps by itself, in an animation nobody sees. It has to run to its end: near the end it is what lets the gun fire again. So it runs, quickly and without its sound
// (see rackInShot), and is long over by the time your hand has done the real thing
Class cAI{L"Class /Script/Engine.AnimInstance"};Fn fCurMon{&cAI,L"GetCurrentActiveMontage"},fRateMon{&cAI,L"Montage_SetPlayRate"};
void ownPump(){static Obj*last=nullptr;static double at=-9;if(!animBusy||!gameHandsAI||!alive(gameHandsAI)){last=nullptr;return;}struct{Obj*r;}a{nullptr};if(!fCurMon.call(gameHandsAI,&a)||!a.r||nameOf(a.r).find("Reload_Bolt")==std::string::npos){last=nullptr;return;}const double t=now();if(a.r==last&&t-at<.1)return;last=a.r;at=t;struct{Obj*m;float rate;float pad;}s{a.r,3.f,0};fRateMon.call(gameHandsAI,&s);static bool said=false;if(!said){said=true;log("the game's own pump runs along unseen, three times as fast");}}
void hookReload(){if(hookedReload||hookFail||!P->sdk->ufunction||!P->sdk->ufunction->hook_ptr)return;void*a=instFn(g.pawn,L"TryStartReload"),*b=instFn(g.pcm,L"DoPlayerReload");bool ok=a&&P->sdk->ufunction->hook_ptr((UEVR_UFunctionHandle)a,preReload,nullptr);if(ok&&b)P->sdk->ufunction->hook_ptr((UEVR_UFunctionHandle)b,preReload,nullptr);
  if(void*c=ok?instFn(g.pawn,L"TryStartBolt"):nullptr)P->sdk->ufunction->hook_ptr((UEVR_UFunctionHandle)c,preBolt,nullptr);
  if(ok){hookedReload=true;log("manual reload: the game's reload is under our control");}else{hookFail=true;log("manual reload: could not take over the game's reload, using the game's own");}}
void startLearning(){cap=Rec{};cap.weapon=kitFor;struct{bool r;uint8_t pad[7];}cy{false,{}};callInst(g.tool,L"HasCycledReload",&cy);cap.cycled=cy.r;cap.M=gun.M;cap.palmR=gun.palmR;cap.muzzle=gun.muzzle;cap.scale=gun.scale;cap.bones=arms.sk.name;cap.parent=arms.sk.parent;cap.ref=arms.sk.ref;cap.parts=wp.parts;recording=true;sawReload=false;quiet=0;recT0=now();}
void recordFrame(bool reloading){if(!recording)return;double t=now();T Wcs=toolCS();T iw=inv(Wcs);RecFrame f;f.t=(float)(t-recT0);f.arm.resize(armCS.size());for(size_t i=0;i<armCS.size();i++){f.arm[i]=iw*armCS[i];f.arm[i].s=1;}f.part.resize(wp.at.size());T W=getWT(gun.root);std::vector<T> c;Obj*cd=nullptr;for(size_t i=0;i<wp.at.size();i++)if(!partNow(wp.at[i],W,f.part[i],c,cd))f.part[i]=cap.fr.empty()?wp.at[i].root0:cap.fr.back().part[i];cap.fr.push_back(std::move(f));
  if(reloading){sawReload=true;quiet=0;}else if(sawReload&&(quiet+=.014)>.35)goto done;if(t-recT0>9||(!sawReload&&t-recT0>1.5)||cap.fr.size()>2400)goto done;return;
done:recording=false;allowGame=false;if(!sawReload||cap.fr.size()<20){log("learning %s: the game did not play a reload",cap.weapon.c_str());return;}
  {FILE*o=_wfopen((wsDir(L"captures")+wide(cap.weapon)+L".cap").c_str(),L"wb");ioRec(o,cap,true);if(o)fclose(o);}
  Learned l;Kit k=learn(cap,hArms[L].palm,hArms[R].palm,&l);rackFallback(k,arms.sk,hArms[L]);note=l.note;if(kit.edited&&kitFromFile&&kit.weapon==cap.weapon&&!relearn){log("learned %s again, your edited kit was kept",cap.weapon.c_str());}else{storeKit(k);kit=k;kitFromFile=true;useKit();}relearn=false;log("learned %s from %d frames. %s",cap.weapon.c_str(),(int)cap.fr.size(),l.note.c_str());haptic(L,.08f,140,.7f);rel.reset(true);}
// ---------------------------------------------------------------- rounds
// The gun in your hands is a copy that belongs to your camera, and it is the copy that fires. Rounds written to it also reach the original;
// written to the original they never reach the copy, which is why a manual reload used to do nothing until the gun was drawn again.
Obj*ammoTool(){if(isA(g.tool,cWeapon.get()))return g.tool;Obj*w=pCurTool.get<Obj*>(g.pawn);return isA(w,cWeapon.get())?w:nullptr;}Obj*original(){Obj*w=pCurTool.get<Obj*>(g.pawn);return isA(w,cWeapon.get())?w:nullptr;}

void readRounds(double t){Obj*w=ammoTool();if(!w)return;struct{int n;}a{0};fRounds.call(w,&a);roundsNow=a.n;if(t-roundsAt>.25){roundsAt=t;struct{int n;}b{0},c{0};if(callInst(w,L"GetMaxMag",&b)&&b.n>0)maxNow=b.n;fPool.call(w,&c);if(c.n<=0&&original()&&original()!=w)fPool.call(original(),&c);poolNow=c.n;{struct{bool r;uint8_t pad[7];}u{false,{}};static Obj*for_=nullptr;static bool endless=false;if(for_!=w){for_=w;endless=callInst(w,L"DesireUnlimitedAmmo",&u)&&u.r;if(endless)log("%s never runs out",kitFor.c_str());}spareNow=endless||c.n>(rel.mag==Reload::Seated&&kit.kind!=RKind::Shell?0:roundsNow);}}}
void setRounds(int n){Obj*w=ammoTool();if(!w)return;struct{int n;}a{n};fSetRounds.call(w,&a);Obj*o=original();if(o&&o!=w){struct{int n;}q{-1};fRounds.call(o,&q);if(q.n!=n)fSetRounds.call(o,&a);}if(!authority&&o)fSrvRounds.call(o,&a);if(g.tool)callInst(g.tool,L"VizUpdateRoundsInMag",&a);callInst(g.pc,L"RefreshAmmo",&a);
  struct{int n;}r{n};fRounds.call(w,&r);if(r.n!=n)log("rounds: asked for %d, the gun says %d",n,r.n);roundsNow=r.n;}
void refill(){int n=std::min(maxNow,poolNow);struct{bool r;uint8_t pad[7];}u{false,{}};if(callInst(ammoTool(),L"DesireUnlimitedAmmo",&u)&&u.r)n=maxNow;setRounds(std::max(n,roundsNow));log("loaded: %d in the gun, %d carried",roundsNow,poolNow);}
void slideFlag(bool back){struct{bool v;uint8_t pad[7];}a{back,{}};callInst(g.tool,L"On Set Slide Racked",&a);}
// ---------------------------------------------------------------- moving the real parts
// The game has two more ways to hide a round than the one everybody uses: "hidden in game" (the revolver's speedloader and its cartridges) and a see-through
// material (the scout's cartridge). Until 1.0 both were in your hand and nobody could see them.
Prop pHidGame{&cScene,L"bHiddenInGame",0};Fn fHidGame{&cScene,L"SetHiddenInGame"};std::vector<Obj*> revealed;
void reveal(Obj*c){if(!alive(c)||!pHidGame.b(c))return;struct{bool h,k;uint8_t pad[6];}a{false,false,{}};fHidGame.call(c,&a);if(std::find(revealed.begin(),revealed.end(),c)==revealed.end())revealed.push_back(c);}
void unreveal(){for(auto*c:revealed)if(alive(c)){struct{bool h,k;uint8_t pad[6];}a{true,false,{}};fHidGame.call(c,&a);}revealed.clear();}
void unghost(Obj*c){if(!alive(c))return;struct{int n;}n{0};fNumMat.call(c,&n);for(int i=0;i<n.n&&i<12;i++){struct{int i;int pad;Obj*m;}a{i,0,nullptr};fGetMat.call(c,&a);if(a.m&&has(nameOf(a.m),{"invisible"})){a.m=nullptr;fSetMat.call(c,&a);}}}   // back to the model's own
void restoreParts(){unreveal();if(alive(skinHid)){bool1(fMainPass,skinHid,true);}skinHid=nullptr;stashSkin();if(partsMoved&&alive(wp.root)){T W=getWT(wp.root);for(auto*n:{&kit.magPart,&kit.rackPart}){int i=partIx(*n);if(i>=0&&wp.at[i].bone<0&&alive(wp.at[i].comp)){setWT(wp.at[i].comp,W*wp.at[i].root0);show(wp.at[i].comp,true);}}for(auto&a:wp.at)if(a.bone<0&&a.on>=0&&alive(a.comp))setWT(a.comp,W*a.root0);}partsMoved=false;}
// sights and the like that hang from a bone we move have to come along
bool under(int b,int top){for(int g_=0;b>=0&&g_<64;g_++){if(b==top)return true;b=b<(int)skinPose.sk.parent.size()?skinPose.sk.parent[b]:-1;}return false;}
void bring(int top,const T&Gw,const T&rest,const T&now_){if(top<0)return;int mi=partIx(kit.magPart);T d=now_*inv(rest);for(size_t i=0;i<wp.at.size();i++){auto&a=wp.at[i];if((int)i==mi||a.bone>=0||a.on<0||!alive(a.comp)||!under(a.on,top)||isAmmo((int)i))continue;partsMoved=true;setWT(a.comp,Gw*(d*a.root0));}}
void placePart(const std::string&name,const T&world_,bool on){int i=partIx(name);if(i<0||wp.at[i].bone>=0||!alive(wp.at[i].comp))return;partsMoved=true;show(wp.at[i].comp,on);if(on){reveal(wp.at[i].comp);if(name==kit.magPart&&(kit.kind!=RKind::Mag)&&(tickNo%6==0||ro.grabbed||ro.shell))unghost(wp.at[i].comp);setWT(wp.at[i].comp,world_);}}
// ---------------------------------------------------------------- magazines and shells that left the gun or your hand are things of their own: they fly, bounce, tumble and come to lie
V3 litterAt;inline Fn fAbs{&cScene,L"SetAbsolute"};LooseSet litter;struct LooseC{Obj*c=nullptr,*owner=nullptr,*mesh=nullptr;}litterC[LooseSet::N+1];V3 litterVel;int litterNear=-1;
Obj*magComp(){int i=partIx(kit.magPart);return i>=0&&wp.at[i].bone<0&&alive(wp.at[i].comp)&&isA(wp.at[i].comp,cSMC.get())&&pStatic.get<Obj*>(wp.at[i].comp)?wp.at[i].comp:nullptr;}
bool magFree(){return kit.kind!=RKind::Single&&magComp();}
bool litterLook(int i,Obj*from){auto&l=litterC[i];if(l.owner!=g.pawn)l=LooseC{};l.owner=g.pawn;if(!alive(l.c)){l.c=addComp(g.pawn,cSMC);if(!l.c)return false;track(l.c);visNow.erase(l.c);struct{uint8_t v;uint8_t pad[7];}nc{0,{}};fColl.call(l.c,&nc);struct{bool p,r,s;uint8_t pad[5];}ab{true,true,true,{}};fAbs.call(l.c,&ab);/* made by you, but it stays where it lies when you move */bool1(fShadow,l.c,false);l.mesh=nullptr;}
  Obj*m=pStatic.get<Obj*>(from);if(l.mesh!=m){l.mesh=m;struct{Obj*m;bool r;uint8_t pad[7];}a{m,false,{}};fSetSM.call(l.c,&a);}
  struct{int n;}n{0};fNumMat.call(from,&n);for(int k=0;k<n.n&&k<8;k++){struct{int i;int pad;Obj*m;}a{k,0,nullptr};fGetMat.call(from,&a);if(a.m&&has(nameOf(a.m),{"invisible"}))a.m=nullptr;fSetMat.call(l.c,&a);}return true;}
void litterStep(V3 origin,float dt,bool have){
  static Obj*for_=nullptr;if(for_!=g.pawn){for_=g.pawn;litter=LooseSet{};}
  if(ro.tossed&&magFree()){Obj*from=magComp();LooseThing x;x.at=ro.tossAt;x.at.p+=origin;x.v=ro.tossV+litterVel;x.w=ro.tossW;x.mid={};x.half={1.5f,1.5f,6};int o=pBounds.offset();Obj*m=pStatic.get<Obj*>(from);if(o>0){auto*e=(V3*)((uint8_t*)m+o);if(finite(e[0])&&finite(e[1])&&len(e[1])>.2f&&len(e[1])<500){x.mid=e[0];x.half=e[1];}}x.kind=(size_t)m;int i=litter.add(x);if(!litterLook(i,from))litter.a[i].on=false;static int said=0;if(said++<3)log("%s is on its own now, %.0f cm/s",nameOf(m).c_str(),len(x.v));}ro.tossed=false;
  Obj*ign[4]={g.pawn,g.pcm,g.tool,nullptr};const int ni=g.tool?3:2;litter.step(dt,origin,[&](V3 a,V3 b,float r,V3&at,V3&n){Hit h{};if(!sphere(g.pawn,a,b,r,ign,ni,h)||!(h.flags&1))return false;at=h.loc;n=h.normal;return (h.flags&2)==0;});
  for(int i=0;i<LooseSet::N;i++){auto&x=litter.a[i];auto&l=litterC[i];if(l.owner!=g.pawn||!alive(l.c))continue;if(!x.on){show(l.c,false);continue;}if(x.moved||tickNo%8==i%8){T w=x.at;w.s*=x.shrink();setWT(l.c,w);}show(l.c,true);}
  // the fresh one in your hand while the old one is still in the gun
  const bool two_=have&&ro.heldOn&&ro.seatedOn&&magFree();auto&l=litterC[LooseSet::N];if(two_&&(ro.grabbed||l.owner!=g.pawn||!alive(l.c)||l.mesh!=pStatic.get<Obj*>(magComp())))litterLook(LooseSet::N,magComp());if(l.owner==g.pawn&&alive(l.c)){if(two_){T w=ro.held;w.p+=origin;setWT(l.c,w);}show(l.c,two_);}
  if(magFree())ro.dropOn=false;}
void drawParts(const T&Gw,V3 origin,bool on){if(!on){if(partsMoved||skinPose.good)restoreParts();return;}
  if(magFree())ro.dropOn=false;T mag=ro.seatedOn?ro.seated:ro.heldOn?ro.held:ro.drop;bool magOn=ro.seatedOn||ro.heldOn||ro.dropOn;if(!magOn&&rel.hand==Reload::Free&&kit.kind==RKind::Shell)magOn=false;T magW=mag;magW.p+=origin;float sl=std::max(ro.slide,slideKick);T rack=Gw*rel.rackAt(kit,sl);if(tickNo%30==0)if(int mi=partIx(kit.magPart);mi>=0)visNow.erase(wp.at[mi].comp);
  if(!kit.magPart.empty()&&magBone<0)placePart(kit.magPart,magW,magOn);if(!kit.rackPart.empty()&&rackBone<0)placePart(kit.rackPart,rack,true);
  if(!ammoIn.empty()){T iM=inv(ammoRest),swing=ro.openPart*inv(kit.openRest);bool in_=rel.mag==Reload::Seated;auto put=[&](int i,const T&w,bool v){auto&c=wp.at[i].comp;if(!alive(c))return;partsMoved=true;if(tickNo%30==0)visNow.erase(c);show(c,v);if(v){reveal(c);setWT(c,w);}};
    for(int i:ammoIn){if(kit.kind==RKind::Cylinder)put(i,Gw*(swing*wp.at[i].root0),in_);else put(i,magW*(iM*wp.at[i].root0),magOn);}for(int i:ammoOut)put(i,magW*(iM*wp.at[i].root0),ro.heldOn||ro.dropOn);}
  if((magBone>=0||rackBone>=0||openBone>=0)&&alive(wp.skin)){   // parts that are bones: draw the weapon with a pose of our own
    if(skinPose.good&&(!alive(skinPose.c)||skinPose.mesh!=pSkelMesh.get<Obj*>(wp.skin)||skinHid!=wp.skin)){restoreParts();}
    if(!skinPose.good){static double retry=0;if(now()<retry)return;retry=now()+4;Obj*sm=pSkelMesh.get<Obj*>(wp.skin);auto ca=skinCache.find(sm);if(ca!=skinCache.end()&&alive(ca->second.c)&&ca->second.owner==g.pawn){skinPose=ca->second;visible(skinPose.c,true);}else if(!skinPose.create(g.pawn,sm,wp.skin,"weapon parts"))return;retry=0;struct{int n;}nm{0};fNumMat.call(wp.skin,&nm);for(int i=0;i<nm.n&&i<32;i++){struct{int i;int pad;Obj*m;}a{i,0,nullptr};fGetMat.call(wp.skin,&a);if(a.m)fSetMat.call(skinPose.c,&a);}skinHid=wp.skin;bool1(fMainPass,wp.skin,false);}
    auto&sk=skinPose.sk;skinLoc=sk.ref;   // every gun of this game rests in exactly the pose stored in its model, so nothing has to be copied from a gun that may be moving
T C=wp.skin==gun.root?Gw:getWT(wp.skin);T iC=inv(C);
    // the game keeps playing its own gun animations on the hidden original: sights and the like must not ride along with that
    if(restSeen){int mi=partIx(kit.magPart);for(size_t i=0;i<wp.at.size();i++){auto&a=wp.at[i];if((int)i==mi||a.bone>=0||a.on<0||!alive(a.comp)||isAmmo((int)i)||(openBone>=0&&under(a.on,openBone))||(rackBone>=0&&under(a.on,rackBone)))continue;T w=Gw*a.root0,q=getWT(a.comp);if(len(w.p-q.p)>.03f||std::fabs(qdot(w.r,q.r))<.99999f){partsMoved=true;setWT(a.comp,w);}}}
    auto put=[&](int b,T world_,bool vis_){if(b<0||b>=(int)skinLoc.size())return;fk(sk,skinLoc,skinCS,T{});T t=iC*world_;if(!vis_)t.s=.001f;int p=sk.parent[b];skinLoc[b]=p<0?t:inv(skinCS[p])*t;};
    if(openBone>=0){put(openBone,Gw*ro.openPart,true);bring(openBone,Gw,kit.openRest,ro.openPart);}put(rackBone,rack,true);if(rackBone>=0)bring(rackBone,Gw,kit.rackRest,rel.rackAt(kit,sl));put(magBone,magW,magOn);fk(sk,skinLoc,skinCS,T{});setWT(skinPose.c,C);skinPose.write(skinLoc,skinCS);}}
// ---------------------------------------------------------------- once per frame, before the hands are used
void handlingPre(double t,V3 palmL,V3 headP,Q headQ,bool gripL){
  auto wake=[&]{auto i=mem.find(gun.key);if(i!=mem.end()&&i->second.rl&&i->second.rounds==roundsNow){rel=i->second.reload;rel.resume(roundsNow);}else rel.reset(roundsNow>0);};
  if(g.tool!=wasTool){wasTool=g.tool;recording=false;allowGame=false;kitFor.clear();kit_M=nullptr;ro=ReloadOut{};blockFire=false;reloadNear=false;if(g.tool&&gun.weapon&&gun.root){if(wp.tool!=g.tool||wp.root!=gun.root)scanParts(g.tool,gun.root);knownRest();roundsAt=0;readRounds(t);wake();}}
  if(!gun.weapon||!gun.ready){manualOn=false;blockFire=false;reloadNear=false;return;}
  std::string w=weaponName(g.tool);if(kitFor!=w)loadKitFor(w,true);else if(t-kitPoll>(workshopOpen()?.25:2)){kitPoll=t;loadKitFor(w,false);}
  hookReload();bool on=cfg.manual_reload>0&&hookedReload&&!(cfg.body_mode>=1);if(on!=manualOn){manualOn=on;wake();if(!on){restoreParts();allowGame=false;}}
  if(live_&&live_->cmdLearn!=live_->learnSeen){live_->learnSeen=live_->cmdLearn;kitFromFile=false;relearn=true;note="Reload once in the game to record it.";}
  readRounds(t);int asked=gameWants.exchange(0);if(manualOn&&!kitFromFile&&cfg.auto_learn>0){allowGame=true;if(!recording&&pReloading.b(g.pawn)){startLearning();sawReload=true;}}else if(!recording)allowGame=!manualOn;(void)asked;
  if(!restSeen&&!animBusy&&t-gun.since>.4&&!recording)restParts();
  float yaw=headingYaw(headQ);Q y=yawQ(yaw);pouchAt[0]=headP+rot(y,{cfg.pouch_fwd,-cfg.pouch_left,-cfg.pouch_down});pouchAt[1]=pouchAt[0];
  reloadNear=false;if(manualOn&&kitReady()&&!recording){T G=lastG;G.p+=camP_-lastGcam;/* where it is now, not where it was a frame ago: at 40 m/s that is half a metre */float df=len(palmL-xf(G,gun.palmL))/11;float dr=1e9f,dm=1e9f;if(!two.held&&rel.hand==Reload::Free){dr=ro.reachRack;dm=ro.reachMag;}pouchR_=cfg.pouch_size*(1+.4f*sstep(700,2500,speedNow));bool pouch=len(palmL-pouchAt[0])<pouchR_;bool needs=!rel.chamber&&rel.mag==Reload::Seated;   // a gun waiting for its slide gives the slide first call
    reloadNear=rel.busy()||pouch||(litterNear>=0&&!two.held)||(!two.held&&((dr<1&&dr<df*(needs?2.2f:1.f))||(dm<1&&dm<df&&(roundsNow==0||dm<.55f))));}(void)gripL;}
float foreAlong=1e9f;
void handlingStep(double t,float dt,const T&G,V3 gunVel,T wristL,V3 palmL,bool gripL,float floorZ){
  bool run=manualOn&&kitReady()&&!recording;ro=ReloadOut{};rackInShot(kit,run&&cfg.manual_reload>=2&&kit.cycles);if(!run){blockFire=false;blockTrigger=false;lastG=G;lastGcam=camP_;return;}
  ReloadIn in;lastPalm=palmL;in.dt=dt;in.gun=G;in.wristL=wristL;in.palmL=palmL;in.palmLlocal=hArms[L].palm;in.gripL=gripL;in.busy=two.held;in.along=foreAlong;unsigned btn=rawButtons.load();in.release=actReload;(void)btn;in.trigger=trigNow>.24f;in.pouch[0]=pouchAt[0];in.pouch[1]=pouchAt[1];in.gunVel=gunVel;in.rounds=roundsNow;in.maxRounds=maxNow;in.spare=spareNow;in.floorZ=floorZ;litterNear=magFree()&&!two.held?litter.closest(palmL+litterAt,9,(size_t)pStatic.get<Obj*>(magComp())):-1;in.looseNear=litterNear>=0;if(kit.boltGun())idleBolt();else if(kit.cycles||cycleAsked)freeBolt();if(cfg.manual_reload>=2&&kit.cycles&&!kit.boltGun())ownPump();in.cycle=cycleAsked||(kit.cycles&&shotsNow>0);cycleAsked=false;rel.rules.triggerRacks=cfg.trigger_racks>0;rel.rules.pumpHold=cfg.two_hand>0;
  rel.rules.mode=(int)cfg.manual_reload;rel.rules.assist=cfg.mag_assist;rel.rules.pouchR=pouchR_;ro=rel.step(kit,in);if(ro.picked&&litterNear>=0)litter.a[litterNear].on=false;
  {V3 at=getWT(gun.root).p;unsigned q=ro.snd;if(q&SndOut)playClip(kit,ClipOut,at);if(q&SndIn)playClip(kit,ClipIn,at);if(q&SndShell)playClip(kit,ClipShell,at);if(q&SndBack)playClip(kit,ClipBack,at);if(q&SndHome)playClip(kit,ClipHome,at);if(q&SndDry)playDry(kit,at);}
  if(ro.eject){setRounds(kit.kind==RKind::Mag&&rel.chamber&&roundsNow>0?1:0);roundsAt=0;}if(ro.insert)refill();if(ro.shell){struct{int n;}p{0};fPool.call(ammoTool(),&p);setRounds(std::min(std::min(maxNow,std::max(p.n,poolNow)),roundsNow+1));}if(ro.chambered||ro.insert)slideFlag(false);
  for(int i=0;i<2;i++)if(ro.buzz[i].a>0)haptic(i,ro.buzz[i].t,ro.buzz[i].f,ro.buzz[i].a);
  if(ro.shell)log("round in: %d of %d",roundsNow,maxNow);{static bool w_=false;bool no=ro.nearPouch&&gripL&&!spareNow&&rel.hand==Reload::Free;if(no&&!w_)log("nothing left to take for %s (the game counts %d)",kitFor.c_str(),poolNow);w_=no;}
  blockFire=ro.block;blockTrigger=blockFire;lastG=G;lastGcam=camP_;
  if(pReloading.b(g.pawn)){static double at=0;if(t-at>.5){at=t;struct{bool ok;uint8_t pad[7];}r{false,{}};fReloadDone.call(g.pcm,&r);log("the game started a reload on its own, stopped it");}}
}
// ---------------------------------------------------------------- the Workshop's window into the game
void openLive(){if(live_)return;liveMap=CreateFileMappingW(INVALID_HANDLE_VALUE,0,PAGE_READWRITE,0,sizeof(LiveData),kLiveName);if(!liveMap)return;live_=(LiveData*)MapViewOfFile(liveMap,FILE_MAP_ALL_ACCESS,0,0,sizeof(LiveData));if(live_){live_->magic=kLiveMagic;live_->size=sizeof(LiveData);live_->learnSeen=live_->cmdLearn;beatWas=live_->beat;}}
void closeLive(){if(live_){live_->active=0;UnmapViewOfFile(live_);live_=nullptr;}if(liveMap){CloseHandle(liveMap);liveMap=nullptr;}}
void pollLive(double t){openLive();if(live_&&live_->beat!=beatWas){beatWas=live_->beat;beatAt=t;}}
template<size_t N>void cpy(char(&d)[N],const std::string&s){size_t n=std::min(s.size(),N-1);memcpy(d,s.data(),n);d[n]=0;}
std::unordered_map<Obj*,bool> meshDone;
void saveMesh(Obj*m,const Skeleton&sk){if(!m||meshDone.count(m))return;meshDone[m]=true;std::wstring p=wsDir(L"meshes")+wide(nameOf(m))+L".mesh";if(GetFileAttributesW(p.c_str())!=INVALID_FILE_ATTRIBUTES)return;Mesh o;o.name=nameOf(m);bool ok=grabMesh((const uint8_t*)m,0x400,sk,o,[](const void*q,size_t n){return readable(q,n);});if(ok){FILE*f=_wfopen(p.c_str(),L"wb");ioMesh(f,o,true);if(f)fclose(f);}log("workshop: shape of %s %s (%d vertices, %d triangles)",o.name.c_str(),ok?"saved":"could not be read",(int)o.pos.size(),(int)o.tri.size()/3);}
void publish(double t,const T&G,bool have,V3 headP,Q headQ,const T*raw,const T*out,float speed,V3 origin){if(!workshopOpen())return;auto&d=*live_;
  if(body.good)saveMesh(body.mesh,body.sk);if(arms.good)saveMesh(arms.mesh,arms.sk);if(wp.skin&&alive(wp.skin)){static Obj*for_=nullptr;Obj*m=pSkelMesh.get<Obj*>(wp.skin);if(m&&m!=for_){for_=m;Poser p;if(p.create(g.pawn,m,wp.skin,"weapon shape")){visible(p.c,false);saveMesh(m,p.sk);p.drop(true);}}}
  d.seq=d.seq+1;std::atomic_thread_fence(std::memory_order_release);d.frame=tickNo;d.active=1;cpy(d.weapon,kitFor);cpy(d.mesh,body.good?nameOf(body.mesh):"");cpy(d.state,rel.stateName());cpy(d.note,note);d.bones=0;if(bodyOk&&rig.cs.size()<=160){d.bones=(int)rig.cs.size();std::copy(rig.cs.begin(),rig.cs.end(),d.cs);}
  d.rounds=roundsNow;d.maxRounds=maxNow;d.reloadOn=manualOn&&kitReady();d.learning=recording;d.gun=G;d.gunOn=have;d.seated=ro.seated;d.held=ro.held;d.drop=ro.drop;d.seatedOn=ro.seatedOn;d.heldOn=ro.heldOn;d.dropOn=ro.dropOn;d.head={headQ,headP,1};for(int i=0;i<2;i++){d.handRaw[i]=raw[i];d.handOut[i]=out[i];d.lagCm[i]=len(raw[i].p-out[i].p);d.pouch[i]=pouchAt[i];}
  d.twoHand=two.held;d.block=blockFire;d.nearPouch=ro.nearPouch;d.slide=ro.slide;d.guide=ro.guide;d.along=ro.along;d.msTick=(float)mTick.avg/1000;d.msView=(float)mView.avg/1000;d.speed=speed;static double lt=0;d.fps=lt>0?(float)(1/std::max(1e-3,t-lt)):0;lt=t;(void)origin;
  std::atomic_thread_fence(std::memory_order_release);d.seq=d.seq+1;}
// before a gun leaves your hand: remember how you left it
void keepReload(){if(gun.weapon&&!gun.key.empty()&&manualOn&&!recording&&kitReady()){auto&m=mem[gun.key];m.rl=true;m.reload=rel;m.rounds=roundsNow;}}
void keepGun(){keepReload();restoreParts();wasTool=(Obj*)1;wp=WeaponParts{};restSeen=false;ammoIn.clear();ammoOut.clear();}
void newLife(){skinCache.clear();for(auto&m:mem)m.second.rl=false;ammoIn.clear();ammoOut.clear();skinPose=Poser{};skinHid=nullptr;partsMoved=false;wasTool=nullptr;kitFor.clear();kit_M=nullptr;wp=WeaponParts{};recording=false;ro=ReloadOut{};}
