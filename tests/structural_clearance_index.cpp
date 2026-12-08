#define FE_EVENT_NO_MAIN
#include "structural_event_readiness.cpp"
#undef FE_EVENT_NO_MAIN
static int indexed_clearance(){
 DFConfig c{64,32,8,128,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();auto initial=snap(n);CHECK(!df_journal_begin(n)&&enable(n,true));int z=n->dwarves[0].z;
 std::vector<int> targets,stages;for(int j=0;j<32;++j){int x=4+4*(j%8),y=4+4*(j/8);CHECK(!df_designate_structural_wall(n,x,y,z,1));targets.push_back(n->index(x,y,z));stages.push_back(n->index(x-1,y,z));}
 CHECK(n->clearance_candidates().empty()&&n->clearanceBuildVisits==32);CHECK(!df_step(n,20)&&!df_audit_logistics(n));CHECK(n->clearanceCandidateVisits==0&&n->clearanceBuildVisits==32);
 for(int j=0;j<2;++j){auto p=n->pos(targets[j]);CHECK(!df_supply_structural_item(n,7,p[0],p[1],p[2]));CHECK(n->clearance_candidates().size()==size_t(j+1));}
 CHECK(n->clearanceBuildVisits==32&&n->clearanceSpatialUpdates==2);
 // Controlled movement round trip: update both occupied-target memberships without rescanning.
 n->relocate_structural_item(0,targets[2]);CHECK(n->clearance_candidates()==(std::set<int>{stages[1],stages[2]}));n->relocate_structural_item(0,targets[0]);CHECK(n->clearance_candidates()==(std::set<int>{stages[0],stages[1]}));CHECK(n->clearanceBuildVisits==32&&n->clearanceSpatialUpdates==6);
 CHECK(!df_designate_structural_stockpile(n,4,24,z)&&!df_designate_structural_stockpile(n,8,24,z));
 for(int t=0;t<250&&(n->items[0].state!=3||n->items[1].state!=3);++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));
 CHECK(n->items[0].state==3&&n->items[1].state==3&&n->items[0].uid==1&&n->items[1].uid==2&&n->clearance_candidates().empty()&&n->clearanceBuildVisits==32);
 std::cout<<"clearance: 32 initial registry visits, 20 idle ticks with zero candidate visits; two blockers inserted, moved and delivered, warm registry visits="<<n->clearanceBuildVisits<<" local updates="<<n->clearanceSpatialUpdates<<" tick="<<n->s.tick<<"\n";
 for(size_t j=0;j<stages.size();++j){auto p=n->pos(stages[j]);CHECK(!df_supply_structural_item(n,4,p[0],p[1],p[2]));}
 auto cp=snap(n);World r(df_load(cp.data(),cp.size()),df_destroy);CHECK(r&&snap(r.get())==cp);for(int t=0;t<400&&n->builtKits.size()<targets.size();++t){CHECK(!df_step(n,1)&&!df_step(r.get(),1)&&snap(n)==snap(r.get())&&!df_audit_logistics(n));}
 CHECK(n->builtKits.size()==32&&n->clearance_candidates().empty()&&n->clearanceBuildVisits==32&&n->clearanceMembershipVisits==32&&n->clearanceTargetByStage.empty());for(size_t j=0;j<targets.size();++j)CHECK(record(n,targets[j],int(j+3),1));CHECK(n->items.size()==34&&checkpoint(n)&&replay(n,initial)&&write_fixture(n,initial,"indexed_clearance"));std::cout<<"32 exact original construction kits embedded; 32 membership removals, no registry rebuild; both blockers stored, replay and restore PASS tick="<<n->s.tick<<"\n";return 0;
}
static int staging_index_reassignment(){
 DFConfig c{32,16,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();auto initial=snap(n);CHECK(!df_journal_begin(n)&&enable(n,true));int z=n->dwarves[0].z,target=n->index(7,7,z),old=n->index(6,7,z);
 CHECK(n->clearance_candidates().empty()&&!n->clearanceBuildVisits);
 CHECK(!df_designate_structural_wall(n,7,7,z,1)&&!df_supply_structural_item(n,7,7,7,z));CHECK(n->clearance_candidates()==std::set<int>{old}&&n->clearanceMembershipVisits==1&&n->clearanceBuildVisits==0);
 // Block old staging by actual geological settling, without moving target.
 CHECK(!df_place_wall(n,6,7,z+1));
 for(int t=0;t<100&&n->constructionTargets.count(old);++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));
 CHECK(n->solid(old)&&!n->constructionTargets.count(old)&&n->constructionTargets.size()==1);int stage=n->constructionTargets.begin()->first;
 CHECK(n->constructionTargets.begin()->second==target&&n->clearance_candidates()==std::set<int>{stage}&&n->clearanceStageByTarget.at(target)==stage&&n->clearanceBuildVisits==0&&n->clearanceMembershipVisits==3);
 CHECK(!df_designate_structural_stockpile(n,12,10,z));auto pos=n->pos(stage);CHECK(!df_supply_structural_item(n,4,pos[0],pos[1],pos[2]));
 auto cp=snap(n);World r(df_load(cp.data(),cp.size()),df_destroy);CHECK(r&&snap(r.get())==cp);for(int t=0;t<300&&!n->builtKits.count(target);++t)CHECK(!df_step(n,1)&&!df_step(r.get(),1)&&snap(n)==snap(r.get())&&!df_audit_logistics(n));
 CHECK(record(n,target,2,1)&&n->items[0].state==3&&n->clearance_candidates().empty()&&n->clearanceBuildVisits==0&&n->clearanceMembershipVisits==4&&checkpoint(n)&&replay(n,initial)&&write_fixture(n,initial,"staging_index_reassignment"));std::cout<<"warm index staging insertion, actual staging collapse and rekey, blocker delivered and original kit built: four membership keys, zero full scans tick="<<n->s.tick<<"\n";return 0;
}
static int mixed_structural_interruption(bool wet=false){
 DFConfig c{64,64,8,512,73};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();auto initial=snap(n);CHECK(!df_journal_begin(n)&&enable(n,true));if(wet)CHECK(!df_enable_unrestricted_hydrology(n)&&!df_enable_flooded_debris_impact(n)&&!df_enable_hydraulic_debris_burial(n));int z=n->dwarves[0].z,y=12;
 std::vector<int> sites,industry,walls;for(int x:{12,36}){int top=n->index(x,y,z);sites.push_back(top);CHECK(!df_fluid_excavate(n,x,y+1,z-1)&&!df_set_stairs(n,x,y+1,z)&&!df_set_stairs(n,x,y+1,z-1));CHECK(build(n,top,8,true));}
 for(int j=0;j<4;++j){int x=8+3*j,yy=24;industry.push_back(n->index(x,yy,z));CHECK(!df_designate_structural_workshop(n,6,x,yy,z)&&!df_queue_structural_recipe(n,x,yy,z,1));for(int type:{3,3,6})CHECK(!df_supply_structural_item(n,type,12,y,z));}
 // Offset construction demand so nonlocal pickup windows overlap.
 CHECK(!df_step(n,16)&&!df_audit_logistics(n));
 for(int j=0;j<4;++j){int x=32+4*j,yy=24;walls.push_back(n->index(x,yy,z));CHECK(!df_designate_structural_wall(n,x,yy,z,1)&&!df_supply_structural_item(n,4,36,y,z));}
 std::array<int,2> victims{-1,-1},interrupted{-1,-1};int constructionItem=-1;for(int t=0;t<350&&(victims[0]<0||victims[1]<0);++t){CHECK(!df_step(n,1)&&!df_audit_logistics(n));victims.fill(-1);interrupted.fill(-1);for(size_t i=0;i<n->hauling.size();++i){int id=n->hauling[i];if(id<0||n->items[id].state!=2)continue;auto d=n->dwarves[i];int p=n->index(d.x,d.y,d.z);if(n->items[id].tile!=p)continue;int dest=n->items[id].destination;auto job=n->structuralWorkshops.find(dest);if(job==n->structuralWorkshops.end())continue;
 if(p==sites[0]&&job->second.recipe==6&&n->smeltHeld.count(dest)==2){victims[0]=int(i);interrupted[0]=dest;}
 if(p==sites[1]&&job->second.recipe==7){victims[1]=int(i);interrupted[1]=dest;constructionItem=id;}}}
 std::cout<<"mixed structural pickup tick="<<n->s.tick<<" victims="<<victims[0]<<","<<victims[1]<<std::endl;CHECK(victims[0]>=0&&victims[1]>=0);
 for(size_t k=0;k<sites.size();++k){auto p=n->pos(sites[k]);CHECK(!df_fluid_excavate(n,p[0],p[1],z-1)&&record(n,sites[k],int(k+1),2));if(wet)for(int d=0;d<(k?7:3);++d)CHECK(!df_add_water(n,p[0],p[1],z-1));}
 CHECK(!df_step(n,1)&&!df_audit_logistics(n));for(int i:victims)CHECK(n->burial->buried(i+1)&&n->hauling[i]<0);if(wet){CHECK(conserved(n)&&n->fluidVolume==10);for(int site:sites)CHECK(n->solid(site-4096)&&!n->tiles[site-4096].water);}CHECK(!n->smeltHeld.count(interrupted[0]));for(int b:interrupted)CHECK(n->structuralWorkshops.at(b).orders==1);CHECK(n->items[constructionItem].uid==constructionItem+1&&n->items[constructionItem].state!=4);
 auto cp=snap(n);World r(df_load(cp.data(),cp.size()),df_destroy);CHECK(r&&snap(r.get())==cp);auto pending=[&](){size_t count=0;for(auto e:n->structuralWorkshops)count+=e.second.orders;for(int i:victims)count+=n->burial->buried(i+1);return count;};size_t peak=0;
 for(int t=0;t<700&&pending();++t){peak=std::max(peak,n->rescueJobs.jobs().size());CHECK(!df_step(n,1)&&!df_step(r.get(),1));if(t%10==0)CHECK(!df_audit_logistics(n)&&snap(n)==snap(r.get())&&(!wet||conserved(n)));}
 size_t alive=0;for(auto d:n->dwarves)alive+=d.health>0;std::cout<<"mixed structural recovery tick="<<n->s.tick<<" alive="<<alive<<" pending="<<pending()<<" peak rescue="<<peak<<" original construction UID="<<constructionItem+1<<" state="<<n->items[constructionItem].state<<std::endl;
 CHECK(!pending()&&alive==512&&peak>=2&&n->rescueRecovered>=2);for(int j=2;j<14;++j)CHECK(n->items[j].state==4&&n->items[j].uid==j+1);for(int b:walls)CHECK(n->builtKits.count(b)&&!n->builtKits.at(b).destroyed);bool reused=false;for(int b:walls)reused|=n->builtKits.at(b).item==constructionItem;
 if(wet&&!reused){
  // Released stair kits and produced masonry compete with the original construction input.
  // Consume the complete remaining physical kit pool without supplying any substitutes.
  int count=0;for(auto v:n->items)count+=v.type==4&&v.state!=4;CHECK(count==6);
  for(int j=0;j<count;++j){int x=8+4*j,yy=18;CHECK(!df_designate_structural_wall(n,x,yy,z,1)&&!df_designate_structural_wall(r.get(),x,yy,z,1));walls.push_back(n->index(x,yy,z));}
  for(int t=0;t<700&&pending();++t){CHECK(!df_step(n,1)&&!df_step(r.get(),1));if(t%10==0)CHECK(!df_audit_logistics(n)&&snap(n)==snap(r.get())&&conserved(n));}
  CHECK(!pending()&&conserved(n)&&n->items.size()==22);for(int b:walls){CHECK(n->builtKits.count(b)&&!n->builtKits.at(b).destroyed);reused|=n->builtKits.at(b).item==constructionItem;}
  for(auto v:n->items)if(v.type==4)CHECK(v.state==4);
  for(auto d:n->dwarves)CHECK(d.health>0);
  std::cout<<"wet follow-on: all six remaining masonry kits reused, original interrupted UID="<<constructionItem+1<<" embedded, tick="<<n->s.tick<<" water="<<n->fluidVolume<<std::endl;
 }
 CHECK(reused&&n->items[constructionItem].state==4);CHECK(n->items.size()==22&&n->items[constructionItem].uid==constructionItem+1&&checkpoint(n)&&replay(n,initial)&&snap(n)==snap(r.get())&&write_fixture(n,initial,wet?"wet_mixed_structural_interruption":"mixed_structural_interruption"));return 0;
}
int main(){return indexed_clearance()||staging_index_reassignment()||mixed_structural_interruption()||mixed_structural_interruption(true);}
