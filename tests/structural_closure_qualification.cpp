// Qualification-only: production code is included exactly as in the existing
// closure tests. Unchecked structural phase is a measurement control, NOT a
// supported public API and never used as an alternate production path.
#include <chrono>
#include <iomanip>
#ifndef _WIN32
#include <sys/resource.h>
#endif
#define FE_CLOSURE_NO_MAIN
#include "structural_closure_disaster.cpp"
#undef FE_CLOSURE_NO_MAIN
using Clock389=std::chrono::steady_clock;
static long peak_rss(){
#ifndef _WIN32
 struct rusage r{};return getrusage(RUSAGE_SELF,&r)==0?r.ru_maxrss:-1;
#else
 return -1;
#endif
}
static int rollback_profile(int side,int levels,int population){
 DFConfig c{side,side,levels,population,42};World w(df_create(&c),df_destroy);CHECK(w&&modes384(w.get())&&!df_enable_fair_thermal_egress(w.get())&&!df_enable_shared_thermal_egress(w.get()));auto n=w.get();int x=side/2,y=side/2,z=levels/2,a=n->index(x,y,z+1),b=n->index(x,y,z);stage(n,0,x,y,z);CHECK(!df_place_wall(n,x,y,z+1)&&basin(n,x,y,z));for(int k=0;k<12;++k)CHECK(!df_add_heat(n,x,y,z+1));for(int k=0;k<2;++k)CHECK(!df_add_water(n,x,y,z));for(int k=0;k<3;++k)CHECK(!df_add_magma(n,x,y,z));n->structural_index();CHECK(n->structuralStage!=0&&item_audit(n));
 // Advance to a positive simulation tick as in the retained collapse sweep.
 // Re-stage only the victim after the real tick; the basin is still sealed.
 CHECK(itick(n)); if(!n->solid(b)){stage(n,0,x,y,z);n->structural_index();} CHECK(n->structuralStage!=0&&!n->solid(b)&&n->solid(a));
 // At maximum configuration, advance the identical production scan to the
 // landing boundary before benchmarking; this avoids thousands of redundant
 // deep copies merely to reach the occupied cell. The actual landing and
 // comparison remain protected. Earlier profiles are unchanged.
 if(side==256&&levels==64){unsigned prep=0;while(!(n->structuralStage==4&&n->structuralCursor<=uint32_t(a)&&uint64_t(n->structuralCursor)+4096>uint32_t(a))&&prep<4096){CHECK(!n->solid(b)&&n->solid(a));n->structural_step_unchecked();++prep;}std::cout<<"max-world setup phases="<<prep<<" stage="<<n->structuralStage<<" cursor="<<n->structuralCursor<<std::endl;CHECK(prep<4096);}
 auto initial=snap(n);CHECK(!initial.empty());w.reset();std::vector<double> checked,unchecked;bool landed=false;unsigned phases=0;double phase_max=0;long before_peak=peak_rss();
 // Each pair begins with the identical canonical world. The first measured
 // phase is active. Continue on the protected world for up to 1024 phases
 // so large worlds also exercise a real landing, not only the marking scan.
 World protectedWorld(df_load(initial.data(),initial.size()),df_destroy),control(df_load(initial.data(),initial.size()),df_destroy);CHECK(protectedWorld&&control);auto p=protectedWorld.get();auto q=control.get();long pair_peak=peak_rss();
 for(unsigned t=0;t<1024;++t){auto start=Clock389::now();p->structural_step();double ms=std::chrono::duration<double,std::milli>(Clock389::now()-start).count();auto now=Clock389::now();q->structural_step_unchecked();double base=std::chrono::duration<double,std::milli>(Clock389::now()-now).count();checked.push_back(ms);unchecked.push_back(base);phase_max=std::max(phase_max,ms);++phases;if(p->solid(b)&&!p->solid(a)){landed=true;break;}if(t%64==0)CHECK(item_audit(p)&&item_audit(q));}
 bool buried=p->burial->buried(1)&&q->burial->buried(1),audited=item_audit(p)&&!df_audit_logistics(p),same=snap(p)==snap(q),restored=checkpoint(p);std::cout<<"landed="<<landed<<" buried="<<buried<<" audited="<<audited<<" same="<<same<<" restored="<<restored<<" stage="<<p->structuralStage<<" tick="<<p->s.tick<<" phases="<<phases<<std::endl;auto mean=[](const std::vector<double>& v){double sum=0;for(auto x:v)sum+=x;return sum/v.size();};std::cout<<std::fixed<<std::setprecision(3)<<"world="<<side<<"x"<<side<<"x"<<levels<<" cells="<<p->tiles.size()<<" population="<<population<<" phases="<<phases<<" checked_mean_ms="<<mean(checked)<<" unchecked_mean_ms="<<mean(unchecked)<<" checked_max_ms="<<phase_max<<" setup_peak_RSS_KiB="<<before_peak<<" pair_peak_RSS_KiB="<<pair_peak<<" final_process_peak_RSS_KiB="<<peak_rss()<<" canonical_checkpoint_bytes="<<initial.size()<<" actual_burial="<<buried<<" identical_checked_unchecked="<<same<<"\n";CHECK(landed&&buried&&audited&&same&&restored);return 0;
}
static int broad_egress(int side=64){
 DFConfig c{side,side,12,1000,42};World w(df_create(&c),df_destroy);CHECK(w&&modes384(w.get())&&!df_enable_fair_thermal_egress(w.get())&&!df_enable_shared_thermal_egress(w.get()));auto n=w.get();int z=6;std::vector<int> origins;
 // Wide exposed region. Heat ledger balances staged external energy; all
 // subsequent evolution uses full ticks, not direct worker updates.
 for(int y=2;y<side-2;++y)for(int x=2;x<side-2;++x){int a=n->index(x,y,z);if(n->walkable(a)){n->heat[a]+=4800;n->thermalEnergy+=4800;n->energyAdded+=4800;n->thermal_touch(a);if(x>=side/2-4&&x<=side/2+4&&y>=side/2-4&&y<=side/2+4)origins.push_back(a);}}
 CHECK(!origins.empty());for(size_t i=0;i<n->dwarves.size();++i){auto p=n->pos(origins[i%origins.size()]);stage(n,int(i),p[0],p[1],p[2]);}n->structural_index();n->reconcile_coupled_heat();CHECK(item_audit(n));auto initial=snap(n);w.reset(df_load(initial.data(),initial.size()));CHECK(w);n=w.get();CHECK(!df_journal_begin(n)&&!df_enable_resumable_thermal_egress(n));std::set<size_t> arrived;int alive=0;auto dist=exact_egress_distances(n);int feasible=0,longest=0;for(auto& d:n->dwarves){int at=n->index(d.x,d.y,d.z);int x=exact_origin_distance(n,dist,at);feasible+=x>=0;longest=std::max(longest,x);}CHECK(feasible==1000);std::cout<<"initial frozen feasible="<<feasible<<" longest="<<longest<<std::endl;
 size_t peakFrontier=0,peakHead=0,pendingTicks=0;bool continued=false;
 for(int t=1;t<=128;++t){CHECK(itick(n)&&n->escapeBudget<=4096&&n->thermalEgressField.empty());peakFrontier=std::max(peakFrontier,n->thermalDiscovery.size());peakHead=std::max(peakHead,n->thermalDiscoveryHead);pendingTicks+=!n->thermalDiscovery.empty();if(n->thermalDiscoveryHead>0&&!continued){auto partial=snap(n);World branch(df_load(partial.data(),partial.size()),df_destroy);World control(df_load(partial.data(),partial.size()),df_destroy);CHECK(branch&&control&&snap(branch.get())==partial&&itick(branch.get())&&itick(control.get())&&snap(branch.get())==snap(control.get()));continued=true;}alive=0;for(size_t i=0;i<n->dwarves.size();++i){auto& d=n->dwarves[i];alive+=d.health>0;int a=n->index(d.x,d.y,d.z);if(d.health&&!n->burial->buried(uint32_t(i+1))&&n->thermal_refuge(a))arrived.insert(i);}if(t%16==0||arrived.size()==1000)std::cout<<"tick="<<t<<" safe="<<arrived.size()<<" alive="<<alive<<std::endl;if(arrived.size()==1000)break;}
 dist=exact_egress_distances(n);int remainingFeasible=0;for(size_t i=0;i<n->dwarves.size();++i)if(!arrived.count(i)){auto& d=n->dwarves[i];remainingFeasible+=exact_origin_distance(n,dist,n->index(d.x,d.y,d.z))>=0;}CHECK(checkpoint(n)&&replay(n,initial));if(side==64&&arrived.size()==1000&&alive==1000)CHECK(write_extended_fixture(n,initial,"closure_resumable_wide_egress"));std::cout<<"world="<<side<<" peak_frontier="<<peakFrontier<<" peak_head="<<peakHead<<" pending_ticks="<<pendingTicks<<" continuation_checked="<<continued<<"\n";std::cout<<"broad egress safe="<<arrived.size()<<" alive="<<alive<<" remaining feasible="<<remainingFeasible<<" restoration_replay=PASS\n";return arrived.size()==1000&&alive==1000?0:1;
}

static uint32_t word390(const std::vector<uint8_t>& b,size_t at){return uint32_t(b[at])|(uint32_t(b[at+1])<<8)|(uint32_t(b[at+2])<<16)|(uint32_t(b[at+3])<<24);}
static void word390(std::vector<uint8_t>& b,size_t at,uint32_t v){for(int k=0;k<4;++k)b[at+k]=uint8_t(v>>(8*k));}
static int resumable_state(){
 DFConfig c{16,16,8,2,42};World w(df_create(&c),df_destroy);CHECK(w&&modes384(w.get()));auto n=w.get();CHECK(df_enable_resumable_thermal_egress(nullptr)==-1&&df_enable_resumable_thermal_egress(n)==-2&&!df_enable_fair_thermal_egress(n)&&!df_enable_shared_thermal_egress(n));auto initial=snap(n);CHECK(!df_journal_begin(n));fail_after=0;int rc=df_enable_resumable_thermal_egress(n);fail_after=-1;CHECK(rc==-3&&!n->resumableThermalEgress&&snap(n)==initial&&!df_journal_count(n));CHECK(!df_enable_resumable_thermal_egress(n)&&!df_enable_resumable_thermal_egress(n)&&df_journal_count(n)==1&&checkpoint(n)&&replay(n,initial));auto activated=snap(n);CHECK(activated[4]==123&&activated.size()==initial.size()+16);DFCommand bad{n->s.tick,155,1,0,0};CHECK(!df_replay(initial.data(),initial.size(),&bad,1,n->s.tick));
 int z=4,x=7,y=7,a=n->index(x,y,z);for(int yy=3;yy<=11;++yy)for(int xx=3;xx<=11;++xx){int t=n->index(xx,yy,z);if(n->walkable(t)){n->heat[t]+=4800;n->thermalEnergy+=4800;n->energyAdded+=4800;n->thermal_touch(t);}}stage(n,0,x,y,z);n->structural_index();n->reconcile_coupled_heat();CHECK(item_audit(n)&&n->thermal_exposed(a));n->escapeBudget=1;CHECK(n->thermal_escape(a)==-1&&n->escapeBudget==0&&n->thermalDiscoveryResult==DFWorld::ThermalDiscoveryResult::Deferred&&n->thermalDiscoveryHead==1&&n->thermalDiscovery.size()>1);
 auto partial=snap(n);World restored(df_load(partial.data(),partial.size()),df_destroy);CHECK(restored&&snap(restored.get())==partial&&restored->thermalDiscovery==n->thermalDiscovery&&restored->thermalDiscoveryHead==n->thermalDiscoveryHead&&restored->thermalDiscoveryParents==n->thermalDiscoveryParents&&restored->thermalDiscoverySeen==n->thermalDiscoverySeen);size_t nd=n->thermalDiscovery.size(),ns=n->thermalSeeds.size();size_t offset=partial.size()-4-word390(partial,8)-8ull*word390(partial,12)-16-4*(ns+n->thermalPathHint.size())-8*nd;CHECK(word390(partial,offset)==ns&&word390(partial,offset+4)==nd);auto invalid=partial;word390(invalid,offset+8,uint32_t(nd));fix_checksum(invalid);CHECK(!df_load(invalid.data(),invalid.size()));invalid=partial;word390(invalid,offset+16+4*ns,word390(partial,12));fix_checksum(invalid);CHECK(!df_load(invalid.data(),invalid.size()));invalid=partial;word390(invalid,offset+16+4*ns+8,word390(partial,offset+16+4*ns));fix_checksum(invalid);CHECK(!df_load(invalid.data(),invalid.size()));invalid=partial;word390(invalid,offset+16+4*ns+4,0);fix_checksum(invalid);CHECK(!df_load(invalid.data(),invalid.size()));
 CHECK(itick(n)&&itick(restored.get())&&snap(n)==snap(restored.get())&&checkpoint(n));std::cout<<"activation / command 155 / envelope 123 / allocation rejection / unfinished frontier head=1 size="<<nd<<" / malformed records / restored full-tick continuation PASS\n";return 0;
}
static int resumable_invalidation(){
 DFConfig c{16,16,8,2,42};World w(df_create(&c),df_destroy);CHECK(w&&modes384(w.get())&&!df_enable_fair_thermal_egress(w.get())&&!df_enable_shared_thermal_egress(w.get())&&!df_enable_resumable_thermal_egress(w.get()));auto n=w.get();int x=6,y=6,z=3,a=n->index(x,y,z),up=n->index(x,y,z+1);CHECK(stairs(n,x,y,z)&&stairs(n,x,y,z+1));for(int k=0;k<4;++k){int b=n->neighbors(a)[k];if(!n->solid(b)){auto p=n->pos(b);CHECK(!df_place_wall(n,p[0],p[1],p[2]));}}CHECK(!df_place_wall(n,x,y,z+2));CHECK(seed_vapor(n,a,7)&&cool(n,a));for(int k=0;k<7;++k)CHECK(!df_add_water(n,x,y,z));CHECK(n->tiles[a].water==7&&n->gravity_landing(a)==a);
 auto phase=[&](){n->thermalFieldPrepared=false;n->thermalEgressField.clear();n->thermalDiscoveryResult=DFWorld::ThermalDiscoveryResult::Idle;n->escapeBudget=4096;};phase();CHECK(n->thermal_escape(a)==up&&n->escapeBudget<=4096&&!n->thermalSeeds.empty());auto dist=exact_egress_distances(n);CHECK(exact_origin_distance(n,dist,a)==1);
 auto original=n->tiles[up].stairs;n->tiles[up].stairs=2;phase();CHECK(n->thermal_escape(a)==-1);phase();CHECK(n->thermal_escape(a)==-1&&n->thermalDiscoveryResult==DFWorld::ThermalDiscoveryResult::UnreachableCurrent&&n->thermalDiscoveryOrigin==a);dist=exact_egress_distances(n);CHECK(exact_origin_distance(n,dist,a)==-1);
 n->tiles[up].stairs=original;phase();CHECK(n->thermal_escape(a)==up);n->heat[up]+=4800;n->thermalEnergy+=4800;n->energyAdded+=4800;n->thermal_touch(up);phase();n->thermal_escape(a);CHECK(!n->thermal_refuge(up)&&std::find(n->thermalSeeds.begin(),n->thermalSeeds.end(),up)==n->thermalSeeds.end());std::cout<<"directed flooded-origin escape / stale-edge rejection / fresh unreachable classification agrees with oracle-sealed / reopening / stale refuge invalidation PASS\n";return 0;
}
static int narrow_resumable(const char* path){
 std::ifstream f(path,std::ios::binary);std::vector<uint8_t> initial{std::istreambuf_iterator<char>(f),{}};World w(df_load(initial.data(),initial.size()),df_destroy);CHECK(w&&w->dwarves.size()==1000);auto n=w.get();CHECK(!df_journal_begin(n)&&!df_enable_fair_thermal_egress(n)&&!df_enable_shared_thermal_egress(n)&&!df_enable_resumable_thermal_egress(n));std::set<size_t> arrived;for(int t=1;t<=128;++t){CHECK(itick(n)&&n->escapeBudget<=4096&&n->thermalEgressField.empty());for(size_t i=0;i<n->dwarves.size();++i){const auto& d=n->dwarves[i];CHECK(d.health);if(n->thermal_refuge(n->index(d.x,d.y,d.z)))arrived.insert(i);}if(t%16==0||arrived.size()==1000)std::cout<<"narrow tick="<<t<<" safe="<<arrived.size()<<"\n";if(arrived.size()==1000)break;}CHECK(arrived.size()==1000&&checkpoint(n)&&replay(n,initial));return 0;
}
// Two separately heated regions with a continuous physical dividing wall.
// No worker teleportation or energy changes after the initial checkpoint.
static int multi_region391(){
 DFConfig c{64,64,12,1000,42};World w(df_create(&c),df_destroy);CHECK(w&&modes384(w.get())&&!df_enable_fair_thermal_egress(w.get())&&!df_enable_shared_thermal_egress(w.get()));auto n=w.get();int z=6;std::vector<int> origins[2];
 // Remove initial worker occupancy from the proposed wall, since public wall
 // placement correctly refuses to overwrite an occupied tile.
 for(size_t i=0;i<n->dwarves.size();++i)stage(n,int(i),16,32,z);
 for(int y=0;y<64;++y){int a=n->index(32,y,z);if(!n->solid(a)){int rc=df_place_wall(n,32,y,z);if(rc)std::cout<<"wall y="<<y<<" rc="<<rc<<" stairs="<<int(n->tiles[a].stairs)<<std::endl;CHECK(!rc);}}
 for(int y=2;y<62;++y)for(int x=2;x<62;++x){if(x>=31&&x<=33)continue;int a=n->index(x,y,z);if(!n->walkable(a))continue;n->heat[a]+=4800;n->thermalEnergy+=4800;n->energyAdded+=4800;n->thermal_touch(a);int g=x<32?0:1;int cx=g?48:16;if(std::abs(x-cx)<=4&&std::abs(y-32)<=4)origins[g].push_back(a);}
 CHECK(!origins[0].empty()&&!origins[1].empty());for(size_t i=0;i<n->dwarves.size();++i){int g=int(i/500);auto p=n->pos(origins[g][i%origins[g].size()]);stage(n,int(i),p[0],p[1],p[2]);CHECK(n->thermal_exposed(n->index(p[0],p[1],p[2])));}
 n->structural_index();n->reconcile_coupled_heat();CHECK(item_audit(n));auto initial=snap(n);w.reset(df_load(initial.data(),initial.size()));CHECK(w);n=w.get();CHECK(!df_journal_begin(n)&&!df_enable_resumable_thermal_egress(n));auto dist=exact_egress_distances(n);int feasible[2]={},longest=0;for(size_t i=0;i<1000;++i){auto& d=n->dwarves[i];int x=exact_origin_distance(n,dist,n->index(d.x,d.y,d.z));feasible[i/500]+=x>=0;longest=std::max(longest,x);}CHECK(feasible[0]==500&&feasible[1]==500);std::cout<<"initial feasible left="<<feasible[0]<<" right="<<feasible[1]<<" longest="<<longest<<std::endl;
 std::set<size_t> arrived;int counts[2]={};int alive=0;for(int t=1;t<=128;++t){CHECK(itick(n)&&n->escapeBudget<=4096&&n->thermalEgressField.empty());alive=0;for(size_t i=0;i<1000;++i){auto& d=n->dwarves[i];alive+=d.health>0;if(d.health&&!n->burial->buried(uint32_t(i+1))&&n->thermal_refuge(n->index(d.x,d.y,d.z))&&arrived.insert(i).second)++counts[i/500];}if(t%16==0||arrived.size()==1000)std::cout<<"tick="<<t<<" safe_left="<<counts[0]<<" safe_right="<<counts[1]<<" alive="<<alive<<std::endl;if(arrived.size()==1000)break;}
 CHECK(checkpoint(n)&&replay(n,initial));std::cout<<"multi-region safe="<<arrived.size()<<" alive="<<alive<<" restoration_replay=PASS"<<std::endl;return arrived.size()==1000&&alive==1000?0:1;
}
// Compare each provably scan-only stage against the old deep-copy boundary.
// Force frontier capacity growth when applicable and sweep allocation rejection.
static int scan_only392(){
 DFConfig c{128,128,12,2,42};World w(df_create(&c),df_destroy);CHECK(w&&modes384(w.get()));auto n=w.get();int x=64,y=64,z=6;stage(n,0,x,y,z);CHECK(!df_place_wall(n,x,y,z+1)&&basin(n,x,y,z));CHECK(itick(n));
 std::set<unsigned> covered;unsigned rejects=0;
 for(unsigned phase=0;phase<1024&&covered.size()<4;++phase){
  unsigned stage=n->structuralStage;
  if(n->structural_scan_only()&&!covered.count(stage)){
   auto initial=snap(n);World control(df_load(initial.data(),initial.size()),df_destroy);CHECK(control);control->structural_step_with_rollback();auto expected=snap(control.get());CHECK(!expected.empty());unsigned local=0;bool completed=false;
   for(int fail=0;fail<32;++fail){World q(df_load(initial.data(),initial.size()),df_destroy);CHECK(q);if(stage==2||stage==3)q->structuralFrontier.shrink_to_fit();bool threw=false;fail_after=fail;try{q->structural_step();}catch(const std::bad_alloc&){threw=true;}bool injected=fail_after<0;fail_after=-1;if(!injected){CHECK(!threw&&snap(q.get())==expected);completed=true;break;}CHECK(threw&&snap(q.get())==initial&&checkpoint(q.get()));++local;q->structural_step();CHECK(snap(q.get())==expected&&checkpoint(q.get()));}
   CHECK(completed&&local>0);rejects+=local;covered.insert(stage);n->structural_step();CHECK(snap(n)==expected&&checkpoint(n));std::cout<<"scan stage="<<stage<<" rejected="<<local<<" equivalence_and_retry=PASS"<<std::endl;
  }else n->structural_step_unchecked();
 }
 CHECK(covered.size()==4);std::cout<<"scan-only stages="<<covered.size()<<" allocation_rejections="<<rejects<<std::endl;return 0;
}
static int scan_max392(){
 DFConfig c{256,256,64,1000,42};World w(df_create(&c),df_destroy);CHECK(w&&modes384(w.get()));auto n=w.get();int x=128,y=128,z=32;stage(n,0,x,y,z);CHECK(!df_place_wall(n,x,y,z+1)&&basin(n,x,y,z));CHECK(itick(n)&&n->structuralStage==1&&n->structural_scan_only());auto initial=snap(n);w.reset();World fast(df_load(initial.data(),initial.size()),df_destroy),slow(df_load(initial.data(),initial.size()),df_destroy);CHECK(fast&&slow);double f=0,s=0;
 for(int i=0;i<3;++i){CHECK(fast->structuralStage==1&&fast->structural_scan_only());auto start=Clock389::now();fast->structural_step();f+=std::chrono::duration<double,std::milli>(Clock389::now()-start).count();start=Clock389::now();slow->structural_step_with_rollback();s+=std::chrono::duration<double,std::milli>(Clock389::now()-start).count();}
 CHECK(snap(fast.get())==snap(slow.get())&&checkpoint(fast.get()));std::cout<<std::fixed<<std::setprecision(3)<<"max scan phases=3 optimized_mean_ms="<<f/3<<" deep_copy_mean_ms="<<s/3<<" peak_process_RSS_KiB="<<peak_rss()<<" identical=PASS"<<std::endl;return 0;
}
// Direct isolation test for the terrain storage used by whole-phase rollback.
// Cross a vertical chunk boundary; reject both allocations of a detach.
static int chunk_rollback393(){
 DFWorld::ChunkGrid grid(32,32,32);const size_t a=(16*32+6)*32+6,b=a-32*32,other=(16*32+20)*32+20;
 grid[a].material=1;grid[b].water=7;grid[other].hardness=11;
 const auto ca=grid.chunk_index(a),cb=grid.chunk_index(b),co=grid.chunk_index(other);CHECK(ca!=cb&&ca!=co&&cb!=co);
 auto original=grid;const auto& before=std::as_const(original);const auto& read=std::as_const(grid);
 CHECK(grid.chunks[ca]==original.chunks[ca]&&grid.chunks[cb]==original.chunks[cb]);
 CHECK(read[a].material==1&&read[b].water==7&&grid.chunks[ca]==original.chunks[ca]);
 unsigned rejected=0;for(int fail=0;fail<2;++fail){bool threw=false;fail_after=fail;try{grid[a].material=0;}catch(const std::bad_alloc&){threw=true;}fail_after=-1;CHECK(threw&&read[a].material==1&&grid.chunks[ca]==original.chunks[ca]);++rejected;}
 auto& source=grid[a];auto& dest=grid[b];dest.material=source.material;source.material=0;dest.water=0;source.water=7;
 CHECK(read[a].material==0&&read[b].material==1&&before[a].material==1&&before[b].material==0&&before[b].water==7);
 CHECK(grid.chunks[ca]!=original.chunks[ca]&&grid.chunks[cb]!=original.chunks[cb]&&grid.chunks[co]==original.chunks[co]&&read[other].hardness==11);
 grid=std::move(original);CHECK(read[a].material==1&&read[b].water==7&&read[other].hardness==11);
 // Public chunk export retains canonical row ordering, including edge padding.
 DFConfig c{17,17,17,1,42};World world(df_create(&c),df_destroy);CHECK(world&&modes384(world.get()));std::array<DFTile,4096> chunk{};CHECK(df_copy_chunk(world.get(),1,1,1,chunk.data(),4096)==4096);DFTile tile{};CHECK(!df_get_tile(world.get(),16,16,16,&tile)&&!std::memcmp(&tile,&chunk[0],sizeof(DFTile)));CHECK(checkpoint(world.get()));
 std::cout<<"cross-chunk terrain isolation, detach rejections="<<rejected<<", rollback and public chunk export PASS"<<std::endl;return 0;
}
// Cross-page rollback isolation, strong assign and deterministic DSU compression.
static int dense_rollback394(){
 RollbackPages<uint32_t> heat(9000,DFWorld::ambientEnergy);heat[4095]=800;heat[4096]=900;
 auto backup=heat;const auto& read=std::as_const(heat);const auto& old=std::as_const(backup);
 CHECK(read[4095]==800&&read[4096]==900&&heat.page_identity(4095)==backup.page_identity(4095));
 bool threw=false;fail_after=0;try{heat[4095]=1;}catch(const std::bad_alloc&){threw=true;}fail_after=-1;
 CHECK(threw&&read[4095]==800&&heat.page_identity(4095)==backup.page_identity(4095));
 std::swap(heat[4095],heat[4096]);CHECK(read[4095]==900&&read[4096]==800&&old[4095]==800&&old[4096]==900&&heat.page_identity(8192)==backup.page_identity(8192));
 unsigned rejects=0;for(int f=0;f<8;++f){bool failed=false;fail_after=f;try{heat.assign(9000,123);}catch(const std::bad_alloc&){failed=true;}fail_after=-1;if(!failed)break;++rejects;CHECK(read[4095]==900&&read[4096]==800&&heat.size()==9000);}
 CHECK(rejects==4&&read[8999]==123);heat=std::move(backup);CHECK(backup.empty()&&read[4095]==800&&read[4096]==900);
 RollbackPages<int> labels(9000,-1);labels[0]=4096;labels[4096]=4097;labels[4097]=-3;auto previous=labels;
 CHECK(DFWorld::find_root(labels,0)==4097&&std::as_const(labels)[0]==4097&&std::as_const(previous)[0]==4096&&labels.page_identity(8192)==previous.page_identity(8192));
 DFWorld::merge(labels,0,8999);CHECK(DFWorld::find_root(labels,8999)==4097&&std::as_const(previous)[8999]==-1);
 std::cout<<"dense cross-page isolation, detach rejection, assign rejections="<<rejects<<", DSU rollback isolation PASS"<<std::endl;return 0;
}
// Same maximum-world canonical landing input for each timed trial. Cloning
// and capacity restoration are deliberately excluded from the measured phase.
// Heap traffic is an upper bound on simultaneously live new requested bytes
// through the instrumented scalar operator new, not RSS or allocator overhead.
static int repeated_profile394(){
 DFConfig c{256,256,64,1000,42};World w(df_create(&c),df_destroy);CHECK(w&&modes384(w.get()));auto n=w.get();int x=128,y=128,z=32,a=n->index(x,y,z+1),b=n->index(x,y,z);stage(n,0,x,y,z);CHECK(!df_place_wall(n,x,y,z+1)&&basin(n,x,y,z));for(int k=0;k<12;++k)CHECK(!df_add_heat(n,x,y,z+1));for(int k=0;k<2;++k)CHECK(!df_add_water(n,x,y,z));for(int k=0;k<3;++k)CHECK(!df_add_magma(n,x,y,z));n->structural_index();CHECK(itick(n));if(!n->solid(b)){stage(n,0,x,y,z);n->structural_index();}CHECK(n->structuralStage==1&&!n->solid(b)&&n->solid(a));
 std::vector<double> scans,landings;size_t maxScanBytes=0,maxLandingBytes=0,maxLandingAllocations=0;
 auto timed=[&](DFWorld* q,std::vector<double>& timings,size_t& maxBytes){phase_allocation_bytes=phase_allocation_count=0;count_phase_allocations=true;auto start=Clock389::now();q->structural_step();auto stop=Clock389::now();count_phase_allocations=false;timings.push_back(std::chrono::duration<double,std::milli>(stop-start).count());maxBytes=std::max(maxBytes,phase_allocation_bytes);};
 scans.reserve(100);landings.reserve(30);for(int i=0;i<100;++i){CHECK(n->structuralStage==1&&n->structural_scan_only());timed(n,scans,maxScanBytes);}
 unsigned prep=100;while(!(n->structuralStage==4&&n->structuralCursor<=uint32_t(a)&&uint64_t(n->structuralCursor)+4096>uint32_t(a))&&prep<4096){CHECK(!n->solid(b)&&n->solid(a));n->structural_step_unchecked();++prep;}CHECK(prep<4096);auto initial=snap(n);CHECK(!initial.empty());w.reset(df_load(initial.data(),initial.size()));CHECK(w);n=w.get();initial.clear();initial.shrink_to_fit();
 std::cout<<"repeated-profile preparation phases="<<prep<<" lattice_payload_bytes="<<(4*n->heat.size()+n->steam.size()+n->rock.size()+n->magma.size()+n->coupledHot.size())<<" navigation_label_bytes="<<sizeof(int)*(n->local.size()+n->components.size())<<std::endl;
 auto clone=[&](){auto q=std::make_unique<DFWorld>(*n);q->tiles.changedChunks.reserve(n->tiles.changedChunks.capacity());q->tiles.accessChangedChunks.reserve(n->tiles.accessChangedChunks.capacity());q->tiles.wakeTiles.reserve(n->tiles.wakeTiles.capacity());q->structuralFrontier.reserve(n->structuralFrontier.capacity());q->structuralEvents.reserve(n->structuralEvents.capacity());q->corridorDigs.reserve(n->corridorDigs.capacity());q->generalDigs.reserve(n->generalDigs.capacity());return q;};
 auto control=clone();control->structural_step_unchecked();CHECK(control->solid(b)&&!control->solid(a)&&control->burial->buried(1)&&item_audit(control.get()));auto expected=snap(control.get());CHECK(!expected.empty());control.reset();
 for(int i=0;i<30;++i){auto q=clone();timed(q.get(),landings,maxLandingBytes);maxLandingAllocations=std::max(maxLandingAllocations,phase_allocation_count);CHECK(q->solid(b)&&!q->solid(a)&&q->burial->buried(1)&&!df_audit_logistics(q.get()));CHECK(q->thermalEnergy==n->thermalEnergy&&q->fluidVolume==n->fluidVolume&&q->magmaVolume==n->magmaVolume);if(i==0||i==29)CHECK(snap(q.get())==expected&&checkpoint(q.get()));std::cout<<"landing_sample="<<i+1<<" ms="<<landings.back()<<" requested_new_bytes="<<phase_allocation_bytes<<std::endl;}
 auto summary=[](std::vector<double> v,const char* name,size_t bytes){std::sort(v.begin(),v.end());double sum=0;for(double t:v)sum+=t;size_t i95=(95*v.size()+99)/100-1;std::cout<<std::fixed<<std::setprecision(3)<<name<<" samples="<<v.size()<<" mean_ms="<<sum/v.size()<<" p95_ms="<<v[i95]<<" max_ms="<<v.back()<<" max_requested_new_bytes="<<bytes<<std::endl;};summary(scans,"scan",maxScanBytes);summary(landings,"landing",maxLandingBytes);std::cout<<"max_landing_allocation_count="<<maxLandingAllocations<<" peak_process_RSS_KiB="<<peak_rss()<<" actual_burials=30 checkpoint_comparison_first_last=PASS"<<std::endl;return 0;
}
int main(int argc,char** argv){if(argc==2){std::string mode=argv[1];if(mode=="repeat394")return repeated_profile394();if(mode=="dense394")return dense_rollback394();if(mode=="chunk393")return chunk_rollback393();if(mode=="scan392")return scan_only392();if(mode=="scanmax392")return scan_max392();if(mode=="multi391")return multi_region391();if(mode=="egress")return broad_egress();if(mode=="egress96")return broad_egress(96);if(mode=="egress128")return broad_egress(128);if(mode=="state")return resumable_state();if(mode=="invalidation")return resumable_invalidation();}if(argc==3&&std::string(argv[1])=="narrow")return narrow_resumable(argv[2]);if(argc==4)return rollback_profile(std::stoi(argv[1]),std::stoi(argv[2]),std::stoi(argv[3]));return 2;}
