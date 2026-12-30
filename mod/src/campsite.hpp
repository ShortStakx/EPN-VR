// The engine side of camp.hpp: fetches the game's models while you play, builds the camp hidden and in small steps, and puts it round you when a
// menu opens. Included by plugin.cpp inside its namespace, after play.hpp.
inline Class cISM{L"Class /Script/Engine.InstancedStaticMeshComponent"},cPoint{L"Class /Script/Engine.PointLightComponent"},cLightB{L"Class /Script/Engine.LightComponent"},cLocalL{L"Class /Script/Engine.LocalLightComponent"},cSunL{L"Class /Script/Engine.DirectionalLightComponent"};
inline Fn fMeshBox{&cSMC,L"GetLocalBounds"},fAddInst{&cISM,L"AddInstance"},fDetach{&cScene,L"K2_DetachFromComponent"},fMobil{&cScene,L"SetMobility"},fLightI{&cLightB,L"SetIntensity"},fLightC{&cLightB,L"SetLightColor"},fLightS{&cLightB,L"SetCastShadows"},fLightR{&cLocalL,L"SetAttenuationRadius"},fLoadA{&cKSL,L"LoadAsset"},fSoft{&cKSL,L"Conv_SoftObjectReferenceToObject"},fFindActor{&cGS,L"GetActorOfClass"};
// one of our own objects, known by its slot, so that it outlives the clean-up of the player's things and is never touched once it is gone
struct Ref{Obj*o=nullptr;int ix=-1;Ref()=default;explicit Ref(Obj*x):o(x),ix(x?*(int*)((uint8_t*)x+0xc):-1){}bool ok()const{return o&&atSlot(ix)==o;}};
struct SoftRef{int ix=-1,serial=0,tag=0,pad=0;FName path;TArr sub{};};static_assert(sizeof(SoftRef)==40);
// the asset if it is in memory already. Never loads and never searches
Obj* softGet(const wchar_t*path){Obj*lib=cdo(cKSL);if(!lib)return nullptr;struct{SoftRef s;Obj*r=nullptr;}a;a.s.path=name(path);return fSoft.call(lib,&a)?a.r:nullptr;}
// Fetching in the background. The engine's own loader does the work on its own thread; only what it has not managed in three seconds is waited for
struct Fetch{struct E{Ref o;int st=0;double since=0;};std::unordered_map<std::wstring,E> e;int flying=0,uid=0x45504e00;   // 0 new, 1 on its way, 2 here, 3 not in this game
  static bool shape(){static int k=0;if(!k){void*f=fLoadA.get();auto off=[&](const wchar_t*n){void*p=f?(void*)P->sdk->ustruct->find_property((UEVR_UStructHandle)f,n):nullptr;return p?P->sdk->fproperty->get_offset((UEVR_FPropertyHandle)p):-1;};k=f&&fSoft.get()&&off(L"Asset")==8&&off(L"OnLoaded")==48&&off(L"LatentInfo")==64?1:2;if(k==2)log("camp: no background loading here, fetching one at a time");}return k==1;}
  Obj* get(const wchar_t*path,double t){auto&x=e[path];if(x.st==2){if(x.o.ok())return x.o.o;x=E{};}if(x.st==3)return nullptr;
    auto here=[&](Obj*o){x.st=2;x.o=Ref(o);return o;};
    if(x.st==0){if(flying>=2)return nullptr;x.since=t;if(!ctx())return nullptr;if(shape()){struct{Obj*w;SoftRef s;int di=-1,ds=0;FName dn;int link=-1,uuid;FName fn;Obj*target;}a{};static_assert(offsetof(decltype(a),di)==48&&offsetof(decltype(a),link)==64&&sizeof(a)==88);a.w=a.target=ctx();a.s=SoftRef{};a.s.path=name(path);a.di=-1;a.link=-1;a.uuid=++uid;fLoadA.call(cdo(cKSL),&a);x.st=1;flying++;return nullptr;}}
    else{if(tickNo%3==0)if(Obj*o=softGet(path)){flying--;return here(o);}if(t-x.since<3)return nullptr;flying--;}
    struct{SoftRef s;Obj*r=nullptr;}b;b.s.path=name(path);if(fLoad.call(cdo(cKSL),&b)&&b.r)return here(b.r);x.st=3;log("not in this game: %ls",path);return nullptr;}
  bool gone(const wchar_t*p){auto i=e.find(p);return i!=e.end()&&i->second.st==3;}}fetch;

// an empty piece of sky: other islands float up here too
V3 clearSky(V3 p){Obj*ig=ctx();for(int i=0;i<6;i++){Hit h{};if(!ig||!sphere(ig,p+V3{0,0,2500},p-V3{0,0,2500},1300,&ig,1,h))break;p.z+=9000;}return p;}
struct Site{enum{Models,Ground,Measure,Pieces,Meadow,Done,Bad};struct Piece{Ref c;camp::Box3 box;camp::Part part;float ground=0;camp::Put at;bool there=false;};
  Obj*host=nullptr;Ref hostR;int phase=Models,ix=0,cell=0;Ref mesh[camp::MCount];bool have[camp::MCount]={};Ref turf,stone;std::vector<Piece> all;Ref grass[3];camp::Box3 grassBox[3];std::vector<camp::Blade> blades;camp::Heights land;Ref light;bool shown=false,pulled=false;V3 at,stage;float yaw=0,k=1,ws=1;double began=0;
  bool ready()const{return phase==Done;}bool usable()const{return phase>=Pieces&&phase<=Done;}   // usable: there is ground to stand on, the rest may still be on its way
  void drop(){if(hostR.ok()){auto kill=[&](Ref&r){if(r.ok())destroy(host,r.o);};for(auto&p:all)kill(p.c);for(auto&g_:grass)kill(g_);kill(light);}auto keep=land;*this=Site{};if(keep.ready){land=keep;}}
  static void place(Obj*c,Q r,V3 p,V3 s){struct alignas(16){FTransform t;bool sweep;uint8_t pad[3];Hit h;bool tele;uint8_t pad2[3];}q{};q.t.r=r;q.t.t=p;q.t.s=s;q.tele=true;fSetWT.call(c,&q);}
  void set(Obj*c,const camp::Put&t){Q y=yawQ(yaw);place(c,norm(y*t.r),at+rot(y,t.p*ws),t.s*ws);}
  Ref spawn(Class&kind,Obj*m,bool shadow){Obj*c=addComp(host,kind);if(!c)return{};Ref r(c);visNow.erase(c);show(c,false);if(m){struct{Obj*m;bool r;uint8_t pad[7];}a{m,false,{}};fSetSM.call(c,&a);bool1(fShadow,c,shadow);collide(c,0);}
    struct{uint8_t l=1,r=1,s=1;bool m=false;uint8_t pad[4]={};}d;fDetach.call(c,&d);return r;}   // it stays where it is put, whatever the player does
  static void collide(Obj*c,uint8_t v){struct{uint8_t v;uint8_t pad[7];}nc{v,{}};fColl.call(c,&nc);}
  static camp::Box3 boxOf(Obj*c){struct{V3 lo,hi;}a{};fMeshBox.call(c,&a);return{a.lo,a.hi};}
  void wear(Obj*c,const Ref&mat){if(!mat.ok())return;struct{int n;}n{0};fNumMat.call(c,&n);for(int i=0;i<std::clamp(n.n,1,8);i++){struct{int i;int pad;Obj*m;}b{i,0,mat.o};fSetMat.call(c,&b);}}
  bool add(int i){const camp::Part&a=camp::plan()[i];Piece p;p.part=a;if(have[a.model]){p.c=spawn(cSMC,mesh[a.model].o,a.flags&camp::Shadow);if(p.c.ok()){p.box=boxOf(p.c.o);if(p.box.ok()){p.there=true;if((a.flags&camp::Turf)&&turf.ok())wear(p.c.o,turf);else if(mesh[a.model].o==mesh[camp::Rock].o)wear(p.c.o,stone);if(i)p.part=camp::settled(a,land,p.ground);}else{destroy(host,p.c.o);p.c=Ref{};}}}all.push_back(p);if(p.there&&shown)put(all.back(),true);return p.there;}
  void put(Piece&p,bool on){if(!p.there||!p.c.ok())return;p.at=camp::fit(p.part,p.box,p.ground,k);if(&p-all.data()<3)p.at.p.z-=land.zero;set(p.c.o,p.at);show(p.c.o,on);}
  // one small piece of work. Returns false when there is nothing left to do, or nothing to do yet
  bool step(double t){if(phase>Models&&phase<Meadow)/* the engine clears away what nothing uses yet: never hand it something that is gone */for(int m=0;m<camp::MCount;m++)if(have[m]&&!mesh[m].ok()){Obj*o=nullptr;for(auto*p:camp::kModel[m].path){if(!p)break;if((o=fetch.get(p,t))||!fetch.gone(p))break;}if(!o)return false;mesh[m]=Ref(o);}
   switch(phase){
    case Models:{if(!began)began=t;bool all_=true;for(int m=0;m<camp::MCount;m++){if(have[m]||(m==camp::Cloud&&!camp::kClouds))continue;bool wait=false;for(auto*p:camp::kModel[m].path){if(!p)break;if(Obj*o=fetch.get(p,t)){if(nameOf(cls(o))!="StaticMesh"){fetch.e[p].st=3;continue;}mesh[m]=Ref(o);have[m]=true;break;}if(!fetch.gone(p)){wait=true;break;}}if(wait)all_=false;}
      auto finish=[&](Ref&to,const wchar_t*const*list,int n){for(int i=0;i<n&&!to.ok();i++){if(Obj*o=fetch.get(list[i],t)){to=Ref(o);return;}if(!fetch.gone(list[i])){all_=false;return;}}};finish(turf,camp::kTurf,2);finish(stone,camp::kStone,1);
      if(!all_)return false;if(!have[camp::Rock]){log("camp: no ground to be had, menus stay in the world");phase=Bad;return false;}all.reserve(camp::plan().size());phase=Ground;return true;}
    case Ground:{if(turf.ok())if(Obj*g_=newMID(turf.o)){static FName base=name(L"Base");struct{FName n;float c[4];}q{base,{camp::kGrassColour.x,camp::kGrassColour.y,camp::kGrassColour.z,1}};fVecP.call(g_,&q);turf=Ref(g_);}if(!add(0)){log("camp: the ground could not be built");phase=Bad;return false;}Obj*r=pRoot.get<Obj*>(host);stage=clearSky((r?getWT(r).p:V3{})+V3{0,0,50000});if(land.ready){ix=1;phase=Pieces;return true;}land=camp::Heights{};auto q=camp::fit(all[0].part,all[0].box,0,1);place(all[0].c.o,q.r,stage+q.p,q.s);collide(all[0].c.o,1);cell=0;phase=Measure;return true;}
    case Measure:{const int n=camp::Heights::N*camp::Heights::N;if(!all[0].c.ok()){phase=Bad;return false;}for(int i=0;i<24&&cell<n;i++,cell++){V3 p=stage+camp::Heights::spot(cell);Hit h{};if(sphere(host,p+V3{0,0,300},p-V3{0,0,300},2,&host,1,h,true)&&*(int*)(h.rest+16)==all[0].c.ix){land.hit[cell]=true;land.z[cell]=h.impact.z-stage.z;}}
      if(cell<n)return true;collide(all[0].c.o,0);int c=0;for(bool b:land.hit)c+=b;if(c<n/4||!land.settle()){land=camp::Heights{};land.guess();log("camp: the ground could not be measured (%d points), using the shape of the model",c);}else log("camp: ground measured, %d of %d points",c,n);ix=1;phase=Pieces;return true;}
    case Pieces:{if(ix<(int)camp::plan().size()){add(ix++);return true;}lamp();blades=camp::meadow(land);ix=0;for(int g_=0;g_<3;g_++)if(have[camp::Grass+g_]){grass[g_]=spawn(cISM,mesh[camp::Grass+g_].o,false);if(grass[g_].ok())grassBox[g_]=boxOf(grass[g_].o);}if(shown)putGrass(true);phase=Meadow;return true;}
    case Meadow:{for(int n=0;n<18&&ix<(int)blades.size();n++,ix++){auto&b=blades[ix];int g_=b.model-camp::Grass;if(!grass[g_].ok()||!grassBox[g_].ok())continue;float s=b.high/grassBox[g_].size().z;struct alignas(16){FTransform t;int r;int pad[3];}a{};a.t.r=yawQ(b.yaw*DEG);a.t.t=b.at-V3{0,0,grassBox[g_].lo.z*s};a.t.s={s,s,s};fAddInst.call(grass[g_].o,&a);}
      if(ix<(int)blades.size())return true;phase=Done;int c=0;for(auto&p:all)c+=p.there;log("camp: %d of %d pieces and %d plants, ready after %.1f s",c,(int)all.size(),(int)blades.size(),t-began);return false;}}
    return false;}
  // the game's own campfire light: 460, warm orange (255 168 88), reaching 20 m, 109 cm up, no shadows. Only the flicker is ours
  void lamp(){light=spawn(cPoint,nullptr,false);if(!light.ok())return;struct{uint8_t v;uint8_t pad[7];}m{2,{}};fMobil.call(light.o,&m);bool1(fLightS,light.o,false);struct{float r;}r{2000};fLightR.call(light.o,&r);struct{float c[4];bool srgb;uint8_t pad[3];}c{{1,.392f,.098f,1},true,{}};fLightC.call(light.o,&c);if(shown)putLamp(true);}
  Piece*fire(){for(auto&p:all)if(p.there&&p.part.model==camp::Hearth)return&p;return nullptr;}
  void putLamp(bool on){Piece*f=fire();if(!light.ok())return;if(!f){show(light.o,false);return;}V3 a=f->part.at;a.x*=k;a.y*=k;a.z=f->ground+109;set(light.o,{Q{},a});show(light.o,on);}
  void putGrass(bool on){for(auto&g_:grass)if(g_.ok()){set(g_.o,{Q{},{},{k,k,1}});show(g_.o,on);}}
  // bring it all round the eye. eye: where your head is, in the world. up: how high that is over the floor
  void open(V3 eye,float up,float yaw_,float k_,float ws_){at=eye-V3{0,0,up*ws_};yaw=yaw_;k=k_;ws=ws_;shown=true;pulled=false;lay();}
  void lay(){for(auto&p:all)put(p,true);putGrass(true);putLamp(true);}
  void close(){if(!shown)return;shown=false;for(auto&p:all)if(p.c.ok())show(p.c.o,false);for(auto&g_:grass)if(g_.ok())show(g_.o,false);if(light.ok())show(light.o,false);}
  void live(double t){if(!shown)return;auto&g0=all[0];if(g0.c.ok()&&!pulled&&len(getWT(g0.c.o).p-(at+rot(yawQ(yaw),g0.at.p*ws)))>1){pulled=true;log("camp: the player carries it along, setting it back every frame");}if(pulled)lay();
    for(size_t i=0;i<all.size();i++){auto&p=all[i];if(p.there&&p.part.life!=camp::Still&&p.c.ok())set(p.c.o,camp::stirred(p.at,camp::stir(p.part,(int)i,t)));}
    if(light.ok()){struct{float v;}a{460*(.72f+.56f*camp::flicker(t))};fLightI.call(light.o,&a);}}
  // whoever carries it: a new player, a new level or the main menu means a new camp
  void on(Obj*h){if(h==host&&hostR.ok())return;if(!h&&!hostR.ok()&&!host)return;drop();if(h){host=h;hostR=Ref(h);}}
}site;
// The way the light falls: the camp turns so that the game's sun is behind you, over your left shoulder. At night the fire does the work
float sunYaw(){Obj*lib=cdo(cGS);if(!lib||!ctx())return 0;for(auto*p:{L"/Game/UltraDynamicSky/Blueprints/Ultra_Dynamic_Sky.Ultra_Dynamic_Sky_C",L"/Game/UltraDynamicSkyAbove/Blueprints/Ultra_Dynamic_Sky.Ultra_Dynamic_Sky_C"}){Obj*k=softGet(p);if(!k)continue;struct{Obj*w,*k,*r;}a{ctx(),k,nullptr};if(!fFindActor.call(lib,&a)||!a.r)continue;void*q=findUp(cls(a.r),L"Sun",false);if(!q)continue;Obj*s=*(Obj**)((uint8_t*)a.r+P->sdk->fproperty->get_offset((UEVR_FPropertyHandle)q));if(!s||!readable(s,16)||atSlot(*(int*)((uint8_t*)s+0xc))!=s||!isA(s,cSunL.get()))continue;V3 d=rot(getWT(s).r,{1,0,0});if(!finite(d)||d.z>-.05f)return 0;return wrapPi(std::atan2(-d.y,-d.x)+140*DEG);}return 0;}
// The picture dips to black for a moment while you change places. Set by hand every frame, because the engine's own fades stand still in the pause menu
inline Fn fFadeSet{&cPCM,L"SetManualCameraFade"},fFadeOff{&cPCM,L"StopCameraFade"};inline Prop pFading{&cPCM,L"bEnableFading",0};
struct Dip{float a=0,go=0,rate=8;bool mine=false;Ref cam;double since=0;
  void to(float g_,float secs){go=g_;rate=1/std::max(secs,.01f);}bool dark()const{return a>=1;}
  void step(Obj*pc,float dt,double t){Obj*c=pc?pPCM.get<Obj*>(pc):nullptr;if(a==0&&go==0){since=t;if(!mine)return;}
    if(a>0&&t-since>6){go=0;rate=4;}/* never leave anyone in the dark */float m=dt*rate;a=go>a?std::min(go,a+m):std::max(go,a-m);
    if(mine&&(!cam.ok()||cam.o!=c)){if(cam.ok())fFadeOff.call(cam.o,nullptr);mine=false;}if(!c)return;if(!mine){if(pFading.b(c)){return;}/* the game is fading itself */mine=true;cam=Ref(c);}
    if(a==0&&go==0){fFadeOff.call(cam.o,nullptr);mine=false;return;}struct{float v;float c[4];bool s;uint8_t pad[3];}q{a,{0,0,0,1},false,{}};static_assert(offsetof(decltype(q),s)==20);fFadeSet.call(cam.o,&q);}}dip;
