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
 DFConfig c{16,16,8,1,42};World w(df_create(&c),df_destroy);CHECK(w);auto initial=save(w.get());CHECK(!df_journal_begin(w.get()));
 CHECK(df_enable_populated_thermal(w.get())==-2);CHECK(!df_enable_unrestricted_hydrology(w.get()));
 CHECK(!df_add_water(w.get(),12,12,4));CHECK(df_enable_populated_thermal(w.get())==-2);CHECK(!df_drain_water(w.get(),12,12,4));
 DFDwarf d{};CHECK(df_copy_dwarves(w.get(),&d,1)==1&&d.x==0&&d.y==0&&d.z==4);
 // Four independent chambers: worker, stockpile with seed, workshop, empty.
 CHECK(!df_place_wall(w.get(),1,0,4)&&!df_place_wall(w.get(),0,1,4));
 for(auto p:std::vector<DFPoint>{{5,5,4},{9,9,4},{13,13,4}}){for(auto q:std::vector<DFPoint>{{p.x-1,p.y,p.z},{p.x+1,p.y,p.z},{p.x,p.y-1,p.z},{p.x,p.y+1,p.z}})CHECK(!df_place_wall(w.get(),q.x,q.y,q.z));}
 CHECK(!df_designate_stockpile(w.get(),5,5,4)&&!df_supply_seed(w.get(),5,5,4)&&!df_designate_stonework(w.get(),9,9,4));
 CHECK(!df_enable_populated_thermal(w.get())&&!df_enable_populated_thermal(w.get()));
 for(auto p:std::vector<DFPoint>{{0,0,4},{5,5,4},{9,9,4},{13,13,4}})for(int k=0;k<7;++k)CHECK(!df_add_magma(w.get(),p.x,p.y,p.z));
 CHECK(!df_step(w.get(),200)&&audit(w.get(),c,0,28));
 for(auto p:std::vector<DFPoint>{{0,0,4},{5,5,4},{9,9,4},{13,13,4}}){DFTile t{};CHECK(!df_get_tile(w.get(),p.x,p.y,p.z,&t)&&phase(w.get(),p.x,p.y,p.z).rock==7);CHECK(t.material==(p.x==13?1:0));}
 CHECK(df_copy_items(w.get(),nullptr,0)==1);CHECK(df_copy_dwarves(w.get(),&d,1)==1&&d.x==0&&d.y==0&&d.z==4&&d.health>0);
 CHECK(df_designate_wall(w.get(),0,0,4)==-2&&df_place_wall(w.get(),0,0,4)==-2);
 CHECK(df_connected(w.get(),13,13,4,13,13,4)!=1&&df_connected(w.get(),0,0,4,0,0,4)==1);
 auto cp=save(w.get());CHECK(cp.size()>8&&cp[4]==21);World r(df_load(cp.data(),uint32_t(cp.size())),df_destroy);CHECK(r&&save(r.get())==cp);
 auto bad=cp;bad[4]=20;checksum(bad);World rejected(df_load(bad.data(),uint32_t(bad.size())),df_destroy);CHECK(!rejected);
 // Continue both simulations identically.
 CHECK(!df_step(w.get(),100)&&!df_step(r.get(),100)&&save(w.get())==save(r.get())&&audit(w.get(),c,0,28));
 std::vector<DFCommand> cmds(df_journal_count(w.get()));CHECK(df_journal_copy(w.get(),cmds.data(),int(cmds.size()))==int(cmds.size()));DFStats ticks{};CHECK(!df_get_stats(w.get(),&ticks));World replay(df_replay(initial.data(),uint32_t(initial.size()),cmds.data(),int(cmds.size()),ticks.tick),df_destroy);CHECK(replay&&save(replay.get())==save(w.get()));
 // Exercise coupled hydraulic and phase processing in a populated world.
 CHECK(!df_set_hydraulic_boundary(w.get(),1,12,2,4)&&!df_set_hydraulic_boundary(w.get(),2,13,2,4));
 for(int k=0;k<100;++k){CHECK(!df_step(w.get(),1));DFPhaseStats ps{};CHECK(!df_get_phase_stats(w.get(),&ps)&&audit(w.get(),c,ps.water_added-ps.water_removed,28));}
 auto hc=save(w.get());World h(df_load(hc.data(),uint32_t(hc.size())),df_destroy);CHECK(h&&save(h.get())==hc);
 CHECK(!df_step(w.get(),20)&&!df_step(h.get(),20)&&save(w.get())==save(h.get()));
 cmds.resize(df_journal_count(w.get()));CHECK(df_journal_copy(w.get(),cmds.data(),int(cmds.size()))==int(cmds.size())&&!df_get_stats(w.get(),&ticks));
 replay.reset(df_replay(initial.data(),uint32_t(initial.size()),cmds.data(),int(cmds.size()),ticks.tick));CHECK(replay&&save(replay.get())==save(w.get()));
 std::cout<<"populated hydraulic boundaries and independent per-tick accounting passed\n";
 std::cout<<"populated initialization, occupied worker/stockpile/workshop deposits, empty rock formation, conservation, version 21 restore and replay passed\n";
}
