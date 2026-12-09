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
// Capture actual scheduler phases without forging internal state. For
// each phase, fault the protected edit exhaustively and compare marks,
// pointer identity, frontier, progress, journal and canonical retry.
static int phase_trial(DFWorld* n,int x,int y,int z){
 n->ensure_connectivity();const auto phase=n->structuralStage;
 const auto marks=n->structuralMarks;const auto frontier=n->structuralFrontier;
 const auto cap=n->structuralFrontier.capacity();const auto head=n->structuralHead,cursor=n->structuralCursor;
 auto cp=snap(n);CHECK(!cp.empty());int jc=df_journal_count(n);
 World control(new DFWorld(*n),df_destroy);reserve_copy(*control,*n);
 const auto ptr=control->structuralMarks.data();
 begin();int rc=df_fluid_excavate(control.get(),x,y,z-1);measuring=false;
 uint64_t count=calls;CHECK(rc==0&&count>0&&control->structuralMarks==marks&&control->structuralMarks.data()==ptr);
 CHECK(control->structuralStage==1&&control->structuralFrontier.empty()&&control->structuralFrontier.capacity()>=cap);
 auto expected=snap(control.get());CHECK(!expected.empty());
 for(uint64_t f=0;f<count;++f){
  World q(new DFWorld(*n),df_destroy);reserve_copy(*q,*n);auto identity=q->structuralMarks.data();
  fail_after=long(f);rc=df_fluid_excavate(q.get(),x,y,z-1);fail_after=-1;
  CHECK(rc==-3&&q->structuralMarks==marks&&q->structuralMarks.data()==identity);
  CHECK(q->structuralFrontier==frontier&&q->structuralHead==head&&q->structuralCursor==cursor&&q->structuralStage==phase&&q->structuralFrontier.capacity()>=cap);
  CHECK(snap(q.get())==cp&&df_journal_count(q.get())==jc&&!df_audit_logistics(q.get()));
  CHECK(!df_fluid_excavate(q.get(),x,y,z-1)&&q->structuralMarks==marks&&q->structuralMarks.data()==identity&&snap(q.get())==expected);
 }
 auto restored=restore(expected);CHECK(restored&&snap(restored.get())==expected);
 for(int t=0;t<16;++t)CHECK(!df_step(control.get(),1)&&!df_step(restored.get(),1)&&snap(control.get())==snap(restored.get())&&!df_audit_logistics(control.get()));
 std::cout<<"PASS structural mark phase="<<phase<<" sites="<<count<<" entries="<<frontier.size()<<" head="<<head<<" cursor="<<cursor<<std::endl;return 0;
}
int main(){
 DFConfig c{32,32,16,2,42};World w(df_create(&c),df_destroy);CHECK(w&&setup_remote(w.get()));auto n=w.get();
 int z=n->dwarves[0].z,x=7,y=7,a=n->index(x,y,z);
 CHECK(!df_journal_begin(n)&&infra(n,a,1));
 // A benign public wall placement restarts discovery with a live surface
 // still present. Observe phase 1 immediately then let actual ticks run.
 CHECK(!df_place_wall(n,25,25,z));
 std::set<unsigned> seen;
 for(int t=0;t<100&&seen.size()<5;++t){
  unsigned phase=n->structuralStage;
  if(seen.insert(phase).second){CHECK(!phase_trial(n,x,y,z));}
  CHECK(!df_step(n,1)&&!df_audit_logistics(n));
 }
 CHECK(seen==std::set<unsigned>({0,1,2,3,4}));
 std::cout<<"PASS all five structural scheduler phases"<<std::endl;return 0;
}
