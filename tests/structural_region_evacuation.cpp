#include <string>
#define FE_SCHEDULED_DEMOLITION_NO_MAIN
#include "structural_scheduled_demolition.cpp"
#undef FE_SCHEDULED_DEMOLITION_NO_MAIN
static bool region(DFWorld* w){return !df_enable_resilient_demolition(w)&&!df_enable_demolition_evacuation(w)&&!df_enable_region_evacuation(w);}
static int corridor(){
 DFConfig c{16,16,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();CHECK(init(n)&&!df_enable_resilient_demolition(n)&&!df_enable_demolition_evacuation(n));int x=7,y=7,z=n->dwarves[0].z,a=n->index(x,y,z),b=n->index(x+1,y,z);
 for(int xx:{x,x+1}){int t=n->index(xx,y,z);CHECK(!df_designate_structural_stair(n,xx,y,z,3,1)&&!df_supply_structural_item(n,4,1,1,z));for(int k=0;k<300&&!live(n,t);++k)CHECK(run_ticks(n,1));CHECK(live(n,t));}
 CHECK(!df_place_wall(n,x-1,y,z)&&!df_place_wall(n,x,y-1,z+1)&&!df_place_wall(n,x,y+1,z));
 for(size_t i=0;i<2;++i){n->release(i);n->drop_haul(i);n->release_build(i);n->release_nutrition(i);auto& d=n->dwarves[i];d.x=x+(i?3:0);d.y=y;d.z=z;d.food=d.drink=d.sleep=d.social=d.stamina=10000;}
 CHECK(!df_queue_structural_demolition(n,x,y,z)&&!df_queue_structural_demolition(n,x+1,y,z));auto cp=snap(n);w.reset(df_load(cp.data(),cp.size()));CHECK(w);n=w.get();World old(df_load(cp.data(),cp.size()),df_destroy);CHECK(old&&!old->evacuate_demolition_target(0,a));
 CHECK(!df_journal_begin(n)&&!df_enable_region_evacuation(n)&&!df_enable_region_evacuation(n)&&df_journal_count(n)==1&&snap(n)[4]==104&&checkpoint(n));auto start=n->s.tick;
 CHECK(run_ticks(n,1)&&n->index(n->dwarves[0].x,n->dwarves[0].y,n->dwarves[0].z)==b&&live(n,a)&&live(n,b)&&checkpoint(n));
 CHECK(run_ticks(n,1)&&!n->demolitionJobs.count(n->index(n->dwarves[0].x,n->dwarves[0].y,n->dwarves[0].z))&&n->dwarves[0].health>0);
 for(int k=0;k<100&&!n->demolitionJobs.empty();++k)CHECK(run_ticks(n,1));CHECK(n->demolitionJobs.empty()&&!live(n,a)&&!live(n,b)&&n->items.size()==2&&checkpoint(n)&&replay(n,cp)&&write_extended_fixture(n,cp,"region_two_site_exit"));
 DFCommand malformed{start,135,1,0,0};CHECK(!df_replay(cp.data(),cp.size(),&malformed,1,start));std::cout<<"two-site exit at "<<start+2<<", both demolished at "<<n->s.tick<<"\n";return 0;
}
static int region_saturation(){
 DFConfig c{48,48,8,65,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();CHECK(general(n));auto initial=snap(n);CHECK(!df_journal_begin(n)&&!df_enable_fair_construction_scheduling(n)&&!df_enable_component_material_scheduling(n)&&!df_enable_indexed_material_scheduling(n)&&!df_enable_scalable_workshop_scheduling(n)&&!df_enable_structural_history(n)&&!df_enable_scheduled_demolition(n)&&region(n));int z=n->dwarves[0].z;std::vector<int> sites;
 for(int i=0;i<65;++i){int x=4+5*(i%9),y=4+5*(i/9),a=n->index(x,y,z);sites.push_back(a);CHECK(!df_designate_structural_wall(n,x,y,z,2)&&!df_supply_structural_item(n,4,x-1,y,z));}
 auto remaining=[&](){return std::count_if(sites.begin(),sites.end(),[&](int a){return !live(n,a);});};for(int k=0;k<1500&&remaining();++k)CHECK(run_ticks(n,1));std::cout<<"built "<<65-remaining()<<" of 65 at tick "<<n->s.tick<<std::endl;CHECK(!remaining());
 for(int i=0;i<64;++i){auto p=n->pos(sites[i]);CHECK(!df_queue_structural_demolition(n,p[0],p[1],p[2]));}auto p=n->pos(sites.back());auto before=snap(n);auto j=df_journal_count(n);CHECK(df_queue_structural_demolition(n,p[0],p[1],p[2])==-2&&snap(n)==before&&df_journal_count(n)==j&&checkpoint(n));
 size_t peak=0;int start=n->s.tick;for(int k=0;k<1000&&!n->demolitionJobs.empty();++k){CHECK(run_ticks(n,1));std::set<uint32_t> workers;for(auto e:n->demolitionJobs)if(e.second.worker)CHECK(workers.insert(e.second.worker).second);peak=std::max(peak,workers.size());}
 std::cout<<"64-site queue remaining "<<n->demolitionJobs.size()<<" peak "<<peak<<" elapsed "<<n->s.tick-start<<std::endl;CHECK(n->demolitionJobs.empty()&&live(n,sites.back())&&n->items.size()==65&&checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,"region_full_queue"));for(int i=0;i<64;++i)CHECK(!live(n,sites[i]));return 0;
}
int main(int argc,char** argv){return argc>1&&std::string(argv[1])=="queue"?region_saturation():corridor();}
