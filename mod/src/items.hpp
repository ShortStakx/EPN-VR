// What you throw is a thing in your hand: the game's own model of it, with a grip of its own. Included by plugin.cpp inside its namespace, after campsite.hpp.
// The model comes from the thing the game itself lets fly for that power, looked up quietly as soon as you carry the power
inline const wchar_t*itemClass(int p){switch(p){case 6:return L"/Game/Ents/Thrown/BP_LPSP_PROJ_FireBall.BP_LPSP_PROJ_FireBall_C";case 11:return L"/Game/Ents/Thrown/BP_LPSP_PROJ_Grenade.BP_LPSP_PROJ_Grenade_C";case 12:return L"/Game/Ents/Thrown/BP_LPSP_PROJ_Mine.BP_LPSP_PROJ_Mine_C";
  case 14:return L"/Game/Ents/Thrown/BP_LPSP_PROJ_Spawn.BP_LPSP_PROJ_Spawn_C";case 15:return L"/Game/Ents/Thrown/BP_ThrownLightFulton.BP_ThrownLightFulton_C";case 16:return L"/Game/Ents/Thrown/BP_LPSP_PROJ_Goo.BP_LPSP_PROJ_Goo_C";case 17:return L"/Game/Ents/Thrown/BP_LPSP_PROJ_DistLauncher.BP_LPSP_PROJ_DistLauncher_C";}return nullptr;}
inline const wchar_t*itemSpare(int p){return p==12?L"StaticMesh /Game/LowPolyAssaultPack/Assets/SM_mine.SM_mine":p==11||p==14||p==16||p==17?L"StaticMesh /Game/LowPolyShooterPack/Art/Projectiles/SM_Grenade_Frag_01.SM_Grenade_Frag_01":nullptr;}
struct Item{int power=-1,at=-1;bool done=false;Obj*mesh=nullptr;V3 mid,half{3,3,5};float s=1;ItemGrip g;
  void use(Obj*m){mesh=m;track(m);mid={};half={3,3,5};int o=pBounds.offset();if(o>0){auto*e=(V3*)((uint8_t*)m+o);if(finite(e[0])&&finite(e[1])&&len(e[1])>.2f&&len(e[1])<2000){mid=e[0];half=e[1];}}g=gripFor(half,power==12);s=g.scale;}
  void step(int p,double t){if(p!=power){*this=Item{};power=p;if(!thrown(p))done=true;}if(done)return;const wchar_t*k=itemClass(p);Obj*c=nullptr;
    if(k&&!fetch.gone(k)){c=fetch.get(k,t);if(!c)return;auto arr=P->sdk->functions->get_uobject_array();const int n=arr?P->sdk->uobject_array->get_object_count(arr):0;if(at<0){at=0;track(c);}
      for(int i=0;i<6000&&at<n;i++,at++){Obj*o=(Obj*)P->sdk->uobject_array->get_object(arr,at);if(!o||outerOf(o)!=c||!isA(o,cSMC.get()))continue;Obj*m=pStatic.get<Obj*>(o);if(m){use(m);done=true;break;}}
      if(!done&&at<n)return;}
    if(!mesh)if(auto*w=itemSpare(p))if(Obj*m=asset(w))use(m);done=true;log("%s: %s, %.0f x %.0f x %.0f cm in the hand",kPowerName[std::clamp(p,0,17)],mesh?nameOf(mesh).c_str():"nothing to hold, an open hand",half.x*2*s,half.y*2*s,half.z*2*s);if(!mesh)g=ItemGrip{};}}item;
void itemHand(V3 at,Q r,double t){item.step(powerNow,t);for(int i=0;i<5;i++)itemCurl[i]=item.g.curl[i];const bool on=toss.held&&item.mesh&&alive(item.mesh);if(!on){if(nade.c&&nade.owner==g.pawn&&alive(nade.c))show(nade.c,false);return;}
  if(nade.owner!=g.pawn){nade=PropMesh{};nade.owner=g.pawn;}if(!alive(nade.c)){if(nade.tried)return;nade.tried=true;nade.c=addComp(g.pawn,cSMC);if(!nade.c)return;track(nade.c);visNow.erase(nade.c);bool1(fShadow,nade.c,false);struct{uint8_t v;uint8_t pad[7];}nc{0,{}};fColl.call(nade.c,&nc);nade.mesh=nullptr;}
  if(nade.mesh!=item.mesh){nade.mesh=item.mesh;struct{Obj*m;bool r;uint8_t pad[7];}a{item.mesh,false,{}};fSetSM.call(nade.c,&a);}
  const Q q=norm(r*item.g.turn);const float s=item.s*sstep(0,.10f,toss.age+.03f);setWT(nade.c,T{q,at+rot(r,item.g.off)-rot(q,item.mid*s),s});show(nade.c,true);}
