#define FE_SCALABLE_NO_MAIN
#include "structural_scalable_workshops.cpp"
#undef FE_SCALABLE_NO_MAIN
static bool enable(DFWorld* n,bool modern){return modes(n)&&!df_enable_scalable_workshop_scheduling(n)&&!df_enable_structural_nutrition_reservations(n)&&(!modern||!df_enable_component_readiness_scheduling(n));}
static int nutrition_case(bool modern){
 DFConfig c{32,16,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();int z=n->dwarves[0].z;for(auto& d:n->dwarves){d.x=2;d.y=2;d.drink=2000;d.food=2000;}
 auto initial=snap(n);CHECK(!df_journal_begin(n)&&enable(n,modern));
 for(int y=0;y<16;++y)CHECK(!df_place_wall(n,16,y,z));
 for(int j=0;j<96;++j)CHECK(!df_supply_structural_item(n,11,20,2,z)&&!df_supply_structural_item(n,10,20,3,z));
 CHECK(!df_supply_structural_item(n,11,5,3,z)&&!df_supply_structural_item(n,11,5,4,z)&&!df_supply_structural_item(n,10,6,3,z)&&!df_supply_structural_item(n,10,6,4,z));
 CHECK(!df_step(n,1));if(!modern){CHECK(n->nutrition[0]<0&&n->nutrition[1]<0);std::cout<<"legacy nutrition: no reservation at tick 1\n";return 0;}
 CHECK(n->nutrition[0]>=192&&n->nutrition[1]>=192&&n->nutrition[0]!=n->nutrition[1]);CHECK(n->nutritionCandidateVisits==3);
 auto cp=snap(n);CHECK(cp[4]==74&&reject(cp,8,1)&&reject(cp,16,72));World r(df_load(cp.data(),cp.size()),df_destroy);CHECK(r&&snap(r.get())==cp);
 for(int t=0;t<100;++t){bool done=true;for(int j=192;j<196;++j)done&=n->items[j].state==4;if(done)break;CHECK(!df_step(n,1)&&!df_step(r.get(),1)&&snap(n)==snap(r.get()));}
 for(int j=192;j<196;++j)CHECK(n->items[j].state==4&&n->items[j].uid==j+1);
 for(int j=0;j<192;++j)CHECK(n->items[j].state==0&&n->items[j].uid==j+1);
 CHECK(checkpoint(n)&&replay(n,initial));std::cout<<"indexed nutrition: 192 isolated, 4 original provisions consumed, tick="<<n->s.tick<<" candidate visits="<<n->nutritionCandidateVisits<<" checkpoint and replay PASS\n";return 0;
}
static int component_case(){
 DFConfig c{32,16,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();auto initial=snap(n);CHECK(!df_journal_begin(n)&&enable(n,true));int z=n->dwarves[0].z,a=n->index(2,2,z),b=n->index(20,2,z);for(int y=0;y<16;++y)CHECK(!df_place_wall(n,16,y,z));
 for(int j=0;j<24;++j){int x=18+j%12,y=2+j/12;CHECK(!df_designate_structural_workshop(n,3,x,y,z)&&!df_queue_structural_recipe(n,x,y,z,1));}
 CHECK(!df_designate_structural_workshop(n,3,5,5,z)&&!df_queue_structural_recipe(n,5,5,z,1));n->refresh_pending_workshops();CHECK(n->component_workshops(a).size()==1&&n->component_workshops(b).size()==24);auto visits=n->workshopComponentVisits;
 for(int j=0;j<32;++j)CHECK(n->component_workshops(a).size()==1);CHECK(n->workshopComponentVisits==visits);
 CHECK(!df_supply_structural_item(n,1,2,2,z));for(int t=0;t<100&&n->items[0].state==0;++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));CHECK(n->items[0].state==1||n->items[0].state==2);n->refresh_pending_workshops();CHECK(n->component_workshops(a).empty());
 CHECK(!df_fluid_excavate(n,16,2,z)&&n->connected(a,b));CHECK(n->component_workshops(a).size()==24);CHECK(!df_place_wall(n,16,2,z)&&!n->connected(a,b));CHECK(n->component_workshops(a).empty());
 for(int t=0;t<200&&n->items[0].state!=4;++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));CHECK(n->items[0].state==4&&n->items[0].uid==1&&checkpoint(n)&&replay(n,initial));std::cout<<"workshop components: 24 isolated, 1 local, 32 warm queries, reservation and split/merge PASS tick="<<n->s.tick<<"\n";return 0;
}
static int index_mutations(){
 DFConfig c{32,16,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();auto initial=snap(n);CHECK(!df_journal_begin(n)&&enable(n,true));int z=n->dwarves[0].z,a=n->index(2,2,z);CHECK(n->indexed_destinations(a).empty());auto visits=n->destinationIndexVisits;for(int j=0;j<24;++j){CHECK(!df_designate_structural_stockpile(n,4+j%12,8+j/12,z));CHECK(n->indexed_destinations(a).size()==size_t(j+1));}CHECK(n->destinationIndexVisits==visits&&n->destinationIndexInserts==24);
 CHECK(!df_supply_structural_item(n,7,2,2,z));CHECK(n->indexed_pool(7,a).size()==1);auto before=n->componentIndexVisits;int b=n->index(3,2,z);n->relocate_structural_item(0,b);CHECK(n->indexed_pool(7,a)==std::set<int>{0}&&n->componentIndexVisits==before&&n->materialIndexMoves==1);n->relocate_structural_item(0,a);CHECK(n->componentIndexVisits==before&&n->materialIndexMoves==2&&checkpoint(n)&&replay(n,initial));std::cout<<"incremental destinations=24 extra scans=0; two internal moves extra pool scans=0 PASS\n";return 0;
}
static int mixed_disaster(){
 DFConfig c{64,64,8,512,73};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();auto initial=snap(n);CHECK(!df_journal_begin(n)&&enable(n,true));int z=n->dwarves[0].z;
 std::vector<int> walls,industry;std::vector<int> wallIds,industrialIds;
 for(int j=0;j<32;++j){int x=2+4*(j%16),y=2+4*(j/16);walls.push_back(n->index(x,y,z));wallIds.push_back(int(n->items.size()+1));CHECK(!df_designate_structural_wall(n,x,y,z,1)&&!df_supply_structural_item(n,4,x-1,y,z));}
 for(int j=0;j<16;++j){int x=2+4*j,y=42;industry.push_back(n->index(x,y,z));CHECK(!df_designate_structural_workshop(n,6,x,y,z)&&!df_queue_structural_recipe(n,x,y,z,1));for(int type:{3,3,6}){industrialIds.push_back(int(n->items.size()+1));CHECK(!df_supply_structural_item(n,type,x,y-7,z));}}
 int worker=-1,at=-1,ws=-1;size_t heldBefore=0;for(int t=0;t<400&&worker<0;++t){CHECK(!df_step(n,1)&&!df_audit_logistics(n));bool allWalls=true;for(int uid:wallIds)allWalls&=n->items[uid-1].state!=0&&n->items[uid-1].state!=3;if(!allWalls)continue;for(size_t i=0;i<n->hauling.size();++i){int id=n->hauling[i];if(id<0||n->items[id].state!=2||n->items[id].type!=3)continue;int dest=n->items[id].destination;if(n->smeltHeld.count(dest)!=2)continue;auto d=n->dwarves[i];int a=n->index(d.x,d.y,d.z);if(a==dest||!n->solid(a-4096)||!n->pass(a+4096)||n->gravity_landing(a+4096)!=a||n->tiles[a].stairs||n->structuralStockpiles.count(a)||n->construction_owned(a))continue;int occupants=0;for(auto v:n->dwarves)occupants+=v.health&&n->index(v.x,v.y,v.z)==a;if(occupants!=1)continue;worker=int(i);at=a;ws=dest;heldBefore=n->smeltHeld.size();break;}}
 std::cout<<"mixed disaster candidate worker="<<worker<<" tick="<<n->s.tick<<" held="<<heldBefore<<std::endl;CHECK(worker>=0);
 auto p=n->pos(at);int debrisUid=int(n->items.size()+1);CHECK(!df_supply_structural_item(n,4,p[0],p[1],p[2]+1));CHECK(!df_step(n,1)&&!df_audit_logistics(n));CHECK(n->burial->buried(worker+1)&&n->hauling[worker]<0&&n->smeltHeld.count(ws)==0&&n->structuralWorkshops.at(ws).orders==1);CHECK(checkpoint(n));
 auto cp=snap(n);World r(df_load(cp.data(),cp.size()),df_destroy);CHECK(r&&snap(r.get())==cp);bool assigned=false;auto pending=[&](){size_t count=0;for(auto e:n->structuralWorkshops)count+=e.second.orders;return count;};
 for(int t=0;t<500&&(pending()||n->burial->buried(worker+1));++t){for(auto e:n->rescueJobs.jobs())assigned|=e.second.victim==uint32_t(worker+1);CHECK(!df_step(n,1)&&!df_step(r.get(),1));if(t%10==0)CHECK(!df_audit_logistics(n)&&snap(n)==snap(r.get()));}
 size_t alive=0;for(auto d:n->dwarves)alive+=d.health>0;std::cout<<"mixed disaster: alive="<<alive<<" pending="<<pending()<<" assigned="<<assigned<<" recovered="<<n->rescueRecovered<<" tick="<<n->s.tick<<std::endl;
 CHECK(!pending()&&alive==512&&assigned&&!n->burial->buried(worker+1)&&n->rescueRecovered>=1);for(size_t j=0;j<walls.size();++j)CHECK(record(n,walls[j],wallIds[j],1));for(int uid:industrialIds)CHECK(n->items[uid-1].state==4&&n->items[uid-1].uid==uid);CHECK(n->items[debrisUid-1].uid==debrisUid&&n->items[debrisUid-1].state!=4);CHECK(n->items.size()==97&&checkpoint(n)&&replay(n,initial)&&snap(n)==snap(r.get()));return 0;
}
// Public-command workloads differ only by activation. Initial worker placement is a fixture.
static int comparative_blocked(){
 DFConfig c{64,32,8,128,42};World legacy(df_create(&c),df_destroy),modern(df_create(&c),df_destroy);CHECK(legacy&&modern);auto a=legacy.get(),b=modern.get();
 for(auto n:{a,b}){for(auto& d:n->dwarves){d.x=2;d.y=2;}CHECK(enable(n,n==b));int z=n->dwarves[0].z;for(int y=0;y<32;++y)CHECK(!df_place_wall(n,32,y,z));for(int j=0;j<127;++j){int x=34+j%28,y=2+j/28;CHECK(!df_designate_structural_workshop(n,3,x,y,z)&&!df_queue_structural_recipe(n,x,y,z,1));}CHECK(!df_designate_structural_workshop(n,3,6,6,z)&&!df_queue_structural_recipe(n,6,6,z,1));}
 std::vector<double> times;for(auto n:{a,b}){auto start=std::chrono::steady_clock::now();CHECK(!df_step(n,20)&&!df_audit_logistics(n));times.push_back(std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count());}
 auto expected=snap(a),actual=snap(b);CHECK(actual[4]==74&&std::vector<uint8_t>(actual.begin()+12,actual.end()-4)==expected);
 std::cout<<"blocked workshop comparison: legacy candidates="<<a->workshopCandidateVisits<<" indexed candidates="<<b->workshopCandidateVisits<<" group build visits="<<b->workshopComponentVisits<<" single-run ms="<<times[0]<<"/"<<times[1]<<" authoritative inner bytes identical\n";CHECK(a->workshopCandidateVisits>0&&b->workshopCandidateVisits==0&&b->workshopComponentVisits==128&&b->readyWorkshopBuildVisits==1&&b->workshopSnapshotVisits==128);return 0;
}
#ifndef FE_COMPONENT_READINESS_NO_MAIN
int main(){return nutrition_case(false)||nutrition_case(true)||component_case()||index_mutations()||mixed_disaster()||comparative_blocked();}

#endif
