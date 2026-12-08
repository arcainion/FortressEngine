#include "fortress.h"
#include <vector>
#include <memory>
#include <iostream>
#define CHECK(x) do{if(!(x)){std::cerr<<#x<<" line "<<__LINE__<<'\n';return 1;}}while(0)
using W=std::unique_ptr<DFWorld,decltype(&df_destroy)>;
static std::vector<uint8_t> save(DFWorld* w){uint32_t n=0;if(df_save_size(w,&n))return {};std::vector<uint8_t>b(n);if(df_save(w,b.data(),n))return {};return b;}
static void put(std::vector<uint8_t>& b,size_t at,uint32_t v){for(int i=0;i<4;++i)b[at+i]=uint8_t(v>>(8*i));}
static void seal(std::vector<uint8_t>& b){uint32_t h=2166136261u;for(size_t i=0;i<b.size()-4;++i)h=(h^b[i])*16777619u;put(b,b.size()-4,h);}
static int depth(DFWorld* w,int x,int y,int z){DFTile t{};return df_get_tile(w,x,y,z,&t)?-1:t.water;}
static bool audit(DFWorld* w,DFConfig c){DFFluidStats st{};if(df_get_fluid_stats(w,&st))return false;uint64_t n=0;std::vector<DFTile> layer(c.width*c.height);for(int z=0;z<c.levels;++z){if(df_copy_layer(w,z,layer.data(),int(layer.size()))!=int(layer.size()))return false;for(auto t:layer){if(t.water<0||t.water>7||(t.material&&t.water))return false;n+=t.water;}}return n==st.volume&&st.added>=st.removed&&n==st.added-st.removed;}
int main(){DFConfig c{16,16,8,0,42};W w(df_create(&c),df_destroy);CHECK(w);auto cp=save(w.get());CHECK(!df_journal_begin(w.get()));CHECK(!df_enable_hydrology(w.get()));
// Three-cell corridor at z=4, dry barrier in the middle; all other lateral exits closed.
for(auto p:std::vector<DFPoint>{{0,1,4},{1,1,4},{2,1,4},{3,0,4}})CHECK(!df_place_wall(w.get(),p.x,p.y,p.z));
CHECK(!df_set_hydraulic_boundary(w.get(),3,1,0,4));CHECK(df_get_hydraulic_boundary(w.get(),1,0,4)==3);CHECK(df_add_water(w.get(),1,0,4)==-2);
for(int i=0;i<7;++i)CHECK(!df_add_water(w.get(),0,0,4));CHECK(!df_step(w.get(),100));CHECK(depth(w.get(),0,0,4)==7&&depth(w.get(),1,0,4)==0&&depth(w.get(),2,0,4)==0&&audit(w.get(),c));
auto mid=save(w.get());CHECK(mid.size()>8&&mid[4]==15);W twin(df_load(mid.data(),uint32_t(mid.size())),df_destroy);CHECK(twin&&save(twin.get())==mid);auto bad=mid;put(bad,48,5);seal(bad);CHECK(!df_load(bad.data(),uint32_t(bad.size())));bad=mid;put(bad,44,(4*16)*16);seal(bad);CHECK(!df_load(bad.data(),uint32_t(bad.size())));bad=mid;put(bad,4,14);seal(bad);CHECK(!df_load(bad.data(),uint32_t(bad.size())));CHECK(!df_set_hydraulic_boundary(w.get(),0,1,0,4));CHECK(!df_step(w.get(),100));CHECK(depth(w.get(),2,0,4)>0&&audit(w.get(),c));CHECK(df_set_hydraulic_boundary(w.get(),3,1,0,4)==-2);
// Isolated vertical pump, valve prevents direct gravity return to inlet.
for(int z=4;z<=5;++z)for(auto p:std::vector<DFPoint>{{9,10,z},{11,10,z},{10,9,z},{10,11,z}})CHECK(!df_place_wall(w.get(),p.x,p.y,p.z));
CHECK(df_set_hydraulic_boundary(w.get(),4,10,10,7)==-2);CHECK(!df_set_hydraulic_boundary(w.get(),4,10,10,4));for(int i=0;i<7;++i)CHECK(!df_add_water(w.get(),10,10,4));
CHECK(!df_step(w.get(),3));CHECK(depth(w.get(),10,10,4)==4&&depth(w.get(),10,10,5)==3);mid=save(w.get());twin.reset(df_load(mid.data(),uint32_t(mid.size())));CHECK(twin&&save(twin.get())==mid);CHECK(!df_step(w.get(),100)&&!df_step(twin.get(),100)&&save(w.get())==save(twin.get()));CHECK(depth(w.get(),10,10,4)==0&&depth(w.get(),10,10,5)==7&&audit(w.get(),c));
// Removing pump opens downward return; no external water is counted in lifting.
CHECK(!df_set_hydraulic_boundary(w.get(),0,10,10,4));CHECK(!df_step(w.get(),1));CHECK(depth(w.get(),10,10,4)==7&&depth(w.get(),10,10,5)==0&&audit(w.get(),c));DFFluidStats st{};CHECK(!df_get_fluid_stats(w.get(),&st)&&st.added==14&&st.removed==0&&st.volume==14);
std::vector<DFCommand> cmd(df_journal_count(w.get()));CHECK(df_journal_copy(w.get(),cmd.data(),int(cmd.size()))==int(cmd.size()));W replay(df_replay(cp.data(),uint32_t(cp.size()),cmd.data(),int(cmd.size()),304),df_destroy);CHECK(replay&&save(replay.get())==save(w.get()));std::cout<<"closed barrier 100 ticks zero leakage; opened corridor flow; seven-unit lift and gravity return; volume 14; exact save/load and replay\n";
// Pump pauses when destination capacity is exhausted or outlet is gated.
W blocked(df_create(&c),df_destroy);CHECK(blocked&&!df_enable_hydrology(blocked.get()));for(int z=4;z<=5;++z)for(auto p:std::vector<DFPoint>{{9,10,z},{11,10,z},{10,9,z},{10,11,z}})CHECK(!df_place_wall(blocked.get(),p.x,p.y,p.z));
CHECK(!df_set_hydraulic_boundary(blocked.get(),4,10,10,4));CHECK(!df_set_hydraulic_boundary(blocked.get(),3,10,10,5));CHECK(!df_add_water(blocked.get(),10,10,4));CHECK(!df_step(blocked.get(),10)&&depth(blocked.get(),10,10,4)==1&&depth(blocked.get(),10,10,5)==0);CHECK(!df_set_hydraulic_boundary(blocked.get(),0,10,10,5));for(int i=0;i<7;++i)CHECK(!df_add_water(blocked.get(),10,10,5));CHECK(!df_step(blocked.get(),10)&&depth(blocked.get(),10,10,4)==1&&depth(blocked.get(),10,10,5)==7);CHECK(!df_drain_water(blocked.get(),10,10,5));CHECK(!df_step(blocked.get(),1)&&depth(blocked.get(),10,10,4)==0&&depth(blocked.get(),10,10,5)==7&&audit(blocked.get(),c));std::cout<<"blocked and full outlet pauses pump; drain enables transfer; malformed structure saves rejected\n";
// Multi-step evacuation: the first move must cross an equal-depth tile.
c.dwarves=1;W evac(df_create(&c),df_destroy);CHECK(evac&&!df_enable_populated_hydrology(evac.get()));
for(int x=0;x<=6;++x)CHECK(!df_place_wall(evac.get(),x,1,4));CHECK(!df_place_wall(evac.get(),7,0,4));
for(int x=0;x<4;++x)for(int k=0;k<6;++k)CHECK(!df_add_water(evac.get(),x,0,4));
CHECK(!df_step(evac.get(),1));DFDwarf d{};CHECK(df_copy_dwarves(evac.get(),&d,1)==1&&d.x==1&&d.y==0&&depth(evac.get(),0,0,4)==6&&depth(evac.get(),1,0,4)==6);
mid=save(evac.get());twin.reset(df_load(mid.data(),uint32_t(mid.size())));CHECK(twin&&save(twin.get())==mid);for(int i=0;i<20;++i){CHECK(!df_step(evac.get(),1)&&!df_step(twin.get(),1));CHECK(audit(evac.get(),c));}CHECK(save(evac.get())==save(twin.get()));CHECK(df_copy_dwarves(evac.get(),&d,1)==1&&depth(evac.get(),d.x,d.y,d.z)<5);std::cout<<"multi-step evacuation crossed equal-depth cell and reached shallow water, exact continuation\n";
// Natural reservoirs are opt-in and only seeded at tick zero in sealed caves.
for(uint32_t seed=42;seed<52;++seed){c={65,49,24,100,seed};W geo(df_create_profile(&c,1),df_destroy);CHECK(geo);cp=save(geo.get());CHECK(!df_journal_begin(geo.get()));CHECK(!df_enable_populated_hydrology(geo.get()));CHECK(!df_seed_geological_reservoirs(geo.get()));CHECK(df_seed_geological_reservoirs(geo.get())==-2);CHECK(!df_get_fluid_stats(geo.get(),&st)&&st.volume>0&&st.volume==st.added&&st.removed==0);uint32_t initial=st.volume;std::vector<DFDwarf> dwarves(c.dwarves);CHECK(df_copy_dwarves(geo.get(),dwarves.data(),c.dwarves)==c.dwarves);for(auto v:dwarves)CHECK(depth(geo.get(),v.x,v.y,v.z)==0);CHECK(audit(geo.get(),c));CHECK(!df_step(geo.get(),10));CHECK(df_seed_geological_reservoirs(geo.get())==-2);CHECK(audit(geo.get(),c));mid=save(geo.get());twin.reset(df_load(mid.data(),uint32_t(mid.size())));CHECK(twin&&save(twin.get())==mid);cmd.resize(df_journal_count(geo.get()));CHECK(df_journal_copy(geo.get(),cmd.data(),int(cmd.size()))==int(cmd.size()));replay.reset(df_replay(cp.data(),uint32_t(cp.size()),cmd.data(),int(cmd.size()),10));CHECK(replay&&save(replay.get())==mid);std::cout<<"seed="<<seed<<" initial_reservoir_units="<<initial<<" dry_spawns=100 conservation_and_replay=PASS\n";}

}
