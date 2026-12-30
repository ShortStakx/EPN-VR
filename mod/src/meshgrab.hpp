// Reads the shape of a skinned mesh out of the running game, for the Workshop's scene view. Unreal keeps these buffers in memory
// (r.FreeSkeletalMeshBuffers is off). Nothing is assumed about where they are: every candidate has to prove itself or it is ignored.
#pragma once
#include "kit.hpp"
#include "rig.hpp"
namespace vr {
template<class Readable>bool grabMesh(const uint8_t*obj,int objSize,const Skeleton&sk,Mesh&m,Readable ok){
  auto u32=[](const uint8_t*p){uint32_t v;memcpy(&v,p,4);return v;};auto ptr=[](const uint8_t*p){const uint8_t*v;memcpy(&v,p,8);return v;};int nb=(int)sk.name.size();
  for(int o=0x28;o+8<=objSize;o+=8){if(!ok(obj+o,8))break;auto*r=ptr(obj+o);if(!ok(r,0x40))continue;
    for(int a=0;a<=0x20;a+=8){auto*list=ptr(r+a);int n=(int)u32(r+a+8),mx=(int)u32(r+a+12);if(n<1||n>8||mx<n||mx>64||!ok(list,8*n))continue;auto*lod=ptr(list);if(!ok(lod,0x300))continue;
      // positions: data pointer, stride 12, vertex count
      const uint8_t*pos=nullptr;int nv=0;for(int p=0x10;p<0x2e0;p+=8){auto*d=ptr(lod+p);int st=(int)u32(lod+p+8),c=(int)u32(lod+p+12);if(st!=12||c<30||c>400000||!ok(d,(size_t)c*12))continue;bool fin=true;for(int i=0;i<c&&fin;i+=std::max(1,c/64)){V3 v;memcpy(&v,d+(size_t)i*12,12);fin=finite(v)&&len(v)<5000;}if(fin){pos=d;nv=c;break;}}
      if(!pos)continue;
      // sections: bone maps and vertex ranges
      auto*sec=ptr(lod);int ns=(int)u32(lod+8);if(ns<1||ns>64||!ok(sec,0x40))continue;int stride=0;for(int s=ns==1?0x100:0x40;s<=0x180;s+=8){bool g=true;int sum=0;for(int i=0;i<ns&&g;i++){auto*q=sec+(size_t)i*s;if(!ok(q,0x40)){g=false;break;}int bv=(int)u32(q+0x10),c=(int)u32(q+0x38),bn=(int)u32(q+0x30);auto*bm=ptr(q+0x28);g=bv==sum&&c>0&&c<=nv&&bn>0&&bn<=nb&&ok(bm,2*bn);sum+=c;}if(g&&sum==nv){stride=s;break;}}
      if(!stride)continue;
      // skin weights: data pointer, vertex count, vertex count x influences
      const uint8_t*sw=nullptr;int inf=0;bool wide=false;for(int p=0x10;p<0x2f0&&!sw;p+=8){auto*d=ptr(lod+p);int c=(int)u32(lod+p+8),t=(int)u32(lod+p+12);if(c!=nv||d==pos)continue;for(int k:{4,8,12})if(t==nv*k)for(int w=0;w<2&&!sw;w++){size_t sz=(size_t)nv*k*(w?3:2);if(!ok(d,sz))continue;bool g=true;for(int i=0;i<nv&&g;i+=std::max(1,nv/200)){int s=0;for(int j=0;j<k;j++)s+=d[(size_t)i*k*(w?3:2)+k*(w?2:1)+j];g=s>=250&&s<=260;}if(g){sw=d;inf=k;wide=w;}}}
      if(!sw)continue;
      // triangles: an object holding an index array
      std::vector<uint32_t> tri;for(int p=0x10;p<0x2f0&&tri.empty();p+=8){int sz=lod[p];if(sz!=2&&sz!=4)continue;auto*ib=ptr(lod+p+8);if(!ok(ib,0x80))continue;for(int q=0;q<=0x70&&tri.empty();q+=8){auto*d=ptr(ib+q);int c=(int)u32(ib+q+8),x=(int)u32(ib+q+12);if(c<30||c%3||c>6000000||x<c||!ok(d,(size_t)c*sz))continue;uint32_t mxI=0;std::vector<uint32_t> t(c);for(int i=0;i<c;i++){uint32_t v=0;memcpy(&v,d+(size_t)i*sz,sz);t[i]=v;mxI=std::max(mxI,v);}if(mxI<(uint32_t)nv&&mxI>(uint32_t)nv/3)tri=std::move(t);}}
      if(tri.empty())continue;
      m.bones=sk.name;m.parent=sk.parent;m.ref=sk.ref;m.pos.resize(nv);memcpy(m.pos.data(),pos,(size_t)nv*12);m.tri=std::move(tri);m.bi.assign((size_t)nv*4,0);m.bw.assign((size_t)nv*4,0);
      for(int s=0;s<ns;s++){auto*q=sec+(size_t)s*stride;int bv=(int)u32(q+0x10),c=(int)u32(q+0x38),bn=(int)u32(q+0x30);auto*bm=ptr(q+0x28);for(int i=bv;i<bv+c;i++){auto*v=sw+(size_t)i*inf*(wide?3:2);for(int j=0;j<4;j++){int b=wide?v[j*2]|v[j*2+1]<<8:v[j];int w=v[inf*(wide?2:1)+j];if(!w||b>=bn)continue;int rb=bm[b*2]|bm[b*2+1]<<8;if(rb>=nb)continue;m.bi[(size_t)i*4+j]=(uint16_t)rb;m.bw[(size_t)i*4+j]=(uint8_t)w;}}}
      return true;}}
  return false;}
}
