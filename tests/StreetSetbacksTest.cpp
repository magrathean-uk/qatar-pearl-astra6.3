#include "Geo.hpp"
#include "Map.hpp"
#include "RenderScene.hpp"
#include "World.hpp"
#include <algorithm>
#include <array>
#include <iostream>
#include <stdexcept>

namespace {
using namespace pearl;

// Fixed centre lines in survey metres, including the curved connectors.
// Separate chains keep the overhanging ends of lanes at roundabouts.
// No graph, instance or mesh ordinals. See docs/StreetSetbacks.md.
struct Point { float x,z; operator Vec3() const {return {x,0,z};} };
struct Site {
    int64_t building, road;
    int bays,glazed;
    std::vector<Point> ceilings;
    std::vector<std::vector<Point>> tracks;
};
const Site sites[]{
    {489858906,120453631,80,80,{{-1026.267f,535.163f}},{
        {{-1032.340f,534.379f},{-1027.980f,534.299f}},
        {{-1026.843f,534.103f},{-1022.693f,532.713f}},
        {{-1021.679f,532.193f},{-1018.139f,529.643f}},
        {{-1017.328f,528.851f},{-1014.698f,525.371f}},
        {{-1035.265f,533.443f},{-1033.210f,533.995f},{-1032.476f,534.165f},{-1032.100f,534.232f},
         {-1031.709f,534.285f},{-1031.296f,534.322f},{-1030.855f,534.342f},{-1030.378f,534.343f}},
        {{-1029.942f,534.335f},{-1029.007f,534.303f},{-1028.585f,534.276f},{-1027.798f,534.192f},
         {-1027.420f,534.133f},{-1027.045f,534.062f},{-1026.275f,533.877f},{-1025.867f,533.761f},
         {-1024.976f,533.478f}},
        {{-1024.561f,533.339f},{-1023.680f,533.029f},{-1023.287f,532.876f},{-1022.562f,532.562f},
         {-1022.220f,532.394f},{-1021.884f,532.214f},{-1021.205f,531.810f},{-1020.852f,531.580f},
         {-1020.086f,531.046f}},
        {{-1019.732f,530.791f},{-1018.985f,530.235f},{-1018.655f,529.973f},{-1018.058f,529.460f},
         {-1017.782f,529.198f},{-1017.514f,528.928f},{-1016.987f,528.343f},{-1016.718f,528.019f},
         {-1016.145f,527.285f}},
    }},
    {876258913,1070409759,28,28,{},{
        {{-939.792f,-518.532f},{-990.862f,-594.862f}},
    }},
    {548166255,1525639801,28,28,{},{
        {{-430.360f,-402.216f},{-429.456f,-402.632f},{-428.633f,-403.192f},{-427.874f,-403.830f},
         {-427.173f,-404.536f},{-426.601f,-405.351f},{-426.080f,-406.198f},{-425.109f,-407.936f},
         {-424.639f,-408.811f},{-424.203f,-409.706f},{-423.787f,-410.607f},{-423.388f,-411.519f},
         {-423.027f,-412.443f},{-422.334f,-414.307f},{-421.625f,-416.158f},{-421.030f,-418.058f},
         {-420.738f,-420.013f},{-420.721f,-420.996f},{-420.733f,-421.991f},{-420.844f,-422.972f}},
    }},
    {874818609,1525687720,12,10,{{-3270.959f,459.074f}},{
        {{-3266.567f,466.262f},{-3266.789f,465.302f},{-3267.121f,464.376f},{-3267.555f,463.478f},
         {-3268.116f,462.666f},{-3268.741f,461.897f},{-3269.408f,461.165f},{-3270.138f,460.515f},
         {-3270.930f,459.952f},{-3271.774f,459.479f},{-3272.667f,459.069f},{-3273.585f,458.680f},
         {-3274.491f,458.263f},{-3275.393f,457.880f},{-3276.315f,457.605f},{-3277.265f,457.434f},
         {-3278.232f,457.367f},{-3279.218f,457.373f},{-3280.206f,457.433f}},
    }},
    {772106076,256499044,18,18,{},{
        {{-668.816f,-819.416f},{-660.366f,-801.927f},{-652.105f,-783.447f}},
    }},
    {613834497,256499044,43,43,{{-671.370f,-845.027f}},{
        {{-673.059f,-839.603f},{-672.920f,-845.715f}},
        {{-673.039f,-845.155f},{-671.456f,-848.964f},{-670.916f,-850.117f},{-670.299f,-851.176f},
         {-669.589f,-852.176f},{-668.762f,-853.144f},{-662.224f,-860.151f}},
        {{-672.995f,-842.424f},{-672.949f,-843.519f},{-672.909f,-844.014f},{-672.856f,-844.484f},
         {-672.789f,-844.936f},{-672.705f,-845.377f},{-672.603f,-845.814f},{-672.482f,-846.255f},
         {-672.340f,-846.706f},{-672.176f,-847.175f},{-671.775f,-848.195f}},
    }},
    {771295825,479775800,77,77,{{-15.582f,463.657f}},{
        {{-21.591f,454.517f},{-17.273f,459.708f},{-8.285f,468.948f},{0.996f,477.602f},
         {17.645f,489.993f}},
    }},
    {155286893,618658225,68,68,
     {{-690.564f,773.672f},{-688.937f,769.355f},{-692.307f,764.838f},{-689.913f,759.382f}},{
        {{-683.432f,777.466f},{-684.071f,777.619f},{-684.664f,777.620f},{-685.214f,777.484f},
         {-685.722f,777.227f},{-686.192f,776.865f},{-686.625f,776.412f},{-687.024f,775.886f},
         {-687.391f,775.301f},{-687.729f,774.673f},{-688.040f,774.017f},{-688.326f,773.350f},
         {-688.591f,772.687f}},
        {{-690.883f,774.207f},{-689.794f,776.287f},{-689.405f,777.085f},{-689.109f,777.777f},
         {-688.897f,778.402f}},
        {{-693.910f,760.414f},{-692.038f,770.193f},{-691.868f,771.160f},{-691.637f,772.128f},
         {-691.356f,773.052f},{-691.013f,773.961f},{-690.548f,774.841f},{-690.024f,775.663f},
         {-689.442f,776.462f},{-686.914f,779.540f}},
        {{-684.729f,777.666f},{-687.332f,774.630f},{-688.041f,773.685f},{-688.578f,772.720f},
         {-688.976f,771.690f},{-689.250f,770.541f},{-691.153f,759.331f}},
    }},
    {1319896352,1356593914,46,46,{{-1227.592f,-798.229f}},{
        {{-1235.051f,-818.220f},{-1216.139f,-774.876f}},
    }},
    {876258851,151541743,12,12,{{-453.875f,-364.218f}},{
        {{-457.372f,-376.812f},{-457.657f,-375.687f},{-457.817f,-374.576f},{-457.853f,-373.487f},
         {-457.767f,-372.428f},{-457.560f,-371.405f},{-457.234f,-370.426f},{-456.790f,-369.498f},
         {-456.230f,-368.628f},{-455.556f,-367.824f},{-454.769f,-367.093f},{-453.870f,-366.442f},
         {-452.861f,-365.878f}},
        {{-458.825f,-368.782f},{-448.997f,-363.987f},{-440.133f,-359.484f},{-437.462f,-358.156f}},
    }},
};

// Clip each triangle to the length of the lane segment and the height of
// the car. The projection of the clipped convex polygon onto the lateral
// axis is an interval, even if all three original vertices miss the lane.
struct Polygon {
    std::array<Vec3,8> pts;
    int n;
    void clip(Vec3 normal,float offset) {
        if (!n) return;
        Polygon out{{},0};
        Vec3 a=pts[n-1];
        float da=dot(a,normal)-offset;
        for (int i=0;i<n;++i) {
            Vec3 b=pts[i];
            float db=dot(b,normal)-offset;
            if ((da<0)!=(db<0)) out.pts[out.n++]=a+(b-a)*(da/(da-db));
            if (db>=0) out.pts[out.n++]=b;
            a=b; da=db;
        }
        *this=out;
    }
};

struct Track {
    Vec3 a,along,right;
    float span;
    Track(Vec3 p,Vec3 q):a(p),along(unit(q-p)),right(cross(along,{0,1,0})),span(length(q-p)) {}
    float gap(Polygon poly) const {
        poly.clip(along,dot(a,along)-.05f);
        poly.clip(-along,-dot(a,along)-span-.05f);
        float lo=1e6f,hi=-1e6f;
        for (int j=0;j<poly.n;++j) {
            float offset=dot(poly.pts[j]-a,right);
            lo=std::min(lo,offset);
            hi=std::max(hi,offset);
        }
        return std::max({0.f,lo,-hi});
    }
};

// Look for a permanent surface, facing the probe, within the given reach.
// Bay glass and other short-range details cannot supply their own backing.
struct Triangle { Vec3 a,b,c; };
bool backed(const std::vector<Triangle>& shell,Vec3 from,Vec3 reach) {
    for (const auto& [a,b,c]:shell) {
        Vec3 e=b-a,f=c-a,r=from-a,h=cross(reach,f),q=cross(r,e);
        float det=dot(e,h);
        if (det<=1e-7f) continue;
        float u=dot(r,h),v=dot(reach,q),t=dot(f,q);
        if (u>=0 && v>=0 && u+v<=det && t>=0 && t<=det) return true;
    }
    return false;
}

bool check(const MapData& map,const Site& site) {
    MapData plot;
    bool road=false;
    for (auto& w:map.ways) {
        if (w.id==site.building && w.get("pearl")=="building") plot.ways.push_back(w);
        if (w.id==site.road && w.get("pearl")=="road") road=true;
    }
    if (plot.ways.size()!=1 || !road) throw std::runtime_error("missing survey geometry");
    Scene scene;
    buildDistricts(scene,plot);
    for (const auto& mesh:scene.meshes)
        if (auto err=Geo::validate(mesh); !err.empty()) throw std::runtime_error(err);
    std::vector<Track> lanes;
    for (const auto& track:site.tracks)
        for (size_t i=1;i<track.size();++i) lanes.emplace_back(track[i-1],track[i]);
    float gap=1e6f;
    int glass=0;
    std::vector<Triangle> shell;
    std::vector<Instance> bays;
    for (auto& obj:scene.objects) {
        const Mesh& m=scene.meshes.at(obj.mesh);
        auto basis=render::rotation(obj.yaw,obj.pitch,obj.roll);
        auto at=[&](uint32_t index) {
            Vec3 p=m.v.at(index).p;
            return obj.p+basis*Vec3{p.x*obj.scale.x,p.y*obj.scale.y,p.z*obj.scale.z};
        };
        bool glazed=false;
        for (size_t i=0;i<m.i.size();i+=3) {
            Vec3 a=at(m.i[i]),b=at(m.i[i+1]),c=at(m.i[i+2]);
            if (obj.nearD==0 && obj.farD>=15000) shell.push_back({a,b,c});
            if (std::min({a.y,b.y,c.y})>2.15f || std::max({a.y,b.y,c.y})<.01f) continue;
            if (m.v[m.i[i]].mat==Facade) glazed=true;
            Polygon poly{{a,b,c},3};
            poly.clip({0,1,0},.01f);
            poly.clip({0,-1,0},-2.15f);
            for (const auto& lane:lanes) gap=std::min(gap,lane.gap(poly));
        }
        if (obj.p.y==0 && obj.nearD==0 && obj.farD<100) {bays.push_back(obj); glass+=glazed;}
    }
    std::cout<<site.building<<" on "<<site.road<<"  "<<gap<<" m, "<<bays.size()<<" bays, "<<glass<<" glazed\n";
    if (bays.size()!=size_t(site.bays) || glass!=site.glazed)
        throw std::runtime_error("changed ground bay or glazing count");
    for (const auto& bay:bays) {
        Vec3 into=forward(bay.yaw);
        Vec3 from=bay.p+Vec3{0,1.56f,0}-into*.02f;
        for (float x:{-2.f,0.f,2.f})
            if (!backed(shell,from+right(bay.yaw)*(x*bay.scale.x),into*.70f))
                throw std::runtime_error("unsupported shopfront");
    }
    for (Vec3 p:site.ceilings)
        if (!backed(shell,p+Vec3{0,2.15f,0},{0,2.25f,0})) throw std::runtime_error("open soffit");
    return gap>=1.2f && gap<3;
}
}

int main() try {
    auto map=loadMap("assets/pearl.map");
    bool ok=true;
    for (auto& site:sites) if (!check(map,site)) ok=false;
    if (!ok) throw std::runtime_error("ground floor intrudes into a lane or is missing");
} catch (const std::exception& error) {
    std::cerr<<"Street setbacks: "<<error.what()<<'\n';
    return 1;
}
