#pragma once
#include "DriveLightTypes.h"
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>
#include <unordered_map>
namespace pearl {
struct Vec3 {float x=0,y=0,z=0;
 Vec3 operator+(Vec3 b)const{return{x+b.x,y+b.y,z+b.z};}
 Vec3 operator-(Vec3 b)const{return{x-b.x,y-b.y,z-b.z};}
 Vec3 operator*(float s)const{return{x*s,y*s,z*s};}
 Vec3 operator/(float s)const{return *this*(1/s);}
 Vec3 operator-()const{return{-x,-y,-z};}
 Vec3& operator+=(Vec3 b){return *this=*this+b;}
 Vec3& operator-=(Vec3 b){return *this=*this-b;}
};
inline float dot(Vec3 a,Vec3 b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline Vec3 cross(Vec3 a,Vec3 b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline float length(Vec3 a){return std::sqrt(dot(a,a));}
inline Vec3 unit(Vec3 a){return a/(length(a)+1e-12f);}
inline Vec3 forward(float yaw){return {std::sin(yaw),0,-std::cos(yaw)};}
inline Vec3 right(float yaw){return {std::cos(yaw),0,std::sin(yaw)};}
using Color=Vec3;
enum Material:uint32_t { Stucco, Asphalt, Pavers, Concrete, Stone, Sand, Grass, Wood, Tile, Metal, Glass, Water, Leaves, Bark, Paint, RoadMark, Tyre, Chrome, Lamp, Interior, Sign, Cloth, Facade, Count };
struct Vertex {Vec3 p,n; float u=0,v=0; Color c{1,1,1}; uint32_t mat=Stucco;};
static_assert(sizeof(Vertex)==48);
struct Mesh {std::vector<Vertex> v;std::vector<uint32_t> i;};
struct Instance {uint32_t mesh=0;Vec3 p{};float yaw=0;Vec3 scale{1,1,1};Color tint{1,1,1};float nearD=0,farD=6000; float pitch=0,roll=0;};
// Vertical face of a built road wall in world metres. The top edge runs from
// a to b. The lower edge shares their x,z and runs from lowA to lowB in y.
struct RoadBarrier {Vec3 a,b; float lowA=0,lowB=0;};
// Round solid piece the player's car can hit. p is the base on its own ground
// or deck. Pushed where the mesh is placed, see src/SolidShapes.hpp.
struct RoundSolid {Vec3 p; float radius=.2f,height=2.5f;};
struct Scene {
 std::vector<Mesh> meshes;
 std::vector<Instance> objects;
 std::vector<RoadBarrier> barriers;
 std::vector<RoundSolid> rounds;
 uint32_t add(Mesh m){meshes.emplace_back(std::move(m));return uint32_t(meshes.size()-1);}
};
struct Camera {Vec3 p{};float yaw=0,pitch=0,roll=0,fov=1.02f;};
struct Frame {
 Camera camera;
 float time=0;
 Vec3 sun{.878f,.413f,-.219f};
 std::vector<Instance> dynamic;
 bool night=false;
 bool haze=false; // optional diffuse Gulf light, independent of the sun bearing
 bool blueSky=false; // optional cloudless Gulf daylight sky (docs/BlueSky.md), light only
 render::DriveLights drivingLights{}; // moving vehicles only, rebuilt by drawVehicles at night
};
struct Way { int64_t id=0; bool closed=false; std::vector<Vec3> pts; std::unordered_map<std::string,std::string> tags;
 std::string get(const std::string& k)const{auto t=tags.find(k);return t==tags.end()?std::string{}:t->second;} };
struct MapData {std::vector<Way> ways;};
MapData loadMap(const std::string& path);
struct Pose {Vec3 p{};float yaw=0,pitch=0,roll=0,speed=0,steer=0,spin=0;};
struct Controls {float throttle=0,brake=0,turn=0;bool handbrake=false,reverse=false;};
struct TrafficCar {Pose pose;uint32_t style=0;bool braking=false;uint32_t id=0;};
}
