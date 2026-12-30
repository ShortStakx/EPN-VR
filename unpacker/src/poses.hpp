// Hand poses that come with the mod: made in the Workshop, packed by tools/poses.py, laid over what the game's animations say while the guns are unpacked.
// A gun somebody edited themselves is never touched. Marked "edited 2", so a newer set can replace them.
#pragma once
#include "../../mod/src/kit.hpp"
#include <windows.h>
#include <map>
#include <sstream>
namespace poses {
inline std::string text(){HRSRC r=FindResourceW(0,MAKEINTRESOURCEW(120),MAKEINTRESOURCEW(10));if(!r)return"";return std::string((const char*)LockResource(LoadResource(0,r)),SizeofResource(0,r));}
inline unsigned mark(){unsigned h=2166136261u;for(unsigned char c:text())h=(h^c)*16777619u;return h;}
using Set=std::map<std::string,vr::Kit>;
inline Set parse(const std::string&t){Set s;std::istringstream f(t);std::string l;vr::Kit*k=nullptr;while(std::getline(f,l)){if(!l.empty()&&l.back()=='\r')l.pop_back();size_t i=l.find(' ');if(i==std::string::npos)continue;std::string a=l.substr(0,i);const char*v=l.c_str()+i+1;if(a=="weapon"){k=&s[v];continue;}if(!k)continue;
  for(int n=0;n<vr::SlotCount;n++){auto&p=k->pose[n];if(a==std::string("pose_")+vr::kSlotName[n])p.ok=vr::getT(v,p.hand);if(a==std::string("fingers_")+vr::kSlotName[n]){char*q=const_cast<char*>(v);for(auto&r:p.f){float c[4]={0,0,0,1};for(float&e:c)e=strtof(q,&q);r=vr::norm({c[0],c[1],c[2],c[3]});}}}}return s;}
inline const Set&all(){static const Set s=parse(text());return s;}
inline bool apply(vr::Kit&k,const std::string&cls){auto i=all().find(cls);if(i==all().end())return false;for(int n=0;n<vr::SlotCount;n++)if(i->second.pose[n].ok)k.pose[n]=i->second.pose[n];k.edited=k.stock=true;return true;}
}
