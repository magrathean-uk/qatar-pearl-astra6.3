#include "World.hpp"
#include "LandmarksGateway.hpp"
#include "LandmarksGewan.hpp"
#include "LandmarksHotels.hpp"
#include "LandmarksHilton.hpp"
#include "RubbiVillas.hpp"
#include "MarinaVillas.hpp"
#include "VeneziaLions.hpp"
#include "VeneziaSun.hpp"
#include "NobiliLink.hpp"
#include "PortoWelcome.hpp"
#include "VivaBasin.hpp"
#include "PoolSplash.hpp"
#include "PoolPanels.hpp"
#include "PoolSlides.hpp"
#include "PoolClub.hpp"
#include "PoolFence.hpp"
#include "AvenueFrames.hpp"
#include "LandmarksMarsaSpan.hpp"
#include "RegisPodium.hpp"
#include "RegisMonuments.hpp"
#include "RegisService.hpp"
#include <optional>

namespace pearl {
void buildLandmarks(Scene& scene,const MapData& map) {
    using namespace landmarks;
    const Way *deck=nullptr,*exit=nullptr;
    std::optional<Gateway> gateway;
    for(const auto& w:map.ways) {
        if(w.pts.size()<2) continue;
        if(w.id==kGewanDeck) deck=&w;
        if(w.id==kGewanExit) exit=&w;
        if(!w.closed || w.pts.size()<3 || w.get("pearl")!="building") continue;
        switch(w.id) {
            case 539858476:
            case 548147178:
                if(!gateway) gateway.emplace(scene);
                gateway->tower(w,w.id==548147178);
                break;
            case 10705010: marsa(scene,w); break;
            case 876258916: landmarks::regis(scene,w); break;
            case 1265637402: hilton(scene,w); break;
        }
    }
    if(deck) gewan(scene,*deck,exit);
    rubbi::build(scene,map);
    venezia::build(scene,map);
    marsaspan::build(scene,map);
    regispodium::build(scene,map);
    regismonuments::build(scene,map);
    service::build(scene,map);
    marinavillas::build(scene,map);
    nobili::build(scene,map);
    porto::build(scene,map);
    viva_basin::build(scene,map);
    avenue::build(scene,map);
    veneziasun::build(scene,map);
    poolslides::build(scene,map);
    poolsplash::build(scene,map);
    poolpanels::build(scene,map);
    poolclub::build(scene,map);
    poolfence::build(scene,map);
}
} // namespace pearl
