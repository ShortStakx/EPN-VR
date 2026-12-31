// Finger curls and elbow trackers from the small helper program that talks to SteamVR. Shared memory, one writer.
#pragma once
#include <cstdint>
struct FingerData{uint32_t magic,size,beat;int32_t index;/* 1 when Index controllers are connected */int32_t ok[2];float curl[2][5];float splay[2][4];uint32_t quit;int32_t elbowOk[2];float elbow[2][3];/* elbow trackers, seen from the headset: OpenVR axes, metres */};
constexpr uint32_t kFingerMagic=0x474e4946;constexpr const wchar_t*kFingerName=L"Local\\EPNVR_Fingers";
