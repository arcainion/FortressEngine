#define FE_EVENT_NO_MAIN
#include "structural_event_readiness.cpp"
#undef FE_EVENT_NO_MAIN
// Material-ready but unsupported constructions must not be revisited by every
// idle hauler. Restore their foundation, retaining original ordinal rotation.
static int blocked_stairs(){
 DFConfig c{64,32,8,128,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();auto initial=snap(n);CHECK(!df_journal_begin(n)&&enable(n,true));int z=n->dwarves[0].z,a=n->index(2,2,z);
 std::vector<int> targets;
 for(int j=0;j<32;++j){int x=5+3*(j%16),y=6+4*(j/16);targets.push_back(n->index(x,y,z));CHECK(!df_designate_structural_stair(n,x,y,z,1,1)&&!df_fluid_excavate(n,x,y,z-1)&&!df_supply_structural_item(n,4,x-1,y,z));}
 n->refresh_pending_workshops();CHECK(n->ready_workshops(a).size()==32&&n->feasible_workshops(a).empty());auto checks=n->terrainReadinessVisits,builds=n->terrainReadinessRebuilds;
 CHECK(!df_step(n,20)&&!df_audit_logistics(n));std::cout<<"blocked stairs: ready="<<n->ready_workshops(a).size()<<" terrain visits="<<n->terrainReadinessVisits<<" builds="<<n->terrainReadinessRebuilds<<" candidates="<<n->workshopCandidateVisits<<" hits="<<n->terrainReadinessHits<<std::endl;
 CHECK(n->workshopCandidateVisits==0&&n->terrainReadinessVisits==checks&&n->terrainReadinessRebuilds==builds&&n->terrainReadinessHits>0);CHECK(write_fixture(n,initial,"terrain_blocked_idle"));
 // Public terrain changes, and then reservation removal/release on a warm group.
 auto p=n->pos(targets[0]);CHECK(!df_place_wall(n,p[0],p[1],z-1));CHECK(n->feasible_workshops(a).size()==1);
 int stage=targets[0]-1;auto ord=*n->feasible_workshops(a).begin();CHECK(n->pendingWorkshopSnapshot[ord]==stage);auto rev=n->terrainReadinessRebuilds;
 CHECK(n->free_destination_erase(stage)==1&&n->feasible_workshops(a).empty());CHECK(n->free_destination_insert(stage).second&&n->feasible_workshops(a)==std::set<size_t>{ord}&&n->terrainReadinessRebuilds==rev);
 for(size_t j=1;j<targets.size();++j){auto p=n->pos(targets[j]);CHECK(!df_place_wall(n,p[0],p[1],z-1));}
 CHECK(n->feasible_workshops(a).size()==32);auto cp=snap(n);World r(df_load(cp.data(),cp.size()),df_destroy);CHECK(r&&snap(r.get())==cp);
 for(int t=0;t<400&&n->builtKits.size()<targets.size();++t){CHECK(!df_step(n,1)&&!df_step(r.get(),1));if(t%10==0)CHECK(!df_audit_logistics(n)&&snap(n)==snap(r.get()));}
 CHECK(n->builtKits.size()==targets.size());for(int b:targets)CHECK(!n->builtKits.at(b).destroyed);for(auto v:n->items)CHECK(v.state==4);CHECK(snap(n)==snap(r.get())&&checkpoint(n)&&replay(n,initial)&&write_fixture(n,initial,"terrain_blocked_stairs"));
 std::cout<<"all 32 original kits embedded after foundation repair, warm reservation round trip, tick="<<n->s.tick<<" PASS\n";return 0;
}
// A partial-water change does not necessarily invalidate navigation. Ensure it
// still invalidates the construction-eligibility subset immediately.
static int partial_water(){
 DFConfig c{16,16,8,4,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();auto initial=snap(n);CHECK(!df_journal_begin(n)&&enable(n,true)&&!df_enable_unrestricted_hydrology(n));int z=n->dwarves[0].z,a=n->index(2,2,z),target=n->index(7,7,z);
 CHECK(!df_designate_structural_wall(n,7,7,z,1)&&!df_supply_structural_item(n,4,6,7,z));n->refresh_pending_workshops();CHECK(n->feasible_workshops(a).size()==1);
 CHECK(!df_add_water(n,7,7,z)&&n->tiles[target].water==1&&n->ready_workshops(a).size()==1&&n->feasible_workshops(a).empty());
 CHECK(!df_drain_water(n,7,7,z)&&!n->tiles[target].water&&n->feasible_workshops(a).size()==1);
 CHECK(!df_supply_structural_item(n,1,7,7,z)&&n->feasible_workshops(a).size()==1&&!n->construction_items_clear(target-1));CHECK(!df_designate_structural_stockpile(n,8,8,z));
 for(int t=0;t<200&&!n->builtKits.count(target);++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));CHECK(record(n,target,1,1)&&n->items[1].state==3&&checkpoint(n)&&replay(n,initial)&&write_fixture(n,initial,"terrain_partial_water"));std::cout<<"partial water invalidation, live physical clearance, original construction kit embedded tick="<<n->s.tick<<" PASS\n";return 0;
}
// Mutate the first frontier parent, retaining all nested checksums. The
// new deferred validator must reject a noncanonical search, not repair it.
static bool malformed_frontier(std::vector<uint8_t> bytes){
 std::vector<std::pair<size_t,size_t>> wrappers;size_t off=0,len=bytes.size();
 while(len>=24){uint32_t version=read32(bytes,off+4);wrappers.emplace_back(off,len);
  if(version==40||version==38||version==39){size_t at=off+(version==40?24:version==39?20:16);uint32_t count=read32(bytes,at-4);if(!count||read32(bytes,at+4)<7)return false;
   // First node must have itself as parent; change only that parent.
   size_t parent=at+8+6*4;patch32(bytes,parent,UINT32_MAX);
   for(auto it=wrappers.rbegin();it!=wrappers.rend();++it)patch32(bytes,it->first+it->second-4,checksum(bytes.data()+it->first,it->second-4));
   World invalid(df_load(bytes.data(),bytes.size()),df_destroy);return !invalid;
  }if(version<41)return false;size_t inner=read32(bytes,off+8);if(inner>=len-12)return false;off+=len-inner-4;len=inner;
 }return false;
}
// Actual third construction supplies the debris that interrupts an assigned
// rescuer. All three constructions and subsequent excavation are public commands.
static int three_structure_disaster(int offset=3){
 DFConfig c{64,64,8,512,73};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();auto initial=snap(n);CHECK(!df_journal_begin(n)&&enable(n,true)&&!df_enable_unrestricted_hydrology(n)&&!df_enable_flooded_debris_impact(n)&&!df_enable_hydraulic_debris_burial(n)&&!df_enable_extended_hydraulic_displacement(n));int z=n->dwarves[0].z,y=12,plane=c.width*c.height;
 std::vector<int> sites,orders;
 for(int x:{12,36}){int top=n->index(x,y,z);sites.push_back(top);if(x==36)CHECK(!df_fluid_excavate(n,x,y+1,z-1)&&!df_set_stairs(n,x,y+1,z)&&!df_set_stairs(n,x,y+1,z-1));CHECK(build(n,top,8,true));}
 // Third structure is the only horizontal rescue face of the first landing.
 int face=n->index(12,y+1,z-1);for(auto p:std::array<std::array<int,2>,3>{{{12,y+1},{13,y+1},{12,y+2}}})CHECK(!df_fluid_excavate(n,p[0],p[1],z-1));
 CHECK(!df_set_stairs(n,13,y+1,z)&&!df_set_stairs(n,13,y+1,z-1)&&build(n,face,8,true)&&record(n,face,3,1));
 std::cout<<"third structure built tick="<<n->s.tick<<" face="<<face<<std::endl;
 for(int x:{12,36}){if(x==36&&offset)CHECK(!df_step(n,offset)&&!df_audit_logistics(n));for(int j=0;j<4;++j){int xx=x-4+3*j,yy=24;orders.push_back(n->index(xx,yy,z));CHECK(!df_designate_structural_workshop(n,6,xx,yy,z)&&!df_queue_structural_recipe(n,xx,yy,z,1));for(int type:{3,3,6})CHECK(!df_supply_structural_item(n,type,x,y,z));}}
 std::array<int,2> victims{-1,-1},interrupted{-1,-1};
 for(int t=0;t<500&&(victims[0]<0||victims[1]<0);++t){CHECK(!df_step(n,1)&&!df_audit_logistics(n));victims.fill(-1);interrupted.fill(-1);for(size_t i=0;i<n->hauling.size();++i){int id=n->hauling[i];if(id<0||n->items[id].state!=2||n->smeltHeld.count(n->items[id].destination)!=2)continue;auto d=n->dwarves[i];int p=n->index(d.x,d.y,d.z);for(size_t k=0;k<sites.size();++k)if(p==sites[k]&&n->items[id].tile==p){victims[k]=int(i);interrupted[k]=n->items[id].destination;}}if(victims[0]>=0||victims[1]>=0)std::cout<<"pickup window "<<n->s.tick<<" "<<victims[0]<<","<<victims[1]<<std::endl;}
 std::cout<<"three structures pickup tick="<<n->s.tick<<" victims="<<victims[0]<<","<<victims[1]<<std::endl;CHECK(victims[0]>=0&&victims[1]>=0&&interrupted[0]!=interrupted[1]);
 for(size_t k=0;k<sites.size();++k){auto p=n->pos(sites[k]);CHECK(!df_fluid_excavate(n,p[0],p[1],z-1)&&record(n,sites[k],int(k+1),2));for(int d=0;d<(k?7:3);++d)CHECK(!df_add_water(n,p[0],p[1],z-1));}
 CHECK(!df_step(n,1)&&!df_audit_logistics(n));for(int i:victims)CHECK(n->burial->buried(i+1)&&n->hauling[i]<0);for(int b:interrupted)CHECK(!n->smeltHeld.count(b)&&n->structuralWorkshops.at(b).orders==1);
 uint32_t rescuer=0;size_t peak=0;for(int t=0;t<70&&!rescuer;++t){peak=std::max(peak,n->rescueJobs.jobs().size());for(auto e:n->rescueJobs.jobs()){auto d=n->dwarves[e.second.worker-1];if(e.second.victim==uint32_t(victims[0]+1)&&n->index(d.x,d.y,d.z)==face){rescuer=e.second.worker;break;}}if(!rescuer)CHECK(!df_step(n,1)&&!df_audit_logistics(n));}
 std::cout<<"actual third rescuer candidate="<<rescuer<<" tick="<<n->s.tick<<" peak="<<peak<<" first buried="<<n->burial->buried(victims[0]+1)<<std::endl;CHECK(rescuer&&peak>=2&&n->burial->buried(victims[0]+1));
 CHECK(!df_fluid_excavate(n,12,y+1,z-2)&&record(n,face,3,2));for(int d=0;d<3;++d)CHECK(!df_add_water(n,12,y+1,z-2));
 CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&n->burial->buried(rescuer)&&n->items[2].tile==face-plane&&conserved(n));for(auto e:n->rescueJobs.jobs())CHECK(e.second.worker!=rescuer);
 auto cp=snap(n);CHECK(!n->rescueFrontiers.empty()&&write_fixture(n,initial,"three_actual_structures_active"));World r(df_load(cp.data(),cp.size()),df_destroy);CHECK(r&&snap(r.get())==cp&&malformed_frontier(cp));std::cout<<"active surface-aware rescue frontier restored; malformed parent with valid checksums rejected\n";
 // Open new safe access faces, but never excavate a burial cell directly.
 for(auto v:{n,r.get()}){CHECK(!df_fluid_excavate(v,11,y,z-1)&&!df_set_stairs(v,11,y,z)&&!df_set_stairs(v,11,y,z-1));CHECK(!df_fluid_excavate(v,13,y+1,z-2)&&!df_set_stairs(v,13,y+1,z-2));}
 auto pending=[&](){size_t count=0;for(int b:orders)count+=n->structuralWorkshops.at(b).orders;for(auto d:n->dwarves)count+=n->burial->buried(d.id);return count;};bool replacement=false;
 for(int t=0;t<700&&pending();++t){for(auto e:n->rescueJobs.jobs())if(e.second.victim==uint32_t(victims[0]+1)&&e.second.worker!=rescuer)replacement=true;CHECK(!df_step(n,1)&&!df_step(r.get(),1));peak=std::max(peak,n->rescueJobs.jobs().size());if(t%10==0)CHECK(!df_audit_logistics(n)&&snap(n)==snap(r.get())&&conserved(n));}
 size_t alive=0;for(auto d:n->dwarves)alive+=d.health>0;std::cout<<"actual three collapse recovery tick="<<n->s.tick<<" pending="<<pending()<<" alive="<<alive<<" recovered="<<n->rescueRecovered<<" peak="<<peak<<" replacement="<<replacement<<std::endl;
 CHECK(!pending()&&alive==512&&replacement&&n->rescueRecovered>=3&&n->fluidVolume==13&&conserved(n));for(int i=3;i<27;++i)CHECK(n->items[i].state==4&&n->items[i].uid==i+1);for(int i=0;i<3;++i)CHECK(n->items[i].state!=4&&n->items[i].uid==i+1);CHECK(n->items.size()==35&&snap(n)==snap(r.get())&&checkpoint(n)&&replay(n,initial)&&write_fixture(n,initial,"three_actual_structures"));return 0;
}
int main(int argc,char** argv){if(argc>1)return three_structure_disaster(std::atoi(argv[1]));return blocked_stairs()||partial_water()||three_structure_disaster();}
