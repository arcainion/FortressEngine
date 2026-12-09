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
static bool setup_remote(DFWorld* n){
 return !df_enable_populated_structural(n)&&!df_enable_incremental_structural(n)&&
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
 !df_enable_surface_debris(n)&&!df_enable_built_kit_provenance(n)&&!df_enable_staircase_support(n);
}
static bool infra(DFWorld* n,int a,int kind){
 auto p=n->pos(a);if(df_designate_structural_infrastructure(n,p[0],p[1],p[2],0,kind))return false;
 auto d=n->dwarves[0];if(df_supply_structural_item(n,4,d.x,d.y,d.z))return false;
 for(int t=0;t<500&&!n->surfaceKits.count(a)&&!n->columnKits.count(a);++t)
  if(df_step(n,1)||df_audit_logistics(n))return false;
 return n->surfaceKits.count(a)||n->columnKits.count(a);
}
static void reserve_copy(DFWorld& q,const DFWorld& n){
 q.tiles.changedChunks.reserve(n.tiles.changedChunks.capacity());q.tiles.accessChangedChunks.reserve(n.tiles.accessChangedChunks.capacity());
 q.tiles.wakeTiles.reserve(n.tiles.wakeTiles.capacity());q.structuralFrontier.reserve(n.structuralFrontier.capacity());
 q.structuralEvents.reserve(n.structuralEvents.capacity());q.corridorDigs.reserve(n.corridorDigs.capacity());q.generalDigs.reserve(n.generalDigs.capacity());
}
static int remote_case(bool coldProof){
 DFConfig c{32,8,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();
 auto initial=snap(n);CHECK(!initial.empty()&&!df_journal_begin(n)&&setup_remote(n));int z=n->dwarves[0].z;
 int a=n->index(15,2,z),b=n->index(16,2,z),far=n->index(17,2,z),remote=n->index(25,5,z);
 int footing=n->index(15,2,z-1);
 CHECK(infra(n,a,1)&&infra(n,b,1)&&infra(n,far,1)&&infra(n,remote,3));
 CHECK(!df_fluid_excavate(n,17,2,z-1)&&!df_fluid_excavate(n,16,2,z-1));
 CHECK(n->walkable(a)&&n->walkable(b)&&n->walkable(far)&&n->connected(a,far));
 CHECK(n->structureCertificates.count(far)&&n->structureDependents.at(n->chunk(a)).count(far));
 CHECK(!n->completed_column(footing)&&!n->builtKits.count(footing)&&!n->builtKits.count(a));
 CHECK(remote_support_edit_requires_rollback(*n,footing));
 if(coldProof)n->reset_structure_work();
 const auto before=snap(n);CHECK(!before.empty());const int jc=df_journal_count(n);
 const auto revisions=n->tiles.revisions;const auto mutation=n->tiles.mutationRevision;
 const auto cache=n->portalCandidates;
 World control(new DFWorld(*n),df_destroy);reserve_copy(*control,*n);
 begin();auto start=Clock::now();int rc=df_fluid_excavate(control.get(),15,2,z-1);
 double ms=std::chrono::duration<double,std::milli>(Clock::now()-start).count();measuring=false;
 const uint64_t count=calls;CHECK(rc==0&&count>0);
 std::cout<<"REMOTE_EDIT cold="<<coldProof<<" ms="<<ms<<" calls="<<count<<" peak="<<peak<<" requested="<<total<<std::endl;
 auto expected=snap(control.get());CHECK(!expected.empty()&&expected!=before);
 uint64_t rejected=0,completed=0;
 for(uint64_t f=0;f<count;++f){
  World trial(new DFWorld(*n),df_destroy);reserve_copy(*trial,*n);
  fail_after=long(f);rc=df_fluid_excavate(trial.get(),15,2,z-1);fail_after=-1;
  if(rc==-3){
   ++rejected;CHECK(snap(trial.get())==before&&df_journal_count(trial.get())==jc);
   CHECK(trial->tiles.revisions==revisions&&trial->tiles.mutationRevision==mutation&&trial->portalCandidates==cache&&!trial->connectivityDirty);
   CHECK(trial->structureWorkReady==n->structureWorkReady&&trial->structureDependents==n->structureDependents);
   CHECK(!df_audit_logistics(trial.get())&&!df_fluid_excavate(trial.get(),15,2,z-1));
  }else{CHECK(rc==0);++completed;}
  CHECK(snap(trial.get())==expected&&df_journal_count(trial.get())==jc+1&&!df_audit_logistics(trial.get()));
 }
 CHECK(rejected>0&&rejected+completed==count);
 CHECK(!df_fluid_excavate(n,15,2,z-1)&&snap(n)==expected);
 CHECK(n->destroyedSurfaces.count(a)&&n->destroyedSurfaces.count(b)&&n->destroyedSurfaces.count(far)&&!n->destroyedSurfaces.count(remote));
 CHECK(n->dirtyChunks.count(n->chunk(a))&&n->dirtyChunks.count(n->chunk(b)));
 World oracle(new DFWorld(*n),df_destroy);reference(*oracle);n->ensure_connectivity();CHECK(equal(*n,*oracle));
 CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&n->items.size()==4);
 for(int i=0;i<4;++i)CHECK(n->items[i].uid==i+1&&n->items[i].state==(i==3?4:0));
 auto cp=snap(n);auto restored=restore(cp);CHECK(restored&&snap(restored.get())==cp);
 std::vector<DFCommand> j(df_journal_count(n));CHECK(df_journal_copy(n,j.data(),j.size())==int(j.size()));
 World replay(df_replay(initial.data(),initial.size(),j.data(),j.size(),n->s.tick),df_destroy);CHECK(replay&&snap(replay.get())==cp);
 std::cout<<"PASS remote ordinary foundation three-surface cascade cold="<<coldProof<<" sites="<<count<<" rejected="<<rejected<<" equivalent_success="<<completed<<std::endl;return 0;
}
static int selection_case(){
 DFConfig c{48,16,8,1,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();CHECK(setup_remote(n));
 int z=n->dwarves[0].z,a=n->index(7,7,z),near=n->index(7,7,z-1),far=n->index(40,7,z-1);
 CHECK(infra(n,a,1));CHECK(n->structureCertificates.count(a));
 // Synchronize before proving that the target chunk is disjoint.
 n->invalidate_surfaces();
 CHECK(n->structureCertificates.count(a)&&n->solid(far));
 begin();bool hit=remote_support_edit_requires_rollback(*n,near),miss=remote_support_edit_requires_rollback(*n,far);measuring=false;
 CHECK(hit&&!miss&&calls==0);
 n->reset_structure_work();CHECK(remote_support_edit_requires_rollback(*n,far));
 std::cout<<"PASS read-only certificate selector affected/disjoint/cold fallback"<<std::endl;return 0;
}
int main(){return selection_case()||remote_case(false)||remote_case(true);}
