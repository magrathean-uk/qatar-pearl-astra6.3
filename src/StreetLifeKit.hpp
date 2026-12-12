#pragma once
// Internal to the StreetLife layer: mesh templates. Not part of the public API.
#include "Geo.hpp"
namespace pearl::streetlife::kit {
constexpr float PI = 3.14159265358979f;
// Pedestrian body plan (metres, scale 1). Pivots: torso at the hip-joint centre, limbs at their proximal joint, hanging
// along -y, facing -z. Foot pivot at the ankle, sole kAnkle below it.
constexpr float kThigh = 0.44f, kShin = 0.43f, kAnkle = 0.075f, kHipX = 0.095f, kShoulderX = 0.19f, kShoulderY = 0.50f,
                kUpper = 0.29f, kFore = 0.27f;
enum Part { Torso, Thigh, Shin, Foot, UpperArm, Forearm, Far, PartCount };
constexpr int kOutfits = 6;  // 0 white thobe, 1 cream thobe, 2 abaya, 3 white T-shirt, 4 navy polo, 5 blue coverall
bool robed(int outfit);
Mesh personPart(int outfit, Part p);
// Boats: heading aligned (bow -z), waterline y=0, centred on the hull. type 0 motor yacht 24 m, 1 motor yacht 16 m,
// 2 centre-console speedboat 9 m, 3 open launch 6.5 m. lod 0 detailed (near, animated), 1 mid, 2 far.
constexpr int kBoatTypes = 4;
struct BoatDim { float len, beam; };
BoatDim boatDim(int type);
Mesh boat(int type, int lod);
Mesh hydrant();     // red iron pillar hydrant, base at y=0
Mesh guardU();      // red inverted U guard, legs across local x
Mesh bin();         // dark green street bin
Mesh chainPost();   // black post with gold finial, 0.9 m
Mesh cone();        // orange traffic cone with white band
}  // namespace pearl::streetlife::kit
