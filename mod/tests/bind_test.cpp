#include "../src/config.hpp"
#include "../src/bindings.hpp"
#include <cstdio>
using namespace vr;int bad=0,n=0;void ok(const char*s,bool c){n++;bad+=!c;printf("%s %s\n",c?"ok  ":"FAIL",s);}
int main(){Config c;int u[ActCount];int k=0;for(auto&d:kDefs)if(d.type=='k')u[k++]=(int)(c.*d.ptr);ok("one binding per action",k==ActCount);Binder b;double t=1;auto st=[&](Pad p,double dt=.011){t+=dt;return b.step(p,u,t,false);};
 Pad p;p.b=PLB;ok("left grip is the grapple (what is near decides later)",st(p).out.b==PLB);p={};p.lt=255;ok("left trigger is the hoverboard",st(p).out.b==PL3);p.lt=70;ok("a finger easing off does not press it twice",st(p).out.b==PL3);p.lt=30;ok("letting go does",st(p).out.b==0);p.lt=70;ok("a resting finger does not press it",st(p).out.b==0);p={};p.b=PL3;ok("left stick press is grenades",st(p).out.b==PRB);{Config o;o.bind_grapple=5;o.bind_board=9;o.bind_power=8;o.cfg_ver=8;carryOver(o,8,true,true);ok("old buttons are carried over",o.bind_grapple==7&&o.bind_board==5&&o.bind_power==9);o.bind_grapple=1;o.bind_board=9;carryOver(o,8,true,true);ok("your own are left alone",o.bind_grapple==1&&o.bind_board==9);}p={};p.rt=200;ok("right trigger fires",st(p).out.rt==200);p={};p.b=PA;ok("A jumps at once",st(p).out.b&PA);ok("and no longer a flip button",!st(p).act[ActFlip]);
 st({});p={};p.b=PY;bool early=false;for(int i=0;i<10;i++)early|=st(p).out.b!=0;ok("Y waits, because holding it is the menu",!early);Bound r=st({});ok("a short press is next power",r.out.b==PY);for(int i=0;i<12;i++)r=st({});ok("only for a moment",r.out.b==0);
 bool m=false,pw=false;for(int i=0;i<50;i++){r=st(p);m|=r.out.b&PStart;pw|=r.out.b&PY;}ok("holding it opens the menu",m&&!pw);r=st({});ok("and does not also change power",!(r.out.b&PY));
 p={};p.ry=32000;r=st(p);ok("right stick up is next weapon",r.out.b==PRight&&r.out.ry==0);for(int i=0;i<20;i++)r=st(p);ok("once per push",r.out.b==0);st({});p.ry=32000;r=b.step(p,u,t+=.011,true);ok("not while flipping",r.out.b==0);
 p={};p.b=PStart;ok("a real menu button works too",st(p).out.b&PStart);
 u[ActFire]=SrcA;u[ActJump]=SrcRTrig;p={};p.b=PA;r=st(p);ok("swapped: A fires",r.out.rt==255&&!(r.out.b&PA));p={};p.rt=255;r=st(p);ok("swapped: trigger jumps",r.out.rt==0&&r.out.b&PA);
 printf("%d/%d passed\n",n-bad,n);return bad;}
