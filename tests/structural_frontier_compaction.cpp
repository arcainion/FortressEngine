#include <string>
#define FE_DYNAMIC_ACCESS_NO_MAIN
#include "structural_dynamic_access.cpp"
#undef FE_DYNAMIC_ACCESS_NO_MAIN
// Geometry and candidate indexes must be strictly derived: compare the
// original full settled-node traversal, and force a cold restore mid-search.
static bool verify_index(DFWorld* n,const DFWorld::AccessFrontier& f){
 std::vector<DFWorld::AccessOrdinal> ref;std::set<int> origins;
 for(auto head:f.settled){const auto& a=f.nodes[head];if(a.depth>=2&&a.walls&&!n->solid(a.tile)&&origins.insert(a.tile).second)ref.push_back(head);}
 return ref==f.candidateOrigins&&f.indexedSettled==f.settled.size();
}
static int compact(){
 DFConfig c{64,64,8,8,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();int x=14,y=14,z=n->dwarves[0].z;
 n->dwarves[0].x=x;n->dwarves[0].y=y;for(size_t j=1;j<n->dwarves.size();++j){n->dwarves[j].x=55;n->dwarves[j].y=55;}
 auto initial=snap(n);CHECK(!df_journal_begin(n)&&dynamic_enable(n)&&!df_enable_fair_access(n)&&!df_enable_durable_access(n));
 for(auto xy:std::array<std::pair<int,int>,4>{{{1,0},{-1,0},{0,1},{0,-1}}})CHECK(!df_place_wall(n,x+xy.first,y+xy.second,z));
 CHECK(!df_supply_structural_item(n,4,x,y,z+1)&&!df_step(n,1)&&n->burial->buried(1)&&n->accessFrontiers.count(1));
 for(int t=0;t<40&&!n->accessFrontiers.at(1).pending.empty();++t){CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&n->accessFrontiers.count(1));CHECK(verify_index(n,n->accessFrontiers.at(1)));}
 auto& f=n->accessFrontiers.at(1);CHECK(f.pending.empty()&&f.seen.empty()&&verify_index(n,f)&&n->accessExhaustedSeenReleased==f.nodes.size());
 auto pops=f.popped;auto origins=f.candidateOrigins.size();auto builds=n->accessMaskBuilds,visits=n->accessOriginIndexVisits;CHECK(origins<pops&&visits==pops);
 auto cp=snap(n);World restored(df_load(cp.data(),cp.size()),df_destroy);CHECK(restored&&snap(restored.get())==cp&&restored->accessFrontiers.at(1).seen.empty());
 CHECK(!df_step(n,1)&&!df_step(restored.get(),1)&&snap(n)==snap(restored.get())&&verify_index(restored.get(),restored->accessFrontiers.at(1)));
 CHECK(n->accessMaskBuilds==builds&&n->accessOriginIndexVisits==visits&&n->accessRecheckVisits==origins);
 // Edit a distant chunk on the same level: must not rebuild the mask.
 for(auto q:{n,restored.get()})CHECK(!df_add_water(q,45,45,z));
 CHECK(!df_step(n,1)&&!df_step(restored.get(),1)&&snap(n)==snap(restored.get()));CHECK(n->accessMaskBuilds==builds&&n->accessOriginIndexVisits==visits&&n->accessFrontierRestarts==0);
 // Local water changes force a conservative geometry comparison but no reset.
 for(auto q:{n,restored.get()})CHECK(!df_add_water(q,20,20,z));
 CHECK(!df_step(n,1)&&!df_step(restored.get(),1)&&snap(n)==snap(restored.get()));CHECK(n->accessMaskBuilds==builds+1&&n->accessFrontierRestarts==0&&n->accessOriginIndexVisits==visits);
 // Local solid edit must restart, including when an old frontier was exhausted.
 for(auto q:{n,restored.get()})CHECK(!df_place_wall(q,19,18,z));
 CHECK(!df_step(n,1)&&!df_step(restored.get(),1)&&snap(n)==snap(restored.get())&&n->accessFrontierRestarts==1&&verify_index(n,n->accessFrontiers.at(1)));
 CHECK(!df_audit_logistics(n)&&checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,"frontier_compaction"));
 std::cout<<"exhausted nodes="<<pops<<" released visited entries="<<pops<<" unique approach tiles="<<origins<<" initial index visits="<<visits<<" warm index rebuilds=0 mask builds="<<n->accessMaskBuilds<<" mask hits="<<n->accessMaskHits<<" chunk checks="<<n->accessMaskChunkChecks<<" local geometry reset PASS tick="<<n->s.tick<<std::endl;
 return 0;
}
// Active routes must never advance through a newly unsafe barrier, including
// when a warm terrain certificate existed before the mutation.
static int route_interruption(bool immediate=false,bool water=false){
 DFConfig c{64,64,8,4,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();int z=n->dwarves[0].z;
 const int xs[]={18,46},ys[]={18,46};for(int i=0;i<2;++i){auto& v=n->dwarves[2*i];auto& d=n->dwarves[2*i+1];v.x=xs[i];v.y=ys[i];d.x=xs[i]+4;d.y=ys[i]+2;}
 auto initial=snap(n);CHECK(!df_journal_begin(n)&&dynamic_enable(n)&&!df_enable_fair_access(n)&&!df_enable_durable_access(n));
 if(immediate){CHECK(!df_enable_immediate_access(n));auto valid=snap(n);CHECK(valid[4]==85);for(size_t offset:{size_t(8),size_t(16)}){auto bad=valid;bad[offset]^=1;fix_checksum(bad);CHECK(!df_load(bad.data(),bad.size()));}DFCommand malformed{n->s.tick,111,1,0,0};CHECK(!df_replay(valid.data(),valid.size(),&malformed,1,n->s.tick));}
 for(int i=0;i<2;++i){for(int x=-2;x<=2;++x)for(int y=-2;y<=2;++y)if(x||y)CHECK(!df_place_wall(n,xs[i]+x,ys[i]+y,z));CHECK(!df_supply_structural_item(n,4,xs[i],ys[i],z+1));}
 for(int t=0;t<15;++t){CHECK(!df_step(n,1)&&!df_audit_logistics(n));if(n->generalDigs.size()==2&&n->generalDigs[0].progress>=3&&n->generalDigs[1].progress>=3)break;}
 CHECK(n->generalDigs.size()==2);auto a=n->generalDigs[0],b=n->generalDigs[1];CHECK(a.progress>=3&&b.progress>=3&&b.progress<9&&n->solid(a.path.front()));auto p=n->pos(a.path.front());
 CHECK(n->access_route_terrain_cached(a.path)&&n->access_route_terrain_cached(b.path));
 if(water)CHECK(!df_add_water(n,p[0],p[1],z+1));else CHECK(!df_place_wall(n,p[0],p[1],z+1));CHECK(!n->access_route_terrain_cached(a.path)&&n->access_route_terrain_cached(b.path));
 if(immediate){CHECK(n->generalDigs.size()==1&&n->generalDigs[0].victim==b.victim&&n->generalDigs[0].progress==b.progress&&!df_audit_logistics(n));CHECK(!df_enable_immediate_access(n));}
 if(water){CHECK(!df_drain_water(n,p[0],p[1],z+1)&&n->generalDigs.size()==1&&n->generalDigs[0].victim==b.victim&&n->generalDigs[0].progress==b.progress);CHECK(n->access_route_terrain_cached(a.path));}
 auto cp=snap(n);World r(df_load(cp.data(),cp.size()),df_destroy);CHECK(r&&snap(r.get())==cp);
 CHECK(!df_step(n,1)&&!df_step(r.get(),1)&&snap(n)==snap(r.get())&&!df_audit_logistics(n));
 CHECK(n->solid(a.path.front()));for(auto& dig:n->generalDigs)CHECK(dig.victim!=a.victim||dig.path!=a.path||(water&&dig.progress<=1));
 auto other=std::find_if(n->generalDigs.begin(),n->generalDigs.end(),[&](auto& d){return d.victim==b.victim;});CHECK(other!=n->generalDigs.end()&&other->worker==b.worker&&other->progress==b.progress+1);
 if(!water)for(auto q:{n,r.get()})CHECK(!df_fluid_excavate(q,p[0],p[1],z+1));
 for(int t=0;t<100&&n->rescueRecovered<2;++t)CHECK(!df_step(n,1)&&!df_step(r.get(),1)&&snap(n)==snap(r.get())&&!df_audit_logistics(n));
 CHECK(n->rescueRecovered==2&&std::all_of(n->dwarves.begin(),n->dwarves.end(),[](auto& d){return d.health>0;})&&n->items.size()==2&&n->items[0].uid==1&&n->items[1].uid==2&&checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,water?"immediate_water_repair":immediate?"immediate_route_safety":"active_route_safety_boundary"));
 std::cout<<(water?"same-tick flood and repair cancelled route; ":immediate?"wall edit cancelled route immediately; ":"active route blocked before next excavation step; ")<<"independent route advanced; both recovered tick="<<n->s.tick<<std::endl;return 0;
}
// Simultaneous subsystem interruption. Transactions and stairs are created
// by the real scheduler. A controlled, audited pre-disaster checkpoint positions
// two already carrying haulers on separate completed stairs; no synthetic
// orders, held inputs, or access reservations are injected.
static int triple_interruption(bool immediate=false,bool managed=false,bool cooled=false,bool adaptive=false,bool reactive=false,bool precise=false,bool vertical=false){
 DFConfig c{64,64,8,512,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();CHECK(dynamic_enable(n)&&!df_enable_fair_access(n)&&!df_enable_durable_access(n));if(immediate)CHECK(!df_enable_immediate_access(n));if(managed)CHECK(!df_enable_managed_access(n));if(cooled)CHECK(!df_enable_cooled_access(n));if(adaptive)CHECK(!df_enable_adaptive_access(n));if(reactive)CHECK(!df_enable_reactive_access(n));if(precise)CHECK(!df_enable_precise_access(n));if(vertical)CHECK(!df_enable_vertical_access(n));int x=28,y=28,z=n->dwarves[0].z;
 std::array<int,3> sites{n->index(x+3,y,z),n->index(12,12,z),n->index(48,12,z)};
 for(int a:sites){auto p=n->pos(a);CHECK(!df_designate_structural_stair(n,p[0],p[1],z,0,1)&&!df_supply_structural_item(n,4,1,1,z));for(int t=0;t<500&&!n->builtKits.count(a);++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));CHECK(n->builtKits.count(a)&&!n->builtKits.at(a).destroyed);CHECK(!df_fluid_excavate(n,p[0],p[1]+1,z-1)&&!df_set_stairs(n,p[0],p[1]+1,z-1)&&!df_set_stairs(n,p[0],p[1]+1,z));}
 const int dx[]={0,3,-5,-5,5,5,6,6},dy[]={0,0,0,1,2,3,0,1};for(int i=0;i<512;++i){auto& d=n->dwarves[i];n->release(i);if(i<8){d.x=x+dx[i];d.y=y+dy[i];}else{d.x=(i-8)%60;d.y=(i-8)/60;}d.z=z;}
 auto positioned=snap(n);w.reset(df_load(positioned.data(),positioned.size()));CHECK(w);n=w.get();CHECK(!df_audit_logistics(n));
 for(int a=-2;a<=2;++a)for(int b=-2;b<=2;++b)if(a||b)CHECK(!df_place_wall(n,x+a,y+b,z));
 std::vector<int> targets,workshops;for(int j=0;j<4;++j){int yy=12+3*j;targets.push_back(n->index(12,yy+16,z));workshops.push_back(n->index(48,yy+16,z));CHECK(!df_designate_structural_wall(n,12,yy+16,z,1)&&!df_supply_structural_item(n,4,4,4,z));CHECK(!df_designate_structural_workshop(n,6,48,yy+16,z)&&!df_queue_structural_recipe(n,48,yy+16,z,1));for(int type:{3,3,6})CHECK(!df_supply_structural_item(n,type,56,4,z));}
 // Wait for real production pickups before starting the emergency. The
 // designated victim remains enclosed. Reposition only an idle access worker.
 auto carries=[&](){unsigned flags=0;for(size_t j=0;j<n->hauling.size();++j){int id=n->hauling[j];if(id<0||n->items[id].state!=2)continue;auto job=n->structuralWorkshops.find(n->items[id].destination);if(job==n->structuralWorkshops.end())continue;if(job->second.recipe==6&&n->smeltHeld.count(job->first)==2)flags|=1;if(job->second.recipe==7)flags|=2;}return flags;};
 for(int t=0;t<80&&carries()!=3;++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));CHECK(carries()==3);
 CHECK(n->hauling[1]<0&&n->nutrition[1]<0&&n->building[1]<0);n->release(1);n->dwarves[1].x=x+3;n->dwarves[1].y=y;n->dwarves[1].z=z;CHECK(n->index(n->dwarves[0].x,n->dwarves[0].y,n->dwarves[0].z)==n->index(x,y,z));
 CHECK(!df_supply_structural_item(n,4,x,y,z+1));
 int industry=-1,construction=-1;DFWorld::GeneralDig dig;int maxProgress=0;
 for(int t=0;t<30;++t){CHECK(!df_step(n,1)&&!df_audit_logistics(n));industry=construction=-1;for(size_t j=0;j<n->hauling.size();++j){int id=n->hauling[j];if(id<0||n->items[id].state!=2)continue;auto dest=n->items[id].destination;auto job=n->structuralWorkshops.find(dest);if(job==n->structuralWorkshops.end())continue;if(job->second.recipe==6&&n->smeltHeld.count(dest)==2)industry=int(j);if(job->second.recipe==7)construction=int(j);}
  for(auto& r:n->generalDigs)if(r.victim==1&&r.progress){auto& d=n->dwarves[r.worker-1];if(n->index(d.x,d.y,d.z)==sites[0]){maxProgress=std::max(maxProgress,int(r.progress));if(industry>=0&&construction>=0){dig=r;break;}}}if(dig.worker)break;
 }
 std::cout<<"triple alignment tick="<<n->s.tick<<" progress="<<maxProgress<<" industry="<<industry<<" construction="<<construction<<" excavator="<<dig.worker<<std::endl;
 CHECK(dig.worker&&industry>=0&&construction>=0&&industry!=construction&&int(dig.worker-1)!=industry&&int(dig.worker-1)!=construction);
 int industrialItem=n->hauling[industry],constructionItem=n->hauling[construction],industrialDest=n->items[industrialItem].destination,constructionDest=n->items[constructionItem].destination;
 // Control only the positions and carried-item tiles at the checkpoint boundary.
 for(auto entry:std::array<std::pair<int,int>,2>{{{industry,sites[1]},{construction,sites[2]}}}){auto p=n->pos(entry.second);auto& d=n->dwarves[entry.first];d.x=p[0];d.y=p[1];d.z=p[2];n->routes[entry.first]=DFWorld::Route{};n->relocate_structural_item(n->hauling[entry.first],entry.second);}
 CHECK(!df_audit_logistics(n));auto initial=snap(n);w.reset(df_load(initial.data(),initial.size()));CHECK(w);n=w.get();CHECK(snap(n)==initial&&!df_audit_logistics(n)&&!df_journal_begin(n)&&n->generalDigs.size()==1&&n->hauling[industry]==industrialItem&&n->hauling[construction]==constructionItem&&n->smeltHeld.count(industrialDest)==2);
 for(int a:sites){auto p=n->pos(a);CHECK(!df_fluid_excavate(n,p[0],p[1],z-1)&&n->builtKits.at(a).destroyed);for(int k=0;k<3;++k)CHECK(!df_add_water(n,p[0],p[1],z-1));}
 CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&conserved(n));for(int j:{industry,construction,int(dig.worker-1)})CHECK(n->burial->buried(j+1)&&n->hauling[j]<0);CHECK(!n->smeltHeld.count(industrialDest)&&n->structuralWorkshops.at(industrialDest).orders==1&&n->structuralWorkshops.at(constructionDest).orders==1);for(auto& a:n->generalDigs)CHECK(a.worker!=dig.worker);std::vector<uint32_t> buried;for(uint32_t j=1;j<=n->dwarves.size();++j)if(n->burial->buried(j))buried.push_back(j);CHECK(buried.size()>=4&&n->burial->buried(1));auto expectedRecovered=n->rescueRecovered+buried.size();std::cout<<"triple collapse tick="<<n->s.tick<<" original victim plus three interrupted workers buried; total="<<buried.size()<<std::endl;
 auto cp=snap(n);World r(df_load(cp.data(),cp.size()),df_destroy);CHECK(r&&snap(r.get())==cp);auto pending=[&](){for(int a:targets)if(!n->builtKits.count(a))return true;for(int a:workshops)if(n->structuralWorkshops.at(a).orders)return true;for(uint32_t j=1;j<=n->dwarves.size();++j)if(n->burial->buried(j))return true;return n->rescueRecovered<expectedRecovered;};
 bool replacement=false;for(int t=0;t<800&&pending();++t){CHECK(!df_step(n,1)&&!df_step(r.get(),1)&&!df_audit_logistics(n)&&conserved(n));if(t%10==0)CHECK(snap(n)==snap(r.get()));for(auto& a:n->generalDigs)replacement|=a.victim==1&&a.worker!=dig.worker;for(auto& a:n->rescueJobs.jobs())replacement|=a.second.victim==1&&a.second.worker!=dig.worker;}
 std::cout<<"triple recovery tick="<<n->s.tick<<" recovered="<<n->rescueRecovered<<" pending="<<pending()<<" replacement="<<replacement<<" construction UID="<<n->items[constructionItem].uid<<" state="<<n->items[constructionItem].state<<std::endl;
 CHECK(!pending()&&replacement&&n->rescueRecovered>=expectedRecovered&&snap(n)==snap(r.get())&&std::all_of(n->dwarves.begin(),n->dwarves.end(),[](auto& d){return d.health>0;}));unsigned consumed=0;for(auto& i:n->items)if(i.type==3||i.type==6){CHECK(i.state==4);++consumed;}CHECK(consumed==12&&n->items[industrialItem].state==4&&n->fluidVolume==9);
 // Consume every remaining masonry kit, including the interrupted original,
 // if recovered salvage was chosen ahead of it in the initial four orders.
 if(n->items[constructionItem].state!=4){int count=0;for(auto& i:n->items)count+=i.type==4&&i.state!=4;for(int j=0;j<count;++j){int xx=8+4*j,yy=22;CHECK(!df_designate_structural_wall(n,xx,yy,z,1)&&!df_designate_structural_wall(r.get(),xx,yy,z,1));targets.push_back(n->index(xx,yy,z));}for(int t=0;t<800&&pending();++t){CHECK(!df_step(n,1)&&!df_step(r.get(),1)&&!df_audit_logistics(n)&&conserved(n));if(t%10==0)CHECK(snap(n)==snap(r.get()));}}
 CHECK(!pending()&&n->items[constructionItem].state==4&&n->items.size()==24&&targets.size()==12&&n->fluidVolume==9&&snap(n)==snap(r.get())&&std::all_of(n->dwarves.begin(),n->dwarves.end(),[](auto& d){return d.health>0;})&&!df_audit_logistics(n));
 for(int a:sites)CHECK(n->builtKits.at(a).destroyed);for(int a:targets)CHECK(n->builtKits.count(a)&&!n->builtKits.at(a).destroyed);for(auto& i:n->items)CHECK(i.state==4);
 CHECK(checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,vertical?"vertical_triple_interruption":precise?"precise_triple_interruption":reactive?"reactive_triple_interruption":adaptive?"adaptive_triple_interruption":cooled?"cooled_triple_interruption":managed?"managed_triple_interruption":immediate?"immediate_triple_interruption":"triple_subsystem_interruption"));std::cout<<"triple physical material recovery complete tick="<<n->s.tick<<" walls="<<targets.size()<<" water="<<n->fluidVolume<<std::endl;return 0;
}
// Independent feature-124 tree-set reference. Compare every expansion,
// insertion ordinal, parent and heap order, not just final routes.
static int bitmap_differential(){
 DFConfig c{32,32,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();
 struct RefNode{int tile,parent;unsigned depth,walls;};
 uint32_t rng=0xabcdef01;auto random=[&](){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;};
 size_t cases=0,pops=0,peak=0;int z=n->dwarves[0].z;
 for(auto center:std::array<std::pair<int,int>,5>{{{16,16},{0,0},{31,31},{0,16},{31,16}}})for(int sample=0;sample<16;++sample){
  int target=n->index(center.first,center.second,z);std::array<uint32_t,DFWorld::accessMaskWords> mask{};
  for(int dy=-9;dy<=9;++dy)for(int dx=-9;dx<=9;++dx){if(std::abs(dx)+std::abs(dy)>9||n->index(center.first+dx,center.second+dy,z)<0)continue;int bit=(dy+9)*19+dx+9;bool solid=sample==1||(sample>1&&random()%100<unsigned(5+sample*6));if(solid)mask[bit/32]|=uint32_t(1)<<(bit%32);}
  DFWorld::AccessFrontier f;n->access_frontier_init(f,target,mask);std::vector<RefNode> nodes{{target,-1,0,0}};std::set<std::pair<int,unsigned>> seen{{target,0}};
  using RefEntry=std::pair<unsigned,size_t>;std::priority_queue<RefEntry,std::vector<RefEntry>,std::greater<RefEntry>> pending;pending.push({0,0});
  while(!pending.empty()){
   CHECK(!f.pending.empty()&&f.pending.top().first==pending.top().first&&f.pending.top().second==pending.top().second);auto head=pending.top().second;pending.pop();auto a=nodes[head];
   if(a.depth<DFWorld::generalSteps+1){auto ns=n->neighbors(a.tile);for(int k=0;k<4;++k){int b=ns[k];if(b<0||b==target)continue;unsigned walls=a.walls+unsigned(n->access_mask_solid(f,b));if(walls>DFWorld::corridorWalls||seen.count({b,walls}))continue;bool repeated=false;for(int j=int(head);j>=0;j=nodes[j].parent)if(nodes[j].tile==b){repeated=true;break;}if(repeated)continue;seen.insert({b,walls});nodes.push_back({b,int(head),a.depth+1,walls});pending.push({a.depth+1+9*walls,nodes.size()-1});}}
   n->access_frontier_pop(f);++pops;CHECK(f.settled.back()==head&&f.nodes.size()==nodes.size()&&f.seen.size()==seen.size()&&f.pending.size()==pending.size());CHECK(f.seen.bits.size()==DFWorld::AccessVisited::words);
   for(size_t j=0;j<nodes.size();++j){auto& x=f.nodes[j];auto& y=nodes[j];CHECK(x.tile==y.tile&&x.parent==y.parent&&x.depth==y.depth&&x.walls==y.walls);CHECK(f.seen.count(n->access_mask_bit(target,y.tile),y.walls));}
  }
  CHECK(f.pending.empty()&&f.popped==nodes.size()&&nodes.size()<=DFWorld::accessMaxNodes);peak=std::max(peak,nodes.size());++cases;
 }
 CHECK(sizeof(DFWorld::AccessNode)==8&&DFWorld::AccessVisited::words*sizeof(uint32_t)==192);std::cout<<"bitmap differential cases="<<cases<<" exact expansions="<<pops<<" peak nodes="<<peak<<" node bytes="<<sizeof(DFWorld::AccessNode)<<" bitmap bytes="<<DFWorld::AccessVisited::words*sizeof(uint32_t)<<std::endl;return 0;
}
int main(int argc,char** argv){std::string mode=argc>1?argv[1]:"compact";return mode=="bitmap"?bitmap_differential():mode=="triple"?triple_interruption():mode=="immediate_triple"?triple_interruption(true):mode=="vertical_triple"?triple_interruption(true,true,true,true,true,true,true):mode=="precise_triple"?triple_interruption(true,true,true,true,true,true):mode=="reactive_triple"?triple_interruption(true,true,true,true,true):mode=="adaptive_triple"?triple_interruption(true,true,true,true):mode=="cooled_triple"?triple_interruption(true,true,true):mode=="managed_triple"?triple_interruption(true,true):mode=="route"?route_interruption():mode=="immediate"?route_interruption(true):mode=="immediate_water"?route_interruption(true,true):compact();}
