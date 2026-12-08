#include <string>
#include <cstdlib>
#include <new>
// Test-only allocation fault injection; never present in the shared library.
static long fail_after=-1;
void* operator new(std::size_t n){if(fail_after==0){fail_after=-1;throw std::bad_alloc();}if(fail_after>0)--fail_after;if(void* p=std::malloc(n?n:1))return p;throw std::bad_alloc();}
void operator delete(void* p) noexcept {std::free(p);}
void operator delete(void* p,std::size_t) noexcept {std::free(p);}
#define FE_STRUCTURAL_ITEM_NO_MAIN
#include "structural_item_enthalpy.cpp"
#undef FE_STRUCTURAL_ITEM_NO_MAIN
static int failure(std::string kind){
 DFConfig c{16,16,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();CHECK(item_modes(n)&&!df_enable_basalt_recovery(n));
 int x=7,y=7,z=4,a=n->index(x,y,z);bool floor=kind=="floor",column=kind=="column";CHECK(floor||column||kind=="stair");
 if(floor||column){CHECK(!df_place_wall(n,x-1,y,z)&&stairs(n,x-2,y,z)&&stairs(n,x-2,y,z+1));CHECK(!df_designate_structural_infrastructure(n,x,y,z,3,4)&&!df_supply_structural_item(n,4,1,1,z));for(int t=0;t<300&&!infra_live(n,a,4);++t)CHECK(itick(n));CHECK(infra_live(n,a,4));if(floor){++z;a=n->index(x,y,z);CHECK(!df_designate_structural_infrastructure(n,x,y,z,1,1)&&!df_supply_structural_item(n,4,1,1,z-1));for(int t=0;t<400&&!infra_live(n,a,1);++t)CHECK(itick(n));CHECK(infra_live(n,a,1));}}
 else {CHECK(!df_designate_structural_stair(n,x,y,z,2,1)&&!df_supply_structural_item(n,4,1,1,z));for(int t=0;t<300&&!live(n,a);++t)CHECK(itick(n));CHECK(live(n,a));}
 int id=floor?1:0;auto present=[&](DFWorld* q){return floor?infra_live(q,a,1):column?infra_live(q,a,4):live(q,a);};
 auto initial=snap(n);CHECK(!df_journal_begin(n));World control(df_load(initial.data(),initial.size()),df_destroy);CHECK(control);auto b=control.get();CHECK(!df_journal_begin(b));
 for(int t=0;t<60&&!n->thermalFailures;++t){for(int k=0;k<10;++k)CHECK(!df_add_heat(n,x,y,z));CHECK(itick(n)&&itick(b));}
 std::cout<<kind<<" tick="<<n->s.tick<<" failures="<<n->thermalFailures<<" present="<<present(n)<<" control="<<present(b)<<" item="<<n->items[id].state<<std::endl;
 CHECK(n->thermalFailures==1&&!present(n)&&present(b)&&n->items[id].uid==id+1&&n->items[id].state!=4&&checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,("thermal_failure_"+kind).c_str()));return 0;
}
static int atomic_harvest(){
 DFConfig c{16,16,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();CHECK(item_modes(n)&&!df_enable_basalt_recovery(n));
 int x=10,y=10,z=4,a=n->index(x,y,z),b=n->index(x-1,y+1,z),face=n->index(x-1,y,z);CHECK(basin(n,x,y,z));
 for(int wall:n->neighbors(b)){if(wall<0||n->pos(wall)[2]!=z||n->solid(wall))continue;auto p=n->pos(wall);CHECK(!df_place_wall(n,p[0],p[1],p[2]));}
 stage(n,0,2,2,z);stage(n,1,3,2,z);
 for(int k=0;k<3;++k)CHECK(!df_add_magma(n,x,y,z));for(int k=0;k<5;++k)CHECK(!df_add_magma(n,x-1,y+1,z));
 for(int t=0;t<100&&(n->rock[a]!=3||n->rock[b]!=5);++t)CHECK(itick(n));CHECK(n->rock[a]==3&&n->rock[b]==5);
 CHECK(!df_fluid_excavate(n,x-1,y,z)&&cool(n,a)&&cool(n,b)&&cool(n,face));
 int rejects=0,success=0;
 for(int mode=0;mode<2;++mode){if(mode)CHECK(!df_harvest_partial_basalt(n,x,y,z));auto cp=snap(n);uint64_t heat=total_heat(n);int localReject=0;bool committed=false;
  for(int f=0;f<64;++f){World r(df_load(cp.data(),cp.size()),df_destroy);CHECK(r&&snap(r.get())==cp&&!df_journal_begin(r.get()));auto before=snap(r.get());fail_after=f;int rc=df_harvest_partial_basalt(r.get(),mode?x-1:x,mode?y+1:y,z);fail_after=-1;
   if(rc){CHECK(rc==-3&&snap(r.get())==before&&df_journal_count(r.get())==0&&item_audit(r.get())&&!df_audit_logistics(r.get()));++rejects;++localReject;}
   else{CHECK(total_heat(r.get())==heat&&item_audit(r.get())&&!df_audit_logistics(r.get())&&checkpoint(r.get())&&df_journal_count(r.get())==1);if(mode)CHECK(r->items.size()==2&&r->items[0].basaltUnits==7&&r->items[1].basaltUnits==1);else CHECK(r->items.size()==1&&r->items[0].basaltUnits==3);++success;committed=true;break;}}
  CHECK(committed&&localReject>0);std::cout<<"mode="<<mode<<" allocation failures rejected="<<localReject<<std::endl;}
 CHECK(success==2);std::cout<<"ATOMIC_HARVEST_PASS rejects="<<rejects<<std::endl;return 0;
}
int main(int argc,char** argv){return argc==2?(std::string(argv[1])=="atomic"?atomic_harvest():failure(argv[1])):1;}
