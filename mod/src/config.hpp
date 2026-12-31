#pragma once
#include <cstring>
// key, type(b/f/i), default, min, max, label, group
#define EPN_CONFIG(X) \
 X(enabled,b,1,0,1,"Mod enabled","General") \
 X(body_mode,i,0,0,2,"Body","Body") \
 X(hide_head,b,1,0,1,"Hide head","Body") \
 X(body_back,f,3,0,15,"Body back","Body") \
 X(eye_forward,f,9,0,16,"Eyes forward","Body") \
 X(eye_up,f,7,0,16,"Eyes up","Body") \
 X(arm_stretch,f,1.12,1,1.4,"Arm stretch","Body") \
 X(lean_scale,f,1,0,1.5,"Spine lean","Body") \
 X(board_legs,b,1,0,1,"Feet on hoverboard","Body") \
 X(leg_ik,b,1,0,1,"Foot placement","Body") \
 X(foot_range,f,28,5,50,"Foot reach","Body") \
 X(empty_hand,i,0,0,1,"Empty hand","Body") \
 X(fit_arm,f,0,0,74,"Arm length","Body") \
 X(fit_shoulder,f,0,0,46,"Shoulder width","Body") \
 X(fit_height,f,0,0,215,"Height","Body") \
 X(fit_pose,b,1,0,1,"Fit body in T-pose","Body") \
 X(fit_world,b,1,0,1,"Eyes at my own height","Body") \
 X(world_size,f,0,0,2.6,"World size","Body") \
 X(fit_again,b,0,0,1,"Measure me again","Body") \
 X(elbow_wrist,b,1,0,1,"Elbows follow wrists","Body") \
 X(arm_tracking,b,1,0,1,"Tracked elbows","Body") \
 X(solid_torso,b,1,0,1,"Solid torso","Body") \
 X(help_reach,b,1,0,1,"Shoulder reach","Body") \
 X(mirror,b,0,0,1,"Mirror","Body") \
 X(prompts,b,1,0,1,"Interact prompts","Display") \
 X(wrist,b,1,0,1,"HUD on your arm","Display") \
 X(mag_count,b,1,0,1,"Magazine count","Display") \
 X(menu_vr,b,1,0,1,"VR menus","Display") \
 X(menu_size,f,1.5,0.7,3,"Menu size","Display") \
 X(menu_distance,f,2.3,1,5,"Menu distance","Display") \
 X(menu_follow,i,1,0,2,"Menu follow","Display") \
 X(hide_hud,b,1,0,1,"Hide flat HUD","Display") \
 X(tight,f,0.9,0,1,"Hand tightness","Feel") \
 X(weight,f,0.5,0,1,"Weapon weight","Feel") \
 X(shoulders,f,1,0,2,"Shoulder reaction","Feel") \
 X(stock,b,1,0,1,"Virtual stock","Feel") \
 X(inertia,f,0.15,0,2,"Body sway","Feel") \
 X(recoil,f,1,0,2,"Recoil","Feel") \
 X(one_hand,f,1,0,2,"One-hand penalty","Feel") \
 X(touch_detail,b,1,0,1,"Detailed haptics","Senses") \
 X(surface_touch,f,1,0,2,"Surface texture","Senses") \
 X(breathing,b,1,0,1,"Breathing","Senses") \
 X(breath_sync,b,1,0,1,"Match my breathing","Senses") \
 X(move_buzz,f,0.3,0,2,"Movement haptics","Senses") \
 X(heartbeat,f,0.6,0,2,"Heartbeat","Senses") \
 X(finger_life,b,1,0,1,"Natural fingers","Senses") \
 X(hit_side,b,1,0,1,"Directional hits","Senses") \
 X(vest,b,1,0,1,"bHaptics vest","Senses") \
 X(holsters,b,1,0,1,"Holsters","Holsters") \
 X(holster_show,b,1,0,1,"Show holstered guns","Holsters") \
 X(holster_size,f,16,8,28,"Holster reach","Holsters") \
 X(shoulder_draw,b,1,0,1,"Shoulder holsters","Holsters") \
 X(manual_reload,i,2,0,2,"Reloading","Reload") \
 X(mag_assist,f,1,0,2,"Magazine guidance","Reload") \
 X(trigger_racks,b,1,0,1,"Trigger racks slide","Reload") \
 X(reload_marks,b,1,0,1,"Grab markers","Reload") \
 X(reload_sound,f,1,0,2,"Reload volume","Reload") \
 X(auto_learn,b,1,0,1,"Learn from game reloads","Reload") \
 X(pouch_down,f,58,20,100,"Belt height","Reload") \
 X(pouch_left,f,16,-40,40,"Belt left","Reload") \
 X(pouch_fwd,f,12,-20,40,"Belt forward","Reload") \
 X(pouch_size,f,17,8,35,"Belt reach","Reload") \
 X(gun_pitch,f,0,-60,60,"Gun pitch","Weapon") \
 X(gun_yaw,f,0,-30,30,"Gun yaw","Weapon") \
 X(gun_fwd,f,0,-15,15,"Gun forward","Weapon") \
 X(gun_right,f,0,-15,15,"Gun right","Weapon") \
 X(gun_up,f,0,-15,15,"Gun up","Weapon") \
 X(hand_pitch,f,12,-60,60,"Hand pitch","Weapon") \
 X(two_hand,i,1,0,2,"Two-handing","Weapon") \
 X(two_hand_strength,f,0.9,0,1,"Off-hand steering","Weapon") \
 X(real_aim,b,1,0,1,"Shoot from barrel","Weapon") \
 X(reload_hands,b,1,0,1,"Reload animation hand","Weapon") \
 X(scope,b,1,0,1,"Working scopes","Weapon") \
 X(scope_zoom,f,1,0.4,2.5,"Scope zoom","Weapon") \
 X(scope_res,i,640,256,1024,"Scope resolution","Weapon") \
 X(reticle,b,1,0,1,"Aim dot","Weapon") \
 X(reticle_size,f,1,0.3,4,"Aim dot size","Weapon") \
 X(no_auto_aim,b,1,0,1,"Disable aim assist","Weapon") \
 X(hand_collision,b,1,0,1,"Solid hands","Physics") \
 X(gun_solid,b,1,0,1,"Solid gun","Physics") \
 X(body_physics,b,1,0,1,"Climbing and vaulting","Physics") \
 X(arm_force,f,950,200,2500,"Arm strength","Physics") \
 X(grip_force,f,2700,900,6000,"Grip strength","Physics") \
 X(carry,b,1,0,1,"Grab objects","Physics") \
 X(enemy_touch,b,1,0,1,"Grab and shove enemies","Physics") \
 X(melee_swing,b,1,0,1,"Swing pickaxe","Physics") \
 X(melee_speed,f,2.2,1,6,"Swing speed","Physics") \
 X(grapple_hand,b,1,0,1,"Grapple from left hand","Movement") \
 X(grapple_hold,b,1,0,1,"Hold to grapple","Movement") \
 X(hook_mark,b,1,0,1,"Grapple reticle","Movement") \
 X(grapple_assist,f,0,0,1,"Grapple aim assist","Movement") \
 X(grapple_pitch,f,0,-45,45,"Grapple angle","Movement") \
 X(flips,b,1,0,1,"Flips","Movement") \
 X(flip_speed,f,1,0.5,2,"Flip speed","Movement") \
 X(grapple_weight,f,1,0,2,"Grapple weight","Movement") \
 X(grapple_pull,f,0.55,0.2,1,"Grapple strength","Movement") \
 X(flow,f,1,0,2,"Speed flow","Movement") \
 X(full_stick,b,1,0,1,"Full stick speed","Movement") \
 X(board_hold,b,1,0,1,"Hold to ride hoverboard","Movement") \
 X(board_stay,b,1,0,1,"Hoverboard stays on","Movement") \
 X(grapple_yank,f,1,0,2,"Grapple yank","Movement") \
 X(wall_run,b,1,0,1,"Wall run without holding the board","Movement") \
 X(board_size,f,0.68,0.4,1.2,"Hoverboard size","Movement") \
 X(board_lean,f,0.7,0,1.5,"Hoverboard lean","Movement") \
 X(board_tuck,f,0.5,0,1,"Hoverboard tuck","Movement") \
 X(throw_hand,b,1,0,1,"Throw by hand","Movement") \
 X(fist_slow,b,0,0,1,"Fist slow motion","Movement") \
 X(culling,b,1,0,1,"Culling","Performance") \
 X(anim_culling,b,1,0,1,"Animation culling","Performance") \
 X(lod_boost,f,1,0,3,"LOD distance","Performance") \
 X(adaptive_res,b,1,0,1,"Adaptive resolution","Performance") \
 X(min_scale,i,70,50,100,"Lowest resolution","Performance") \
 X(perf_preset,i,-1,-1,2,"Effects cut (-1 automatic)","Performance") \
 X(eye_res,i,0,0,150,"Headset resolution","Performance") \
 X(upscaler,i,1,0,2,"Upscaling (0 game, 1 temporal, 2 DLSS)","Performance") \
 X(foveated,b,0,0,1,"Foveated rendering","Performance") \
 X(perf_test,b,0,0,1,"Test my PC","Performance") \
 X(body_shadow,b,1,0,1,"Body shadow","Performance") \
 X(remap,b,1,0,1,"VR buttons","Controls") \
 X(ads_two_hand,b,0,0,1,"Two-hand aim zoom","Controls") \
 X(fingers,b,1,0,1,"Index finger tracking","Controls") \
 X(haptics,f,1,0,2,"Haptic strength","Controls") \
 X(bind_fire,k,6,0,19,"Fire","Buttons") \
 X(bind_grapple,k,7,0,19,"Grapple","Buttons") \
 X(bind_jump,k,1,0,19,"Jump","Buttons") \
 X(bind_reload,k,2,0,19,"Reload / use","Buttons") \
 X(bind_slow,k,3,0,19,"Slow motion","Buttons") \
 X(bind_power,k,9,0,19,"Power","Buttons") \
 X(bind_nextpower,k,4,0,19,"Next power","Buttons") \
 X(bind_melee,k,10,0,19,"Pickaxe","Buttons") \
 X(bind_board,k,5,0,19,"Hoverboard","Buttons") \
 X(bind_next,k,11,0,19,"Next weapon","Buttons") \
 X(bind_prev,k,12,0,19,"Previous weapon","Buttons") \
 X(bind_aim,k,0,0,19,"Aim zoom","Buttons") \
 X(bind_menu,k,17,0,19,"Menu","Buttons") \
 X(bind_loadout,k,16,0,19,"Inventory","Buttons") \
 X(bind_up,k,0,0,19,"D-pad up","Buttons") \
 X(bind_down,k,0,0,19,"D-pad down","Buttons") \
 X(bind_flip,k,0,0,19,"Flip","Buttons") \
 X(elbow_l0,f,0,-60,60,"Elbow","Hidden") \
 X(elbow_l1,f,0,-60,60,"Elbow","Hidden") \
 X(elbow_l2,f,0,-60,60,"Elbow","Hidden") \
 X(elbow_r0,f,0,-60,60,"Elbow","Hidden") \
 X(elbow_r1,f,0,-60,60,"Elbow","Hidden") \
 X(elbow_r2,f,0,-60,60,"Elbow","Hidden") \
 X(fore_lx,f,0,-1,1,"Forearm in the hand","Hidden") \
 X(fore_ly,f,0,-1,1,"Forearm in the hand","Hidden") \
 X(fore_lz,f,0,-1,1,"Forearm in the hand","Hidden") \
 X(fore_rx,f,0,-1,1,"Forearm in the hand","Hidden") \
 X(fore_ry,f,0,-1,1,"Forearm in the hand","Hidden") \
 X(fore_rz,f,0,-1,1,"Forearm in the hand","Hidden") \
 X(hud_seen,i,0,0,1000000,"Arm HUD proven","Hidden") \
 X(fore_sure,f,0,0,1,"Forearm known","Hidden") \
 X(perf_found,i,0,0,65535,"What the test found","Hidden") \
 X(seen_eye,f,0,0,225,"Eyes above your floor","Hidden") \
 X(seen_arm,f,0,0,80,"Longest reach seen","Hidden") \
 X(game_eye,f,0,0,215,"Eyes in the game","Hidden") \
 X(cfg_ver,i,10,0,99,"Settings version","Hidden") \
 X(comfort,b,1,0,1,"Comfort camera","General") \
 X(log_verbose,b,0,0,1,"Verbose log","General")
struct Config{
#define X(n,t,d,a,b,l,g) float n=(float)(d);
EPN_CONFIG(X)
#undef X
};
struct ConfigDef{const char*key;char type;float def,lo,hi;const char*label;const char*group;float Config::*ptr;};
static const ConfigDef kDefs[]={
#define X(n,t,d,a,b,l,g) {#n,#t[0],(float)(d),(float)(a),(float)(b),l,g,&Config::n},
EPN_CONFIG(X)
#undef X
};

// settings from an older version: only what that version meant differently is touched
inline bool carryOver(Config&c,int ver,bool any,bool hasTight){if(!any||ver>=10)return false;c.perf_preset=-1;c.cfg_ver=10;if(ver>=9)return true;if(ver<5){c.body_shadow=1;if(!hasTight||c.weight<=.351f)c.weight=.5f;if(c.inertia>.699f&&c.inertia<.701f)c.inertia=.15f;}if(ver<7)c.body_shadow=1;
  if(ver<8){if((int)c.bind_flip==1)c.bind_flip=0;c.empty_hand=0;if((int)c.bind_loadout==0&&(int)c.bind_menu!=16)c.bind_loadout=16;}
  // 1.0: the grapple moved to the left grip, the board to the left trigger, grenades to the left stick. Buttons you had chosen yourself stay where they are
  if((int)c.bind_grapple==5&&(int)c.bind_board==9){c.bind_grapple=7;c.bind_board=5;if((int)c.bind_power==8)c.bind_power=9;}c.fist_slow=0;
  return true;}
// body measurements: 0 is "work it out yourself", and so is anything no person has. true: something had to go
struct BodyRange{const char*key;float lo,hi;};static const BodyRange kBody[]={{"fit_height",140,210},{"fit_arm",42,74},{"fit_shoulder",28,46}};
inline const BodyRange*bodyRange(const char*k){for(auto&b:kBody)if(!strcmp(b.key,k))return &b;return nullptr;}
inline bool tidy(Config&c){bool ch=false;auto z=[&](float&v,float lo,float hi){if(v!=0&&!(v>=lo&&v<=hi)){v=0;ch=true;}};z(c.fit_height,120,220);z(c.fit_arm,36,78);z(c.fit_shoulder,26,48);z(c.seen_eye,25,225);z(c.seen_arm,36,80);z(c.game_eye,90,210);
  auto dir=[&](float&x,float&y,float&w){float n=x*x+y*y+w*w;if(n!=0&&!(n>.8f&&n<1.25f)){x=y=w=0;ch=true;}};dir(c.fore_lx,c.fore_ly,c.fore_lz);dir(c.fore_rx,c.fore_ry,c.fore_rz);return ch;}
