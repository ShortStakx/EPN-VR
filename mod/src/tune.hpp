// Performance: the engine settings the mod asks for, chosen by graphics card, and the steps the pilot (perf.hpp) moves between.
// Every name here was found registered in the game's exe, none of them marked cheat or read-only. A value is written only when it differs, two per frame at most:
// sending all of them at every new life was a 40-66 ms stall.
void say(const std::string&a,const std::string&b,double until,float bar);
struct Want{const wchar_t*n;float v;char how;};   // '=' exactly, '<' never above, '>' never below what the game had
struct Tuner{struct Cv{UEVR_IConsoleVariableHandle h=nullptr;float was=0,now_=0,goal=0;bool on=false,sent=false;};std::map<std::wstring,Cv> c;std::vector<std::wstring> order;size_t chk=0;int missing=0;
  float read(Cv&v){return v.h?P->sdk->console->variable_get_float(v.h):v.now_;}
  void open(const wchar_t*n,Cv&v){auto*k=P->sdk->console;auto m=k&&k->find_variable&&P->sdk->functions->get_console_manager?P->sdk->functions->get_console_manager():nullptr;if(m)v.h=k->find_variable(m,n);if(v.h)v.was=v.now_=k->variable_get_float(v.h);else if(m){missing++;log("performance: %ls is not a console variable here, sent as a command instead",n);}}
  void write(const std::wstring&n,Cv&v,float x){wchar_t b[128];if(v.h){swprintf(b,128,L"%.6g",x);P->sdk->console->variable_set_ex(v.h,b,0x09000000);}/* the console's own rank, so the game's menus do not undo it */else{swprintf(b,128,L"%ls %.6g",n.c_str(),x);exec(b);}v.now_=x;v.sent=true;}
  void want(const std::vector<Want>&l){for(auto&x:c)x.second.on=false;for(auto&w:l){auto i=c.find(w.n);if(i==c.end()){i=c.emplace(w.n,Cv{}).first;open(w.n,i->second);order.push_back(w.n);}Cv&v=i->second;v.on=true;v.goal=w.how=='<'&&v.h?std::min(v.was,w.v):w.how=='>'&&v.h?std::max(v.was,w.v):w.v;}
    for(auto&x:c)if(!x.second.on)x.second.goal=x.second.h?x.second.was:x.second.now_;}
  bool same(Cv&v){float r=read(v);return (v.h||v.sent||!v.on)&&std::fabs(r-v.goal)<=1e-3f*std::max(1.f,std::fabs(v.goal))&&!(std::fabs(v.goal)<.01f&&std::fabs(r-v.goal)>1e-6f);}
  void step(int most=2){size_t n=order.size();for(size_t i=0;i<n&&most>0;i++){chk=(chk+1)%n;auto&v=c[order[chk]];if(!same(v)){write(order[chk],v,v.goal);most--;}}}
  void now(const wchar_t*n){auto i=c.find(n);if(i!=c.end()&&!same(i->second))write(i->first,i->second,i->second.goal);}
}tuner;
Tier tier=Tier::Mid;bool tuneOpen=false,dlssOk=false,dlssOff=false;float gameScale=0;
int presetNow(){int p=(int)cfg.perf_preset;return p>=0?p:tier==Tier::Low?2:tier==Tier::Mid?1:-1;}   // -1: a strong card, only what nobody can see
void addPreset(std::vector<Want>&w,int p){auto add=[&](std::initializer_list<Want>l){w.insert(w.end(),l);};
  if(p==0)return;
  add({{L"r.SkyAtmosphere.AerialPerspectiveLUT.FastApplyOnOpaque",1,'>'},{L"r.BloomQuality",1,'<'},{L"r.TranslucencyLightingVolumeDim",24,'<'},{L"r.Shadow.MaxResolution",1024,'<'}});
  if(int pool=texturePool(probe.mb))add({{L"r.Streaming.LimitPoolSizeToVRAM",1,'='},{L"r.Streaming.PoolSize",(float)pool,'<'}});
  if(p<0)return;
  add({{L"r.VolumetricFog",0,'='},{L"r.DistanceFieldAO",0,'='},{L"r.LightShaftQuality",0,'='},{L"r.RefractionQuality",1,'<'},{L"r.CapsuleShadows",0,'='},{L"r.ContactShadows",0,'='},{L"r.TranslucencyVolumeBlur",0,'='},{L"r.SceneColorFormat",3,'<'},{L"r.SkyAtmosphere.FastSkyLUT",1,'>'},
    {L"r.VolumetricRenderTarget.Mode",3,'='},{L"r.PostProcessAAQuality",3,'<'},{L"r.Tonemapper.Quality",1,'<'},{L"r.TemporalAA.R11G11B10History",1,'>'},{L"r.VolumetricCloud.StepSizeOnZeroConservativeDensity",2,'>'},{L"r.VolumetricCloud.ViewRaySampleMaxCount",p>1?64.f:128.f,'<'},{L"r.VolumetricCloud.Shadow.ViewRaySampleMaxCount",p>1?16.f:32.f,'<'},{L"r.Shadow.MaxCSMResolution",p>1?512.f:1024.f,'<'},{L"r.Shadow.CSM.MaxCascades",2,'<'},{L"r.Shadow.DistanceScale",.7f,'<'},
    {L"foliage.DensityScale",p>1?.6f:.8f,'<'},{L"grass.densityScale",p>1?.5f:.7f,'<'},{L"fx.Niagara.QualityLevel",p>1?1.f:2.f,'<'}});
  if(p>1)add({{L"r.MaxAnisotropy",4,'<'},{L"r.DetailMode",0,'<'},{L"GLPerf.Clouds",0,'='},{L"r.Upscale.Quality",1,'<'},{L"grass.CullDistanceScale",.7f,'<'},{L"r.BloomQuality",0,'<'}});}
// The engine's own foveation (r.VRS.*) may silently do nothing here, so it has to prove itself: the card's time with and without it, taken in turns
struct EdgeTest{enum St{Wait,Run,Works,Dead}st=Wait;int n=0;double sum[2]={},from=-1;int cnt[2]={};bool on()const{return st==Works||(st==Run&&n/2%2);}
  bool look(const Look&l,double t){   // true when the setting changes
    if(st==Wait){if(from<0)from=t;if(t-from<12)return false;if(l.gpu<0){st=Dead;log("coarser edges: the card's time is not known here, so it cannot be checked. Left off");return true;}st=Run;n=0;return true;}
    if(st!=Run)return false;if(l.worst>.12)return false;bool was=on();if(n%2){sum[was]+=l.gpu;cnt[was]++;}n++;if(n<24)return on()!=was;
    double off=sum[0]/std::max(1,cnt[0]),with=sum[1]/std::max(1,cnt[1]);st=with<off*.98?Works:Dead;auto*e=P->sdk->functions->get_uengine?(uint8_t*)P->sdk->functions->get_uengine():nullptr;void*x=e&&readable(e+0xb08)?*(void**)(e+0xb08):nullptr;
    log("coarser edges: card %.2f ms without, %.2f ms with: %s. The engine %s a headset of its own",off,with,st==Works?"it works, kept on":"no gain, turned off",x?"sees":"does not see");return true;}}edge;
// ---- what costs what on THIS computer. Each thing in turn is switched and switched back, three times over, while you stand still. What saves something and is hardly
// seen stays that way; the rest is only written down
struct Bench{struct Try{const char*what;std::vector<Want> w;bool keep;};static const std::vector<Try>&all(){static const std::vector<Try> t={{"lighter clouds",{{L"r.VolumetricRenderTarget.Mode",3,'='}},true},{"lighter anti-aliasing",{{L"r.PostProcessAAQuality",3,'='}},true},{"plain tone curve",{{L"r.Tonemapper.Quality",1,'='}},true},
    {"simpler things far away",{{L"r.StaticMeshLODDistanceScale",2.2f,'='}},true},{"simpler people far away",{{L"r.SkeletalMeshLODRadiusScale",.5f,'='}},true},{"shorter sight",{{L"r.ViewDistanceScale",.55f,'='}},true},
    {"no clouds at all",{{L"r.VolumetricCloud",0,'='}},false},{"no picture effects",{{L"r.PostProcessing.DisableMaterials",1,'='}},false},{"no outlines",{{L"r.CustomDepth",0,'='}},false},{"no upscaling",{{L"r.TemporalAA.Upsampling",0,'='}},false},{"skin on the vertex side",{{L"r.SkinCache.Mode",0,'='}},false},{"no glass, smoke or sparks",{{L"r.SeparateTranslucency",0,'='},{L"r.EmitterSpawnRateScale",0,'='}},false},{"a quarter of the pixels",{{L"r.ScreenPercentage",50,'='}},false}};return t;}
  static constexpr int kLooks=4,kTurns=6;bool run=false;int i=0,turn=0,n=0;double sum[2]={},sec[2]={};int cnt[2]={};float saved[16]={};
  bool on()const{return turn%2;}int parts()const{return (int)all().size();}float done()const{return (i+turn/(float)kTurns)/parts();}
  void begin(){run=true;i=turn=n=0;sum[0]=sum[1]=0;cnt[0]=cnt[1]=0;log("test: what costs what on this computer, %d things",parts());}
  void wants(std::vector<Want>&w){auto put=[&](const Try&t){for(auto&x:t.w){for(auto&y:w)if(!wcscmp(y.n,x.n)){y=x;goto next;}w.push_back(x);next:;}};if(run){if(on())put(all()[i]);return;}for(int k=0;k<parts();k++)if(all()[k].keep&&((int)cfg.perf_found>>k&1))put(all()[k]);}
  bool look(const Look&l,double ms){   // true when a setting changes
    if(l.worst>.15)return false;if(++n>2){sum[on()]+=ms;cnt[on()]++;}if(n<kLooks+2)return false;n=0;if(++turn<kTurns)return true;
    const double a=sum[0]/std::max(1,cnt[0]),b=sum[1]/std::max(1,cnt[1]);saved[i]=(float)(a>0?1-b/a:0);log("test: %-26s %.1f ms becomes %.1f, %+.0f %%",all()[i].what,a,b,-100*saved[i]);turn=0;sum[0]=sum[1]=0;cnt[0]=cnt[1]=0;if(++i<parts())return true;
    run=false;int m=0;for(int k=0;k<parts();k++)if(all()[k].keep&&saved[k]>.025f)m|=1<<k;cfg.perf_found=(float)(m|1<<15);cfg.perf_test=0;cfgDirty=true;std::string s;for(int k=0;k<parts();k++)if(m>>k&1)s+=std::string(s.empty()?"":", ")+all()[k].what;log("test: done. Kept: %s",s.empty()?"nothing, none of it was worth it":s.c_str());return true;}}bench;
void tuneWants(){if(cfg.enabled<=0){tuner.want({});return;}   // mod off: everything goes back to the values the game had
  const Rung now_=pilot.r.empty()?Rung{100,0,1}:pilot.r[pilot.at];std::vector<Want> w;const bool ada=cfg.adaptive_res>0;const int p=presetNow();auto add=[&](std::initializer_list<Want>l){w.insert(w.end(),l);};
  // the buffers keep their largest size and only the used part changes, so a step costs no re-allocation
  if(ada)add({{L"r.SceneRenderTargetResizeMethodForceOverride",1,'='},{L"r.SceneRenderTargetResizeMethod",2,'='},{L"r.ScreenPercentage",now_.scale,'='}});
  addPreset(w,p);static float lens=.58f;static bool lensTold=false;if(P->vr->get_ue_projection_matrix){UEVR_Matrix4x4f m{};P->vr->get_ue_projection_matrix(0,&m);if(m.m[0][0]>.2f&&m.m[1][1]>.2f&&std::isfinite(m.m[0][0]+m.m[1][1]))lens=lensShare(m.m[0][0],m.m[1][1]);}
  const Detail d=detailFor(tier,p,now_.cuts,pilot.cpuLevel,cfg.lod_boost,lens);if(!lensTold&&g.active){lensTold=true;log("detail: through this headset things count as %.0f %% of their size on a flat screen, put right. Models %.2f, plants %.2f, people %.2f, sight %.2f",lens*100,d.mesh,d.plants,d.people,d.reach);}
  add({{L"r.StaticMeshLODDistanceScale",d.mesh,'='},{L"foliage.LODDistanceScale",d.plants,'='},{L"r.SkeletalMeshLODRadiusScale",d.people,'<'},{L"r.ViewDistanceScale",d.reach,'='},{L"foliage.DitheredLOD",1,'>'}});
  if(cfg.culling>0)add({{L"r.AllowOcclusionQueries",1,'='},{L"r.Shadow.RadiusThreshold",.05f,'>'},{L"r.MinScreenRadiusForLights",.06f,'>'},{L"r.MinScreenRadiusForCSMDepth",.02f,'>'},{L"foliage.MinimumScreenSize",d.tiny,'>'},{L"r.LightMaxDrawDistanceScale",.8f,'<'}});
  if(pilot.cpuLevel>0)add({{L"vr.RoundRobinOcclusion",1,'='}});if(pilot.cpuLevel>1||p>1)add({{L"a.URO.Enable",1,'='}});if(pilot.cpuLevel>2)add({{L"grass.CullDistanceScale",.6f,'<'},{L"fx.Niagara.QualityLevel",0,'<'}});
  if(now_.cuts&CutGlass)add({{L"r.SeparateTranslucencyScreenPercentage",50,'<'}});if(now_.cuts&CutSparks)add({{L"r.EmitterSpawnRateScale",.5f,'<'},{L"r.ParticleLightQuality",0,'='}});if(now_.cuts&CutClouds&&p>0&&p<2)add({{L"GLPerf.Clouds",0,'='}});
  if(cfg.foveated>0&&probe.vrs>1)add({{L"r.VRS.Enable",1,'='},{L"r.VRS.EnableImage",1,'='},{L"vr.VRS.HMDFixedFoveationLevel",edge.st==EdgeTest::Run?(edge.on()?3.f:0.f):edge.on()&&(now_.cuts&CutEdges)?2.f:0.f,'='}});
  if((int)cfg.upscaler>0)add({{L"r.TemporalAA.Upsampling",p>1&&(int)cfg.upscaler<2?0.f:1.f,'='}});/* on a light card everything after the anti-aliasing stays at the small size too */if((int)cfg.upscaler==2&&dlssOk&&!dlssOff)add({{L"r.TemporalAA.Upscaler",1,'='},{L"r.NGX.DLSS.Quality.Auto",1,'='},{L"r.NGX.DLSS.Enable",1,'='}});else add({{L"r.TemporalAA.Upscaler",0,'='},{L"r.NGX.DLSS.Enable",0,'='}});/* said outright: left alone, the engine keeps it running */
  bench.wants(w);tuner.want(w);tuner.now(L"r.ScreenPercentage");}
bool askDlss(){static Class k{L"Class /Script/DLSSBlueprint.DLSSLibrary"};static Fn f{&k,L"IsDLSSSupported"};auto*c=k.get();if(!c||!f.get())return false;struct{bool r;uint8_t pad[7];}a{};f.call(P->sdk->uclass->get_class_default_object((UEVR_UClassHandle)c),&a);return a.r;}
// UEVR reads its config.txt right after its plugins start, so the size of the eye buffers can still be chosen here. It cannot be changed safely later
void fitEyes(){probe.open(P->renderer&&P->renderer->renderer_type==1?P->renderer->device:nullptr);tier=tierOf(probe.name,probe.mb);log("graphics: %s, %d MB, variable rate shading tier %d, treated as a %s card",probe.name.empty()?"unknown":probe.name.c_str(),probe.mb,probe.vrs,tierName(tier));
  if(!P->vr->is_openxr||!P->vr->is_openxr()||!P->vr->get_hmd_width)return;unsigned w=P->vr->get_hmd_width(),h=P->vr->get_hmd_height();if(w<800||h<800)return;float s=cfg.eye_res>0?cfg.eye_res/100:cfg.perf_preset<0?eyeScale(eyeBudget(tier,probe.name,probe.mb),w,h):0;log("headset asks for %u x %u per eye",w,h);if(s<=0)return;
  std::wstring p=dir+L"\\config.txt";std::string t;char b[4096];FILE*f=_wfopen(p.c_str(),L"rb");if(!f)return;while(size_t n=fread(b,1,sizeof b,f))t.append(b,n);fclose(f);if(t.size()<20)return;snprintf(b,sizeof b,"%.6f",s);std::string o=setKey(t,"OpenXR_ResolutionScale",b);if(o!=t){f=_wfopen(p.c_str(),L"wb");if(!f)return;fwrite(o.data(),1,o.size(),f);fclose(f);}log("eye buffers: %.0f %% of that, %.0f x %.0f",s*100,w*s,h*s);}
bool hzKnown=false;void findHz(){std::wstring p=dir+L"\\log.txt";FILE*f=_wfopen(p.c_str(),L"r");if(!f)return;char l[1024];float h=0;while(fgets(l,1024,f))if(float x=hzFromLog(l))h=x;fclose(f);if(h<=0)return;hzKnown=true;pilot.setHz(h,tier);
  log("headset runs at %.0f Hz, one refresh is %.1f ms, aiming for %.0f fps",h,1000/h,h/pilot.goal);if(h>100&&tier!=Tier::High)log("advice: set the headset to 72 or 80 Hz. At %.0f Hz a frame that is a little late drops you to %.0f fps, and there is no time left for this card",h,h/3);}
struct Sum{int n=0,late=0,looks=0,gpuN=0;double sec=0,worst=0,gpu=0,other=0,th[ThCount]={};int thN[ThCount]={};std::map<std::string,int> by;}sum;
void perfLine(double t){static double pv=0;static unsigned pt=0;if(pv<=0||t-pv>45){pv=t;pt=tickNo;sum=Sum{};return;}if(t-pv<30)return;auto av=[](double a,int n){return n?a/n:-1.;};int u=0,b=0;probe.memory(u,b);std::string who="unknown";int m=0;for(auto&x:sum.by)if(x.second>m)m=x.second,who=x.first;
  unsigned w=P->vr->get_hmd_width?P->vr->get_hmd_width():0,h=w?P->vr->get_hmd_height():0;float s=pilot.r.empty()||cfg.adaptive_res<=0?gameScale:pilot.r[pilot.at].scale;double sec=std::max(sum.sec,.001);char g_[160];if(probe.nv.ok&&sum.gpuN)snprintf(g_,160,"card %.0f %% busy, %.1f ms a frame, %d of %d MHz, %d degrees, held %x",probe.nv.load*100.,av(sum.gpu,sum.gpuN),probe.nv.clock.load(),probe.nv.maxClock.load(),probe.nv.hot.load(),probe.nv.why.load());else if(sum.gpuN)snprintf(g_,160,"card at most %.1f ms, others use %.0f %% of it",av(sum.gpu,sum.gpuN),100*av(sum.other,sum.gpuN));else snprintf(g_,160,"card time unknown");
  log("perf: %.0f fps, %.1f %% late, worst %.0f ms | %s | processor: game %.1f, render %.1f, submit %.1f ms | held back by %s | headset %.0f Hz%s, aim %.0f fps | eye %u x %u at %.0f %%, step %d of %d%s | %s, %d MB, %d of %d used | preset %s%d, distance step %d | mod %.2f ms, worst %.1f, %.1f queries",
    sum.n/sec,100.*sum.late/std::max(1,sum.n),sum.worst*1000,g_,av(sum.th[0],sum.thN[0]),av(sum.th[1],sum.thN[1]),av(sum.th[2],sum.thN[2]),who.c_str(),pilot.hz,hzKnown?"":" (a guess)",pilot.hz/pilot.goal,w,h,s,pilot.at+1,(int)pilot.r.size(),pilot.useless?", fewer pixels did not help":"",
    probe.name.c_str(),probe.mb,u,b,cfg.perf_preset<0?"automatic ":"",presetNow(),pilot.cpuLevel,(mTick.avg+mView.avg)/1000,(mTick.worst+mView.worst)/1000,queries/std::max(1.,(double)(tickNo-pt)));
  pv=t;pt=tickNo;queries=0;sum=Sum{};}
std::string S_(const char*f,double a,double b){char t[96];snprintf(t,96,f,a,b);return t;}
// once per tick, in the menu too
void tuneStep(double t){static double lt=0;double dt=t-lt;lt=t;probe.mark(ThGame);
  if(!tuneOpen){tuneOpen=true;probe.open(nullptr);tier=tierOf(probe.name,probe.mb);Tuner::Cv s,a;tuner.open(L"r.ScreenPercentage",s);tuner.open(L"r.TemporalAA.Upsampling",a);gameScale=s.h?s.now_:100;if(s.h)log("the game renders at %.0f %%, upscaling in the anti-aliasing %s",s.now_,a.now_>0?"on":"off");}
  static bool asked=false;if(!asked&&(int)cfg.upscaler==2){asked=true;dlssOk=askDlss();log("DLSS: %s",dlssOk?"supported, on":"not supported here, using the engine's own upscaling");}
  static double hzAt=-9;if(!hzKnown&&t-hzAt>5){static int n=0;hzAt=t;if(n++<24)findHz();}
  static LadderWant had{Tier::Mid,true,true,true,-1};static float key[7]={-9};LadderWant lw{tier,presetNow()>0||cfg.perf_preset<0,cfg.foveated>0&&probe.vrs>1&&edge.st!=EdgeTest::Dead,(int)cfg.upscaler==2&&dlssOk&&!dlssOff,(int)cfg.min_scale==70?tier==Tier::Low?50:tier==Tier::Mid?60:70:(int)cfg.min_scale};bool redo=false;if(!(lw==had)){had=lw;pilot.start(makeLadder(lw),tier);redo=true;}
  const float k[7]={cfg.enabled,cfg.perf_preset,cfg.culling,cfg.lod_boost,cfg.adaptive_res,cfg.upscaler,cfg.foveated};if(memcmp(k,key,sizeof k)){memcpy(key,k,sizeof k);redo=true;}
  static Obj*life=nullptr;static bool act=false;if(life!=g.pawn||act!=g.active){life=g.pawn;act=g.active;pilot.pause(3);}
  static Tally tally;const int cpu0=pilot.cpuLevel;if(dt>0&&dt<.5)tally.frame(dt,pilot.goalMs());else if(dt>0){tally=Tally{};pilot.pause(2);}
  if(tally.due()){Look l=tally.take();double th[ThCount];probe.sample(l.sec,l.frames,l.gpu,l.other,th);l.cpu=std::max(th[0],std::max(th[1],th[2]));
    sum.n+=l.frames;sum.late+=l.late;sum.sec+=l.sec;sum.worst=std::max(sum.worst,l.worst);if(l.gpu>=0){sum.gpu+=l.gpu;sum.other+=l.other;sum.gpuN++;}for(int i=0;i<ThCount;i++)if(th[i]>=0){sum.th[i]+=th[i];sum.thN[i]++;}
    if(!hzKnown&&l.frames/l.sec>pilot.hz*1.06&&pilot.hz<119)pilot.setHz(pilot.hz<79?80:pilot.hz<89?90:120,tier);
    if(cfg.perf_test>0&&!bench.run&&g.active&&cfg.enabled>0){bench.begin();redo=true;}if(bench.run&&!g.active){bench.run=false;redo=true;log("test: stopped");}
    if(bench.run){if(bench.look(l,l.gpu>=0?l.gpu:l.sec*1000/l.frames))redo=true;if(bench.run){char b[64];snprintf(b,64,"%.0f %%, STAND STILL",bench.done()*100);say("TESTING YOUR PC",b,t+1.2,bench.done());}else say("TEST DONE","",t+4,0);}
    const bool proving=!bench.run&&lw.edges&&g.active&&edge.st<EdgeTest::Works;if(proving){if(edge.st==EdgeTest::Run||t-edge.from>10)for(int i=0;i<(int)pilot.r.size();i++)if(pilot.r[i].cuts&CutEdges)pilot.at=i;if(edge.look(l,t))redo=true;}   // it only fits the full picture, so the test runs there
    else if(!bench.run&&cfg.adaptive_res>0&&cfg.enabled>0){int from=pilot.at;if(pilot.look(l)){redo=true;static int told=0;if(told<80){told++;log("quality step %d -> %d of %d: %.0f %%, %s",from+1,pilot.at+1,(int)pilot.r.size(),pilot.r[pilot.at].scale,l.gpu>=0?S_("card %.1f ms of %.1f",l.gpu,pilot.budget(l)).c_str():S_("%.0f of %.0f frames late",l.late,l.frames).c_str());}}
      if(pilot.settled){pilot.settled=false;log("aiming for a steady %.0f fps now",pilot.hz/pilot.goal);}
      static int floor_=0;if(lw.dlss&&pilot.at+1==(int)pilot.r.size()&&pilot.load>1.1){if(++floor_>6){dlssOff=true;log("DLSS costs this card more than it saves, back to the normal picture");}}else floor_=0;}
    sum.by[pilot.bound]++;if(pilot.cpuLevel!=cpu0){redo=true;log("processor %s: distance step %d",pilot.cpuLevel>cpu0?"is the limit":"has room again",pilot.cpuLevel);}}
  if(redo)tuneWants();tuner.step(t<5?4:2);if(g.active)perfLine(t);}
