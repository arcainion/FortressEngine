#include <string>
#define FE_DYNAMIC_ACCESS_NO_MAIN
#include "structural_dynamic_access.cpp"
#undef FE_DYNAMIC_ACCESS_NO_MAIN
static uint32_t read32(const std::vector<uint8_t>& b,size_t o){uint32_t v=0;for(unsigned i=0;i<4;++i)v|=uint32_t(b[o+i])<<(8*i);return v;}
static void set32(std::vector<uint8_t>& b,size_t o,uint32_t v){for(unsigned i=0;i<4;++i)b[o+i]=uint8_t(v>>(8*i));}
static int durable(bool reset){
 DFConfig c{32,32,8,132,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();int x=14,y=14,z=n->dwarves[0].z;
 n->dwarves[0].x=x;n->dwarves[0].y=y;for(size_t j=1;j<n->dwarves.size();++j){n->dwarves[j].x=2;n->dwarves[j].y=2;}
 CHECK(df_enable_durable_access(n)==-2&&dynamic_enable(n)&&!df_enable_fair_access(n)&&!df_enable_durable_access(n)&&!df_enable_durable_access(n));
 for(auto xy:std::array<std::pair<int,int>,4>{{{1,0},{-1,0},{0,1},{0,-1}}})CHECK(!df_place_wall(n,x+xy.first,y+xy.second,z));
 CHECK(!df_supply_structural_item(n,4,x,y,z+1)&&!df_step(n,1)&&n->burial->buried(1)&&n->accessFrontiers.count(1)&&n->generalDigs.empty());
 if(!reset){for(int t=0;t<40&&!n->accessFrontiers.at(1).pending.empty();++t){CHECK(!df_step(n,1)&&n->burial->buried(1)&&n->generalDigs.empty()&&n->accessFrontiers.count(1)&&!df_audit_logistics(n));}CHECK(n->accessFrontiers.at(1).pending.empty());auto cp=snap(n);World loaded(df_load(cp.data(),cp.size()),df_destroy);CHECK(loaded&&snap(loaded.get())==cp&&loaded->accessFrontiers.at(1).pending.empty());CHECK(loaded->accessFrontiers.at(1).settled==n->accessFrontiers.at(1).settled);std::cout<<"exhausted at tick="<<n->s.tick<<" nodes="<<n->accessFrontiers.at(1).popped<<std::endl;}
 auto& f=n->accessFrontiers.at(1);std::vector<int> origins;for(auto head:f.settled){auto a=f.nodes[head];if(a.depth==2&&a.walls==1&&!n->solid(a.tile)&&std::find(origins.begin(),origins.end(),a.tile)==origins.end())origins.push_back(a.tile);}CHECK(origins.size()>=2);
 auto a=n->pos(origins.front()),b=n->pos(origins.back());
 auto position=[&](){for(size_t j=1;j<n->dwarves.size();++j){auto p=j==131?b:a;n->release(j);n->dwarves[j].x=p[0];n->dwarves[j].y=p[1];n->dwarves[j].z=p[2];}};
 position();CHECK(!df_place_wall(n,a[0],a[1],z+1)&&!df_place_wall(n,b[0],b[1],z+1));
 auto cp=snap(n);w.reset(df_load(cp.data(),cp.size()));CHECK(w);n=w.get();CHECK(!df_step(n,1)&&n->generalDigs.empty()&&n->accessFrontiers.count(1)&&!df_audit_logistics(n));
 std::cout<<"first crowded tick="<<n->s.tick<<" cursor="<<n->accessFrontiers.at(1).durableWorker<<" attempts="<<n->accessRecheckAttempts<<" pending="<<n->accessFrontiers.at(1).pending.size()<<std::endl;
 CHECK(n->accessFrontiers.at(1).durableWorker==129&&n->accessRecheckAttempts==128);
 position();cp=snap(n);CHECK(read32(cp,4)==84&&read32(cp,12)==1&&read32(cp,20)==129&&read32(cp,24)==unsigned(!reset));
 for(auto v:std::array<std::pair<size_t,uint32_t>,4>{{{16,99999},{20,99999},{20,1},{24,2}}}){auto bad=cp;set32(bad,v.first,v.second);fix_checksum(bad);CHECK(!df_load(bad.data(),bad.size()));}
 World restored(df_load(cp.data(),cp.size()),df_destroy);CHECK(restored&&snap(restored.get())==cp&&restored->accessFrontiers.at(1).durableWorker==129);
 CHECK(!df_journal_begin(n));
 for(auto q:{n,restored.get()}){CHECK(!df_fluid_excavate(q,b[0],b[1],z+1));if(reset)CHECK(!df_place_wall(q,x+5,y+4,z));}
 CHECK(!df_step(n,1)&&!df_step(restored.get(),1)&&snap(n)==snap(restored.get())&&!df_audit_logistics(n));
 std::cout<<"after "<<(reset?"geometry reset":"exhaustion")<<" tick="<<n->s.tick<<" restarts="<<n->accessFrontierRestarts<<" attempts="<<n->accessRecheckAttempts<<" active="<<n->generalDigs.size()<<" worker="<<(n->generalDigs.empty()?0:n->generalDigs[0].worker)<<std::endl;
 CHECK(n->generalDigs.size()==1&&n->generalDigs[0].worker==132&&n->accessFrontierRestarts==unsigned(reset));
 for(int t=0;t<40&&n->burial->buried(1);++t)CHECK(!df_step(n,1)&&!df_step(restored.get(),1)&&snap(n)==snap(restored.get())&&!df_audit_logistics(n)&&n->accessSearchOps<=4096);
 CHECK(!n->burial->buried(1)&&n->dwarves[0].health&&n->items[0].uid==1&&checkpoint(n)&&replay(n,cp)&&write_extended_fixture(n,cp,reset?"durable_access_reset":"durable_access_exhausted"));
 DFCommand malformed{n->s.tick,110,1,0,0};auto final=snap(n);CHECK(!df_replay(final.data(),final.size(),&malformed,1,n->s.tick));std::cout<<"victim recovered tick="<<n->s.tick<<std::endl;return 0;
}
static int events(){
 DFConfig c{64,64,32,8,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();int z=n->dwarves[0].z;auto initial=snap(n);CHECK(!df_journal_begin(n)&&dynamic_enable(n)&&!df_enable_fair_access(n)&&!df_enable_durable_access(n));
 std::vector<std::vector<int>> paths;for(int x:{8,24,40,56})for(int y:{8,24,40,56}){CHECK(!df_place_wall(n,x,y,z));paths.push_back({n->index(x,y,z),n->index(x+1,y,z)});}
 for(auto& p:paths)CHECK(n->access_route_terrain_cached(p)&&n->access_barrier_terrain_cached(p[0]));CHECK(n->accessRouteSafetyCache.size()==16&&n->tiles.accessChangedChunks.empty());
 auto checks=n->accessRouteChunkChecks,barrierChecks=n->accessCertificateChunkChecks,builds=n->accessRouteBuilds;
 CHECK(!df_add_water(n,8,8,z+1)&&!df_drain_water(n,8,8,z+1)&&!df_add_water(n,8,8,z+1));CHECK(n->tiles.accessChangedChunks.size()==1);
 n->synchronize_structure_work();CHECK(n->tiles.changedChunks.empty()&&n->tiles.accessChangedChunks.size()==1);
 for(auto& p:paths){CHECK(n->access_route_terrain_cached(p)==n->access_route_terrain(p));CHECK(n->access_barrier_terrain_cached(p[0])==n->access_barrier_terrain(p[0]));}
 CHECK(n->accessRouteChunkChecks-checks==1&&n->accessCertificateChunkChecks-barrierChecks==1&&n->accessRouteBuilds-builds==1&&n->tiles.accessChangedChunks.empty());
 std::cout<<"tracked route chunks= "<<n->accessRouteSafetyDependents.size()<<" changed chunk visits="<<n->accessRouteChunkChecks-checks<<" route builds="<<n->accessRouteBuilds-builds<<"\n";
 CHECK(!df_drain_water(n,8,8,z+1)&&!df_fluid_excavate(n,24,8,z-1));n->synchronize_structure_work();CHECK(n->tiles.accessChangedChunks.size()==2);checks=n->accessRouteChunkChecks;builds=n->accessRouteBuilds;
 for(auto& p:paths)CHECK(n->access_route_terrain_cached(p)==n->access_route_terrain(p));CHECK(n->accessRouteChunkChecks-checks==2&&n->accessRouteBuilds-builds==2);
 CHECK(!df_audit_logistics(n)&&checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,"durable_access_events"));std::cout<<"two changed chunks: "<<n->accessRouteChunkChecks-checks<<" visits, "<<n->accessRouteBuilds-builds<<" rebuilds\n";return 0;
}
int main(int argc,char** argv){std::string mode=argc>1?argv[1]:"exhausted";return mode=="events"?events():durable(mode=="reset");}
