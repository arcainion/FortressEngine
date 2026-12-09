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
int main(int argc,char** argv){
 CHECK(argc==2);int side=std::atoi(argv[1]);CHECK(side==19||side==128||side==256);
 DFConfig cfg{side,side==19?21:side,side==19?19:side/4,side==256?1000:side==128?100:2,42};
 World w(df_create(&cfg),df_destroy);CHECK(w);w->surfaceNavigation=true;cold(*w);
 if(side==19){
  // Surface mode intentionally invalidates connectivity on public stair
  // changes. Check that contract instead of expecting incremental union.
  const int a=w->index(15,5,16), k=w->chunk(a);
  w->ensure_connectivity();CHECK(w->local[a]==INT32_MIN);
  CHECK(df_set_stairs(w.get(),15,5,16)==0&&w->connectivityDirty);
  {World oracle(new DFWorld(*w),df_destroy);reference(*oracle);w->ensure_connectivity();CHECK(equal(*w,*oracle));}
  CHECK(w->local[a]!=INT32_MIN);
  CHECK(df_set_stairs(w.get(),16,5,16)==0&&w->connectivityDirty);
  w->ensure_connectivity();
  CHECK(df_remove_stairs(w.get(),16,5,16)==0&&w->connectivityDirty);
  {World oracle(new DFWorld(*w),df_destroy);reference(*oracle);w->ensure_connectivity();CHECK(equal(*w,*oracle));}
  CHECK(w->local[w->index(16,5,16)]==INT32_MIN);
  std::cout<<"PASS public surface stair insertion and adjacent removal"<<std::endl;
  // Legacy hydrology has a genuine incremental topology-added path.
  DFConfig legacy{19,21,19,0,42};w.reset(df_create(&legacy));CHECK(w);
  CHECK(df_enable_hydrology(w.get())==0);
  const int x=15,y=5,lz=legacy.levels/2,cell=w->index(x,y,lz),ck=w->chunk(cell);
  CHECK(df_place_wall(w.get(),x,y,lz)==0);w->ensure_connectivity();
  CHECK(w->local[cell]==INT32_MIN&&w->portalCandidates[ck]);
  CHECK(df_fluid_excavate(w.get(),x,y,lz)==0);
  CHECK(!w->connectivityDirty&&w->local[cell]!=INT32_MIN&&!w->portalCandidates[ck]);
  CHECK(df_place_wall(w.get(),16,y,lz)==0&&w->connectivityDirty);
  {World oracle(new DFWorld(*w),df_destroy);reference(*oracle);w->ensure_connectivity();CHECK(equal(*w,*oracle));}
  CHECK(w->portalCandidates[ck]);
  std::cout<<"PASS public legacy incremental boundary insertion and adjacent wall"<<std::endl;
  // Sweep actual public excavation failures from a legal, journaled,
  // warm legacy boundary wall. Compare successful same-world retry to
  // a no-fault control, not merely a reconstructed connectivity cache.
  w.reset(df_create(&legacy));CHECK(w&&df_enable_hydrology(w.get())==0);
  CHECK(df_place_wall(w.get(),x,y,lz)==0);
  auto baseline=snap(w.get());CHECK(!baseline.empty());w.reset();
  auto prepare=[&](){
   auto q=restore(baseline);if(!q||df_journal_begin(q.get()))throw std::runtime_error("legacy restore");
   q->ensure_connectivity();q->indexed_pool(1,q->index(0,0,lz));return q;
  };
  w=prepare();auto beforeEdit=snap(w.get());CHECK(!beforeEdit.empty());
  begin();int rc=df_fluid_excavate(w.get(),x,y,lz);measuring=false;
  const uint64_t count=calls;CHECK(rc==0&&count>0&&df_journal_count(w.get())==1);
  auto expected=snap(w.get());CHECK(!expected.empty()&&expected!=beforeEdit);w.reset();
  for(uint64_t f=0;f<count;++f){
   w=prepare();auto nav=w->nav;auto graph=w->graph;
   fail_after=long(f);rc=df_fluid_excavate(w.get(),x,y,lz);fail_after=-1;
   CHECK(rc==-3&&snap(w.get())==beforeEdit&&df_journal_count(w.get())==0);
   CHECK(!w->connectivityDirty&&w->nav.rebuilds==nav.rebuilds&&w->graph.portal_edges==graph.portal_edges);
   CHECK(w->componentIndex[1].valid);
   CHECK(df_fluid_excavate(w.get(),x,y,lz)==0&&snap(w.get())==expected&&df_journal_count(w.get())==1);
   w.reset();
  }
  std::cout<<"PASS legacy boundary excavation allocation sweep count="<<count<<std::endl;
  w.reset(df_create(&cfg));CHECK(w);cold(*w);
  for(int surface=0;surface<2;++surface){w->surfaceNavigation=surface;cold(*w);World r(new DFWorld(*w),df_destroy);reference(*r);w->ensure_connectivity();CHECK(equal(*w,*r));
   for(int i=0;i<48;++i){int x=i%2?15:16,y=(i*7)%cfg.height,z=(i*11)%cfg.levels;edit(*w,x,y,z,i%3);edit(*r,x,y,z,i%3);reference(*r);w->ensure_connectivity();CHECK(equal(*w,*r));}
  }
  std::cout<<"PASS exact DSU and portal equivalence across 96 dirty edits and partial chunks"<<std::endl;return 0;
 }
 // Interleaved repeated cold and dirty rebuild measurements on identical
 // generated terrain, with exact raw labels and graph counters compared.
 for(int trial=0;trial<5;++trial){
  cold(*w);World r(new DFWorld(*w),df_destroy);
  for(int dirty=0;dirty<2;++dirty){
   if(dirty){
    // Simultaneous changes on both sides of horizontal and vertical seams.
    for(int z=15;z+1<cfg.levels;z+=16)
     for(int y=15;y+1<cfg.height;y+=16)
      for(int x=15;x+1<cfg.width;x+=16)
       for(int dz=0;dz<2;++dz)for(int dy=0;dy<2;++dy)for(int dx=0;dx<2;++dx){
        int v=(trial+dx+dy+dz)%3;
        edit(*w,x+dx,y+dy,z+dz,v);edit(*r,x+dx,y+dy,z+dz,v);
       }
    CHECK(w->dirtyChunks.size()>1);
   }
   for(int order=0;order<2;++order){bool candidate=(trial+order)%2;auto& t=candidate?*w:*r;
    begin();auto start=Clock::now();if(candidate)t.ensure_connectivity();else reference(t);double ms=std::chrono::duration<double,std::milli>(Clock::now()-start).count();measuring=false;
    std::cout<<"TRAVERSAL side="<<side<<" trial="<<trial<<" dirty="<<dirty<<" candidate="<<candidate<<" ms="<<ms<<" calls="<<calls<<" peak="<<peak<<" requested="<<total<<std::endl;
   }CHECK(equal(*w,*r));
  }
  auto retained=w->portalCandidates.back();CHECK(retained);
  edit(*w,15,16,cfg.levels/2,trial%3);edit(*r,15,16,cfg.levels/2,trial%3);
  reference(*r);w->ensure_connectivity();CHECK(equal(*w,*r));
  CHECK(w->portalCandidates.back()==retained);
  size_t entries=0,capacity=0,nonempty=0;
  for(const auto& v:w->portalCandidates){CHECK(v);entries+=v->size();capacity+=v->capacity();if(!v->empty())++nonempty;else CHECK(v.use_count()==0);}
  std::cout<<"CACHE_STORAGE side="<<side<<" slots="<<w->portalCandidates.size()<<" nonempty="<<nonempty<<" entries="<<entries<<" payload_capacity_bytes="<<capacity*sizeof(int)<<" slot_capacity_bytes="<<w->portalCandidates.capacity()*sizeof(w->portalCandidates[0])<<std::endl;
 }
 // Differential terrain edits above are prepared diagnostics, not a
 // persisted feature chain. Build an independent legal surface-mode world
 // for canonical failure testing through public enablement APIs.
 w.reset(df_create(&cfg));CHECK(w);
 CHECK(!df_enable_populated_structural(w.get())&&!df_enable_structural_hauling(w.get())&&
       !df_enable_structural_nutrition(w.get())&&!df_enable_destructible_stockpiles(w.get())&&
       !df_enable_dynamic_construction_staging(w.get())&&!df_enable_resilient_logistics(w.get())&&
       !df_enable_logistics_audit(w.get())&&!df_enable_surface_navigation(w.get()));
 auto before=snap(w.get());CHECK(!before.empty());w.reset();
 auto control=restore(before);CHECK(control&&control->surfaceNavigation&&snap(control.get())==before);cold(*control);
 begin();control->ensure_connectivity();measuring=false;uint64_t n=calls;CHECK(n>4);CHECK(snap(control.get())==before);control.reset();
 std::set<uint64_t> positions{0,1,n/4,n/2,3*n/4,n-1};
 for(auto pos:positions){
  w.reset();w=restore(before);CHECK(w);cold(*w);auto nav=w->nav;auto graph=w->graph;bool rejected=false;
  fail_after=long(pos);try{w->ensure_connectivity();}catch(const std::bad_alloc&){rejected=true;}fail_after=-1;
  CHECK(rejected&&w->connectivityDirty&&w->local.empty()&&w->components.empty()&&w->boundary.empty()&&w->regions.empty()&&w->dirtyChunks.empty()&&w->portalCandidates.empty());
  CHECK(w->nav.rebuilds==nav.rebuilds&&w->graph.chunks_rebuilt==graph.chunks_rebuilt&&snap(w.get())==before);
  World r(new DFWorld(*w),df_destroy);reference(*r);w->ensure_connectivity();CHECK(equal(*w,*r)&&snap(w.get())==before);
  std::cout<<"CONNECTIVITY_FAULT side="<<side<<" position="<<pos<<" rollback=PASS retry=PASS"<<std::endl;
 }
 // A legal restored world, warm graph, and explicit dirty requests isolate
 // failure of derived reconstruction without mutating authority.
 auto prepare_dirty=[&](){
  auto q=restore(before);if(!q)throw std::runtime_error("dirty fixture restore failed");cold(*q);q->ensure_connectivity();
  q->dirtyChunks.insert(0);q->dirtyChunks.insert(1);q->connectivityDirty=true;
  return q;
 };
 w.reset();w=prepare_dirty();begin();w->ensure_connectivity();measuring=false;
 const uint64_t dirtyCalls=calls;CHECK(dirtyCalls>4);CHECK(snap(w.get())==before);w.reset();
 for(auto pos:std::set<uint64_t>{0,1,dirtyCalls/4,dirtyCalls/2,3*dirtyCalls/4,dirtyCalls-1}){
  w=prepare_dirty();auto nav=w->nav;auto graph=w->graph;bool rejected=false;
  fail_after=long(pos);try{w->ensure_connectivity();}catch(const std::bad_alloc&){rejected=true;}fail_after=-1;
  CHECK(rejected&&w->connectivityDirty&&w->local.empty()&&w->components.empty()&&w->portalCandidates.empty());
  CHECK(w->nav.rebuilds==nav.rebuilds&&w->graph.chunks_rebuilt==graph.chunks_rebuilt&&snap(w.get())==before);
  World r(new DFWorld(*w),df_destroy);reference(*r);w->ensure_connectivity();CHECK(equal(*w,*r)&&snap(w.get())==before);
  std::cout<<"DIRTY_FAULT side="<<side<<" position="<<pos<<" rollback=PASS retry=PASS"<<std::endl;w.reset();
 }
 std::cout<<"PASS repeated traversal and sampled cold rebuild allocation failures side="<<side<<" calls="<<n<<" samples="<<positions.size()<<std::endl;
 return 0;
}
