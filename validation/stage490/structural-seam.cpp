#define main previous_stage_main
#include "../../tests/large_world_terrain_commit_profile.cpp"
#undef main
// The exact stage480 traversal is retained here solely as a differential oracle.
static void reference_chunk(DFWorld& w,int k){
 int cx=k%w.tiles.nx,cy=(k/w.tiles.nx)%w.tiles.ny,cz=k/(w.tiles.nx*w.tiles.ny);
 auto& bs=w.boundary[k];auto& rs=w.regions[k];bs.clear();rs.clear();std::vector<int> members;
 for(int z=cz*16;z<std::min(w.c.levels,cz*16+16);++z)for(int y=cy*16;y<std::min(w.c.height,cy*16+16);++y)for(int x=cx*16;x<std::min(w.c.width,cx*16+16);++x){
  int a=w.index(x,y,z);bool open=w.walkable(a);int label=open?-1:INT32_MIN;if(std::as_const(w.local)[a]!=label)w.local[a]=label;if(open)members.push_back(a);++w.graph.tiles_relabelled;
 }
 for(int a:members){auto ns=w.neighbors(a);for(int d:{1,3,5})if(w.edge(a,ns[d],d)&&w.chunk(ns[d])==k)w.merge(w.local,a,ns[d]);if(w.on_boundary(a))bs.push_back(a);}
 for(int a:members)if(w.local[a]<0)rs.push_back(a);++w.graph.chunks_rebuilt;
}
static void reference(DFWorld& w){
 if(!w.connectivityDirty)return;
 w.invalidate_material_index();w.destinationIndexValid=false;w.workshopComponentValid=false;
 if(w.local.empty()){w.local.assign_uniform_shared(w.tiles.size(),INT32_MIN);w.boundary.resize(w.tiles.chunks.size());w.regions.resize(w.tiles.chunks.size());for(int k=0;k<int(w.boundary.size());++k)w.dirtyChunks.insert(k);}
 for(int k:w.dirtyChunks)reference_chunk(w,k);
 w.components.assign_uniform_shared(w.tiles.size(),INT32_MIN);w.nav.components=0;
 for(auto& rs:w.regions)for(int a:rs)if(w.local[a]<0&&w.local[a]!=INT32_MIN){w.components[a]=-1;++w.nav.components;}
 w.graph.portal_edges=0;
 for(auto& bs:w.boundary)for(int a:bs){auto ns=w.neighbors(a);for(int d:{1,3,5})if(w.edge(a,ns[d],d)&&w.chunk(ns[d])!=w.chunk(a)){w.join(a,ns[d]);++w.graph.portal_edges;}}
 w.dirtyChunks.clear();w.connectivityDirty=false;++w.nav.rebuilds;
}
static bool equal(const DFWorld& a,const DFWorld& b){
 if(a.local.size()!=b.local.size()||a.components.size()!=b.components.size()||a.boundary!=b.boundary||a.regions!=b.regions||a.nav.components!=b.nav.components||a.nav.rebuilds!=b.nav.rebuilds||a.graph.tiles_relabelled!=b.graph.tiles_relabelled||a.graph.chunks_rebuilt!=b.graph.chunks_rebuilt||a.graph.portal_edges!=b.graph.portal_edges||a.connectivityDirty||b.connectivityDirty)return false;
 for(size_t i=0;i<a.local.size();++i)if(a.local[i]!=b.local[i]||a.components[i]!=b.components[i])return false;
 return true;
}
static void cold(DFWorld& w){w.portalCandidates.clear();w.local.clear();w.components.clear();w.boundary.clear();w.regions.clear();w.dirtyChunks.clear();w.connectivityDirty=true;}
static void edit(DFWorld& w,int x,int y,int z,int variant){
 int a=w.index(x,y,z);auto& t=w.tiles[a];t.material=variant==0?1:0;t.hardness=variant==0?5:0;t.water=variant==1?7:0;t.stairs=variant==2?1:0;
 w.tiles.changed(a);w.dirtyChunks.insert(w.chunk(a));int up=w.neighbors(a)[5];if(up>=0)w.dirtyChunks.insert(w.chunk(up));w.connectivityDirty=true;
}
// Adapt the existing structural_support_graph fixture to a real X seam.
// Use public commands, scheduler-consumed original kits and journal replay.
static int support_case(bool wet,bool advanced){
 DFConfig c{21,8,8,1,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();
 auto initial=snap(n);CHECK(!initial.empty()&&!df_journal_begin(n));
 int z=n->dwarves[0].z;
 CHECK(!df_set_stairs(n,13,0,z)&&!df_set_stairs(n,13,0,z+1));
 CHECK(!df_enable_populated_structural(n)&&!df_enable_incremental_structural(n)&&
       !df_enable_structural_evacuation(n)&&!df_enable_structural_hauling(n)&&
       !df_enable_structural_nutrition(n)&&!df_enable_destructible_stockpiles(n)&&
       !df_enable_dynamic_construction_staging(n)&&!df_enable_resilient_logistics(n)&&
       !df_enable_logistics_audit(n)&&!df_enable_surface_navigation(n)&&
       !df_enable_surface_gravity(n)&&!df_enable_foundation_support(n)&&!df_enable_support_graph(n));
 CHECK(!df_enable_structural_debris(n)&&!df_enable_surface_debris(n));
 if(advanced)CHECK(!df_enable_built_kit_provenance(n)&&!df_enable_staircase_support(n));
 if(wet)CHECK(!df_enable_unrestricted_hydrology(n));
 CHECK(!df_place_wall(n,14,0,z)&&!df_place_wall(n,15,1,z)&&!df_place_wall(n,16,1,z));
 CHECK(!df_designate_structural_infrastructure(n,15,0,z,2,4)&&!df_supply_structural_item(n,4,13,1,z));
 for(int t=0;t<600&&n->items[0].state!=4;++t){CHECK(!df_step(n,1)&&!df_audit_logistics(n));}
 CHECK(n->items[0].state==4);
 CHECK(!df_fluid_excavate(n,15,0,z-1)&&df_get_foundation_support(n,15,0,z)==1);
 CHECK(!df_designate_structural_infrastructure(n,15,0,z+1,1,2)&&!df_supply_structural_item(n,4,13,1,z));
 for(int t=0;t<600&&n->items[1].state!=4;++t){CHECK(!df_step(n,1)&&!df_audit_logistics(n));}
 CHECK(n->items[1].state==4);
 CHECK(!df_designate_structural_infrastructure(n,16,0,z+1,4,2)&&!df_supply_structural_item(n,4,13,1,z));
 for(int t=0;t<600&&n->items[2].state!=4;++t){CHECK(!df_step(n,1)&&!df_audit_logistics(n));}
 CHECK(n->items[2].state==4);
 const int a=n->index(15,0,z+1),b=n->index(16,0,z+1);
 CHECK(n->chunk(a)!=n->chunk(b)&&n->walkable(a)&&n->walkable(b)&&n->connected(a,b));
 CHECK(n->portalCandidates[n->chunk(a)]&&n->portalCandidates[n->chunk(b)]);
 if(wet)for(int i=0;i<7;++i)CHECK(!df_add_water(n,17,0,z));
 n->ensure_connectivity();CHECK(!n->connectivityDirty);
 const auto before=snap(n);CHECK(!before.empty());
 const int jc=df_journal_count(n);CHECK(jc>0);
 const auto oldNav=n->nav;const auto oldGraph=n->graph;
 const auto oldRevisions=n->tiles.revisions;const auto oldMutation=n->tiles.mutationRevision;
 const auto oldCandidates=n->portalCandidates;
 const std::array<int,3> ids{n->items[0].uid,n->items[1].uid,n->items[2].uid};
 World control(new DFWorld(*n),df_destroy);
 // Match publication queue capacities so control and failure trials have
 // the same ordinary allocation sequence as the original fixture.
 auto reserve=[&](DFWorld& q){
  q.tiles.changedChunks.reserve(n->tiles.changedChunks.capacity());
  q.tiles.accessChangedChunks.reserve(n->tiles.accessChangedChunks.capacity());
  q.tiles.wakeTiles.reserve(n->tiles.wakeTiles.capacity());
  q.structuralFrontier.reserve(n->structuralFrontier.capacity());
  q.structuralEvents.reserve(n->structuralEvents.capacity());
  q.corridorDigs.reserve(n->corridorDigs.capacity());
  q.generalDigs.reserve(n->generalDigs.capacity());
 };
 reserve(*control);
 begin();auto start=Clock::now();int rc=df_fluid_excavate(control.get(),15,0,z);double ms=std::chrono::duration<double,std::milli>(Clock::now()-start).count();measuring=false;
 std::cout<<"STRUCTURAL_EDIT advanced="<<advanced<<" wet="<<wet<<" ms="<<ms<<" calls="<<calls<<" peak="<<peak<<" requested="<<total<<std::endl;
 const uint64_t count=calls;CHECK(rc==0&&count>0);
 auto expected=snap(control.get());CHECK(!expected.empty()&&expected!=before);
 uint64_t rejected=0,completed=0;
 for(uint64_t f=0;f<count;++f){
  World trial(new DFWorld(*n),df_destroy);reserve(*trial);
  fail_after=long(f);rc=df_fluid_excavate(trial.get(),15,0,z);fail_after=-1;
  if(rc==-3){
   ++rejected;
   CHECK(snap(trial.get())==before&&df_journal_count(trial.get())==jc);
   CHECK(!trial->connectivityDirty&&trial->tiles.revisions==oldRevisions&&trial->tiles.mutationRevision==oldMutation);
   CHECK(trial->portalCandidates==oldCandidates&&trial->nav.rebuilds==oldNav.rebuilds&&trial->graph.portal_edges==oldGraph.portal_edges);
   CHECK(!df_audit_logistics(trial.get()));
   CHECK(!df_fluid_excavate(trial.get(),15,0,z));
  }else{CHECK(rc==0);++completed;}
  CHECK(snap(trial.get())==expected&&df_journal_count(trial.get())==jc+1&&!df_audit_logistics(trial.get()));
 }
 CHECK(rejected>0&&rejected+completed==count);
 std::cout<<"PASS structural column fault sweep advanced="<<advanced<<" wet="<<wet<<" sites="<<count<<" rejected="<<rejected<<" equivalent_success="<<completed<<std::endl;
 CHECK(!df_fluid_excavate(n,15,0,z));
 CHECK(snap(n)==expected);
 for(int i=0;i<3;++i){CHECK(n->items[i].uid==ids[i]&&n->items[i].state==0&&n->items[i].worker==0&&n->items[i].destination==-1);}
 std::cout<<"PASS original three structural kits released without ownership duplication"<<std::endl;
 CHECK(n->destroyedColumns.count(n->index(15,0,z))&&n->destroyedSurfaces.count(a)&&n->destroyedSurfaces.count(b));
 CHECK(n->connectivityDirty&&n->dirtyChunks.count(n->chunk(a))&&n->dirtyChunks.count(n->chunk(b)));
 World oracle(new DFWorld(*n),df_destroy);reference(*oracle);n->ensure_connectivity();CHECK(equal(*n,*oracle));
 CHECK(!n->walkable(a)&&!n->walkable(b)&&!df_audit_logistics(n));
 if(wet){CHECK(!df_step(n,1));CHECK(n->fluidVolume==7);}
 auto cp=snap(n);CHECK(!cp.empty());auto loaded=restore(cp);CHECK(loaded&&snap(loaded.get())==cp);
 std::vector<DFCommand> journal(df_journal_count(n));CHECK(df_journal_copy(n,journal.data(),journal.size())==int(journal.size()));
 World replay(df_replay(initial.data(),initial.size(),journal.data(),journal.size(),n->s.tick),df_destroy);
 CHECK(replay&&snap(replay.get())==cp);
 std::cout<<"PASS cross-chunk physical support loss advanced="<<advanced<<" wet="<<wet<<" ticks="<<n->s.tick<<std::endl;return 0;
}
// Actual stacked built stairs with an unaffected remote kit. Adapt the
// established structural_stair_support fixture, without debris-impact mode.
static int stair_case(){
 DFConfig c{32,16,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();
 auto initial=snap(n);CHECK(!initial.empty()&&!df_journal_begin(n));
 CHECK(!df_enable_populated_structural(n)&&!df_enable_incremental_structural(n)&&
       !df_enable_localized_structural(n)&&!df_enable_structural_cooldown(n)&&
       !df_enable_burial(n)&&!df_enable_burial_survival(n)&&!df_enable_rescue(n)&&
       !df_enable_rescue_pathfinding(n)&&!df_enable_concurrent_rescue(n)&&
       !df_enable_persistent_rescue(n)&&!df_enable_adaptive_rescue(n)&&
       !df_enable_structural_evacuation(n)&&!df_enable_structural_hauling(n)&&
       !df_enable_structural_nutrition(n)&&!df_enable_destructible_stockpiles(n)&&
       !df_enable_dynamic_construction_staging(n)&&!df_enable_resilient_logistics(n)&&
       !df_enable_logistics_audit(n)&&!df_enable_surface_navigation(n)&&
       !df_enable_surface_gravity(n)&&!df_enable_foundation_support(n)&&
       !df_enable_support_graph(n)&&!df_enable_structural_debris(n)&&
       !df_enable_surface_debris(n)&&!df_enable_built_kit_provenance(n)&&
       !df_enable_staircase_support(n));
 int z=n->dwarves[0].z;
 int a=n->index(7,7,z),b=n->index(7,7,z+1),other=n->index(22,8,z);
 CHECK(!df_place_wall(n,6,7,z)&&!df_set_stairs(n,5,7,z)&&!df_set_stairs(n,5,7,z+1));
 auto build=[&](int cell,int kind){
  auto p=n->pos(cell);auto d=n->dwarves[0];
  if(df_designate_structural_stair(n,p[0],p[1],p[2],0,kind)||df_supply_structural_item(n,4,d.x,d.y,d.z))return false;
  for(int t=0;t<600&&!n->builtKits.count(cell);++t)if(df_step(n,1)||df_audit_logistics(n))return false;
  return n->builtKits.count(cell)&&!n->builtKits.at(cell).destroyed;
 };
 CHECK(build(a,1)&&build(b,2)&&build(other,3));
 CHECK(n->edge(a,b,5)&&n->staircase_supported(b));
 n->ensure_connectivity();CHECK(n->connected(a,b)&&n->chunk(a)!=n->chunk(other));
 auto before=snap(n);CHECK(!before.empty());int jc=df_journal_count(n);
 auto reserve=[&](DFWorld& q){
  q.tiles.changedChunks.reserve(n->tiles.changedChunks.capacity());q.tiles.accessChangedChunks.reserve(n->tiles.accessChangedChunks.capacity());
  q.tiles.wakeTiles.reserve(n->tiles.wakeTiles.capacity());q.structuralFrontier.reserve(n->structuralFrontier.capacity());
  q.structuralEvents.reserve(n->structuralEvents.capacity());q.corridorDigs.reserve(n->corridorDigs.capacity());q.generalDigs.reserve(n->generalDigs.capacity());
 };
 World control(new DFWorld(*n),df_destroy);reserve(*control);
 begin();auto start=Clock::now();int rc=df_fluid_excavate(control.get(),7,7,z-1);double ms=std::chrono::duration<double,std::milli>(Clock::now()-start).count();measuring=false;
 const uint64_t count=calls;CHECK(rc==0&&count>0);
 std::cout<<"STAIR_EDIT ms="<<ms<<" calls="<<count<<" peak="<<peak<<" requested="<<total<<std::endl;
 auto expected=snap(control.get());CHECK(!expected.empty()&&expected!=before);
 uint64_t rejected=0,completed=0;
 for(uint64_t f=0;f<count;++f){
  World trial(new DFWorld(*n),df_destroy);reserve(*trial);
  fail_after=long(f);rc=df_fluid_excavate(trial.get(),7,7,z-1);fail_after=-1;
  if(rc==-3){
   ++rejected;CHECK(snap(trial.get())==before&&df_journal_count(trial.get())==jc);
   CHECK(!trial->connectivityDirty&&trial->portalCandidates==n->portalCandidates&&trial->tiles.revisions==n->tiles.revisions);
   CHECK(!trial->builtKits.at(a).destroyed&&!trial->builtKits.at(b).destroyed&&!trial->builtKits.at(other).destroyed);
   CHECK(!df_audit_logistics(trial.get())&&!df_fluid_excavate(trial.get(),7,7,z-1));
  }else{CHECK(rc==0);++completed;}
  CHECK(snap(trial.get())==expected&&df_journal_count(trial.get())==jc+1&&!df_audit_logistics(trial.get()));
 }
 CHECK(rejected>0&&rejected+completed==count);
 CHECK(!df_fluid_excavate(n,7,7,z-1)&&snap(n)==expected);
 CHECK(n->builtKits.at(a).destroyed&&n->builtKits.at(b).destroyed&&!n->builtKits.at(other).destroyed);
 CHECK(!n->edge(a,b,5));
 for(int i=0;i<3;++i)CHECK(n->items[i].uid==i+1&&n->items[i].state==(i==2?4:0));
 World oracle(new DFWorld(*n),df_destroy);reference(*oracle);n->ensure_connectivity();CHECK(equal(*n,*oracle));
 auto cp=snap(n);auto restored=restore(cp);CHECK(restored&&snap(restored.get())==cp);
 std::vector<DFCommand> j(df_journal_count(n));CHECK(df_journal_copy(n,j.data(),j.size())==int(j.size()));
 World replay(df_replay(initial.data(),initial.size(),j.data(),j.size(),n->s.tick),df_destroy);CHECK(replay&&snap(replay.get())==cp);
 std::cout<<"PASS stacked built stair footing fault sweep sites="<<count<<" rejected="<<rejected<<" equivalent_success="<<completed<<std::endl;
 return 0;
}
int main(){if(support_case(false,false)||support_case(true,false)||support_case(false,true)||support_case(true,true))return 1;return stair_case();}

