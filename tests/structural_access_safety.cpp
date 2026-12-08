#include <string>
#define FE_DYNAMIC_ACCESS_NO_MAIN
#include "structural_dynamic_access.cpp"
#undef FE_DYNAMIC_ACCESS_NO_MAIN
// Direct certificate probes isolate derived cache behavior. All terrain and
// item mutations use public commands; the temporary occupancy perturbation
// is reversed before checkpointing and does not affect the journal.
static int certificates(){
 DFConfig c{64,64,32,8,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();int z=n->dwarves[0].z;CHECK(z==16);
 auto initial=snap(n);CHECK(!df_journal_begin(n)&&dynamic_enable(n));
 int a=n->index(15,8,z),b=n->index(40,40,z),neighbor=n->index(16,8,z);
 CHECK(!df_place_wall(n,15,8,z)&&!df_place_wall(n,16,8,z)&&!df_place_wall(n,40,40,z));
 CHECK(n->access_barrier_safe(a)&&n->access_barrier_safe(b)&&n->accessCertificateBuilds==2);
 CHECK(n->accessSafetyCache.at(a).chunks.count(n->chunk(neighbor))&&n->accessSafetyCache.at(a).chunks.count(n->chunk(n->index(16,8,8))));
 for(int i=0;i<100;++i)CHECK(n->access_barrier_safe(a)&&n->access_barrier_safe(b));
 CHECK(n->accessCertificateHits==200&&n->accessCertificateBuilds==2);
 CHECK(!df_add_water(n,55,8,z));CHECK(n->access_barrier_safe(a)&&n->access_barrier_safe(b)&&n->accessCertificateBuilds==2);
 CHECK(!df_fluid_excavate(n,16,8,8));CHECK(!n->access_barrier_safe(a)&&n->access_barrier_safe(b)&&n->accessCertificateBuilds==3);
 CHECK(!n->access_barrier_safe(a)&&n->accessCertificateBuilds==3);
 CHECK(!df_place_wall(n,16,8,8));CHECK(n->access_barrier_safe(a)&&n->access_barrier_safe(b)&&n->accessCertificateBuilds==4);
 CHECK(!df_add_water(n,15,8,z+1));CHECK(!n->access_barrier_safe(a)&&n->access_barrier_safe(b)&&n->accessCertificateBuilds==5);
 CHECK(!df_drain_water(n,15,8,z+1));CHECK(n->access_barrier_safe(a)&&n->access_barrier_safe(b)&&n->accessCertificateBuilds==6);
 auto before=n->accessCertificateBuilds;auto worker=n->dwarves[0];n->dwarves[0].x=15;n->dwarves[0].y=8;n->dwarves[0].z=z+1;
 CHECK(!n->access_barrier_safe(a)&&n->accessCertificateBuilds==before);n->dwarves[0]=worker;CHECK(n->access_barrier_safe(a));
 CHECK(!df_supply_structural_item(n,4,15,8,z+1));CHECK(!n->access_barrier_safe(a)&&n->access_barrier_terrain_cached(a)&&n->accessCertificateBuilds==before);
 CHECK(n->access_barrier_safe(b));auto cp=snap(n);World r(df_load(cp.data(),cp.size()),df_destroy);CHECK(r&&r->accessSafetyCache.empty()&&snap(r.get())==cp);
 CHECK(!r->access_barrier_safe(a)&&r->access_barrier_safe(b)&&snap(r.get())==cp);
 CHECK(!df_audit_logistics(n)&&checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,"access_safety_certificates"));
 std::cout<<"certificate builds="<<n->accessCertificateBuilds<<" hits="<<n->accessCertificateHits<<" invalidations="<<n->accessCertificateInvalidations<<" chunk checks="<<n->accessCertificateChunkChecks<<" cached="<<n->accessSafetyCache.size()<<std::endl;return 0;
}
// Bound the derived cache and verify it does not alter canonical bytes.
static int capacity(){
 DFConfig c{64,64,8,8,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();CHECK(dynamic_enable(n));auto initial=snap(n);int z=n->dwarves[0].z;
 for(int y=4;y<40;++y)for(int x=4;x<40;++x){int a=n->index(x,y,z);CHECK(!n->access_barrier_terrain_cached(a));CHECK(n->accessSafetyCache.size()<=DFWorld::accessSafetyLimit);}
 CHECK(n->accessCertificateBuilds==1296&&n->accessCertificateInvalidations==1024&&n->accessSafetyCache.size()==272&&snap(n)==initial);
 for(auto e:n->accessSafetyDependents)for(int a:e.second)CHECK(n->accessSafetyCache.count(a)&&n->accessSafetyCache.at(a).chunks.count(e.first));
 std::cout<<"cache capacity="<<DFWorld::accessSafetyLimit<<" builds="<<n->accessCertificateBuilds<<" evicted="<<n->accessCertificateInvalidations<<" remaining="<<n->accessSafetyCache.size()<<std::endl;return 0;
}
// Real completed staircase failure during a mixed workload. Both completed
// structures are provenance-tracked; no synthetic production reservations.
static int integrated_collapse(bool repeated=false,bool fair=false,bool durable=false){
 DFConfig c{64,64,8,512,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();CHECK(dynamic_enable(n)&&(!fair||!df_enable_fair_access(n))&&(!durable||!df_enable_durable_access(n)));int x=28,y=28,z=n->dwarves[0].z;
 int stair=n->index(x+3,y,z),landing=n->index(x+3,y,z-1);
 CHECK(!df_designate_structural_stair(n,x+3,y,z,0,1)&&!df_supply_structural_item(n,4,1,1,z));
 for(int t=0;t<500&&!n->builtKits.count(stair);++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));CHECK(n->builtKits.count(stair)&&!n->builtKits.at(stair).destroyed);auto kit=n->items[0].uid;
 int other=n->index(x-3,y,z),otherLanding=n->index(x-3,y,z-1);int otherKit=0;
 if(repeated){CHECK(!df_designate_structural_stair(n,x-3,y,z,0,1)&&!df_supply_structural_item(n,4,1,1,z));for(int t=0;t<500&&!n->builtKits.count(other);++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));CHECK(n->builtKits.count(other)&&!n->builtKits.at(other).destroyed);otherKit=n->items[1].uid;CHECK(!df_fluid_excavate(n,x-3,y+1,z-1)&&!df_set_stairs(n,x-3,y+1,z-1)&&!df_set_stairs(n,x-3,y+1,z));}
 CHECK(!df_fluid_excavate(n,x+3,y+1,z-1)&&!df_set_stairs(n,x+3,y+1,z-1)&&!df_set_stairs(n,x+3,y+1,z));
 const int dx[]={0,3,-5,-5,5,5,6,6},dy[]={0,0,0,1,2,3,0,1};for(int i=0;i<512;++i){auto& d=n->dwarves[i];n->release(i);if(i<8){d.x=x+(repeated&&i==2?-3:dx[i]);d.y=y+dy[i];}else{d.x=(i-8)%60;d.y=(i-8)/60;}d.z=z;}
 auto initial=snap(n);w.reset(df_load(initial.data(),initial.size()));CHECK(w);n=w.get();CHECK(!df_audit_logistics(n)&&!df_journal_begin(n));
 for(int a=-2;a<=2;++a)for(int b=-2;b<=2;++b)if(a||b)CHECK(!df_place_wall(n,x+a,y+b,z));CHECK(!df_supply_structural_item(n,4,x,y,z+1));
 std::vector<int> targets,workshops;for(int j=0;j<4;++j){int yy=12+3*j;targets.push_back(n->index(12,yy,z));workshops.push_back(n->index(48,yy,z));CHECK(!df_designate_structural_wall(n,12,yy,z,1)&&!df_supply_structural_item(n,4,4,4,z));CHECK(!df_designate_structural_workshop(n,6,48,yy,z)&&!df_queue_structural_recipe(n,48,yy,z,1));for(int type:{3,3,6})CHECK(!df_supply_structural_item(n,type,56,4,z));}
 for(int t=0;t<20&&(n->generalDigs.empty()||n->generalDigs[0].progress<4);++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));
 CHECK(n->generalDigs.size()==1&&n->generalDigs[0].progress==4&&n->generalDigs[0].victim==1);auto active=n->generalDigs[0];auto d=n->dwarves[active.worker-1];
 bool construction=false;for(auto id:n->hauling){if(id<0)continue;auto it=n->structuralWorkshops.find(n->items[id].destination);if(it!=n->structuralWorkshops.end()&&DFWorld::is_construction(it->second.recipe))construction=true;}
 std::cout<<"before collapse tick="<<n->s.tick<<" excavator="<<active.worker<<" tile="<<n->index(d.x,d.y,d.z)<<" stair="<<stair<<" held="<<n->smeltHeld.size()<<" construction="<<construction<<std::endl;
 if(repeated&&n->index(d.x,d.y,d.z)==other){std::swap(stair,other);std::swap(landing,otherLanding);std::swap(kit,otherKit);}
 auto sp=n->pos(stair);auto kit_record=[&](uint32_t uid,int tile){return std::any_of(n->items.begin(),n->items.end(),[&](const auto& item){return item.uid==uid&&item.tile==tile;});};
 CHECK(n->index(d.x,d.y,d.z)==stair&&!n->smeltHeld.empty()&&construction);
 CHECK(!df_fluid_excavate(n,sp[0],sp[1],z-1)&&n->builtKits.at(stair).destroyed);for(int k=0;k<3;++k)CHECK(!df_add_water(n,sp[0],sp[1],z-1));
 CHECK(!df_step(n,1)&&n->burial->buried(active.worker)&&n->burial->buried(1)&&kit_record(kit,landing)&&conserved(n)&&!df_audit_logistics(n));
 uint32_t secondWorker=0;
 if(repeated){
  for(int t=0;t<25&&!secondWorker;++t){for(const auto& e:n->generalDigs){if(e.victim!=1||e.worker==active.worker)continue;const auto& u=n->dwarves[e.worker-1];std::cout<<"replacement candidate tick="<<n->s.tick<<" worker="<<e.worker<<" tile="<<n->index(u.x,u.y,u.z)<<" other="<<other<<" progress="<<e.progress<<std::endl;if(n->index(u.x,u.y,u.z)==other&&e.progress){secondWorker=e.worker;break;}}
   if(!secondWorker)CHECK(!df_step(n,1)&&!df_audit_logistics(n));}
  CHECK(secondWorker&&n->burial->buried(1));auto q=n->pos(other);CHECK(!df_fluid_excavate(n,q[0],q[1],q[2]-1)&&n->builtKits.at(other).destroyed);for(int k=0;k<3;++k)CHECK(!df_add_water(n,q[0],q[1],q[2]-1));
  CHECK(!df_step(n,1)&&n->burial->buried(secondWorker)&&kit_record(otherKit,otherLanding)&&conserved(n)&&!df_audit_logistics(n));std::cout<<"second collapse tick="<<n->s.tick<<" worker="<<secondWorker<<std::endl;
 }
 auto cp=snap(n);World r(df_load(cp.data(),cp.size()),df_destroy);CHECK(r&&snap(r.get())==cp);
 bool replacement=false;auto observe=[&](){for(auto& e:n->generalDigs)replacement|=e.victim==1&&e.worker!=active.worker&&e.worker!=secondWorker;for(auto& e:n->rescueJobs.jobs())replacement|=e.second.victim==1&&e.second.worker!=active.worker&&e.second.worker!=secondWorker;};observe();
 auto pending=[&](){for(int a:targets)if(!n->builtKits.count(a))return true;for(int a:workshops)if(n->structuralWorkshops.at(a).orders)return true;return n->rescueRecovered<(repeated?3:2);};
 for(int t=0;t<800&&pending();++t){CHECK(!df_step(n,1)&&!df_step(r.get(),1)&&!df_audit_logistics(n)&&conserved(n));if(t%10==0)CHECK(snap(n)==snap(r.get()));observe();}
 std::cout<<"integrated collapse recovered="<<n->rescueRecovered<<" replacement="<<replacement<<" pending="<<pending()<<" tick="<<n->s.tick<<std::endl;
 CHECK(!pending()&&replacement&&n->rescueRecovered==(repeated?3:2)&&snap(n)==snap(r.get())&&std::all_of(n->dwarves.begin(),n->dwarves.end(),[](auto& d){return d.health>0;}));
 unsigned consumed=0;for(auto& item:n->items)if(item.type==3||item.type==6){CHECK(item.state==4);++consumed;}CHECK(consumed==12);for(int a:targets)CHECK(n->builtKits.count(a)&&!n->builtKits.at(a).destroyed);
 CHECK(n->fluidVolume==(repeated?6u:3u)&&std::any_of(n->items.begin(),n->items.end(),[&](const auto& i){return i.uid==kit;})&&(!repeated||std::any_of(n->items.begin(),n->items.end(),[&](const auto& i){return i.uid==otherKit;}))&&n->items.size()==(repeated?23:22)&&checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,durable?"durable_access_repeated_collapse":fair?"fair_access_repeated_collapse":repeated?"access_safety_repeated_collapse":"access_safety_integrated_collapse"));return 0;
}
// Frozen feature-120 predicate: compare independently of the split cache implementation.
static bool reference_safety(const DFWorld& w,int a){
  if(a<0||!w.solid(a)||w.tiles[a].material!=1||w.tiles[a].hardness!=5||w.tiles[a].ore||w.tiles[a].designation||w.tiles[a].stairs||w.tiles[a].water)return false;
  auto ns=w.neighbors(a); if(ns[4]<0||!w.solid(ns[4]))return false;
  if(ns[5]>=0&&(w.solid(ns[5])||w.tiles[ns[5]].stairs||w.tiles[ns[5]].water||w.constructed_surface(ns[5])||w.itemsByTile.count(ns[5])))return false;
  if(w.builtKits.count(a)||w.columnKits.count(a)||w.surfaceKits.count(a)||w.structuralStockpiles.count(a)||w.structuralWorkshops.count(a)||w.itemsByTile.count(a))return false;
  for(auto e:w.constructionTargets)if(e.second==a||e.second==ns[5])return false;
  for(int b:ns){if(b<0||!w.solid(b))continue;for(int q=b;;q=w.neighbors(q)[4]){if(q<0||!w.solid(q)||w.destroyedColumns.count(q))return false;if(w.pos(q)[2]==0)break;}}
  for(const auto& d:w.dwarves)if(w.index(d.x,d.y,d.z)==a||(ns[5]>=0&&w.index(d.x,d.y,d.z)==ns[5]))return false;
  return true;
 }
static int differential(){
 DFConfig c{64,64,32,8,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();CHECK(dynamic_enable(n));int z=n->dwarves[0].z;
 std::vector<int> probes;for(int y=8;y<=40;y+=8)for(int x=8;x<=40;x+=8){CHECK(!df_place_wall(n,x,y,z));probes.push_back(n->index(x,y,z));}
 unsigned comparisons=0,positive=0,negative=0;auto verify=[&](){for(int a:probes){bool ref=reference_safety(*n,a),actual=n->access_barrier_safe(a);if(actual!=ref){std::cerr<<"predicate mismatch tile="<<a<<" tick="<<n->s.tick<<std::endl;return false;}++comparisons;if(ref)++positive;else ++negative;}return true;};
 CHECK(verify());
 // Vary edit order, chunks and dependency depth deterministically. No worker
 // relocation, simulated safety flags or injected cache records are needed.
 for(unsigned i=0;i<100;++i){auto p=n->pos(probes[(i*17)%probes.size()]);int x=p[0],y=p[1];switch(i%4){
  case 0:CHECK(!df_add_water(n,x,y,z+1));break;
  case 1:if(n->tiles[n->index(x,y,z+1)].water)CHECK(!df_drain_water(n,x,y,z+1));else CHECK(!df_add_water(n,x,y,z+1));break;
  case 2:if(n->solid(n->index(x,y,z-1)))CHECK(!df_fluid_excavate(n,x,y,z-1));else CHECK(!df_place_wall(n,x,y,z-1));break;
  case 3:if(n->solid(n->index(x,y,z)))CHECK(!df_fluid_excavate(n,x,y,z));else if(!n->tiles[n->index(x,y,z)].water)CHECK(!df_place_wall(n,x,y,z));break;
 }CHECK(verify());if(i%10==0){auto cp=snap(n);World restored(df_load(cp.data(),cp.size()),df_destroy);CHECK(restored&&snap(restored.get())==cp);for(int a:probes)CHECK(restored->access_barrier_safe(a)==reference_safety(*n,a));}}
 CHECK(positive&&negative&&n->accessCertificateHits&&n->accessCertificateInvalidations&&checkpoint(n));
 std::cout<<"differential comparisons="<<comparisons<<" positive="<<positive<<" negative="<<negative<<" hits="<<n->accessCertificateHits<<" builds="<<n->accessCertificateBuilds<<" invalidations="<<n->accessCertificateInvalidations<<std::endl;return 0;
}
int main(int argc,char** argv){std::string mode=argc>1?argv[1]:"certificates";return mode=="durable_repeated"?integrated_collapse(true,true,true):mode=="fair_repeated"?integrated_collapse(true,true):mode=="differential"?differential():mode=="repeated"?integrated_collapse(true):mode=="integrated"?integrated_collapse():mode=="capacity"?capacity():certificates();}
