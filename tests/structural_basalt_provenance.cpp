#include <string>
#include <cstdlib>
#include <new>
static long fail_after=-1;
// Test-only heap allocation traffic measurement, disabled outside benchmark.
static bool count_phase_allocations=false;
static size_t phase_allocation_bytes=0,phase_allocation_count=0;
void* operator new(std::size_t n){if(fail_after==0){fail_after=-1;throw std::bad_alloc();}if(fail_after>0)--fail_after;if(void* p=std::malloc(n?n:1)){if(count_phase_allocations){phase_allocation_bytes+=n?n:1;++phase_allocation_count;}return p;}throw std::bad_alloc();}
void operator delete(void* p) noexcept {std::free(p);}
void operator delete(void* p,std::size_t) noexcept {std::free(p);}
#define FE_STRUCTURAL_ITEM_NO_MAIN
#include "structural_item_enthalpy.cpp"
#undef FE_STRUCTURAL_ITEM_NO_MAIN
static bool logistics_tick(DFWorld* n){return itick(n)&&!df_audit_logistics(n);}
static int activation382(){DFConfig c{16,16,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();uint64_t total=99;CHECK(df_enable_basalt_provenance(nullptr)==-1&&df_enable_basalt_provenance(n)==-2&&df_copy_basalt_transfers(n,nullptr,0,&total)==-2&&item_modes(n)&&!df_enable_basalt_recovery(n)&&!df_enable_basalt_logistics(n));auto initial=snap(n);CHECK(initial[4]==119&&!df_journal_begin(n)&&!df_enable_basalt_provenance(n));auto cp=snap(n);CHECK(cp[4]==120&&checkpoint(n)&&!df_enable_basalt_provenance(n)&&df_journal_count(n)==1&&snap(n)==cp&&df_copy_basalt_transfers(n,nullptr,0,&total)==0&&total==0);DFCommand bad{n->s.tick,152,1,0,0};CHECK(!df_replay(initial.data(),initial.size(),&bad,1,n->s.tick));CHECK(replay(n,initial)&&write_extended_fixture(n,initial,"basalt_provenance_activation"));return 0;}
static int logistics382(std::string mode){
 bool exact=mode=="exact"||mode=="atomic_exact",atomic=mode=="atomic"||mode=="atomic_exact",destination=mode=="destination"||mode=="collapse"; int rejects=0;bool faultDone=false,removed=false;
 int second=exact?4:5;
 DFConfig c{16,16,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();CHECK(item_modes(n)&&!df_enable_basalt_recovery(n));int z=4,x=10,y=10,x2=5,y2=10,a=n->index(x,y,z),b=n->index(x2,y2,z),hub=n->index(7,5,z);CHECK(basin(n,x,y,z)&&basin(n,x2,y2,z));stage(n,0,2,2,z);stage(n,1,3,2,z);auto initial=snap(n);w.reset(df_load(initial.data(),initial.size()));CHECK(w);n=w.get();CHECK(!df_journal_begin(n));
 for(int k=0;k<3;++k)CHECK(!df_add_magma(n,x,y,z));for(int k=0;k<second;++k)CHECK(!df_add_magma(n,x2,y2,z));for(int t=0;t<100&&(n->rock[a]!=3||n->rock[b]!=second);++t)CHECK(logistics_tick(n));CHECK(n->rock[a]==3&&n->rock[b]==second);
 CHECK(!df_fluid_excavate(n,x-1,y,z)&&!df_fluid_excavate(n,x2-1,y2,z));for(int q:{a,b,n->index(x-1,y,z),n->index(x2-1,y2,z)})CHECK(cool(n,q));CHECK(!df_harvest_partial_basalt(n,x,y,z)&&!df_harvest_partial_basalt(n,x2,y2,z));CHECK(n->items.size()==2&&n->items[0].tile!=n->items[1].tile&&n->items[0].basaltUnits==3&&n->items[1].basaltUnits==second);CHECK(n->connected(n->items[0].tile,hub)&&n->connected(n->items[1].tile,hub));CHECK(!df_designate_structural_stockpile(n,7,5,z));
 auto pre=snap(n);World control(df_load(pre.data(),pre.size()),df_destroy);CHECK(control);CHECK(!df_enable_basalt_logistics(n)&&!df_enable_basalt_provenance(n));uint64_t energy=total_heat(n);int active=-1,transport=0,completed=-1;auto source0=n->items[0].tile,source1=n->items[1].tile;auto energy_ok=[&](){return total_heat(n)==energy&&n->basaltHarvested==3+second;};
 for(int t=0;t<220;++t){CHECK(logistics_tick(n)&&energy_ok());for(int id=0;id<2;++id)if(n->items[id].state==2){active=id;CHECK(checkpoint(n));if(n->items[id].tile!=(id?source1:source0))transport|=1<<id;}
  if(destination&&!removed&&active>=0&&n->items[active].state==2){if(mode=="collapse"){
   CHECK(!df_place_wall(n,7,5,z+1));
   for(int k=0;k<30&&!n->solid(hub);++k)CHECK(logistics_tick(n)&&energy_ok());
   CHECK(n->solid(hub)&&n->structuralStockpiles.count(hub)&&!n->freeStockpiles.count(hub)&&checkpoint(n));
   CHECK(n->items[active].state==0&&n->items[active].uid==active+1);
   CHECK(!df_fluid_excavate(n,7,5,z)&&n->freeStockpiles.count(hub));removed=true;continue;
  }CHECK(!df_remove_structural_stockpile(n,7,5,z));CHECK(n->items[active].state==0&&n->items[active].uid==active+1);CHECK(!df_designate_structural_stockpile(n,8,5,z));hub=n->index(8,5,z);removed=true;}
  if(atomic&&!faultDone)for(int id=0;id<2;++id){auto& v=n->items[id];if(v.state!=2||v.tile!=hub||n->basalt_receiver(hub,id)<0)continue;auto cp=snap(n);bool committed=false;for(int f=0;f<64;++f){World q(df_load(cp.data(),cp.size()),df_destroy);CHECK(q&&snap(q.get())==cp);auto worker=q->items[id].worker;fail_after=f;q->finish_basalt_haul(worker-1,id,hub);fail_after=-1;if(q->basaltTransfers.empty()){CHECK(snap(q.get())==cp&&item_audit(q.get())&&!df_audit_logistics(q.get()));++rejects;}else{CHECK(q->basaltTransfers.size()==1&&item_audit(q.get())&&!df_audit_logistics(q.get())&&checkpoint(q.get())&&total_heat(q.get())==energy);committed=true;break;}}CHECK(committed&&rejects>0);faultDone=true;break;}
  if(n->items[0].basaltUnits==7||n->items[1].basaltUnits==7){completed=n->s.tick;break;}
 }
 for(int t=0;t<100;++t)CHECK(logistics_tick(control.get()));CHECK(control->items[0].basaltUnits==3&&control->items[1].basaltUnits==second);
 std::cout<<"completed="<<completed<<" transported="<<transport<<" allocation rejects="<<rejects<<" destination removed="<<removed<<" uids="<<n->items[0].uid<<","<<n->items[1].uid<<" states="<<n->items[0].state<<","<<n->items[1].state<<" units="<<int(n->items[0].basaltUnits)<<","<<int(n->items[1].basaltUnits)<<std::endl;
 CHECK(completed>0&&(!atomic||faultDone)&&(!destination||removed)&&transport==3&&n->items.size()==2&&n->items[0].uid==1&&n->items[1].uid==2);int receiver=n->items[0].basaltUnits==7?0:1,donor=1-receiver;CHECK(n->items[receiver].tile==hub&&n->items[receiver].state==0&&n->materialAvailable[1].count(receiver)&&n->items[donor].basaltUnits==second-4&&!n->materialAvailable[1].count(donor)&&energy_ok());if(exact)CHECK(n->items[donor].state==4);CHECK(n->basaltTransfers.size()==1&&n->basaltTransferTotal==1);auto e=n->basaltTransfers[0];CHECK(e[1]==uint32_t(donor+1)&&e[2]==uint32_t(receiver+1)&&e[3]==uint32_t(hub)&&e[4]==7-e[7]);uint64_t count=0;uint32_t data[8]={};CHECK(df_copy_basalt_transfers(n,nullptr,0,&count)==1&&count==1&&df_copy_basalt_transfers(n,data,7,&count)==-1&&df_copy_basalt_transfers(n,data,8,&count)==1&&std::equal(e.begin(),e.end(),data));auto cp=snap(n);CHECK(checkpoint(n));size_t pos=0;for(size_t i=0;i+32<cp.size();i+=4){bool match=true;for(size_t j=0;j<8;++j){uint32_t word=0;for(int k=0;k<4;++k)word|=uint32_t(cp[i+4*j+k])<<(8*k);match&=word==e[j];}if(match){pos=i;break;}}CHECK(pos>0);for(auto mut:std::array<std::pair<int,uint32_t>,5>{{{0,n->s.tick+1},{1,e[2]},{3,uint32_t(n->tiles.size())},{4,0},{5,UINT32_MAX}}}){auto bad=cp;overwrite(bad,int(pos+4*mut.first),mut.second);CHECK(!df_load(bad.data(),bad.size()));}
 CHECK(!df_designate_structural_workshop(n,3,4,5,z)&&!df_queue_structural_recipe(n,4,5,z,1));for(int t=0;t<250&&n->items.size()<3;++t)CHECK(logistics_tick(n)&&total_heat(n)==energy);CHECK(n->items.size()==3&&n->items[receiver].state==4&&n->items[2].type==3&&n->items[2].uid==3&&n->items[donor].basaltUnits==second-4&&n->basaltTransfers[0]==e&&n->structuralWorkshops.at(n->index(4,5,z)).orders==0);CHECK(checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,("basalt_provenance_"+mode).c_str()));std::cout<<"industrial completion="<<n->s.tick<<" donor="<<e[1]<<" receiver="<<e[2]<<" moved="<<e[4]<<" residual="<<int(n->items[donor].basaltUnits)<<std::endl;return 0;
}
#ifndef FE_BASALT_PROVENANCE_NO_MAIN
int main(int argc,char** argv){if(argc!=2)return 1;std::string m=argv[1];return m=="activation"?activation382():(m=="exact"||m=="overflow"||m=="atomic"||m=="atomic_exact"||m=="destination"||m=="collapse")?logistics382(m):1;}

#endif
