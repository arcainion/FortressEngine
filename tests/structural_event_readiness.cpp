#include <string>
#define FE_COMPONENT_READINESS_NO_MAIN
#include "structural_component_readiness.cpp"
#undef FE_COMPONENT_READINESS_NO_MAIN
static bool write_fixture(DFWorld* n,const std::vector<uint8_t>& initial,const char* name){
 const char* dir=std::getenv("FE_EVENT_FIXTURES");if(!dir)return true;
 std::string base=std::string(dir)+"/"+name;auto final=snap(n);std::vector<DFCommand> j(df_journal_count(n));if(df_journal_copy(n,j.data(),j.size())!=int(j.size()))return false;
 auto write=[&](const char* ext,const void* data,size_t len){std::ofstream f(base+ext,std::ios::binary);f.write(static_cast<const char*>(data),len);return bool(f);};
 std::ofstream f(base+".journal",std::ios::binary);uint32_t tick=n->s.tick,ct=uint32_t(j.size());f.write(reinterpret_cast<char*>(&tick),4);f.write(reinterpret_cast<char*>(&ct),4);f.write(reinterpret_cast<char*>(j.data()),j.size()*sizeof(DFCommand));return bool(f)&&write(".initial",initial.data(),initial.size())&&write(".expected",final.data(),final.size());
}
static int persistent_quantities(){
 DFConfig c{64,32,8,128,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();for(auto& d:n->dwarves){d.x=2;d.y=2;}auto initial=snap(n);CHECK(!df_journal_begin(n)&&enable(n,true));int z=n->dwarves[0].z,a=n->index(2,2,z);
 for(int j=0;j<128;++j){int x=4+j%28,y=4+j/28;CHECK(!df_designate_structural_workshop(n,6,x,y,z)&&!df_queue_structural_recipe(n,x,y,z,1));}
 CHECK(!df_step(n,20)&&!df_audit_logistics(n));CHECK(n->workshopSnapshotVisits==128&&n->workshopComponentVisits==128&&n->readyWorkshopBuildVisits==128&&n->workshopCandidateVisits==0);std::cout<<"idle 128 orders / 128 workers / 20 ticks: snapshot="<<n->workshopSnapshotVisits<<" component="<<n->workshopComponentVisits<<" ready="<<n->readyWorkshopBuildVisits<<" candidates="<<n->workshopCandidateVisits<<" hits="<<n->readyWorkshopHits<<"\n";
 CHECK(!df_supply_structural_item(n,3,2,2,z)&&!df_supply_structural_item(n,6,2,2,z));CHECK(n->ready_workshops(a).empty());CHECK(!df_step(n,10)&&n->items[0].state==0&&n->items[1].state==0);
 CHECK(!df_supply_structural_item(n,3,2,2,z));CHECK(n->ready_workshops(a).size()==128);bool reserved=false;for(int t=0;t<100&&!reserved;++t){CHECK(!df_step(n,1)&&!df_audit_logistics(n));reserved=!n->smeltHeld.empty();}CHECK(reserved&&n->ready_workshops(a).empty());auto cp=snap(n);World r(df_load(cp.data(),cp.size()),df_destroy);CHECK(r&&snap(r.get())==cp);
 for(int t=0;t<250&&n->items.size()==3;++t)CHECK(!df_step(n,1)&&!df_step(r.get(),1)&&snap(n)==snap(r.get()));CHECK(n->items.size()==4&&n->items[0].state==4&&n->items[1].state==4&&n->items[2].state==4);CHECK(checkpoint(n)&&replay(n,initial)&&write_fixture(n,initial,"quantities"));
 std::cout<<"quantity transition: 2/3 inputs blocked, 3/3 enabled 128 orders; one exclusive transaction completed at tick "<<n->s.tick<<"; replay PASS\n";return 0;
}
static int cross_component_move(){
 DFConfig c{32,16,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();auto initial=snap(n);CHECK(!df_journal_begin(n)&&enable(n,true));int z=n->dwarves[0].z,a=n->index(2,2,z),b=n->index(20,2,z);for(int y=0;y<16;++y)CHECK(!df_place_wall(n,16,y,z));CHECK(!n->connected(a,b));
 CHECK(!df_designate_structural_workshop(n,3,5,5,z)&&!df_queue_structural_recipe(n,5,5,z,1)&&!df_designate_structural_workshop(n,3,21,5,z)&&!df_queue_structural_recipe(n,21,5,z,1));CHECK(!df_supply_structural_item(n,1,2,2,z));n->refresh_pending_workshops();CHECK(n->ready_workshops(a).size()==1&&n->ready_workshops(b).empty());auto visits=n->componentIndexVisits;
 n->relocate_structural_item(0,b);CHECK(n->indexed_pool(1,a).empty()&&n->indexed_pool(1,b)==std::set<int>{0}&&n->ready_workshops(a).empty()&&n->ready_workshops(b).size()==1&&n->componentIndexVisits==visits);
 n->relocate_structural_item(0,a);CHECK(n->ready_workshops(a).size()==1&&n->ready_workshops(b).empty()&&n->componentIndexVisits==visits&&n->items[0].uid==1&&n->materialIndexMoves==2);CHECK(checkpoint(n)&&replay(n,initial)&&write_fixture(n,initial,"cross_component"));std::cout<<"cross-component internal relocation round trip: readiness transferred, original UID preserved, zero extra material pool visits PASS\n";return 0;
}
// Real stacked staircase collapse interrupts concurrent industrial hauling.
static int concurrent_collapse(){
 DFConfig c{64,64,8,512,73};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();auto initial=snap(n);CHECK(!df_journal_begin(n)&&enable(n,true));int z=n->dwarves[0].z,x=12,y=12,top=n->index(x,y,z),upper=n->index(x,y,z+1),bottom=top-4096;
 CHECK(!df_place_wall(n,x-1,y,z)&&!df_set_stairs(n,x-2,y,z)&&!df_set_stairs(n,x-2,y,z+1));
 CHECK(!df_fluid_excavate(n,x,y+1,z-1)&&!df_set_stairs(n,x,y+1,z)&&!df_set_stairs(n,x,y+1,z-1));
 CHECK(build(n,top,8,true)&&build(n,upper,9,true));CHECK(record(n,top,1,1)&&record(n,upper,2,1));
 std::vector<int> orders;for(int j=0;j<8;++j){int xx=8+3*j,yy=24;orders.push_back(n->index(xx,yy,z));CHECK(!df_designate_structural_workshop(n,6,xx,yy,z)&&!df_queue_structural_recipe(n,xx,yy,z,1));for(int type:{3,3,6})CHECK(!df_supply_structural_item(n,type,x,y,z));}
 std::vector<size_t> workers;std::set<int> interrupted;for(int t=0;t<300&&workers.size()<2;++t){CHECK(!df_step(n,1)&&!df_audit_logistics(n));workers.clear();interrupted.clear();for(size_t i=0;i<n->hauling.size();++i){int id=n->hauling[i];if(id<0||n->items[id].state!=2||n->items[id].tile!=top||n->smeltHeld.count(n->items[id].destination)!=2)continue;auto d=n->dwarves[i];if(n->index(d.x,d.y,d.z)!=top)continue;workers.push_back(i);interrupted.insert(n->items[id].destination);}}
 std::cout<<"concurrent collapse candidate tick="<<n->s.tick<<" active victims="<<workers.size()<<std::endl;CHECK(workers.size()>=2&&interrupted.size()==workers.size());
 CHECK(!df_fluid_excavate(n,x,y,z-1)&&record(n,top,1,2)&&record(n,upper,2,2));CHECK(!df_step(n,1)&&!df_audit_logistics(n));for(size_t i:workers)CHECK(n->burial->buried(i+1)&&n->hauling[i]<0);for(int b:interrupted)CHECK(!n->smeltHeld.count(b)&&n->structuralWorkshops.at(b).orders==1);CHECK(n->items[0].tile==bottom&&n->items[1].tile==bottom&&checkpoint(n));
 auto cp=snap(n);World r(df_load(cp.data(),cp.size()),df_destroy);CHECK(r&&snap(r.get())==cp);auto pending=[&](){size_t count=0;for(int b:orders)count+=n->structuralWorkshops.at(b).orders;for(size_t i:workers)count+=n->burial->buried(i+1);return count;};
 size_t peakJobs=0;for(int t=0;t<500&&pending();++t){peakJobs=std::max(peakJobs,n->rescueJobs.jobs().size());CHECK(!df_step(n,1)&&!df_step(r.get(),1));if(t%10==0)CHECK(!df_audit_logistics(n)&&snap(n)==snap(r.get()));}
 size_t alive=0;for(auto d:n->dwarves)alive+=d.health>0;std::cout<<"concurrent collapse: alive="<<alive<<" pending="<<pending()<<" rescues="<<n->rescueRecovered<<" peak rescue jobs="<<peakJobs<<" tick="<<n->s.tick<<std::endl;CHECK(!pending()&&alive==512&&n->rescueRecovered>=workers.size());for(int i=2;i<26;++i)CHECK(n->items[i].state==4&&n->items[i].uid==i+1);CHECK(n->items[0].uid==1&&n->items[1].uid==2&&n->items.size()==34&&checkpoint(n)&&replay(n,initial)&&snap(n)==snap(r.get())&&write_fixture(n,initial,"concurrent_collapse"));return 0;
}
#ifndef FE_EVENT_NO_MAIN
int main(){return persistent_quantities()||cross_component_move()||component_case()||mixed_disaster()||comparative_blocked()||concurrent_collapse();}

#endif
