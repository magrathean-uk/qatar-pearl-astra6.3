#define main probe_bake_main_for_test
#include "bake.cpp"
#undef main
#include <cassert>
int main(){pearl::MapData map;pearl::Way ground;ground.id=1;ground.tags["highway"]="residential";ground.pts={{-50,0,0},{50,0,0}};pearl::Way bridge=ground;bridge.id=2;bridge.pts={{-50,10,0},{50,10,0}};map.ways={ground,bridge};auto probes=placeProbes(map,3500);bool low=false,high=false;for(auto p:probes)if(fabsf(p.x)<20&&fabsf(p.z)<1){low|=fabsf(p.y-1.65f)<.01f;high|=fabsf(p.y-11.65f)<.01f;}assert(low&&high);pearl::Way loop;loop.id=3;loop.closed=true;loop.tags["highway"]="residential";loop.pts={{0,0,0},{100,0,0},{100,0,100}};map.ways={loop};probes=placeProbes(map,3500);bool closing=false;for(auto p:probes)if(hypotf(p.x-50,p.z-50)<20)closing=true;assert(closing);puts("grade separation and closed-road coverage passed");}
