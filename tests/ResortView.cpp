// Optional placement diagnostic. Use the existing CPU rasteriser to view just
// the hotel, survey footprints and furnishings. No world build or GPU needed.
#include "LandmarksHotels.hpp"
#include "Map.hpp"
#include "RenderScene.hpp"
#include "VehiclesView.hpp"

using namespace pearl;
int main(int argc,char** argv) {
    if(argc!=2) return 2;
    Scene s;
    auto map=loadMap("assets/pearl.map");
    Geo base;
    base.box({0,-1.65f,-730},{600,.3f,650},{.046f,.451f,.481f},Paint);
    for(auto& w:map.ways) {
        auto kind=w.get("pearl");
        if(w.id==10705010) landmarks::marsa(s,w);
        if(w.id==15 && kind=="land")
            base.extrude(w.pts,-1.58f,1.475f,{.791f,.739f,.638f},Stone);
        if(w.id==151528202) base.extrude(w.pts,-.14f,.065f,{.883f,.794f,.652f},Sand);
        if(w.pts.empty() || length(w.pts.front()-Vec3{0,0,-710})>180) continue;
        if(kind=="building" && w.id!=10705010)
            base.extrude(w.pts,-.12f,buildingHeight(w),landmarks::ivory);
        if(kind=="path") base.ribbon(w.pts,2,landmarks::ivory,Pavers,-.018f);
        if(kind=="road") base.ribbon(w.pts,surveyedRoadWidth(w),{.37f,.36f,.347f},Asphalt);
        if(kind=="area" && w.get("man_made")=="pier")
            base.extrude(w.pts,-1.55f,.84f,{.584f,.503f,.392f},Wood);
    }
    landmarks::put(s,base.finish(s),{});
    Frame frame;
    Vec3 eye{146,116,-943}, aim{-11,8,-712};
    std::string view=argv[1];
    if(view=="plan") {eye={-9,290,-732};aim={-9,0,-732.01f};}
    if(view=="pool") {eye={9,47,-789};aim={-21,6,-707};}
    if(view=="club") {eye={167,63,-703};aim={67,2,-662};}
    if(view=="beach") {eye={45,21,-806};aim={-4,1,-749};}
    Vec3 dir=unit(aim-eye);
    frame.camera={eye,std::atan2(dir.x,-dir.z),std::asin(dir.y),0,view=="plan"?.981f:.683f};
    vehview::Image im(1440,810);
    im.sky(frame.sun);
    for(auto& mesh:s.meshes) for(auto& v:mesh.v) {
        // The CPU diagnostic has no branch or window atlas.
        if(v.mat==Leaves && v.u>=2) v.c={.238f,.453f,.147f};
        if(v.mat==Facade) v.c={.251f,.302f,.308f};
    }
    for(auto& i:s.objects) {
        auto& mesh=s.meshes[i.mesh];
        auto p=render::place(i,render::bounds(mesh));
        float d=length(p.world.centre-eye);
        if(d<i.nearD || d>=i.farD) continue;
        vehview::draw(im,mesh,i,frame.camera,float(im.w)/im.h,i.mesh);
    }
    return im.save("/dev/stdout")?0:1;
}
