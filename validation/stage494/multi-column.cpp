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
// Two physical columns with independent construction staging, joined to
// one primitive solid anchor. Remove their original footings, then the
// sole remaining anchor in one public operation.
static int multi_case(){
 DFConfig c{32,8,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();
 auto initial=snap(n);CHECK(!initial.empty()&&!df_journal_begin(n)&&setup_remote(n));int z=n->dwarves[0].z;
 const int a=n->index(15,2,z),b=n->index(16,2,z),remote=n->index(25,5,z),anchor=n->index(14,2,z);
 CHECK(!df_place_wall(n,14,2,z));
 for(int x:{15,16,25}){
  int y=x==25?5:2,cell=n->index(x,y,z);
  CHECK(!df_designate_structural_infrastructure(n,x,y,z,3,4));
  auto d=n->dwarves[0];CHECK(!df_supply_structural_item(n,4,d.x,d.y,d.z));
  for(int t=0;t<600&&!n->columnKits.count(cell);++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));
  CHECK(n->columnKits.count(cell)&&n->solid(cell));
 }
 CHECK(!df_fluid_excavate(n,16,2,z-1)&&!df_fluid_excavate(n,15,2,z-1));
 CHECK(!n->destroyedColumns.count(a)&&!n->destroyedColumns.count(b));
 CHECK(n->structureCertificates.count(a)&&n->structureCertificates.count(b));
 CHECK(n->chunk(a)!=n->chunk(b)&&!n->completed_column(anchor)&&remote_support_edit_requires_rollback(*n,anchor));
 n->ensure_connectivity();auto before=snap(n);CHECK(!before.empty());int jc=df_journal_count(n);
 World control(new DFWorld(*n),df_destroy);reserve_copy(*control,*n);
 begin();int rc=df_fluid_excavate(control.get(),14,2,z);measuring=false;const uint64_t count=calls;CHECK(rc==0&&count>0);
 auto expected=snap(control.get());CHECK(!expected.empty()&&expected!=before);
 uint64_t rejected=0,completed=0;
 for(uint64_t f=0;f<count;++f){
  World trial(new DFWorld(*n),df_destroy);reserve_copy(*trial,*n);
  fail_after=long(f);rc=df_fluid_excavate(trial.get(),14,2,z);fail_after=-1;
  if(rc==-3){++rejected;CHECK(snap(trial.get())==before&&df_journal_count(trial.get())==jc&&!df_audit_logistics(trial.get()));CHECK(!df_fluid_excavate(trial.get(),14,2,z));}
  else{CHECK(rc==0);++completed;}
  CHECK(snap(trial.get())==expected&&df_journal_count(trial.get())==jc+1&&!df_audit_logistics(trial.get()));
 }
 CHECK(rejected>0&&rejected+completed==count);
 CHECK(!df_fluid_excavate(n,14,2,z)&&snap(n)==expected);
 CHECK(n->destroyedColumns.count(a)&&n->destroyedColumns.count(b)&&!n->destroyedColumns.count(remote)&&!n->solid(a)&&!n->solid(b));
 CHECK(n->dirtyChunks.count(n->chunk(a))&&n->dirtyChunks.count(n->chunk(b)));
 for(int i=0;i<3;++i)CHECK(n->items[i].uid==i+1&&n->items[i].state==(i==2?4:0));
 World oracle(new DFWorld(*n),df_destroy);reference(*oracle);n->ensure_connectivity();CHECK(equal(*n,*oracle));
 auto cp=snap(n);auto restored=restore(cp);CHECK(restored&&snap(restored.get())==cp);
 std::vector<DFCommand> j(df_journal_count(n));CHECK(df_journal_copy(n,j.data(),j.size())==int(j.size()));
 World replay(df_replay(initial.data(),initial.size(),j.data(),j.size(),n->s.tick),df_destroy);CHECK(replay&&snap(replay.get())==cp);
 std::cout<<"PASS simultaneous two-column cross-chunk cascade sites="<<count<<" rejected="<<rejected<<" equivalent_success="<<completed<<std::endl;return 0;
}
int main(){return multi_case();}
