#pragma once
#include "DistrictsFacades.hpp"

namespace pearl::districts::marina {

// A small set of room treatments shared by every fitted width. A drawn
// sheer warms the daylight and lowers the contrast between adjacent leaves.
// The same room key selects the residential atlas tile up close.
struct Room {
    Color light;
    int fabric; // -1 open, 0 sheer, 1 blind
};
inline Room room(int pattern,int floor,int column) {
    constexpr Room rooms[]{
        {{.37f,.49f,.49f},-1}, {{.49f,.59f,.57f},-1},
        {{.59f,.65f,.59f}, 0}, {{.41f,.54f,.53f},-1},
        {{.65f,.69f,.62f}, 1}, {{.35f,.44f,.44f},-1},
        {{.52f,.61f,.58f}, 0}, {{.45f,.54f,.51f},-1}
    };
    // Offset both row and column in each kit. Adjacent flats can share a
    // blind setting without producing a checkerboard or a stack of stripes.
    constexpr int arrangement[4][5]{
        {1,6,3,7,0}, {3,0,4,1,5}, {6,2,5,3,7}, {0,7,1,5,2}
    };
    return rooms[(arrangement[pattern%4][floor%5]+column*3+column*floor)%8];
}

// Colours interpolate in linear light. The lower frame picks up bounced
// daylight while the lintel shades the head, more strongly in a deep porch.
inline void graded(Elevation& panel,float x,float y,float w,float h,float z,
                   Color left,Color right,float head,Material material) {
    auto first=panel.g.mark().v;
    panel.face(x,y,w,h,z,left,material);
    auto& v=panel.g.m.v;
    v[first+1].c=right;
    v[first+2].c=right*head;
    v[first+3].c=left*head;
}

inline void light(Elevation& panel,float x,float y,float w,float h,float z,
                  Room room,bool porch) {
    if (!panel.far && room.fabric>=0) {
        auto start=panel.g.mark().v;
        panel.glass(x,y,w,h,room.fabric,z);
        auto& vertices=panel.g.m.v;
        for (size_t k=start;k<vertices.size();++k)
            vertices[k].c=vertices[k].c*(porch?(k<start+2?.79f:.51f):(k<start+2?.94f:.77f));
    } else if (porch && room.fabric==0 && w<4.f) {
        // Partly drawn linen in one leaf, flush with the rest of the
        // glass. Split the pane rather than floating a decal over it.
        float draw=w*.38f;
        graded(panel,x-(w-draw)*.5f,y,draw,h,z,{.68f,.712f,.623f},room.light,.69f,Glass);
        graded(panel,x+draw*.5f,y,w-draw,h,z,pane*1.29f,pane*1.15f,.67f,Glass);
    } else {
        Color tint=room.light*(porch?.87f:1.f);
        graded(panel,x,y,w,h,z,tint,tint*.94f,porch?.69f:.78f,Glass);
    }
}
} // namespace pearl::districts::marina
