#include "fortress.h"
#include <vector>
#include <memory>
#include <iostream>
#include <chrono>
#include <algorithm>
#define CHECK(x) do{if(!(x)){std::cerr<<#x<<" line "<<__LINE__<<'\n';return 1;}}while(0)
using World=std::unique_ptr<DFWorld,decltype(&df_destroy)>;
static std::vector<uint8_t> save(DFWorld* w){uint32_t n=0;if(df_save_size(w,&n))return {};std::vector<uint8_t> b(n);if(df_save(w,b.data(),n))return {};return b;}
static void put(std::vector<uint8_t>& b,size_t at,uint32_t v){for(int i=0;i<4;++i)b[at+i]=uint8_t(v>>(8*i));}
static void checksum(std::vector<uint8_t>& b){uint32_t h=2166136261u;for(size_t i=0;i<b.size()-4;++i)h=(h^b[i])*16777619u;put(b,b.size()-4,h);}
static DFPhaseTile phase(DFWorld* w,int x,int y,int z){DFPhaseTile p{};if(df_get_phase_tile(w,x,y,z,&p))p.water=UINT32_MAX;return p;}
static bool audit(DFWorld* w,DFConfig c,uint64_t water,uint64_t magma){uint64_t e=0,wa=0,ma=0,vapor=0,rock=0;DFThermalStats s{};DFFluidStats f{};if(df_get_thermal_stats(w,&s)||df_get_fluid_stats(w,&f)||s.probes>4096||f.probes>4096)return false;std::vector<DFThermalTile> layer(c.width*c.height);std::vector<DFTile> terrain(layer.size());for(int z=0;z<c.levels;++z){if(df_copy_thermal_layer(w,z,layer.data(),int(layer.size()))!=int(layer.size())||df_copy_layer(w,z,terrain.data(),int(layer.size()))!=int(layer.size()))return false;for(int y=0;y<c.height;++y)for(int x=0;x<c.width;++x){auto p=phase(w,x,y,z);auto t=layer[y*c.width+x];if(p.water+p.magma+p.rock>7||p.steam>7||p.latent!=800*p.steam+400*p.magma||t.energy<p.latent||t.temperature!=(t.energy-p.latent)/(8+p.water+p.magma+p.rock+p.steam)||p.magma!=t.magma||p.water!=uint32_t(terrain[y*c.width+x].water)||((p.water||p.magma||p.rock||p.steam)&&terrain[y*c.width+x].material&&!(p.rock==7&&!p.steam&&!p.water&&!p.magma&&terrain[y*c.width+x].material==1&&terrain[y*c.width+x].hardness==8)))return false;e+=t.energy;wa+=p.water;ma+=p.magma;vapor+=p.steam;rock+=p.rock;}}DFPhaseStats ps{};if(df_get_phase_stats(w,&ps)||!ps.enabled||ps.water!=wa||ps.steam!=vapor||ps.rock!=rock||ps.magma!=ma||ps.latent!=800*vapor+400*ma||ps.latent+ps.sensible!=e||ps.water_added<ps.water_removed||ps.water_added-ps.water_removed!=water||ps.magma_added<ps.magma_removed||ps.magma_added-ps.magma_removed!=magma||ps.evaporated<ps.condensed||ps.evaporated-ps.condensed!=vapor)return false;return wa+vapor==water&&ma+rock==magma&&wa==f.volume&&ma==s.magma_volume&&e==s.energy&&e==uint64_t(c.width)*c.height*c.levels*2344+s.energy_added-s.energy_removed;}
int main(){
 DFConfig c{16,16,8,1,42};World w(df_create(&c),df_destroy);CHECK(w);auto initial=save(w.get());CHECK(!df_journal_begin(w.get()));CHECK(df_enable_thermal_hazards(w.get())==-2);CHECK(!df_enable_unrestricted_hydrology(w.get())&&!df_enable_populated_thermal(w.get()));
 CHECK(!df_place_wall(w.get(),1,0,4)&&!df_place_wall(w.get(),0,1,4));
 auto legacy=save(w.get());CHECK(legacy[4]==21);CHECK(!df_enable_thermal_hazards(w.get())&&!df_enable_thermal_hazards(w.get())); CHECK(!df_enable_environmental_telemetry(w.get()));
 for(int i=0;i<20;++i)CHECK(!df_add_heat(w.get(),0,0,4));
 CHECK(!df_step(w.get(),1));DFDwarf d{};CHECK(df_copy_dwarves(w.get(),&d,1)==1&&d.health<10000&&d.health>0);std::cout<<"first tick health "<<d.health<<'\n';
 DFEnvironmentalStats env{}; CHECK(!df_get_environmental_stats(w.get(),&env)&&env.temperature_damage==344&&env.actual_health_lost==344&&env.evacuation_attempts==1&&env.evacuation_failures==1); auto cp=save(w.get());CHECK(cp[4]==24); auto bad=cp; put(bad,12+11*8,0xffffffffu); checksum(bad); World rejected(df_load(bad.data(),uint32_t(bad.size())),df_destroy); CHECK(!rejected);World r(df_load(cp.data(),uint32_t(cp.size())),df_destroy);CHECK(r&&save(r.get())==cp);CHECK(!df_step(w.get(),10)&&!df_step(r.get(),10)&&save(w.get())==save(r.get())&&audit(w.get(),c,0,0));
 std::vector<DFCommand> cmds(df_journal_count(w.get()));CHECK(df_journal_copy(w.get(),cmds.data(),int(cmds.size()))==int(cmds.size()));DFStats ticks{};CHECK(!df_get_stats(w.get(),&ticks));World replay(df_replay(initial.data(),uint32_t(initial.size()),cmds.data(),int(cmds.size()),ticks.tick),df_destroy);CHECK(replay&&save(replay.get())==save(w.get()));
 for(int i=0;i<100;++i){CHECK(!df_add_heat(w.get(),0,0,4));CHECK(!df_step(w.get(),1));} CHECK(!df_get_environmental_stats(w.get(),&env)&&env.thermal_deaths==1&&env.mixed_deaths==0); CHECK(df_copy_dwarves(w.get(),&d,1)==1&&d.health==0); auto fatal=save(w.get()); World dead(df_load(fatal.data(),uint32_t(fatal.size())),df_destroy);CHECK(dead&&save(dead.get())==fatal); CHECK(!df_step(w.get(),10)); DFEnvironmentalStats after{};CHECK(!df_get_environmental_stats(w.get(),&after)&&after.thermal_deaths==1&&after.actual_health_lost==env.actual_health_lost); World e(df_create(&c),df_destroy);CHECK(e&&!df_enable_unrestricted_hydrology(e.get())&&!df_enable_populated_thermal(e.get())&&!df_enable_thermal_hazards(e.get())&&!df_enable_environmental_telemetry(e.get()));for(int i=0;i<10;++i)CHECK(!df_add_heat(e.get(),0,0,4));CHECK(!df_step(e.get(),1));CHECK(df_copy_dwarves(e.get(),&d,1)==1&&(d.x!=0||d.y!=0)&&d.health>0);CHECK(audit(e.get(),c,0,0)); DFEnvironmentalStats escaped{}; CHECK(!df_get_environmental_stats(e.get(),&escaped)&&escaped.evacuation_attempts==1&&escaped.evacuation_steps==1&&escaped.evacuation_failures==0);std::cout<<"thermal escape, conservation, version 24 continuation and replay passed\n";
 World flood(df_create(&c),df_destroy); CHECK(flood&&!df_enable_unrestricted_hydrology(flood.get())&&!df_enable_populated_thermal(flood.get())&&!df_enable_thermal_hazards(flood.get())&&!df_enable_environmental_telemetry(flood.get()));
 CHECK(!df_place_wall(flood.get(),1,0,4)&&!df_place_wall(flood.get(),0,1,4));
 for(int j=0;j<7;++j) CHECK(!df_add_water(flood.get(),0,0,4));
 CHECK(!df_step(flood.get(),1)); DFEnvironmentalStats fs{}; CHECK(!df_get_environmental_stats(flood.get(),&fs)&&fs.drowning_damage==100&&fs.actual_health_lost==100&&fs.temperature_damage==0); CHECK(audit(flood.get(),c,7,0));
 CHECK(!df_step(flood.get(),120)); CHECK(!df_get_environmental_stats(flood.get(),&fs)&&fs.drowning_deaths==1&&fs.mixed_deaths==0); CHECK(audit(flood.get(),c,7,0));
 std::cout<<"Successful evacuation, corrupt counters, drowning casualty passed\n";
 World route(df_create(&c),df_destroy); CHECK(route&&!df_enable_unrestricted_hydrology(route.get())&&!df_enable_populated_thermal(route.get())&&!df_enable_thermal_hazards(route.get())&&!df_enable_safe_thermal_routes(route.get())&&!df_enable_environmental_telemetry(route.get()));
 CHECK(!df_designate_stockpile(route.get(),12,0,4)&&!df_supply_seed(route.get(),0,0,4));
 for(int j=0;j<50;++j){CHECK(!df_step(route.get(),1));CHECK(df_copy_dwarves(route.get(),&d,1)==1);if(d.x>=2&&d.x<=8&&d.y==0)break;}
 CHECK(d.x>=2&&d.x<=8&&d.y==0); int hx=d.x+2;
 CHECK(!df_add_heat(route.get(),hx,0,4)); CHECK(!df_step(route.get(),1)); DFEnvironmentalStats rs{}; CHECK(!df_get_environmental_stats(route.get(),&rs)&&rs.route_invalidations==1); CHECK(df_copy_dwarves(route.get(),&d,1)==1&&d.health==10000);
 CHECK(!df_step(route.get(),100)); CHECK(audit(route.get(),c,0,0));
 std::cout<<"Dynamic cached-route invalidation passed\n";

}
