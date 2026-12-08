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
 DFConfig c{16,16,8,1,42};World w(df_create(&c),df_destroy);CHECK(w);auto initial=save(w.get());CHECK(!df_journal_begin(w.get()));CHECK(df_enable_safe_thermal_routes(w.get())==-2);CHECK(!df_enable_unrestricted_hydrology(w.get())&&!df_enable_populated_thermal(w.get())&&!df_enable_thermal_hazards(w.get()));
 auto legacy=save(w.get());CHECK(legacy[4]==22);CHECK(!df_enable_safe_thermal_routes(w.get()));CHECK(!df_enable_safe_thermal_routes(w.get()));
 DFPoint a{1,2,4},b{5,2,4};DFPoint path[100];DFRouteStats st{};CHECK(df_plan_route(w.get(),a,b,1000,path,100,&st)==5);
 CHECK(!df_add_heat(w.get(),3,2,4));int n=df_plan_route(w.get(),a,b,1000,path,100,&st);CHECK(n==7);for(int i=0;i<n;++i)CHECK(path[i].x!=3||path[i].y!=2);CHECK(df_plan_route(w.get(),a,b,1,path,100,&st)==-4);CHECK(df_plan_route(w.get(),a,{3,2,4},1000,path,100,&st)==-2);
 CHECK(!df_remove_heat(w.get(),3,2,4));CHECK(df_plan_route(w.get(),a,b,1000,path,100,&st)==5);
 CHECK(!df_add_heat(w.get(),3,2,4));CHECK(!df_designate_stockpile(w.get(),5,2,4));CHECK(!df_supply_seed(w.get(),1,2,4));
 for(int i=0;i<100;++i){CHECK(!df_step(w.get(),1));DFDwarf d{};CHECK(df_copy_dwarves(w.get(),&d,1)==1&&d.health==10000);if(i==10){auto cp=save(w.get());CHECK(cp[4]==23);World r(df_load(cp.data(),uint32_t(cp.size())),df_destroy);CHECK(r&&save(r.get())==cp);CHECK(!df_step(r.get(),1)&&!df_step(w.get(),1)&&save(r.get())==save(w.get()));}}
 CHECK(audit(w.get(),c,0,0));std::vector<DFCommand> cmds(df_journal_count(w.get()));CHECK(df_journal_copy(w.get(),cmds.data(),int(cmds.size()))==int(cmds.size()));DFStats ticks{};CHECK(!df_get_stats(w.get(),&ticks));World replay(df_replay(initial.data(),uint32_t(initial.size()),cmds.data(),int(cmds.size()),ticks.tick),df_destroy);CHECK(replay&&save(replay.get())==save(w.get()));std::cout<<"Safe route detour, cooling recovery, bounded search, worker survival, conservation, save/load and replay passed\n";
 World f(df_create(&c),df_destroy);CHECK(f&&!df_enable_unrestricted_hydrology(f.get())&&!df_enable_populated_thermal(f.get())&&!df_enable_thermal_hazards(f.get())&&!df_enable_safe_thermal_routes(f.get()));
 CHECK(!df_designate_stockpile(f.get(),1,0,4)&&!df_designate_farm(f.get(),4,4,4)&&!df_supply_seed(f.get(),3,4,4)&&!df_queue_plant(f.get(),4,4,4));DFFarm plot{};
 for(int i=0;i<500;++i){CHECK(!df_step(f.get(),1)&&df_copy_farms(f.get(),&plot,1)==1);if(plot.state==2)break;}CHECK(plot.state==2&&plot.remaining==120);
 for(int i=0;i<10;++i)CHECK(!df_add_heat(f.get(),4,4,4));CHECK(!df_step(f.get(),1)&&df_copy_farms(f.get(),&plot,1)==1&&plot.remaining==120);
 DFThermalTile t{};for(int i=0;i<20;++i){CHECK(!df_get_thermal_tile(f.get(),4,4,4,&t));if(t.temperature<335)break;CHECK(!df_remove_heat(f.get(),4,4,4));}
 CHECK(!df_step(f.get(),1)&&df_copy_farms(f.get(),&plot,1)==1&&plot.remaining==119);CHECK(!df_step(f.get(),200)&&df_copy_farms(f.get(),&plot,1)==1&&plot.state==0&&df_copy_items(f.get(),nullptr,0)==2&&audit(f.get(),c,0,0));std::cout<<"Heated crop pause, cooling recovery and harvest passed\n";

 CHECK(!df_designate_stonework(f.get(),8,8,4)&&!df_queue_recipe(f.get(),6,8,8,4));DFConstruction job{};bool assigned=false;
 for(int i=0;i<500;++i){CHECK(!df_step(f.get(),1)&&df_copy_construction(f.get(),&job,1)==1);if(job.worker){assigned=true;break;}}CHECK(assigned);
 for(int i=0;i<10;++i)CHECK(!df_add_heat(f.get(),8,8,4));CHECK(!df_step(f.get(),1)&&df_copy_construction(f.get(),&job,1)==1&&!job.worker&&job.progress==0&&df_copy_items(f.get(),nullptr,0)==2);
 for(int i=0;i<20;++i){CHECK(!df_get_thermal_tile(f.get(),8,8,4,&t));if(t.temperature<335)break;CHECK(!df_remove_heat(f.get(),8,8,4));}
 CHECK(!df_step(f.get(),500));DFItem produced[2];CHECK(df_copy_items(f.get(),produced,2)==2&&df_copy_construction(f.get(),nullptr,0)==0&&(produced[0].type==10||produced[1].type==10)&&audit(f.get(),c,0,0));std::cout<<"Thermal manufacturing interruption, reservation release and cooking recovery passed\n";

}
