#pragma once
#include "Pearl.hpp"
namespace pearl {
class RoadFootprint;
void buildTerrain(Scene&,const MapData&);
void buildRoads(Scene&,const MapData&);
void buildDistricts(Scene&,const MapData&);
void buildLandmarks(Scene&,const MapData&);
void buildLandscape(Scene&,const MapData&);
void buildSigns(Scene&,const MapData&);
void buildStreetLife(Scene&,const MapData&);
struct Fleet {
    uint32_t body[8]{}, wheels[8]{}, cabin=0, steering=0;
    std::vector<uint32_t> extra;
};
void buildVehicles(Scene&, Fleet&);
void buildParked(Scene&,const Fleet&,const std::vector<TrafficCar>& parked);
// Vehicles.hpp draws the player and the moving traffic each frame.
void animateStreetLife(Frame&,const Camera&,float time);
}
