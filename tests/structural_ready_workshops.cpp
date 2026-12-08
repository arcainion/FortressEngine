#include <string>
#define FE_SCALABLE_NO_MAIN
#include "structural_scalable_workshops.cpp"
#undef FE_SCALABLE_NO_MAIN
#include <chrono>
#include <fstream>
static void fixture(DFWorld* n,const std::vector<uint8_t>& initial,const char* name){
 const char* dir=std::getenv("FE_READY_FIXTURES");if(!dir)return;std::string base=std::string(dir)+"/"+name;
 auto write=[&](const char* suffix,const void* data,size_t bytes){std::ofstream out(base+suffix,std::ios::binary);out.write(static_cast<const char*>(data),bytes);if(!out)throw std::runtime_error("fixture write");};
 auto final=snap(n);std::vector<DFCommand> journal(df_journal_count(n));if(df_journal_copy(n,journal.data(),journal.size())!=int(journal.size()))throw std::runtime_error("journal");
 write(".initial",initial.data(),initial.size());write(".expected",final.data(),final.size());std::ofstream out(base+".journal",std::ios::binary);uint32_t tick=n->s.tick,count=uint32_t(journal.size());out.write(reinterpret_cast<char*>(&tick),4);out.write(reinterpret_cast<char*>(&count),4);out.write(reinterpret_cast<char*>(journal.data()),journal.size()*sizeof(DFCommand));if(!out)throw std::runtime_error("journal write");
}
static int destination_recovery(){
 DFConfig c{32,16,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();auto initial=snap(n);CHECK(!df_journal_begin(n)&&modes(n)&&!df_enable_scalable_workshop_scheduling(n));int z=n->dwarves[0].z,a=n->index(2,2,z),b=n->index(20,2,z),dest=n->index(5,14,z);
 for(int y=0;y<16;++y)CHECK(!df_place_wall(n,16,y,z));
 for(int y=1;y<=2;++y)for(int x=18;x<30;++x)CHECK(!df_designate_structural_stockpile(n,x,y,z));
 CHECK(!df_designate_structural_stockpile(n,5,14,z));CHECK(!df_supply_structural_item(n,7,2,2,z));
 CHECK(n->indexed_destinations(a)==std::set<int>{dest});auto visits=n->destinationIndexVisits;
 for(int j=0;j<32;++j)CHECK(n->indexed_destinations(a)==std::set<int>{dest});CHECK(n->destinationIndexVisits==visits);
 for(int t=0;t<100&&n->items[0].state==0;++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));CHECK(n->items[0].state==1||n->items[0].state==2);CHECK(n->indexed_destinations(a).empty()&&n->indexed_pool(7,a).empty());auto materialVisits=n->componentIndexVisits,materialInserts=n->componentIndexInserts;
 CHECK(!df_remove_structural_stockpile(n,5,14,z));CHECK(n->items[0].state==0&&n->items[0].uid==1&&n->indexed_pool(7,a)==std::set<int>{0});CHECK(n->componentIndexVisits==materialVisits&&n->componentIndexInserts==materialInserts+1);CHECK(!df_designate_structural_stockpile(n,5,14,z));CHECK(n->indexed_destinations(a)==std::set<int>{dest});
 CHECK(!df_fluid_excavate(n,16,2,z)&&n->connected(a,b));CHECK(n->indexed_destinations(a).size()==25);
 CHECK(!df_place_wall(n,16,2,z)&&!n->connected(a,b));CHECK(n->indexed_destinations(a)==std::set<int>{dest});
 auto cp=snap(n);World restored(df_load(cp.data(),cp.size()),df_destroy);CHECK(restored&&snap(restored.get())==cp);
 for(int t=0;t<200&&n->items[0].state!=3;++t)CHECK(!df_step(n,1)&&!df_step(restored.get(),1)&&!df_audit_logistics(n)&&snap(n)==snap(restored.get()));
 CHECK(n->items[0].state==3&&n->items[0].tile==dest&&n->items[0].uid==1&&checkpoint(n)&&replay(n,initial));fixture(n,initial,"destinations");
 std::cout<<"destination index: 25 destinations, 32 warm queries no additional scans; reservation, warm release insertion, removal, split/merge and recovery PASS tick="<<n->s.tick<<" visits="<<n->destinationIndexVisits<<" hits="<<n->destinationIndexHits<<std::endl;return 0;
}
static int release_recovery(){
 DFConfig c{32,16,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();auto initial=snap(n);CHECK(!df_journal_begin(n)&&modes(n)&&!df_enable_scalable_workshop_scheduling(n));int z=n->dwarves[0].z,a=n->index(2,2,z),stair=n->index(23,10,z);
 CHECK(!df_designate_structural_stair(n,23,10,z,1,1)&&!df_supply_structural_item(n,4,2,2,z));CHECK(n->indexed_pool(4,a).size()==1);
 for(int t=0;t<200&&n->items[0].state==0;++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));CHECK(n->items[0].state==1||n->items[0].state==2);int stage=n->items[0].destination;
 CHECK(n->indexed_pool(4,a).empty());n->refresh_pending_workshops();CHECK(n->pendingFreeOrdinals.empty());
 CHECK(!df_fluid_excavate(n,23,10,z-1));for(int t=0;t<10;++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));CHECK(n->items[0].state==0&&n->freeStockpiles.count(stage));CHECK(n->indexed_pool(4,a).size()==1);
 CHECK(!df_place_wall(n,23,10,z-1));for(int t=0;t<500&&!n->builtKits.count(stair);++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));CHECK(record(n,stair,1,1)&&checkpoint(n)&&replay(n,initial));fixture(n,initial,"release");std::cout<<"reservation release and original stair kit reuse PASS tick="<<n->s.tick<<std::endl;return 0;
}
static int expanded_held(){
 DFConfig c{64,64,8,512,73};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();auto initial=snap(n);CHECK(!df_journal_begin(n)&&modes(n)&&!df_enable_scalable_workshop_scheduling(n));int z=n->dwarves[0].z;
 for(int j=0;j<256;++j){int x=2+4*(j%16),y=2+4*(j/16);CHECK(!df_designate_structural_workshop(n,6,x,y,z)&&!df_queue_structural_recipe(n,x,y,z,1)&&!df_supply_structural_item(n,3,x,y,z)&&!df_supply_structural_item(n,3,x,y,z)&&!df_supply_structural_item(n,6,x,y,z));}
 size_t peak=0;bool restored=false;auto remaining=[&](){size_t count=0;for(auto e:n->structuralWorkshops)count+=e.second.orders;return count;};
 for(int t=0;t<1200&&remaining();++t){CHECK(!df_step(n,1));if(t%10==0)CHECK(!df_audit_logistics(n));peak=std::max(peak,n->smeltHeld.size());if(!restored&&n->smeltHeld.size()>448){auto cp=snap(n);World r(df_load(cp.data(),cp.size()),df_destroy);CHECK(r&&snap(r.get())==cp&&!df_audit_logistics(r.get())&&corrupt_count(cp,52,1793));CHECK(!df_step(n,1)&&!df_step(r.get(),1)&&snap(n)==snap(r.get()));restored=true;}}
 size_t alive=0;for(auto d:n->dwarves)alive+=d.health>0;std::cout<<"industrial 256 orders: remaining="<<remaining()<<" alive="<<alive<<" peakHeld="<<peak<<" tick="<<n->s.tick<<" restoredAbove448="<<restored<<std::endl;
 CHECK(!remaining()&&alive==512&&peak>448&&restored&&n->items.size()==1024&&!df_audit_logistics(n));for(int j=0;j<768;++j)CHECK(n->items[j].state==4&&n->items[j].uid==j+1);for(int j=768;j<1024;++j)CHECK(n->items[j].type==4&&n->items[j].uid==j+1);CHECK(checkpoint(n)&&replay(n,initial));fixture(n,initial,"held256");return 0;
}
int main(){return destination_recovery()||release_recovery()||expanded_held();}
