#define FE_EVENT_NO_MAIN
#include "structural_event_readiness.cpp"
#undef FE_EVENT_NO_MAIN
// Independent navigation components; same recipe in two components and a different
// recipe in the third. Warm groups must survive irrelevant supply and reservations.
static int localized_readiness(){
 DFConfig c{48,16,8,8,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();auto initial=snap(n);CHECK(!df_journal_begin(n)&&enable(n,true));
 int z=n->dwarves[0].z,a=n->index(2,2,z),b=n->index(20,2,z),c0=n->index(36,2,z);
 for(int y=0;y<16;++y)for(int x:{16,32})CHECK(!df_place_wall(n,x,y,z));CHECK(!n->connected(a,b)&&!n->connected(b,c0)&&!n->connected(a,c0));
 for(int j=0;j<8;++j){for(int x:{4,20,36}){int recipe=x==36?6:3;CHECK(!df_designate_structural_workshop(n,recipe,x,4+j,z)&&!df_queue_structural_recipe(n,x,4+j,z,1));}}
 n->refresh_pending_workshops();for(int p:{a,b,c0})CHECK(n->ready_workshops(p).empty());CHECK(n->readyWorkshopBuildVisits==24);auto initialVisits=n->readyWorkshopBuildVisits;
 CHECK(!df_supply_structural_item(n,7,2,2,z));for(int p:{a,b,c0})CHECK(n->ready_workshops(p).empty());CHECK(n->readyWorkshopBuildVisits==initialVisits&&n->readyIrrelevantChanges==1);
 CHECK(!df_supply_structural_item(n,1,2,2,z));CHECK(n->ready_workshops(a).size()==8&&n->ready_workshops(b).empty()&&n->ready_workshops(c0).empty());CHECK(n->readyWorkshopBuildVisits==initialVisits+8);
 // Since v3d.20, reservation removal erases one ordinal without a recipe
 // scan. Release dirties only that recipe (eight entries here). Check the
 // incremental update counter as well as the ready sets and exact scan counts.
 auto updates=n->readyReservationUpdates;
 int target=n->index(4,4,z);CHECK(n->free_destination_erase(target)==1);CHECK(n->ready_workshops(a).size()==7&&n->ready_workshops(b).empty()&&n->ready_workshops(c0).empty());CHECK(n->readyWorkshopBuildVisits==initialVisits+8&&n->readyReservationUpdates==updates+1);CHECK(n->free_destination_insert(target).second);CHECK(n->ready_workshops(a).size()==8&&n->ready_workshops(b).empty()&&n->ready_workshops(c0).empty());CHECK(n->readyWorkshopBuildVisits==initialVisits+16&&n->readyReservationUpdates==updates+2);
 // Same-component relocation must not change quantities. Cross-component movement
 // changes two groups, not the third. Round trip restores journal-equivalent state.
 auto visits=n->readyWorkshopBuildVisits;auto scans=n->componentIndexVisits;
 n->relocate_structural_item(1,n->index(3,2,z));CHECK(n->ready_workshops(a).size()==8&&n->readyWorkshopBuildVisits==visits);
 n->relocate_structural_item(1,b);CHECK(n->ready_workshops(a).empty()&&n->ready_workshops(b).size()==8&&n->ready_workshops(c0).empty());CHECK(n->readyWorkshopBuildVisits==visits+16&&n->componentIndexVisits==scans);
 n->relocate_structural_item(1,a);CHECK(n->ready_workshops(a).size()==8&&n->ready_workshops(b).empty()&&n->ready_workshops(c0).empty());CHECK(n->readyWorkshopBuildVisits==visits+32&&n->componentIndexVisits==scans);
 std::cout<<"localized supply, reservation, release and movement: readiness visits="<<n->readyWorkshopBuildVisits<<" local invalidations="<<n->readyLocalInvalidations<<" irrelevant changes="<<n->readyIrrelevantChanges<<"\n";
 // A topology change must rebuild groups and share availability on reconnection.
 CHECK(!df_fluid_excavate(n,16,2,z)&&n->connected(a,b));CHECK(n->ready_workshops(a).size()==16&&n->ready_workshops(b).size()==16&&n->ready_workshops(c0).empty());CHECK(!df_place_wall(n,16,2,z)&&!n->connected(a,b));CHECK(n->ready_workshops(a).size()==8&&n->ready_workshops(b).empty());
 // Complete one real reservation and release/consume with warm/cold continuation.
 auto cp=snap(n);World r(df_load(cp.data(),cp.size()),df_destroy);CHECK(r&&snap(r.get())==cp);
 for(int t=0;t<200&&n->items[1].state!=4;++t){CHECK(!df_step(n,1)&&!df_step(r.get(),1)&&!df_audit_logistics(n)&&snap(n)==snap(r.get()));}
 CHECK(n->items[1].state==4&&n->items[1].uid==2&&checkpoint(n)&&replay(n,initial)&&write_fixture(n,initial,"localized_readiness"));
 std::cout<<"topology split/merge, physical consumption, warm/cold continuation and journal replay PASS tick="<<n->s.tick<<"\n";return 0;
}
// Two independent constructed stairs, two concurrent industrial haulers and
// two separate burial sites. Both foundations are removed before the next tick.
static int multi_site(){
 DFConfig c{64,64,8,512,73};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();auto initial=snap(n);CHECK(!df_journal_begin(n)&&enable(n,true));int z=n->dwarves[0].z,y=12;
 std::vector<int> sites,orders;for(int x:{12,36}){int top=n->index(x,y,z);sites.push_back(top);CHECK(!df_fluid_excavate(n,x,y+1,z-1)&&!df_set_stairs(n,x,y+1,z)&&!df_set_stairs(n,x,y+1,z-1));CHECK(build(n,top,8,true));}
 for(int x:{12,36})for(int j=0;j<4;++j){int xx=x-4+3*j,yy=24;orders.push_back(n->index(xx,yy,z));CHECK(!df_designate_structural_workshop(n,6,xx,yy,z)&&!df_queue_structural_recipe(n,xx,yy,z,1));for(int type:{3,3,6})CHECK(!df_supply_structural_item(n,type,x,y,z));}
 // Multiple orders at each site make simultaneous pickup possible.
 std::array<int,2> victims{-1,-1};std::array<int,2> interrupted{-1,-1};for(int t=0;t<350&&(victims[0]<0||victims[1]<0);++t){CHECK(!df_step(n,1)&&!df_audit_logistics(n));victims.fill(-1);interrupted.fill(-1);for(size_t i=0;i<n->hauling.size();++i){int id=n->hauling[i];if(id<0||n->items[id].state!=2||n->smeltHeld.count(n->items[id].destination)!=2)continue;auto d=n->dwarves[i];int p=n->index(d.x,d.y,d.z);for(size_t k=0;k<sites.size();++k)if(p==sites[k]&&n->items[id].tile==p){victims[k]=int(i);interrupted[k]=n->items[id].destination;}}}
 std::cout<<"multi-site pickup tick="<<n->s.tick<<" victims="<<victims[0]<<","<<victims[1]<<std::endl;CHECK(victims[0]>=0&&victims[1]>=0&&interrupted[0]!=interrupted[1]);
 for(size_t k=0;k<sites.size();++k){auto p=n->pos(sites[k]);CHECK(!df_fluid_excavate(n,p[0],p[1],z-1)&&record(n,sites[k],int(k+1),2));}
 CHECK(!df_step(n,1)&&!df_audit_logistics(n));for(int i:victims)CHECK(n->burial->buried(i+1)&&n->hauling[i]<0);for(int b:interrupted)CHECK(!n->smeltHeld.count(b)&&n->structuralWorkshops.at(b).orders==1);
 auto cp=snap(n);World r(df_load(cp.data(),cp.size()),df_destroy);CHECK(r&&snap(r.get())==cp);auto pending=[&](){size_t count=0;for(int b:orders)count+=n->structuralWorkshops.at(b).orders;for(int i:victims)count+=n->burial->buried(i+1);return count;};size_t peak=0;for(int t=0;t<700&&pending();++t){CHECK(!df_step(n,1)&&!df_step(r.get(),1));peak=std::max(peak,n->rescueJobs.jobs().size());if(t%10==0)CHECK(!df_audit_logistics(n)&&snap(n)==snap(r.get()));}
 size_t alive=0;for(auto d:n->dwarves)alive+=d.health>0;std::cout<<"multi-site recovery: alive="<<alive<<" pending="<<pending()<<" peak rescue jobs="<<peak<<" recovered="<<n->rescueRecovered<<" tick="<<n->s.tick<<std::endl;CHECK(!pending()&&alive==512&&peak>=2&&n->rescueRecovered>=2);for(int i=2;i<26;++i)CHECK(n->items[i].state==4&&n->items[i].uid==i+1);CHECK(n->items.size()==34&&n->items[0].uid==1&&n->items[1].uid==2&&checkpoint(n)&&replay(n,initial)&&snap(n)==snap(r.get())&&write_fixture(n,initial,"multi_site"));return 0;
}

int main(){return localized_readiness()||multi_site();}
