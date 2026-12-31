// The engine side of scenefile.hpp: fetches the game's models while you play, builds the place hidden and in small steps, and puts it round you when a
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
V3 clearSky(V3 p){Obj*ig=ctx();for(int i=0;i<6;i++){Hit h{};if(!ig||!sphere(ig,p+V3{0,0,2500},p-V3{0,0,2500},1300,&ig,1,h))break;p.z+=9000/big;}return p;}
// ---- which place. The Workshop saves them in workshop\scenes; without one there is the camp the mod comes with. The main menu may have its own
inline const char kCampText[]=
#include "camp_default.inc"
;
struct Places{struct One{const wchar_t*file;scn::Place p;uint64_t stamp=1;int serial=0;};One one[2]={{L"menus.place"},{L"main.place"}};double looked[2]={-9,-9};
  static uint64_t stampOf(const std::wstring&f){WIN32_FILE_ATTRIBUTE_DATA a;if(!GetFileAttributesExW(f.c_str(),GetFileExInfoStandard,&a))return 0;uint64_t v=0;memcpy(&v,&a.ftLastWriteTime,8);return v|1ull<<63;}
  // the file, or what stands in for it. Looks at the disk once a second at most
  const One& get(bool main,double t){auto look=[&](int i){auto&o=one[i];if(t-looked[i]<1)return;looked[i]=t;std::wstring f=wsDir(L"scenes")+o.file;uint64_t s=stampOf(f);if(s==o.stamp)return;int bad=0;scn::Place q;if(s){if(!scn::load(_wfopen(f.c_str(),L"rb"),q,&bad)){log("scene: %ls could not be read, keeping what was there",o.file);if(o.serial){o.stamp=s;return;}s=0;}else log("scene: %ls, %d things, %d plants, %d lights%s",o.file,(int)q.items.size(),q.plants(),(int)q.lamps.size(),bad?", some lines left out":"");}
      if(!s&&!i)scn::read(kCampText,sizeof kCampText-1,q);o.stamp=s;o.p=std::move(q);static int n=0;o.serial=++n;};
    look(0);if(main){look(1);if(one[1].stamp>>63)return one[1];}return one[0];}}places;

struct Site{enum{Models,Pieces,Beds,Done,Bad};struct Piece{Ref c;scn::Item item;scn::Put at;bool there=false;};struct Lamp{Ref c;scn::Lamp l;};
  Obj*host=nullptr;Ref hostR;int phase=Models,ix=0,bed=0,serial=0,grown=0;scn::Place src;std::vector<std::string> model;std::vector<int> which;std::vector<Ref> mesh;std::vector<char> have;std::map<std::string,Ref> look;std::vector<Piece> all;std::vector<Ref> beds;std::vector<Lamp> lamps;bool shown=false,pulled=false;V3 at;float yaw=0,k=1,ws=1;double began=0;
  bool ready()const{return phase==Done;}bool usable()const{return phase>=Pieces&&phase<=Done&&ix>0;}   // usable: the first pieces stand, the rest may still be on its way
  void drop(){if(hostR.ok()){auto kill=[&](Ref&r){if(r.ok())destroy(host,r.o);};for(auto&p:all)kill(p.c);for(auto&g_:beds)kill(g_);for(auto&l:lamps)kill(l.c);}*this=Site{};}
  static std::wstring wideOf(const std::string&s){return{s.begin(),s.end()};}
  static void place(Obj*c,Q r,V3 p,V3 s){struct alignas(16){FTransform t;bool sweep;uint8_t pad[3];Hit h;bool tele;uint8_t pad2[3];}q{};q.t.r=r;q.t.t=p;q.t.s=s;q.t=outF(q.t);q.tele=true;fSetWT.call(c,&q);}
  void set(Obj*c,const scn::Put&t){Q y=yawQ(yaw);place(c,norm(y*t.r),at+rot(y,t.p*ws),t.s*ws);}
  Ref spawn(Class&kind,Obj*m,bool shadow){Obj*c=addComp(host,kind);if(!c)return{};Ref r(c);visNow.erase(c);show(c,false);if(m){struct{Obj*m;bool r;uint8_t pad[7];}a{m,false,{}};fSetSM.call(c,&a);bool1(fShadow,c,shadow);struct{uint8_t v;uint8_t pad[7];}nc{0,{}};fColl.call(c,&nc);}
    struct{uint8_t l=1,r=1,s=1;bool m=false;uint8_t pad[4]={};}d;fDetach.call(c,&d);return r;}   // it stays where it is put, whatever the player does
  void wear(Obj*c,const Ref&mat){if(!mat.ok())return;struct{int n;}n{0};fNumMat.call(c,&n);for(int i=0;i<std::clamp(n.n,1,8);i++){struct{int i;int pad;Obj*m;}b{i,0,mat.o};fSetMat.call(c,&b);}}
  static std::string lookKey(const scn::Item&i){return i.look+(i.tinted()?" "+std::to_string(i.tint.x)+" "+std::to_string(i.tint.y)+" "+std::to_string(i.tint.z):"");}
  void put(Piece&p,bool on){if(!p.there||!p.c.ok())return;p.at=scn::placed(p.item,k);set(p.c.o,p.at);show(p.c.o,on);}
  bool add(int i){Piece p;p.item=src.items[i];int m=which[i];if(have[m]){p.c=spawn(cSMC,mesh[m].o,p.item.flags&scn::Shadow);if(p.c.ok()){p.there=true;if(!p.item.look.empty())wear(p.c.o,look[lookKey(p.item)]);}}all.push_back(p);if(p.there&&shown)put(all.back(),true);return p.there;}
  void lamp(const scn::Lamp&l){Ref r=spawn(cPoint,nullptr,false);if(!r.ok())return;struct{uint8_t v;uint8_t pad[7];}m{2,{}};fMobil.call(r.o,&m);bool1(fLightS,r.o,false);struct{float r;}q{l.reach*big};fLightR.call(r.o,&q);struct{float c[4];bool srgb;uint8_t pad[3];}c{{l.colour.x,l.colour.y,l.colour.z,1},true,{}};fLightC.call(r.o,&c);struct{float v;}a{l.power*big*big};fLightI.call(r.o,&a);lamps.push_back({r,l});if(shown)putLamp(lamps.back(),true);}
  void putLamp(Lamp&l,bool on){if(!l.c.ok())return;V3 a=l.l.p;a.x*=k;a.y*=k;set(l.c.o,{Q{},a});show(l.c.o,on);}
  void putBed(Ref&g_,bool on){if(g_.ok()){set(g_.o,{Q{},{},{k,k,1}});show(g_.o,on);}}
  // one small piece of work. Returns false when there is nothing left to do, or nothing to do yet
  bool step(double t){if(phase==Pieces||phase==Beds)/* the engine clears away what nothing uses yet: never hand it something that is gone */for(size_t m=0;m<mesh.size();m++)if(have[m]&&!mesh[m].ok()){std::wstring p=wideOf(model[m]);Obj*o=fetch.get(p.c_str(),t);if(!o){if(!fetch.gone(p.c_str()))return false;have[m]=0;}else mesh[m]=Ref(o);}
   switch(phase){
    case Models:{if(!began){began=t;std::map<std::string,int> n;auto id=[&](const std::string&s){auto i=n.find(s);if(i!=n.end())return i->second;int k_=(int)model.size();n[s]=k_;model.push_back(s);return k_;};for(auto&i:src.items){which.push_back(id(i.model));if(!i.look.empty())look[lookKey(i)];}for(auto&b:src.beds)id(b.model);mesh.resize(model.size());have.assign(model.size(),0);}
      bool all_=true;for(size_t m=0;m<model.size();m++){if(have[m])continue;std::wstring p=wideOf(model[m]);if(Obj*o=fetch.get(p.c_str(),t)){if(nameOf(cls(o))!="StaticMesh"){fetch.e[p].st=3;continue;}mesh[m]=Ref(o);have[m]=1;}else if(!fetch.gone(p.c_str()))all_=false;}
      for(auto&i:src.items){if(i.look.empty())continue;Ref&r=look[lookKey(i)];if(r.ok())continue;std::wstring p=wideOf(i.look);if(Obj*o=fetch.get(p.c_str(),t)){r=Ref(o);if(i.tinted())if(Obj*g_=newMID(o)){static FName base=name(L"Base");struct{FName n;float c[4];}q{base,{i.tint.x,i.tint.y,i.tint.z,1}};fVecP.call(g_,&q);r=Ref(g_);}}else if(!fetch.gone(p.c_str()))all_=false;}
      if(!all_)return false;int ground=0,stand=0,any=0;for(size_t i=0;i<src.items.size();i++){bool g_=src.items[i].flags&scn::Land;ground+=g_;stand+=g_&&have[which[i]];any+=have[which[i]]!=0;}if(!any||(ground&&!stand)){log("scene: nothing to stand on, menus stay in the world");phase=Bad;return false;}all.reserve(src.items.size());phase=Pieces;return true;}
    case Pieces:{if(ix<(int)src.items.size()){add(ix++);return true;}for(auto&l:src.lamps)lamp(l);ix=0;bed=0;phase=Beds;return true;}
    case Beds:{if(bed<(int)src.beds.size()){auto&b=src.beds[bed];if((int)beds.size()<=bed){int m=-1;for(size_t i=0;i<model.size();i++)if(model[i]==b.model)m=(int)i;beds.push_back(m>=0&&have[m]?spawn(cISM,mesh[m].o,false):Ref{});if(shown)putBed(beds.back(),true);}
        Ref&g_=beds[bed];if(!g_.ok()||ix>=(int)b.v.size()){bed++;ix=0;return true;}for(int n=0;n<18&&ix<(int)b.v.size();n++,ix++){auto&q=b.v[ix];struct alignas(16){FTransform t;int r;int pad[3];}a{};a.t.r=yawQ(q.yaw*DEG);a.t.t=q.p;a.t.s={q.s,q.s,q.s};fAddInst.call(g_.o,&a);grown++;}return true;}
      phase=Done;ix=1;int c=0;for(auto&p:all)c+=p.there;log("camp: %d of %d pieces and %d plants, ready after %.1f s",c,(int)all.size(),grown,t-began);return false;}}
    return false;}
  // bring it all round the eye. eye: where your head is, in the world. up: how high that is over the floor
  void open(V3 eye,float up,float yaw_,float k_,float ws_){at=eye-V3{0,0,up*ws_};yaw=yaw_;k=k_;ws=ws_;shown=true;pulled=false;lay();}
  void lay(){for(auto&p:all)put(p,true);for(auto&g_:beds)putBed(g_,true);for(auto&l:lamps)putLamp(l,true);}
  void close(){if(!shown)return;shown=false;for(auto&p:all)if(p.c.ok())show(p.c.o,false);for(auto&g_:beds)if(g_.ok())show(g_.o,false);for(auto&l:lamps)if(l.c.ok())show(l.c.o,false);}
  void live(double t){if(!shown)return;if(!pulled)for(auto&g0:all){if(!g0.there||!g0.c.ok()||g0.item.life!=scn::Still)continue;if(len(getWT(g0.c.o).p-(at+rot(yawQ(yaw),g0.at.p*ws)))>1){pulled=true;log("camp: the player carries it along, setting it back every frame");}break;}if(pulled)lay();
    for(size_t i=0;i<all.size();i++){auto&p=all[i];if(p.there&&p.item.life!=scn::Still&&p.c.ok())set(p.c.o,scn::stirred(p.at,scn::stir(p.item.life,(int)i,t)));}
    for(auto&l:lamps)if(l.l.flicker&&l.c.ok()){struct{float v;}a{l.l.power*big*big*(.72f+.56f*scn::flicker(t))};fLightI.call(l.c.o,&a);}}
  // whoever carries it: a new player, a new level or the main menu means a new camp, and so does a scene saved in the Workshop. That one changes round you while you stand in it
  void on(Obj*h,bool main,double t){const auto&w=places.get(main,t);if(h==host&&(hostR.ok()||!h)&&serial==w.serial)return;const bool same=h==host&&h&&hostR.ok(),was=same&&shown;V3 a=at;float y=yaw,k_=k,s=ws;drop();if(h){host=h;hostR=Ref(h);src=w.p;serial=w.serial;if(was){at=a;yaw=y;k=k_;ws=s;shown=true;}}}
}site;
// The way the light falls: the camp turns so that the game's sun is behind you, over your left shoulder. At night the fire does the work
float sunYaw(){Obj*lib=cdo(cGS);if(!lib||!ctx())return 0;for(auto*p:{L"/Game/UltraDynamicSky/Blueprints/Ultra_Dynamic_Sky.Ultra_Dynamic_Sky_C",L"/Game/UltraDynamicSkyAbove/Blueprints/Ultra_Dynamic_Sky.Ultra_Dynamic_Sky_C"}){Obj*k=softGet(p);if(!k)continue;struct{Obj*w,*k,*r;}a{ctx(),k,nullptr};if(!fFindActor.call(lib,&a)||!a.r)continue;void*q=findUp(cls(a.r),L"Sun",false);if(!q)continue;Obj*s=*(Obj**)((uint8_t*)a.r+P->sdk->fproperty->get_offset((UEVR_FPropertyHandle)q));if(!s||!readable(s,16)||atSlot(*(int*)((uint8_t*)s+0xc))!=s||!isA(s,cSunL.get()))continue;V3 d=rot(getWT(s).r,{1,0,0});if(!finite(d)||d.z>-.05f)return 0;return wrapPi(std::atan2(-d.y,-d.x)+140*DEG);}return 0;}
// The main menu's level is empty: no sky and no sun, so a camp there is pitch dark. The game's own sky is brought in, as its levels have it. If that
// does not come, a plain sun, a softer light from the other side and the engine's own blue sky do
inline Class cSunA{L"Class /Script/Engine.DirectionalLight"},cAir{L"Class /Script/Engine.SkyAtmosphereComponent"};inline Fn fSpawn{&cGS,L"BeginDeferredActorSpawnFromClass"},fSpawnEnd{&cGS,L"FinishSpawningActor"},fAirSun{&cSunL,L"SetAtmosphereSunLight"},fKillA{&cActor,L"K2_DestroyActor"};
struct Sky{enum{New,Coming,Trying,Own,Plain,NotNeeded};int st=New;Obj*host=nullptr;Ref hostR,actor,lamp[2],air;double at=0;float hour=-2;/* the game's own version of the sky first, the bought one it is made from after it */static constexpr const wchar_t*kSky[]={L"/Game/UltraDynamicSky/Blueprints/Ultra_Dynamic_Sky_Child.Ultra_Dynamic_Sky_Child_C",L"/Game/UltraDynamicSky/Blueprints/Ultra_Dynamic_Sky.Ultra_Dynamic_Sky_C"};int kind=0;
  static float* number(Obj*o,std::initializer_list<const wchar_t*> n){for(auto*x:n)if(void*p=findUp(cls(o),x,false)){int k=P->sdk->fproperty->get_offset((UEVR_FPropertyHandle)p);if(k>0&&readable((uint8_t*)o+k,4))return(float*)((uint8_t*)o+k);}return nullptr;}
  static Obj* sunOf(Obj*a){void*q=a?findUp(cls(a),L"Sun",false):nullptr;if(!q)return nullptr;Obj*s=*(Obj**)((uint8_t*)a+P->sdk->fproperty->get_offset((UEVR_FPropertyHandle)q));return s&&readable(s,16)&&atSlot(*(int*)((uint8_t*)s+0xc))==s&&isA(s,cSunL.get())?s:nullptr;}
  // without a choice of yours it is late morning, whatever it would have been
  static float dayHour(Obj*a){float*v=number(a,{L"Time of Day",L"Time Of Day",L"TimeOfDay"});return v&&*v>=800&&*v<=1600?-1:10.5f;}
  // every setting of a sky, as text, to compare the one in the main menu with the one in the game
  static void write(Obj*a,const wchar_t*file){auto*F=P->sdk->ffield;auto*C=P->sdk->ffield_class;if(!F||!C||!a||!alive_(a))return;FILE*f=_wfopen((wsDir(L"game")+file).c_str(),L"w");if(!f)return;fprintf(f,"%s\n",nameOf(cls(a)).c_str());Obj*k=cls(a);for(int d=0;k&&d<8;d++){std::string kn=nameOf(k);if(kn=="Actor"||kn=="Object")break;fprintf(f,"\n[%s]\n",kn.c_str());int n=0;for(auto p=P->sdk->ustruct->get_child_properties((UEVR_UStructHandle)k);p&&n<900;p=F->get_next(p),n++){auto*fn=(FName*)F->get_fname(p);auto*ty=(FName*)C->get_fname(F->get_class(p));if(!fn||!ty)continue;std::string t=str(*ty);int o=P->sdk->fproperty->get_offset((UEVR_FPropertyHandle)p);uint8_t*v=(uint8_t*)a+o;if(o<=0||!readable(v,16))continue;fprintf(f,"%s = ",str(*fn).c_str());
      if(t=="FloatProperty")fprintf(f,"%.5g",*(float*)v);else if(t=="IntProperty")fprintf(f,"%d",*(int*)v);else if(t=="ByteProperty"||t=="EnumProperty")fprintf(f,"%d",*v);else if(t=="BoolProperty")fprintf(f,"%s",P->sdk->fboolproperty->get_value_from_object((UEVR_FBoolPropertyHandle)p,a)?"true":"false");else if(t=="ObjectProperty"){Obj*q=*(Obj**)v;fprintf(f,"%s",q&&readable(q,16)&&atSlot(*(int*)((uint8_t*)q+0xc))==q?(nameOf(cls(q))+" "+nameOf(q)).c_str():"-");}else if(t=="StructProperty"){float*q=(float*)v;fprintf(f,"(%.5g %.5g %.5g %.5g)",q[0],q[1],q[2],q[3]);}else fprintf(f,"<%s>",t.c_str());fputc('\n',f);}
      k=(Obj*)P->sdk->ustruct->get_super_struct((UEVR_UStructHandle)k);}fclose(f);}
  static bool alive_(Obj*o){return readable(o,16)&&atSlot(*(int*)((uint8_t*)o+0xc))==o;}
  static void compare(){static bool done=false;if(done)return;done=true;Obj*lib=cdo(cGS);for(auto*p:{L"/Game/UltraDynamicSky/Blueprints/Ultra_Dynamic_Sky.Ultra_Dynamic_Sky_C",L"/Game/UltraDynamicSkyAbove/Blueprints/Ultra_Dynamic_Sky.Ultra_Dynamic_Sky_C"}){Obj*k=softGet(p);if(!k||!lib)continue;struct{Obj*w,*k,*r;}a{ctx(),k,nullptr};if(fFindActor.call(lib,&a)&&a.r){log("sky: the game has %s here",nameOf(cls(a.r)).c_str());write(a.r,L"sky_game.txt");return;}}log("sky: none of the two found here");}
  void setHour(Obj*a,float h){if(h<0)return;if(float*v=number(a,{L"Time of Day",L"Time Of Day",L"TimeOfDay"})){float was=*v;*v=h*100;/* it counts to 2400 */if(st==Coming)log("sky: %.0f becomes %.0f",was,*v);}}
  void clear(){if(actor.ok())fKillA.call(actor.o,nullptr);if(hostR.ok())for(Ref*r:{&lamp[0],&lamp[1],&air})if(r->ok())destroy(host,r->o);*this=Sky{};}
  void plain(){V3 way[2]={{std::cos(40*DEG)*.79f,std::sin(40*DEG)*.79f,-.61f},{-.6f,-.55f,-.58f}};for(int i=0;i<2;i++){Obj*c=addComp(host,cSunL);if(!c)continue;lamp[i]=Ref(c);struct{uint8_t v;uint8_t pad[7];}m{2,{}};fMobil.call(c,&m);bool1(fLightS,c,i==0);struct{float v;}a{i?1.6f:6.f};fLightI.call(c,&a);struct{float c[4];bool srgb;uint8_t pad[3];}q{{i?.55f:1,i?.72f:.90f,i?1:.74f,1},true,{}};fLightC.call(c,&q);if(!i)bool1(fAirSun,c,true);
      struct{uint8_t l=1,r=1,s=1;bool m=false;uint8_t pad[4]={};}d;fDetach.call(c,&d);Site::place(c,basisXZ(unit(way[i]),{0,0,1}),{},{1,1,1});}
    if(Obj*c=addComp(host,cAir))air=Ref(c);st=Plain;log("sky: a plain sun%s",air.ok()?" and the engine's sky":"");}
  // true once there is light, or nothing more to wait for
  bool step(double t,Obj*h,float want){if(h!=host||!hostR.ok()){clear();if(!h)return false;host=h;hostR=Ref(h);at=t;}
    switch(st){case New:{Obj*lib=cdo(cGS);bool lit=false;for(Obj*k:{cSunA.get(),softGet(kSky[1])}){struct{Obj*w,*k,*r;}a{ctx(),k,nullptr};if(k&&lib&&fFindActor.call(lib,&a)&&a.r)lit=true;}if(lit){st=NotNeeded;return true;}st=Coming;}[[fallthrough]];
      case Coming:{Obj*k=fetch.get(kSky[kind],t);if(!k){if(fetch.gone(kSky[kind])&&kind<1){kind++;return false;}if(fetch.gone(kSky[kind])||t-at>5)plain();return st==Plain;}Obj*lib=cdo(cGS);struct alignas(16){Obj*w,*k;FTransform t;uint8_t how;uint8_t pad[7];Obj*own,*r;}a{};static_assert(offsetof(decltype(a),t)==16&&offsetof(decltype(a),own)==72);a.w=ctx();a.k=k;a.t.r=Q{};a.t.s={1,1,1};a.how=1;
        if(!lib||!fSpawn.call(lib,&a)||!a.r){log("sky: the game's own would not come");plain();return true;}if(want<0)want=dayHour(a.r);setHour(a.r,want);hour=want;struct alignas(16){Obj*a;uint64_t pad;FTransform t;Obj*r;}b{};b.a=a.r;b.t=a.t;fSpawnEnd.call(lib,&b);actor=Ref(a.r);st=Trying;at=t;return false;}
      case Trying:if(t-at<.35)return false;if(actor.ok()&&sunOf(actor.o)){st=Own;{log("sky: %s, in the main menu",nameOf(cls(actor.o)).c_str());write(actor.o,L"sky_menu.txt");}}else{log("sky: the game's own came without a sun");if(actor.ok())fKillA.call(actor.o,nullptr);actor=Ref{};plain();}return true;
      case Own:if(want>=0&&want!=hour&&actor.ok()){hour=want;setHour(actor.o,want);callInst(actor.o,L"Update Sky",nullptr);}return true;}
    return true;}
}sky;
// The picture dips to black for a moment while you change places. Set by hand every frame, because the engine's own fades stand still in the pause menu
inline Fn fFadeSet{&cPCM,L"SetManualCameraFade"},fFadeOff{&cPCM,L"StopCameraFade"};inline Prop pFading{&cPCM,L"bEnableFading",0};
struct Dip{float a=0,go=0,rate=8;bool mine=false;Ref cam;double since=0;
  void to(float g_,float secs){go=g_;rate=1/std::max(secs,.01f);}bool dark()const{return a>=1;}
  void step(Obj*pc,float dt,double t){Obj*c=pc?pPCM.get<Obj*>(pc):nullptr;if(a==0&&go==0){since=t;if(!mine)return;}
    if(a>0&&t-since>6){go=0;rate=4;}/* never leave anyone in the dark */float m=dt*rate;a=go>a?std::min(go,a+m):std::max(go,a-m);
    if(mine&&(!cam.ok()||cam.o!=c)){if(cam.ok())fFadeOff.call(cam.o,nullptr);mine=false;}if(!c)return;if(!mine){if(pFading.b(c)){return;}/* the game is fading itself */mine=true;cam=Ref(c);}
    if(a==0&&go==0){fFadeOff.call(cam.o,nullptr);mine=false;return;}struct{float v;float c[4];bool s;uint8_t pad[3];}q{a,{0,0,0,1},false,{}};static_assert(offsetof(decltype(q),s)==20);fFadeSet.call(cam.o,&q);}}dip;
