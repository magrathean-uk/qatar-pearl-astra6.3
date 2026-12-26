// WebAssembly boundary. Keep simulation state, placement, culling, motion and
// sound in C++. The worker copies only newly built meshes and visible draws.
#include "Simulation.hpp"
#include "Map.hpp"
#include "NightLights.hpp"
#include "Recess.hpp"
#include "ShopLayout.hpp"
#include "StreetLife.hpp"
#include "Terrain.hpp"
#include "CoastalVillas.hpp"
#include <emscripten.h>
#include <optional>

using namespace pearl;
using namespace pearl::render;
using namespace pearl::sim;

namespace {
// Keep WorldBuild's order, common road surface and sign plan. A worker uploads
// one layer at a time, retaining object IDs, barriers and posts between layers.
struct BrowserGame : Simulation {
    static constexpr int layerCount = 7;
    std::optional<RoadFootprint> roads;
    std::vector<signs::Placement> plan;

    void buildLayer(int layer) {
        switch (layer) {
            case 0:
                roads.emplace(map);
                buildTerrainOn(scene, map, *roads);
                break;
            case 1: buildRoads(scene, map); break;
            case 2: buildDistricts(scene, map); break;
            case 3:
                buildLandmarks(scene, map);
                coastal::build(scene, map);
                break;
            case 4: buildLandscape(scene, map); break;
            case 5:
                plan = signs::planSigns(map, &*roads);
                streetlife::buildLayer(scene, map, *roads);
                signs::buildSignsStats(scene, plan);
                break;
            case 6:
                finishWorld(*roads, plan);
                roads.reset();
                plan.clear();
                break;
        }
    }
};
BrowserGame game;
Recess recessField;
SoundGenerator generator;
std::vector<NightEmitter> lights;
std::vector<uint8_t> lampGrid;
size_t lampCount=0;

// One immutable, tightly packed buffer for both graphics APIs. A cell
// holds a range into a variable-length list, never a fixed light budget.
void indexLamps() {
    auto city=indexNightLights(std::move(lights));
    lampCount=city.emitters.size();
    lampGrid.resize(sizeof(NightGrid)+city.ranges.size()*sizeof(NightRange)
        +city.indices.size()*sizeof(RenderUInt)+lampCount*sizeof(NightEmitter));
    auto* out=lampGrid.data();
    auto append=[&](auto* data,size_t count) {
        if(count) std::memcpy(out,data,count*sizeof(*data));
        out+=count*sizeof(*data);
    };
    append(&city.grid,1);
    append(city.ranges.data(),city.ranges.size());
    append(city.indices.data(),city.indices.size());
    append(city.emitters.data(),lampCount);
}

struct GpuVertex {
    Vec3 p;
    float u, v;
    int8_t nx, ny, nz;
    uint8_t visibility, r, g, b, material;
};
static_assert(sizeof(GpuVertex) == 28);
struct Range {
    unsigned layer, count, offset;
    ShopLayout shops;
    bool cutout;
};
std::vector<GpuVertex> vertices;
std::vector<uint32_t> indices;
std::vector<Range> ranges;
std::vector<Bounds> models;
std::vector<std::array<MirrorLocal,3>> mirrorModels;
std::vector<MirrorOcclusion> mirrorOccluders;
std::vector<Placement> fixed, moving;
unsigned matched = 0;

// Keep the native and fallback cabin geometry. Give the two displays
// in VehiclesCockpit.inl a common set of local coordinates across their
// glass and printed strokes, so WebGPU can illuminate them as live LCDs.
void dashboardUV(GpuVertex& v) {
    if (v.material!=Lamp && v.material!=Glass) return;
    auto face=[&](Vec3 centre,float rake,float w,float h,float tag) {
        auto p=v.p-centre;
        auto n=unit(Vec3{0,rake,1});
        float y=dot(p,cross(n,{1,0,0}));
        if (std::abs(dot(p,n))>.008f || std::abs(p.x)>w+.002f || std::abs(y)>h+.002f) return;
        v.u=tag+p.x;
        v.v=y;
    };
    face({-.45f,1.205f,-.705f},.25f,.255f,.075f,-32);
    face({0,1.212f,-.60f},.30f,.16f,.078f,-36);
}

void pack(unsigned layer, Mesh& mesh) {
    const auto* ao = recessField.lookup(mesh);
    matched += ao != nullptr;
    models.push_back(bounds(mesh));
    mirrorModels.emplace_back();
    mirrorOccluders.emplace_back();
    if (layer==6) {
        auto& faces=mirrorModels.back();
        faces=mirrorGeometry(mesh);
        if (faces[0].present || faces[1].present || faces[2].present)
            mirrorOccluders.back().build(mesh);
    }
    ranges.push_back({layer, unsigned(mesh.i.size()), unsigned(indices.size()*4), shopLayout(mesh),false});
    const auto base = uint32_t(vertices.size());
    auto colour = [](float v){return uint8_t(std::clamp(v,0.f,1.f)*255+.5f);};
    auto normal = [](float v){return int8_t(std::round(std::clamp(v,-1.f,1.f)*127));};
    for (auto& v : mesh.v) {
        // Terrain gives the fallback turf on construction plots its own
        // level, in both sheets. Treat this as reclaimed fill on the Pearl.
        if (layer==0 && v.mat==Grass && v.n.y>.998f &&
            (std::abs(v.p.y+.059f)<.0001f || std::abs(v.p.y+.259f)<.0001f)) {
            v.mat=Sand;
            v.c={.775f,.707f,.592f};
        }
        if(v.mat==Leaves && v.u>=2 && v.u<=3) ranges.back().cutout=true;
        vertices.push_back({v.p,v.u,v.v,normal(v.n.x),normal(v.n.y),normal(v.n.z),
            uint8_t(ao ? *ao++ : 255),colour(v.c.x),colour(v.c.y),colour(v.c.z),uint8_t(v.mat)});
        if (mirrorModels.back()[2].present) dashboardUV(vertices.back());
    }
    for (auto i : mesh.i) indices.push_back(base+i);
    mesh = {}; // release CPU geometry before the next layer
}

void finish() {
    game.holdAtStart = true;
    game.updateSound();
    fixed.reserve(game.scene.objects.size());
    for (auto& i : game.scene.objects) {
        if (i.mesh>=ranges.size() || !ranges[i.mesh].count) continue;
        // Only extend the last LOD of the stationary fleet and the deck
        // batches. Without them the basin empties at island-view distances.
        if (ranges[i.mesh].layer==5 && (i.farD==2600 ||
            (i.nearD>0 && (i.farD==1600 || i.farD==1700 || i.farD==1900 || i.farD==2100))))
            i.farD=8200;
        Placement p = place(i, models[i.mesh]);
        auto shops = ranges[i.mesh].shops;
        if (shops != ShopLayout::None) p.data.tint.w = float(2+shopBank(i,shops));
        fixed.push_back(p);
    }
    Visibility::sortByMesh(fixed);
    game.scene = {};
    recessField = {};
}

// Start/count pairs for groups of indexed instanced draws. All transforms
// use the view-relative basis in RenderTypes.h, including reflected geometry.
constexpr int passes = 5; // camera, near/middle/far shadow, reflected camera
std::array<DrawList,passes> lists;
std::array<DrawList,3> rearLists;
std::vector<ObjectData> transforms;
struct Command { uint32_t layer, count, offset, first, instances; };
std::vector<Command> commands;
struct Packet {
    uint32_t draws[passes+1];
    uint32_t transformCount, commandCount;
    ObjectData* transforms;
    Command* commands;
    uint32_t cameraInstances, firstCutout;
    ViewData view;
    DriveLights vehicles;
    float status[24];
    RenderRow contactCount;
    RenderRow cars[3*32];
    uint32_t rearMask, rearEnd[3];
    struct RearCamera { RenderRow right, up, forward, eye, sun; } rear[3];
    WindscreenData pane;
} packet;
static_assert(offsetof(Packet,view) == 48);
static_assert(offsetof(Packet,rearMask)==664*4 && sizeof(Packet)==744*4);

float elapsed = 0;
int spawnIndex = 0;
bool drone = false, customStart = false;
Pose picked;
void fly(bool enable) {
    game.centreView();
    game.opt.eye = game.opt.showCar = drone = enable;
    if (!enable) return;
    const auto p = game.motion.player();
    game.opt.freeCamera = {p.p-forward(p.yaw)*55+Vec3{0,40,0},p.yaw,-.43f};
}
void look(float dx, float dy) {
    if (game.camera == 1 && !drone) {
        game.orbitYaw = std::remainder(game.orbitYaw + dx*.006f,2*pearlPi);
        game.orbitPitch = std::clamp(game.orbitPitch+dy*.004f,-.35f,.9f);
    } else {
        game.lookYaw = std::remainder(game.lookYaw + dx*.004f,2*pearlPi);
        game.lookPitch = std::clamp(game.lookPitch-dy*.004f,drone ? -1.13f : -1.3f,1.3f);
    }
}

// Only send cars near visible ground. These are body and four tyre occluders,
// not decals projected onto whatever happens to be under an overpass.
void tyreContacts(const View& view) {
    struct Car {float distance; Pose pose; uint32_t style;};
    static std::vector<Car> near;
    near.clear();
    auto add = [&](const Pose& pose, uint32_t style) {
        Vec3 d=pose.p-view.eye;
        float d2=dot(d,d);
        if (d2<65*65 && view.inCamera(d,4)) near.push_back({d2,pose,style});
    };
    if (!game.opt.eye || game.opt.showCar) add(game.motion.player(),1);
    for(auto& c:game.motion.traffic()) add(c.pose,c.style);
    for(auto& c:game.motion.parked()) add(c.pose,c.style);
    std::sort(near.begin(),near.end(),[](auto& a,auto& b){return a.distance<b.distance;});
    const int n=std::min(size_t(32),near.size());
    packet.contactCount={float(n),0,0,0};
    for(int i=0;i<n;i++) {
        const auto& p=near[i].pose;
        const auto& car=vehicles::spec(near[i].style%kCarStyles);
        const auto tyre=vehicles::wheelCentre(car,0);
        packet.cars[3*i]=row(p.p-view.eye,car.W*.5f);
        packet.cars[3*i+1]={std::cos(p.yaw),std::sin(p.yaw),car.L*.5f,p.pitch};
        packet.cars[3*i+2]={std::abs(tyre.x),tyre.z,tyre.z+car.wheelbase,car.tyreW};
    }
}

std::vector<uint32_t> motionParts;
void collect(const Frame& frame, const View& view, int quality, int shadowMask, bool water, bool software) {
    for (auto& list : lists) list.clear();
    for (auto& list : rearLists) list.clear();
    moving.clear();
    // The renderer resolves negative part keys against its last presented
    // frame. Pedestrians, signals and other independent animations use zero.
    for (size_t j=0;j<frame.dynamic.size();++j) {
        const auto& i=frame.dynamic[j];
        if (i.mesh >= ranges.size() || !ranges[i.mesh].count) continue;
        moving.push_back(placeSphere(i,models[i.mesh]));
        moving.back().data.tint.w=j<motionParts.size() ? -float(motionParts[j]) : 0.f;
    }
    Visibility::sortByMesh(moving);
    bool seesWater = false;
    const float farLimit = software ? 490 : quality == 0 ? 720 : quality == 1 ? 1650 : 9000;
    const float minSize = software ? .023f : quality == 0 ? .011f : quality == 1 ? .003f : 0;
    // Scale only the close-up bands of paired LODs. The far end of a
    // group stays put so that the skyline and coarse geometry are intact.
    // Parked bodies, fittings and wheels use one anchor at the axles.
    const float parked = software ? 10.f : quality == 0 ? 26.f : quality == 1 ? 64.f : 110.f;
    const float carScale = (110.f*110.f)/(parked*parked);
    const float fineScale = software ? 36.f : quality == 0 ? 6.25f : quality == 1 ? 1.56f : 1.f;
    auto emit = [&](const Placement& p, bool dynamic) {
        Vec3 d = p.world.centre-view.eye;
        float d2 = dot(d,d);
        float band=d2;
        if (!dynamic) {
            const auto layer=ranges[p.mesh].layer;
            if (layer==6) {
                Vec3 axis=Vec3{p.data.x.w,p.data.y.w,p.data.z.w}-view.eye;
                float dist=dot(axis,axis);
                band=std::max(dist,std::min(dist*carScale,120.f*120.f));
            } else if (layer==0 && (p.start2==140*140 || p.end2==140*140)) {
                band=std::max(d2,std::min(d2*fineScale,150.f*150.f));
            } else if (quality==0 && (layer==2 || layer==4)) {
                const float limit=layer==2 ? 210.f : 90.f;
                band=std::max(d2,std::min(d2*fineScale,limit*limit));
            }
        }
        if (band<p.start2 || band>=p.end2) return;
        float r = p.world.radius;
        const auto layer=ranges[p.mesh].layer;
        // A villa, a pier or a tower may be tiny compared with the whole
        // island but it still contributes its outline even in Eco mode.
        const bool skyline=view.eye.y>60 && (layer<=3 || (layer==5 && p.end2>=8200*8200));
        if (!dynamic && !skyline && d2 > 900 && (r*r < d2*minSize*minSize ||
            (d2 > (r+farLimit)*(r+farLimit) && r<25))) return;
        if (skyline && quality<2 && r*r<d2*(software?.0000016f:.0000004f)) return;
        auto add = [&](int pass) {
            lists[pass].add(p.mesh,p.data);
            auto& data=lists[pass].instances.back();
            data.x.w-=view.eye.x; data.y.w-=view.eye.y; data.z.w-=view.eye.z;
        };
        if (view.inCamera(d,r,dynamic ? nullptr : &p)) {
            add(0);
            seesWater |= p.world.water;
        }
        if (!p.world.water) {
            if (water && view.eye.y<550 && view.inReflection(d,r) && r*r > d2*.000035f) add(4);
            if(frame.night) {
                if(quality>0 && (shadowMask&1) && r>.045f && view.inSun(Overhead,d,r)) add(1);
            } else for (int j=0; j<CascadeCount; ++j)
                if ((shadowMask & (1<<j)) && r > (.025f + j*j*.15f) && view.inSun(j,d,r)) add(1+j);
        }
    };
    auto next=moving.begin();
    for (const auto& p:fixed) {
        while(next!=moving.end() && next->mesh<p.mesh) emit(*next++,true);
        emit(p,false);
    }
    while(next!=moving.end()) emit(*next++,true);
    if (!seesWater) lists[4].clear();
    // Use the visible tagged glass polygons, including steering and cabin
    // occlusion. A forward street view normally costs no rear passes.
    const CabinMirrors cabin=findCabinMirrors(frame,view,mirrorModels,mirrorOccluders);
    packet.rearMask=cabin.visible;
    packet.pane={};
    if (cabin.instance>=0) {
        const auto& car=frame.dynamic[cabin.instance];
        const auto& faces=mirrorModels[car.mesh];
        packet.pane=driverGlass(view,car,models[car.mesh],faces);
        std::array<std::optional<View>,3> rears;
        std::array<const View*,3> seen{};
        for (int i=0;i<3;++i) if (cabin.visible&(1u<<i)) {
            const auto back=rearFrame(frame,car,faces[i],i);
            const View& rear=rears[i].emplace(back,uint32_t(std::round(192*faces[i].aspect)),192);
            seen[i]=&rear;
            const auto& r=rear.data;
            packet.rear[i]={r.right,r.up,r.forward,r.eyeTime,r.sun};
        }
        if (cabin.visible) collectRear(seen,fixed,frame.dynamic,models,cabin.instance,cabin.steering,moving,rearLists);
    }
    transforms.clear();
    commands.clear();
    unsigned firstCutout[passes+3]{};
    for (int j=0; j<passes+3; ++j) {
        if(j<=passes) packet.draws[j] = commands.size();
        auto& list=j<passes ? lists[j] : rearLists[j-passes];
        // Keep one contiguous instance array per pass. Reorder commands
        // only. Opaque casters can use the hardware depth-only pipeline.
        for(int mask=0;mask<=1;++mask) {
            if(mask) firstCutout[j]=commands.size();
            for (auto& b : list.batches) {
                const auto& r = ranges[b.mesh];
                if(int(r.cutout)!=mask) continue;
                commands.push_back({r.layer,r.count,r.offset,uint32_t(transforms.size()+b.first),b.count});
            }
        }
        transforms.insert(transforms.end(),list.instances.begin(),list.instances.end());
        if (j>=passes) packet.rearEnd[j-passes]=commands.size();
    }
    packet.commands = commands.data();
    packet.commandCount = commands.size();
    packet.transforms = transforms.data();
    packet.transformCount = transforms.size();
    packet.view = view.data;
    packet.view.pad0 = uint32_t(std::round(std::max(0.f,game.motion.telemetry().rpm)));
    packet.vehicles = frame.drivingLights;
    tyreContacts(view);
    packet.cameraInstances=lists[0].instances.size();
    packet.firstCutout=firstCutout[0];
    packet.contactCount.y=float(firstCutout[1]);
    packet.contactCount.z=float(firstCutout[2]);
    packet.contactCount.w=float(firstCutout[3]);
}
float* status() {
    auto p=game.motion.player();
    auto t=game.motion.telemetry();
    float values[] = {p.p.x,p.p.y,p.p.z,p.yaw,p.speed,t.odometer,float(t.hits),
        float(t.onRoad),float(game.motion.fixtureStats().contacts),float(game.opt.demo),
        float(game.camera),float(game.night),float(game.haze),float(game.blueSky),
        float(game.sunSlot),float(game.motion.traffic().size()),elapsed,float(drone),
        float(game.motion.parked().size()),float(game.motion.roadSegmentCount()),
        float(fixed.size()),float(matched),float(lampCount),float(t.gear)};
    static_assert(sizeof(values)==sizeof(packet.status));
    std::copy_n(values,24,packet.status);
    return packet.status;
}
} // namespace

#define WEB extern "C" EMSCRIPTEN_KEEPALIVE
WEB int loadWorld(unsigned seed) {
    if (seed) game.motion.setSeed(seed);
    return game.load("assets",{}) && recessField.load("assets/ambient/recess.pao");
}
WEB const uint32_t* buildLayer(int layer) {
    vertices.clear(); indices.clear();
    game.buildLayer(layer);
    auto& scene=game.scene;
    night_detail::collect(scene,lights);
    size_t nv=0, ni=0;
    for (size_t m=models.size();m<scene.meshes.size();++m) {
        nv+=scene.meshes[m].v.size(); ni+=scene.meshes[m].i.size();
    }
    vertices.reserve(nv); indices.reserve(ni);
    for (size_t m=models.size();m<scene.meshes.size();++m) pack(layer,scene.meshes[m]);
    if (layer+1 == BrowserGame::layerCount) {indexLamps(); finish();}
    static uint32_t result[7];
    result[0]=uintptr_t(vertices.data()); result[1]=nv*sizeof(GpuVertex);
    result[2]=uintptr_t(indices.data()); result[3]=ni*4; result[4]=models.size();
    result[5]=uintptr_t(lampGrid.data()); result[6]=lampGrid.size();
    return result;
}
WEB void releaseUpload() {
    std::vector<GpuVertex>().swap(vertices);
    std::vector<uint32_t>().swap(indices);
    std::vector<uint8_t>().swap(lampGrid);
}
WEB void action(int code) {
    if ((code>='0' && code<='9') || code=='X' || (code && std::strchr("TIJVGEFK",code))) {
        game.opt.eye=game.opt.showCar=drone=false;
        game.opt.vfov=50; game.opt.lens=game.opt.sunSet=false;
        if (code!='X') customStart=false;
        game.reverseStop=false;
        game.reverser={};
        game.controls={};
        elapsed=game.time=0;
        if (code>='0' && code<='9') spawnIndex=(code-'0'+9)%10;
        if (code=='T') {spawnIndex=0; game.startTour();}
        else if (code=='I') game.startCauseway();
        else if (code=='J') game.startArrival();
        else if (const char* at=std::strchr("VGEFK",code))
            game.startDrive(drivestarts::all[std::string_view("VGEFK").find(*at)]);
        else {
            game.jump(spawnIndex);
            if (customStart) game.motion.reset(picked.p,picked.yaw);
        }
        game.updateSound();
    } else switch(code) {
        case 'P': game.toggleDemo(); break;
        case 'D':
        case 'A': // go back to the previous journey
            if (code=='D') game.recover();
            else if (!game.returnToPrevious()) break;
            if (drone) fly(false);
            elapsed=game.time=0;
            game.controls={};
            game.updateSound();
            break;
        case 'C':
            if (drone) fly(false);
            else game.camera=(game.camera+1)%3;
            game.centreView(); break;
        case 'N': game.night=!game.night; break;
        case 'H': game.haze=!game.haze; break;
        case 'B': game.blueSky=!game.blueSky; break;
        case 'L': game.night=false; game.sunSlot=(game.sunSlot+1)%film::sunPresets; break;
        case 'U': fly(!drone); break;
        case 'Z': game.centreView(); break;
        case 'Q': game.reverser.release(); break;
        case '!': game.takeOver({1}); break;
    }
}
WEB void lighting(int sun, int haze, int blue) {
    game.night=sun<0;
    if (sun>=0) game.sunSlot=sun%film::sunPresets;
    game.haze=haze; game.blueSky=blue;
}
WEB void placeCar(float x,float z,float yaw) {
    auto p=game.motion.spawnNear({x,0,z},yaw);
    picked=p;
    customStart=true;
    action('X');
    game.updateSound();
}
WEB bool canReturn() { return game.hasPrevious; }
// A map camera has no dependency on the last road pose. Keep street life
// running and cull it from this same eye, including while changing islands.
WEB void observe(float x,float y,float z,float heading,float pitch,float vfov) {
    game.opt.eye=drone=true;
    game.opt.showCar=false;
    game.lookYaw=game.lookPitch=0;
    game.opt.freeCamera={{x,y,z},heading,pitch};
    game.opt.vfov=vfov*180/pearlPi;
}
WEB bool endOfRoad() {
    if (!game.opt.demo || game.opt.arrival || game.opt.causeway) return false;
    const auto v=game.motion.pilotPath();
    return v.terminal && v.length-v.along<6 && v.distance<2;
}
// Optional review telemetry. Use doubles here so OSM IDs survive the trip.
WEB const double* pilotPath() {
    if (!game.opt.demo || game.opt.arrival || game.opt.causeway) return nullptr;
    const auto visit=game.motion.pilotPath();
    if (visit.path<0) return nullptr;
    static double values[16];
    values[0]=visit.path; values[1]=visit.connector; values[2]=visit.along;
    values[3]=visit.length; values[4]=visit.distance; values[5]=visit.height;
    auto lane=[&](int offset,Motion::PilotPath::Lane l) {
        const auto& way=game.map.ways[l.way];
        values[offset]=double(way.id);
        values[offset+1]=l.edge; values[offset+2]=l.lane; values[offset+3]=l.reverse?-1:1;
        values[offset+4]=way.get("layer").empty()?NAN:tagFloat(way,"layer",0);
    };
    lane(6,visit.from); lane(11,visit.to);
    return values;
}
WEB float* tick(int steps, float gas, float brake, float turn, int hand, int reverse,
                float pad, float panX, float panY, float dx, float dy, float lift, int fast, int behind) {
    look(dx,dy);
    Controls c{gas,std::max(pad,brake),turn,bool(hand),bool(reverse)};
    for (int i=0;i<steps;++i) {
        if (drone) {
            auto& camera=game.opt.freeCamera;
            const float yaw=camera.yaw+game.lookYaw;
            camera.p+=(forward(yaw)*(gas-brake)+right(yaw)*turn+Vec3{0,lift,0})*(dt*(fast ? 145 : 27));
            camera.p.x=std::clamp(camera.p.x,-3600.f,3500.f);
            camera.p.z=std::clamp(camera.p.z,-2700.f,2400.f);
            camera.p.y=std::clamp(camera.p.y,1.2f,1800.f);
            game.advance({},false,0,panX,panY);
        } else game.advance(c,brake>0,pad,panX,panY,behind!=0);
    }
    elapsed+=steps*dt;
    return status();
}
WEB const Packet* renderFrame(int width,int height,int quality,int shadows,int water) {
    const bool software=quality<0;
    quality=std::max(0,quality);
    vehicles::setViewerDistances(software ? 12.f : quality==0 ? 29.f : 60.f, 450.f);
    Frame frame=game.frame(&motionParts);
    if (!game.opt.lens && !game.opt.eye && height>width) frame.camera.fov=1.18f;
    // In the drone and film cameras, keep sun coverage on the ground even
    // when the eye sits above the normal street-level cascade range.
    const float altitude=std::clamp(frame.camera.p.y-16.f,0.f,4800.f);
    std::array<float,CascadeCount> limits{splits[0]+altitude*1.4f,
        splits[1]+altitude*3.6f,splits[2]+altitude*6.5f};
    View view(frame,width,height,limits);
    collect(frame,view,quality,shadows,water,software);
    status();
    return &packet;
}
WEB const float* stereo(int n) {
    static float block[2*8192];
    if (n<=0 || n>8192) return nullptr;
    generator.render(game.sound.snapshot(),block,block+n,n);
    return block;
}
// Camera manifests use the same command-line parser as native captures.
WEB char* shotBuffer() { static char text[1024]; return text; }
WEB int setShot() {
    std::istringstream stream(shotBuffer());
    std::vector<std::string> args;
    for (std::string word; stream>>word;) args.push_back(word);
    capture::Options opt;
    if (!capture::parse(args,opt)) return 0;
    game.sunSlot=0; drone=customStart=game.reverseStop=false;
    game.prepare(opt); elapsed=0; game.holdAtStart=false;
    game.updateSound();
    return 1;
}
