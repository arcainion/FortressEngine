#define FE_EVENT_NO_MAIN
#include "structural_event_readiness.cpp"
#undef FE_EVENT_NO_MAIN
// A single component containing four different recipes: material changes should
// only re-evaluate the dependent recipe buckets. Compare to a fresh restore.
static int recipe_membership(){
 DFConfig c{48,32,8,16,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();auto initial=snap(n);CHECK(!df_journal_begin(n)&&enable(n,true));int z=n->dwarves[0].z,a=n->index(2,2,z);
 for(int j=0;j<32;++j){int x=4+j%8,y=4+j/8;int recipe=std::array<int,4>{3,4,5,6}[j/8];CHECK(!df_designate_structural_workshop(n,recipe,x,y,z)&&!df_queue_structural_recipe(n,x,y,z,1));}
 n->refresh_pending_workshops();CHECK(n->ready_workshops(a).empty()&&n->readyWorkshopBuildVisits==32&&n->workshopSnapshotVisits==32);
 CHECK(!df_supply_structural_item(n,1,2,2,z));CHECK(n->ready_workshops(a).size()==8&&n->readyWorkshopBuildVisits==40);
 CHECK(!df_supply_structural_item(n,2,2,2,z));CHECK(n->ready_workshops(a).size()==8&&n->readyWorkshopBuildVisits==48);
 CHECK(!df_supply_structural_item(n,5,2,2,z));CHECK(n->ready_workshops(a).size()==16&&n->readyWorkshopBuildVisits==64);
 CHECK(!df_supply_structural_item(n,6,2,2,z));CHECK(n->ready_workshops(a).size()==24&&n->readyWorkshopBuildVisits==80);
 CHECK(!df_supply_structural_item(n,3,2,2,z)&&!df_supply_structural_item(n,3,2,2,z));CHECK(n->ready_workshops(a).size()==32&&n->readyWorkshopBuildVisits==88);
 std::cout<<"recipe buckets: 32 initial + 56 affected visits across five event groups; reference 160 event visits\n";
 // A new pending order is deliberately outside the frozen tick-zero snapshot.
 CHECK(!df_designate_structural_workshop(n,3,20,6,z)&&!df_queue_structural_recipe(n,20,6,z,1));n->refresh_pending_workshops();CHECK(n->pendingWorkshopSnapshot.size()==32);
 auto cp=snap(n);World r(df_load(cp.data(),cp.size()),df_destroy);CHECK(r&&snap(r.get())==cp);
 CHECK(!df_step(n,1)&&!df_step(r.get(),1)&&snap(n)==snap(r.get()));n->refresh_pending_workshops();CHECK(n->pendingWorkshopSnapshot.size()==33&&n->workshopSnapshotVisits==32&&n->pendingMembershipVisits==1);
 bool removed=false;for(int t=0;t<400&&!removed;++t){CHECK(!df_step(n,1)&&!df_step(r.get(),1)&&snap(n)==snap(r.get())&&!df_audit_logistics(n));for(auto e:n->structuralWorkshops)if(!e.second.orders)removed=true;}
 CHECK(removed);CHECK(!df_step(n,1)&&!df_step(r.get(),1)&&snap(n)==snap(r.get()));n->refresh_pending_workshops();std::vector<int> expected;for(auto e:n->structuralWorkshops)if(e.second.orders)expected.push_back(e.first);CHECK(n->pendingWorkshopSnapshot==expected&&n->workshopSnapshotVisits==32&&n->pendingMembershipVisits>=2);
 std::cout<<"membership insertion and completion: original registry scans="<<n->workshopSnapshotVisits<<" changed keys="<<n->pendingMembershipVisits<<" remaining="<<expected.size()<<" tick="<<n->s.tick<<"\n";
 CHECK(checkpoint(n)&&replay(n,initial)&&write_fixture(n,initial,"recipe_membership"));return 0;
}
static int multi_site_replacement(bool wet=false){
 DFConfig c{64,64,8,512,73};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();auto initial=snap(n);CHECK(!df_journal_begin(n)&&enable(n,true));if(wet)CHECK(!df_enable_unrestricted_hydrology(n)&&!df_enable_flooded_debris_impact(n)&&!df_enable_hydraulic_debris_burial(n));int z=n->dwarves[0].z,y=12;
 std::vector<int> sites,orders;for(int x:{12,36}){int top=n->index(x,y,z);sites.push_back(top);CHECK(!df_fluid_excavate(n,x,y+1,z-1)&&!df_set_stairs(n,x,y+1,z)&&!df_set_stairs(n,x,y+1,z-1));CHECK(build(n,top,8,true));}
 for(int x:{12,36})for(int j=0;j<4;++j){int xx=x-4+3*j,yy=24;orders.push_back(n->index(xx,yy,z));CHECK(!df_designate_structural_workshop(n,6,xx,yy,z)&&!df_queue_structural_recipe(n,xx,yy,z,1));for(int type:{3,3,6})CHECK(!df_supply_structural_item(n,type,x,y,z));}
 // Multiple orders at each site make simultaneous pickup possible.
 std::array<int,2> victims{-1,-1};std::array<int,2> interrupted{-1,-1};for(int t=0;t<350&&(victims[0]<0||victims[1]<0);++t){CHECK(!df_step(n,1)&&!df_audit_logistics(n));victims.fill(-1);interrupted.fill(-1);for(size_t i=0;i<n->hauling.size();++i){int id=n->hauling[i];if(id<0||n->items[id].state!=2||n->smeltHeld.count(n->items[id].destination)!=2)continue;auto d=n->dwarves[i];int p=n->index(d.x,d.y,d.z);for(size_t k=0;k<sites.size();++k)if(p==sites[k]&&n->items[id].tile==p){victims[k]=int(i);interrupted[k]=n->items[id].destination;}}}
 std::cout<<"multi-site pickup tick="<<n->s.tick<<" victims="<<victims[0]<<","<<victims[1]<<std::endl;CHECK(victims[0]>=0&&victims[1]>=0&&interrupted[0]!=interrupted[1]);
 for(size_t k=0;k<sites.size();++k){auto p=n->pos(sites[k]);CHECK(!df_fluid_excavate(n,p[0],p[1],z-1)&&record(n,sites[k],int(k+1),2));if(wet)for(int d=0;d<(k?7:3);++d)CHECK(!df_add_water(n,p[0],p[1],z-1));}
 CHECK(!df_step(n,1)&&!df_audit_logistics(n));for(int i:victims)CHECK(n->burial->buried(i+1)&&n->hauling[i]<0);if(wet)CHECK(conserved(n)&&n->fluidVolume==10);for(int b:interrupted)CHECK(!n->smeltHeld.count(b)&&n->structuralWorkshops.at(b).orders==1);
 // Wait for two independent assignments and interrupt one actual rescuer with
 // publicly supplied falling masonry. Keep the other site active.
 uint32_t interruptedRescuer=0, originalVictim=0;int impactTile=-1;size_t peak=0;
 for(int t=0;t<30&&!interruptedRescuer;++t){
  peak=std::max(peak,n->rescueJobs.jobs().size());
  if(n->rescueJobs.jobs().size()>=2)for(auto e:n->rescueJobs.jobs()){
   auto d=n->dwarves[e.second.worker-1];int at=n->index(d.x,d.y,d.z);int occupants=0;for(auto v:n->dwarves)occupants+=v.health&&n->index(v.x,v.y,v.z)==at;
   if(occupants==1&&n->solid(at-4096)&&n->pass(at+4096)&&n->gravity_landing(at+4096)==at&&!n->tiles[at].stairs&&!n->structuralStockpiles.count(at)&&!n->construction_owned(at)){
    interruptedRescuer=e.second.worker;originalVictim=e.second.victim;impactTile=at;break;
   }
  }
  if(!interruptedRescuer)CHECK(!df_step(n,1)&&!df_audit_logistics(n));
 }
 std::cout<<"multi-site rescuer candidate tick="<<n->s.tick<<" rescuer="<<interruptedRescuer<<" victim="<<originalVictim<<" peak="<<peak<<std::endl;
 CHECK(interruptedRescuer&&peak>=2);auto ip=n->pos(impactTile);int debrisUid=int(n->items.size()+1);CHECK(!df_supply_structural_item(n,4,ip[0],ip[1],ip[2]+1));if(wet)for(int k=0;k<3;++k)CHECK(!df_add_water(n,ip[0],ip[1],ip[2]));
 CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&n->burial->buried(interruptedRescuer));for(auto e:n->rescueJobs.jobs())CHECK(e.second.worker!=interruptedRescuer);if(wet)CHECK(conserved(n)&&n->fluidVolume==13&&n->solid(impactTile));
 auto cp=snap(n);World r(df_load(cp.data(),cp.size()),df_destroy);CHECK(r&&snap(r.get())==cp);auto pending=[&](){size_t count=0;for(int b:orders)count+=n->structuralWorkshops.at(b).orders;for(int i:victims)count+=n->burial->buried(i+1);return count+n->burial->buried(interruptedRescuer);};bool replacement=false;for(int t=0;t<700&&pending();++t){for(auto e:n->rescueJobs.jobs())if(e.second.victim==originalVictim&&e.second.worker!=interruptedRescuer)replacement=true;CHECK(!df_step(n,1)&&!df_step(r.get(),1));peak=std::max(peak,n->rescueJobs.jobs().size());if(t%10==0)CHECK(!df_audit_logistics(n)&&snap(n)==snap(r.get())&&(!wet||conserved(n)));}
 size_t alive=0;for(auto d:n->dwarves)alive+=d.health>0;std::cout<<"multi-site recovery: alive="<<alive<<" pending="<<pending()<<" peak rescue jobs="<<peak<<" recovered="<<n->rescueRecovered<<" tick="<<n->s.tick<<std::endl;CHECK(!pending()&&alive==512&&peak>=2&&n->rescueRecovered>=3&&replacement);for(int i=2;i<26;++i)CHECK(n->items[i].state==4&&n->items[i].uid==i+1);CHECK(n->items.size()==35&&n->items[debrisUid-1].uid==debrisUid&&n->items[debrisUid-1].state!=4&&n->items[0].uid==1&&n->items[1].uid==2&&checkpoint(n)&&replay(n,initial)&&snap(n)==snap(r.get())&&write_fixture(n,initial,wet?"wet_multi_site_replacement":"multi_site_replacement"));return 0;
}

int main(){return recipe_membership()||multi_site_replacement()||multi_site_replacement(true);}
