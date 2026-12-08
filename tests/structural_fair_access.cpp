#include <string>
#define FE_DYNAMIC_ACCESS_NO_MAIN
#include "structural_dynamic_access.cpp"
#undef FE_DYNAMIC_ACCESS_NO_MAIN
static void put32(std::vector<uint8_t>& b,size_t off,uint32_t value){for(unsigned j=0;j<4;++j)b[off+j]=uint8_t(value>>(8*j));}
static uint32_t get32(const std::vector<uint8_t>& b,size_t off){uint32_t v=0;for(unsigned j=0;j<4;++j)v|=uint32_t(b[off+j])<<(8*j);return v;}
// Controlled arrival at two already settled approach locations. The first
// group is too large for the recheck quota, and its overhead is unsafe.
// A valid starting checkpoint is used for subsequent public mutation/replay.
static int crowded(){
 DFConfig c{32,32,8,132,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();int x=14,y=14,z=n->dwarves[0].z;
 n->dwarves[0].x=x;n->dwarves[0].y=y;for(size_t j=1;j<n->dwarves.size();++j){n->dwarves[j].x=2;n->dwarves[j].y=2;}
 CHECK(df_enable_fair_access(n)==-2&&dynamic_enable(n)&&!df_enable_fair_access(n)&&!df_enable_fair_access(n));
 for(auto xy:std::array<std::pair<int,int>,4>{{{1,0},{-1,0},{0,1},{0,-1}}})CHECK(!df_place_wall(n,x+xy.first,y+xy.second,z));
 CHECK(!df_supply_structural_item(n,4,x,y,z+1)&&!df_step(n,1)&&n->burial->buried(1)&&n->accessFrontiers.count(1)&&n->generalDigs.empty());
 auto& f=n->accessFrontiers.at(1);std::vector<int> origins;for(auto head:f.settled){auto a=f.nodes[head];if(a.depth==2&&a.walls==1&&!n->solid(a.tile)&&std::find(origins.begin(),origins.end(),a.tile)==origins.end())origins.push_back(a.tile);}CHECK(origins.size()>=2);
 auto a=n->pos(origins.front()),b=n->pos(origins.back());
 auto position=[&](){for(size_t j=1;j<n->dwarves.size();++j){auto p=j==131?b:a;n->release(j);n->dwarves[j].x=p[0];n->dwarves[j].y=p[1];n->dwarves[j].z=p[2];}};
 position();CHECK(!df_place_wall(n,a[0],a[1],z+1)&&!df_place_wall(n,b[0],b[1],z+1));CHECK(!n->general_open_safe(origins.front())&&!n->general_open_safe(origins.back()));
 auto cp=snap(n);w.reset(df_load(cp.data(),cp.size()));CHECK(w);n=w.get();CHECK(!df_audit_logistics(n));
 CHECK(!df_step(n,1)&&n->generalDigs.empty()&&n->accessFrontiers.count(1)&&!df_audit_logistics(n));
 auto& cursor=n->accessFrontiers.at(1);std::cout<<"tick="<<n->s.tick<<" attempts="<<n->accessRecheckAttempts<<" cursor="<<cursor.recheckNode<<","<<cursor.recheckWorker<<" probes="<<n->accessSearchOps<<std::endl;
 CHECK(n->accessRecheckAttempts==128&&cursor.recheckWorker==129&&cursor.recheckNode&&n->accessSearchOps<=4096);
 position();cp=snap(n);CHECK(get32(cp,4)==83&&get32(cp,12)==1);w.reset(df_load(cp.data(),cp.size()));CHECK(w);n=w.get();CHECK(snap(n)==cp&&n->accessFrontiers.at(1).recheckWorker==129);
 for(auto off:std::array<size_t,3>{{16,20,24}}){auto bad=cp;put32(bad,off,99999);fix_checksum(bad);CHECK(!df_load(bad.data(),bad.size()));}
 auto bad=cp;put32(bad,24,0);fix_checksum(bad);CHECK(!df_load(bad.data(),bad.size()));bad=cp;put32(bad,24,1);fix_checksum(bad);CHECK(!df_load(bad.data(),bad.size()));
 World control(df_load(cp.data()+28,get32(cp,8)),df_destroy);CHECK(control&&!control->fairAccess);World restored(df_load(cp.data(),cp.size()),df_destroy);CHECK(restored);
 CHECK(!df_journal_begin(n)&&!df_fluid_excavate(n,b[0],b[1],z+1)&&!df_fluid_excavate(control.get(),b[0],b[1],z+1)&&!df_fluid_excavate(restored.get(),b[0],b[1],z+1));
 CHECK(!df_step(n,1)&&!df_step(control.get(),1)&&!df_step(restored.get(),1)&&snap(n)==snap(restored.get())&&!df_audit_logistics(n));
 std::cout<<"tick="<<n->s.tick<<" fair attempts="<<n->accessRecheckAttempts<<" fair admissions="<<n->accessRecheckAdmissions<<" legacy attempts="<<control->accessRecheckAttempts<<" legacy admissions="<<control->accessRecheckAdmissions<<" active="<<n->generalDigs.size()<<std::endl;
 CHECK(n->accessRecheckAdmissions==1&&n->generalDigs.size()==1&&n->generalDigs[0].worker==132&&n->accessRecheckAttempts<=128&&control->accessRecheckAdmissions==0);
 for(int t=0;t<40&&n->burial->buried(1);++t)CHECK(!df_step(n,1)&&!df_step(restored.get(),1)&&snap(n)==snap(restored.get())&&!df_audit_logistics(n)&&n->accessSearchOps<=4096);
 CHECK(!n->burial->buried(1)&&n->dwarves[0].health&&n->items[0].uid==1&&checkpoint(n)&&replay(n,cp)&&write_extended_fixture(n,cp,"fair_access_crowded"));
 DFCommand malformed{n->s.tick,109,1,0,0};auto final=snap(n);CHECK(!df_replay(final.data(),final.size(),&malformed,1,n->s.tick));std::cout<<"recovered tick="<<n->s.tick<<std::endl;return 0;
}

static int route_certificates(){
 DFConfig c{64,64,32,8,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();int z=n->dwarves[0].z;CHECK(z==16);auto initial=snap(n);CHECK(!df_journal_begin(n)&&dynamic_enable(n)&&!df_enable_fair_access(n));
 int a=n->index(15,8,z),b=n->index(16,8,z),open=n->index(17,8,z),other=n->index(40,40,z);std::vector<int> route{a,b,open},remote{other,n->index(41,40,z)};
 CHECK(!df_place_wall(n,15,8,z)&&!df_place_wall(n,16,8,z)&&!df_place_wall(n,40,40,z));
 CHECK(n->access_route_terrain_cached(route)&&n->access_route_terrain_cached(remote)&&n->accessRouteBuilds==2);
 CHECK(n->accessRouteSafetyCache.at(route).chunks.count(n->chunk(n->index(16,8,8))));
 for(int k=0;k<100;++k)CHECK(n->access_route_terrain_cached(route)&&n->access_route_terrain_cached(remote));
 CHECK(n->accessRouteHits==200&&n->accessRouteBuilds==2);
 CHECK(!df_add_water(n,55,8,z)&&n->access_route_terrain_cached(route)&&n->access_route_terrain_cached(remote)&&n->accessRouteBuilds==2);
 CHECK(!df_fluid_excavate(n,16,8,8)&&!n->access_route_terrain_cached(route)&&n->access_route_terrain_cached(remote)&&n->accessRouteBuilds==3);
 CHECK(!n->access_route_terrain_cached(route)&&n->accessRouteBuilds==3);
 CHECK(!df_place_wall(n,16,8,8)&&n->access_route_terrain_cached(route)&&n->access_route_terrain_cached(remote)&&n->accessRouteBuilds==4);
 CHECK(!df_add_water(n,17,8,z+1)&&!df_place_wall(n,17,8,z)&&!n->access_route_terrain_cached(route)&&n->access_route_terrain_cached(remote)&&n->accessRouteBuilds==5);
 CHECK(!df_drain_water(n,17,8,z+1)&&n->access_route_terrain_cached(route)&&n->accessRouteBuilds==6);
 CHECK(!df_supply_structural_item(n,4,15,8,z+1)&&n->access_route_terrain_cached(route)&&!n->access_barrier_dynamic_safe(a)&&n->accessRouteBuilds==6);
 // Compare the aggregate result to the original uncached terrain predicate
 // under public edits, including opening and closing previously open steps.
 unsigned comparisons=0;for(unsigned i=0;i<40;++i){auto p=n->pos(i%2?b:open);int q=n->index(p[0],p[1],z+1);if(n->tiles[q].water)CHECK(!df_drain_water(n,p[0],p[1],z+1));else CHECK(!df_add_water(n,p[0],p[1],z+1));for(const auto& path:{route,remote}){bool ref=true;for(int tile:path)if(n->solid(tile)&&!n->access_barrier_terrain(tile))ref=false;CHECK(n->access_route_terrain_cached(path)==ref);++comparisons;}}
 auto cp=snap(n);World restored(df_load(cp.data(),cp.size()),df_destroy);CHECK(restored&&snap(restored.get())==cp&&restored->accessRouteSafetyCache.empty());CHECK(restored->access_route_terrain_cached(route)==n->access_route_terrain_cached(route)&&snap(restored.get())==cp);
 for(const auto& e:n->accessRouteSafetyDependents)for(const auto& path:e.second)CHECK(n->accessRouteSafetyCache.count(path)&&n->accessRouteSafetyCache.at(path).chunks.count(e.first));
 std::cout<<"route comparisons="<<comparisons<<" builds="<<n->accessRouteBuilds<<" hits="<<n->accessRouteHits<<" invalidations="<<n->accessRouteInvalidations<<" chunk checks="<<n->accessRouteChunkChecks<<std::endl;
 CHECK(!df_audit_logistics(n)&&checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,"fair_access_route_certificates"));return 0;
}
static int fresh_group(){
 DFConfig c{32,32,8,512,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();int x=14,y=14,z=n->dwarves[0].z;
 n->dwarves[0].x=x;n->dwarves[0].y=y;for(size_t j=1;j<n->dwarves.size();++j){n->dwarves[j].x=x+1;n->dwarves[j].y=y+1;}
 auto initial=snap(n);CHECK(!df_journal_begin(n)&&dynamic_enable(n)&&!df_enable_fair_access(n));
 for(auto xy:std::array<std::pair<int,int>,4>{{{1,0},{-1,0},{0,1},{0,-1}}})CHECK(!df_place_wall(n,x+xy.first,y+xy.second,z));
 CHECK(!df_place_wall(n,x+1,y+1,z+1)&&!df_supply_structural_item(n,4,x,y,z+1));auto cp=snap(n);CHECK(get32(cp,12)==0);World control(df_load(cp.data()+16,get32(cp,8)),df_destroy);CHECK(control);
 CHECK(!df_step(n,1)&&!df_step(control.get(),1)&&!df_audit_logistics(n)&&n->accessFrontiers.count(1)&&control->accessFrontiers.count(1));
 std::cout<<"fresh crowded group="<<n->dwarves.size()-1<<" fair probes="<<n->accessSearchOps<<" legacy probes="<<control->accessSearchOps<<" fair pops="<<n->accessFrontierPops<<" legacy pops="<<control->accessFrontierPops<<std::endl;
 CHECK(n->accessFrontierPops==32&&n->accessSearchOps<control->accessSearchOps&&n->generalDigs.empty()&&checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,"fair_access_fresh_group"));return 0;
}
int main(int argc,char** argv){std::string mode=argc>1?argv[1]:"crowded";return mode=="routes"?route_certificates():mode=="fresh"?fresh_group():crowded();}
