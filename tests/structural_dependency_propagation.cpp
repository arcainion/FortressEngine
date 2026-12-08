#define main previous_main
#include "structural_hauling.cpp"
#undef main
static bool setup(DFWorld* n){return !df_enable_populated_structural(n)&&!df_enable_incremental_structural(n)&&!df_enable_localized_structural(n)&&!df_enable_structural_cooldown(n)&&!df_enable_burial(n)&&!df_enable_burial_survival(n)&&!df_enable_rescue(n)&&!df_enable_rescue_pathfinding(n)&&!df_enable_concurrent_rescue(n)&&!df_enable_persistent_rescue(n)&&!df_enable_adaptive_rescue(n)&&!df_enable_structural_evacuation(n)&&!df_enable_structural_hauling(n)&&!df_enable_structural_nutrition(n)&&!df_enable_destructible_stockpiles(n)&&!df_enable_dynamic_construction_staging(n)&&!df_enable_resilient_logistics(n)&&!df_enable_logistics_audit(n)&&!df_enable_surface_navigation(n)&&!df_enable_surface_gravity(n)&&!df_enable_foundation_support(n)&&!df_enable_support_graph(n)&&!df_enable_structural_debris(n)&&!df_enable_surface_debris(n)&&!df_enable_debris_impact(n);}
static bool conserved(DFWorld* n){uint64_t sum=0;for(size_t a=0;a<n->tiles.size();++a){auto t=n->tiles[a];if(t.water&&t.material)return false;sum+=t.water;}return sum==n->fluidVolume&&n->waterAdded==n->waterRemoved+sum;}
static bool checkpoint(DFWorld* n){auto cp=snap(n);World r(df_load(cp.data(),cp.size()),df_destroy);return r&&snap(r.get())==cp&&!df_audit_logistics(r.get());}
static bool replay(DFWorld* n,const std::vector<uint8_t>& initial){std::vector<DFCommand> j(df_journal_count(n));if(df_journal_copy(n,j.data(),j.size())!=int(j.size()))return false;World r(df_replay(initial.data(),initial.size(),j.data(),j.size(),n->s.tick),df_destroy);return r&&snap(r.get())==snap(n);}
static bool record(DFWorld* n,int a,uint32_t uid,int state){auto p=n->pos(a);uint32_t u=0;int v=0;return !df_get_built_kit(n,p[0],p[1],p[2],&u,&v)&&u==uid&&v==state;}
static bool build(DFWorld* n,int a,int recipe,bool supply){auto p=n->pos(a);int rc=recipe==7?df_designate_structural_wall(n,p[0],p[1],p[2],0):df_designate_structural_stair(n,p[0],p[1],p[2],0,recipe-7);if(rc)return false;if(supply){auto d=n->dwarves[0];if(df_supply_structural_item(n,4,d.x,d.y,d.z))return false;}for(int t=0;t<500&&!n->builtKits.count(a);++t){if(df_step(n,1)||df_audit_logistics(n))return false;}return n->builtKits.count(a)&&!n->builtKits.at(a).destroyed;}
static void patch32(std::vector<uint8_t>& b,size_t off,uint32_t v){for(int i=0;i<4;++i)b[off+i]=uint8_t(v>>(8*i));}
static bool reject(std::vector<uint8_t> b,size_t off,uint32_t v){patch32(b,off,v);patch32(b,b.size()-4,checksum(b.data(),b.size()-4));World r(df_load(b.data(),b.size()),df_destroy);return !r;}
static bool audit_index(DFWorld* n){
 for(auto& e:n->structureCertificates){for(auto d:e.second.dependencies){auto it=n->structureDependents.find(d.first);if(it==n->structureDependents.end()||!it->second.count(e.first))return false;}}
 for(auto& e:n->structureDependents)for(int a:e.second){auto it=n->structureCertificates.find(a);if(it==n->structureCertificates.end()||std::none_of(it->second.dependencies.begin(),it->second.dependencies.end(),[&](auto d){return d.first==e.first;}))return false;}
 return true;
}
static bool infra(DFWorld* n,int a,int kind){auto p=n->pos(a);if(df_designate_structural_infrastructure(n,p[0],p[1],p[2],0,kind))return false;auto d=n->dwarves[0];if(df_supply_structural_item(n,4,d.x,d.y,d.z))return false;for(int t=0;t<500&&!n->surfaceKits.count(a)&&!n->columnKits.count(a);++t)if(df_step(n,1)||df_audit_logistics(n))return false;return n->surfaceKits.count(a)||n->columnKits.count(a);}
static int localized(){
 DFConfig c{32,16,8,3,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();auto initial=snap(n);CHECK(!df_journal_begin(n)&&setup(n)&&!df_enable_built_kit_provenance(n)&&!df_enable_staircase_support(n));int z=n->dwarves[0].z;
 int stair=n->index(7,7,z),wall=n->index(22,5,z),floor=n->index(22,8,z),column=n->index(25,8,z);
 CHECK(build(n,stair,8,true)&&build(n,wall,7,true)&&infra(n,floor,1)&&infra(n,column,4));
 CHECK(n->structureCertificates.size()==4&&audit_index(n));auto before=snap(n);World cold(df_load(before.data(),before.size()),df_destroy);CHECK(cold&&snap(cold.get())==before);
 auto checks=n->structureChecks,hits=n->structureHits,visits=n->structureReverseVisits,candidates=n->structureCandidateVisits;CHECK(!df_fluid_excavate(n,7,7,z-1)&&!df_fluid_excavate(cold.get(),7,7,z-1));
 CHECK(n->structureChecks-checks==1&&n->structureHits-hits==0&&n->structureReverseVisits-visits==1&&n->structureCandidateVisits-candidates==1);CHECK(n->structureCertificates.size()==3&&audit_index(n)&&snap(n)==snap(cold.get()));
 CHECK(record(n,stair,n->items[0].uid,2)&&record(n,wall,n->items[1].uid,1)&&!n->destroyedSurfaces.count(floor)&&!n->destroyedColumns.count(column));
 CHECK(!df_step(n,1)&&!df_step(cold.get(),1)&&snap(n)==snap(cold.get())&&checkpoint(n)&&replay(n,initial));
 std::cout<<"localized live wall/stair/floor/column support: one candidate, three skipped; cold/warm canonical equivalence PASS\n";return 0;
}
static int vertical(){
 DFConfig c{16,16,30,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();auto initial=snap(n);CHECK(!df_journal_begin(n)&&setup(n)&&!df_enable_built_kit_provenance(n)&&!df_enable_staircase_support(n));int z=n->dwarves[0].z;CHECK(z==15);int a=n->index(7,7,z),b=n->index(7,7,z+1);CHECK(n->chunk(a)!=n->chunk(b));
 CHECK(!df_place_wall(n,6,7,z)&&!df_set_stairs(n,5,7,z)&&!df_set_stairs(n,5,7,z+1));CHECK(build(n,a,8,true)&&build(n,b,9,true));CHECK(n->edge(a,b,5)&&n->structureCertificates.count(b)&&audit_index(n));
 CHECK(!df_fluid_excavate(n,7,7,z-1));CHECK(record(n,a,n->items[0].uid,2)&&record(n,b,n->items[1].uid,2)&&!n->edge(a,b,5));CHECK(!df_step(n,1)&&!df_audit_logistics(n));CHECK(n->items.size()==2&&n->items[0].tile==a-256&&n->items[1].tile==a-256&&audit_index(n));CHECK(checkpoint(n)&&replay(n,initial));
 std::cout<<"vertical chunk 0/1 staircase collapse; both original kits landed; checkpoint/replay PASS\n";return 0;
}
static int debris(){
 DFConfig c{8,8,8,3,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();auto initial=snap(n);CHECK(!df_journal_begin(n)&&setup(n)&&!df_enable_built_kit_provenance(n)&&!df_enable_staircase_support(n));int z=n->dwarves[0].z,x=3,y=2,top=n->index(x,y,z),bottom=n->index(x,y,z-1);
 CHECK(!df_fluid_excavate(n,x,y+1,z-1)&&!df_set_stairs(n,x,y+1,z)&&!df_set_stairs(n,x,y+1,z-1));CHECK(build(n,top,8,true));auto kit=n->items[0].uid;
 CHECK(!df_designate_structural_stockpile(n,0,3,z)&&!df_supply_structural_item(n,7,x,y,z));for(int i=0;i<300&&!(n->items[1].state==2&&n->items[1].tile==top);++i)CHECK(!df_step(n,1)&&!df_audit_logistics(n));CHECK(n->items[1].state==2&&n->items[1].tile==top);int victim=n->items[1].worker;auto cargo=n->items[1].uid;
 CHECK(!df_fluid_excavate(n,x,y,z-1)&&record(n,top,kit,2));CHECK(!df_step(n,1)&&!df_audit_logistics(n));CHECK(n->burial->buried(victim)&&n->items[0].tile==bottom&&n->items[1].tile==bottom&&n->items[0].uid==kit&&n->items[1].uid==cargo);CHECK(checkpoint(n));
 bool assigned=false;for(int i=0;i<150&&n->burial->buried(victim);++i){for(auto r:n->rescueJobs.jobs())assigned|=r.second.victim==uint32_t(victim);CHECK(!df_step(n,1)&&!df_audit_logistics(n));}CHECK(assigned&&!n->burial->buried(victim)&&n->rescueRecovered==1&&n->dwarves[victim-1].health>0);
 CHECK(!df_designate_structural_stockpile(n,1,3,z));for(int i=0;i<300&&(n->items[0].state!=3||n->items[1].state!=3);++i)CHECK(!df_step(n,1)&&!df_audit_logistics(n));CHECK(n->items[0].state==3&&n->items[1].state==3&&n->items.size()==2&&n->items[0].uid==kit&&n->items[1].uid==cargo);CHECK(checkpoint(n)&&replay(n,initial));
 // Reuse the recovered masonry without supplying any replacement material.
 auto stored=n->pos(n->items[0].tile);CHECK(!df_remove_structural_stockpile(n,stored[0],stored[1],stored[2]));int reuse=n->index(5,5,z);CHECK(build(n,reuse,8,false)&&record(n,reuse,kit,1)&&n->items[0].state==4&&n->items.size()==2);CHECK(checkpoint(n)&&replay(n,initial));
 std::cout<<"constructed staircase debris buried hauling worker; autonomous rescue, original cargo stockpiles and exact masonry reuse PASS ticks="<<n->s.tick<<'\n';return 0;
}
static int wall_debris(){
 DFConfig c{8,8,8,3,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();auto initial=snap(n);CHECK(!df_journal_begin(n)&&setup(n)&&!df_enable_built_kit_provenance(n)&&!df_enable_staircase_support(n));int z=n->dwarves[0].z,x=3,y=2,top=n->index(x,y,z+1),bottom=n->index(x,y,z);
 CHECK(!df_place_wall(n,4,2,z)&&!df_place_wall(n,4,2,z+1)&&!df_place_wall(n,2,2,z));CHECK(!df_set_stairs(n,2,3,z)&&!df_set_stairs(n,2,3,z+1));
 CHECK(build(n,top,7,true));auto kit=n->items[0].uid;CHECK(n->solid(top)&&n->graph_grounded(top));
 CHECK(!df_designate_structural_stockpile(n,0,3,z)&&!df_supply_structural_item(n,7,x,y,z));for(int i=0;i<300&&!(n->items[1].state==2&&n->items[1].tile==bottom);++i)CHECK(!df_step(n,1)&&!df_audit_logistics(n));CHECK(n->items[1].state==2&&n->items[1].tile==bottom);int victim=n->items[1].worker;auto cargo=n->items[1].uid;
 CHECK(!df_fluid_excavate(n,4,2,z+1)&&record(n,top,kit,2));CHECK(!df_step(n,1)&&!df_audit_logistics(n));CHECK(n->burial->buried(victim)&&n->items[0].tile==bottom&&n->items[0].uid==kit&&n->items[1].uid==cargo);CHECK(checkpoint(n));
 bool assigned=false;for(int i=0;i<150&&n->burial->buried(victim);++i){for(auto r:n->rescueJobs.jobs())assigned|=r.second.victim==uint32_t(victim);CHECK(!df_step(n,1)&&!df_audit_logistics(n));}CHECK(assigned&&!n->burial->buried(victim)&&n->rescueRecovered==1&&n->dwarves[victim-1].health>0);
 CHECK(!df_designate_structural_stockpile(n,1,3,z));for(int i=0;i<300&&(n->items[0].state!=3||n->items[1].state!=3);++i)CHECK(!df_step(n,1)&&!df_audit_logistics(n));CHECK(n->items[0].state==3&&n->items[1].state==3&&n->items.size()==2&&n->items[0].uid==kit&&n->items[1].uid==cargo);CHECK(checkpoint(n)&&replay(n,initial));
 // Reuse the recovered masonry without supplying any replacement material.
 auto stored=n->pos(n->items[0].tile);CHECK(!df_remove_structural_stockpile(n,stored[0],stored[1],stored[2]));int reuse=n->index(5,5,z);CHECK(build(n,reuse,7,false)&&record(n,reuse,kit,1)&&n->items[0].state==4&&n->items.size()==2);CHECK(checkpoint(n)&&replay(n,initial));
 std::cout<<"constructed wall debris buried hauling worker; autonomous rescue, original cargo stockpiles and exact masonry reuse PASS ticks="<<n->s.tick<<'\n';return 0;
}
static int surface_chain(){
 DFConfig c{32,8,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();auto initial=snap(n);CHECK(!df_journal_begin(n)&&setup(n)&&!df_enable_built_kit_provenance(n)&&!df_enable_staircase_support(n));int z=n->dwarves[0].z;
 int a=n->index(15,2,z),b=n->index(16,2,z),far=n->index(17,2,z),remote=n->index(25,5,z);CHECK(infra(n,a,1)&&infra(n,b,1)&&infra(n,far,1)&&infra(n,remote,3));
 CHECK(!df_fluid_excavate(n,17,2,z-1)&&!df_fluid_excavate(n,16,2,z-1));CHECK(n->walkable(a)&&n->walkable(b)&&n->walkable(far));CHECK(n->structureCertificates.count(far)&&n->structureDependents.at(n->chunk(a)).count(far));
 auto cp=snap(n);World cold(df_load(cp.data(),cp.size()),df_destroy);CHECK(cold&&snap(cold.get())==cp);CHECK(!df_fluid_excavate(n,15,2,z-1)&&!df_fluid_excavate(cold.get(),15,2,z-1));CHECK(n->destroyedSurfaces.count(a)&&n->destroyedSurfaces.count(b)&&n->destroyedSurfaces.count(far)&&!n->destroyedSurfaces.count(remote));CHECK(n->structureCertificates.count(remote)&&!n->structureCertificates.count(far)&&audit_index(n)&&snap(n)==snap(cold.get()));
 CHECK(!df_step(n,1)&&!df_step(cold.get(),1)&&snap(n)==snap(cold.get())&&!df_audit_logistics(n));CHECK(n->items.size()==4);for(int j=0;j<3;++j)CHECK(n->items[j].uid==j+1&&n->items[j].state==0&&n->pos(n->items[j].tile)[2]==z-1);CHECK(n->items[3].state==4);
 CHECK(checkpoint(n)&&replay(n,initial));std::cout<<"cross-chunk surface certificate chain invalidated, unrelated bridge survives, original kits and cold/warm replay PASS\n";return 0;
}
#ifndef FE_DEPENDENCY_NO_MAIN
int main(){if(localized()||vertical()||debris()||wall_debris()||surface_chain())return 1;return 0;}

#endif
