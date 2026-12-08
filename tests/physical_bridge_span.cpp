#include "fortress.h"
#include <iostream>
#include <vector>
#include <memory>
#include <set>
#include <string>
#include <fstream>
#include <iterator>
#include <cstdlib>
#include <cstdint>
#define CHECK(x) do{if(!(x)){std::cerr<<__LINE__<<": "<<#x<<'\n';return 1;}}while(0)
using World=std::unique_ptr<DFWorld,decltype(&df_destroy)>;
static std::vector<uint8_t> snap(DFWorld* w){uint32_t n=0;if(df_save_size(w,&n))return {};std::vector<uint8_t> b(n);if(df_save(w,b.data(),n))return {};return b;}
static bool checkpoint(DFWorld* w){auto b=snap(w);World q(df_load(b.data(),uint32_t(b.size())),df_destroy);return q&&snap(q.get())==b;}
static bool modes(DFWorld* n){return !df_enable_populated_structural(n)&&!df_enable_incremental_structural(n)&&!df_enable_structural_evacuation(n)&&!df_enable_structural_hauling(n)&&!df_enable_structural_nutrition(n)&&!df_enable_destructible_stockpiles(n)&&!df_enable_dynamic_construction_staging(n)&&!df_enable_resilient_logistics(n)&&!df_enable_logistics_audit(n)&&!df_enable_surface_navigation(n)&&!df_enable_surface_gravity(n)&&!df_enable_foundation_support(n)&&!df_enable_support_graph(n)&&!df_enable_structural_debris(n)&&!df_enable_surface_debris(n);}
static int status(DFWorld* n,int x,int y,int z){int k=0;int r=df_get_structural_infrastructure(n,x,y,z,&k);return k==3?r:0;}
static void overwrite(std::vector<uint8_t>& b,size_t off,uint32_t v){for(int k=0;k<4;++k)b[off+k]=uint8_t(v>>(8*k));}
static void fixsum(std::vector<uint8_t>& b){uint32_t h=2166136261u;for(size_t i=0;i<b.size()-4;++i){h^=b[i];h*=16777619u;}overwrite(b,b.size()-4,h);}
int main(int argc,char** argv){
 const bool loss=argc>=2&&std::string(argv[1])=="loss";
 const bool partial=argc>=3&&std::string(argv[1])=="partial";
 const bool repair=argc>=3&&std::string(argv[1])=="thermal_repair";
 const bool thermal=argc>=3&&(std::string(argv[1])=="thermal"||repair);
 const bool coupled=argc>=3&&(std::string(argv[1])=="coupled"||partial||thermal);
 DFConfig c{8,8,8,1,42};World w(nullptr,df_destroy);
 if(coupled){std::ifstream f(argv[2],std::ios::binary);std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(f)),{});CHECK(!bytes.empty());w.reset(df_load(bytes.data(),uint32_t(bytes.size())));CHECK(w&&!df_get_config(w.get(),&c));CHECK(!df_enable_shared_thermal_egress(w.get())&&!df_enable_resumable_thermal_egress(w.get()));}
 else w.reset(df_create(&c));
 CHECK(w);auto n=w.get();auto initial=snap(n);CHECK(!df_journal_begin(n));if(!coupled)CHECK(modes(n));std::vector<DFDwarf> ds(c.dwarves);CHECK(df_copy_dwarves(n,ds.data(),c.dwarves)==c.dwarves);int z=ds[0].z;
 auto audit=[&](){if(df_audit_logistics(n))return false;if(!coupled)return true;uint64_t e=0,a=0,r=0;return !df_get_item_energy_stats(n,&e,&a,&r)&&a>=r&&a-r==e;};
 CHECK(df_designate_bridge_span(n,2,0,6,0,z)<0);
 for(int y=0;y<c.height;++y)for(int x=3;x<=5;++x)CHECK(!df_fluid_excavate(n,x,y,z-1));
 DFPoint path[64];DFRouteStats rs{};auto crosses=[&](){return df_plan_route(n,{2,0,z},{6,0,z},4096,path,64,&rs)==5;};
 CHECK(!crosses());auto before=snap(n);CHECK(df_designate_bridge_span(n,2,0,7,1,z)<0&&snap(n)==before);
 CHECK(!df_designate_bridge_span(n,6,0,2,0,z));auto plan=snap(n);CHECK(plan.size()>before.size()&&plan[4]==124&&checkpoint(n));
 auto jn=df_journal_count(n);CHECK(!df_designate_bridge_span(n,2,0,6,0,z)&&df_journal_count(n)==jn&&snap(n)==plan);
 DFPoint a{},b{};CHECK(df_get_bridge_span(n,4,0,z,&a,&b)==1&&a.x==2&&b.x==6&&a.y==0&&b.y==0&&a.z==z&&b.z==z);CHECK(df_get_bridge_span(n,2,0,z,&a,&b)==0);
 CHECK(df_designate_bridge_span(n,2,0,6,1,z)<0);CHECK(df_designate_bridge_span(n,1,0,7,0,z)<0);CHECK(df_designate_structural_stockpile(n,4,0,z)<0);CHECK(df_designate_structural_workshop(n,1,4,0,z)<0);CHECK(df_designate_structural_infrastructure(n,4,0,z,1,3)<0);CHECK(df_designate_structural_infrastructure(n,3,0,z,1,1)<0);
 auto bad=plan;overwrite(bad,20,UINT32_MAX);fixsum(bad);CHECK(!df_load(bad.data(),uint32_t(bad.size())));CHECK(checkpoint(n));
 for(int x=3;x<=5;++x){CHECK(!df_designate_structural_infrastructure(n,x,0,z,1,3));CHECK(status(n,x,0,z)==1&&checkpoint(n));CHECK(!df_supply_structural_item(n,4,0,0,z));
  for(int t=0;t<400&&status(n,x,0,z)!=2;++t)CHECK(!df_step(n,1)&&audit());
  CHECK(status(n,x,0,z)==2&&checkpoint(n));CHECK(df_copy_items(n,nullptr,0)==0);std::cout<<"segment "<<x<<" completed\n";if(x<5)CHECK(!crosses());
 }
 CHECK(crosses());for(int i=0;i<5;++i)CHECK(path[i].x==i+2&&path[i].y==0&&path[i].z==z);
 CHECK(!df_designate_structural_stockpile(n,6,0,z)&&!df_supply_structural_item(n,7,0,0,z));bool carried=false;DFItem it{};CHECK(df_copy_items(n,&it,1)==1);int cargo=it.id;for(int t=0;t<300;++t){CHECK(!df_step(n,1)&&audit());CHECK(df_copy_items(n,&it,1)==1);carried|=it.state==2&&it.x>=3&&it.x<=5&&it.y==0&&it.z==z;if(it.state==3&&it.x==6&&it.y==0)break;}CHECK(carried&&it.state==3&&it.x==6&&it.y==0&&it.id==cargo);
 if(loss){
  CHECK(!df_fluid_excavate(n,2,0,z-1));for(int x=3;x<=5;++x)CHECK(status(n,x,0,z)==2);CHECK(checkpoint(n));
  CHECK(!df_fluid_excavate(n,6,0,z-1));for(int x=3;x<=5;++x)CHECK(status(n,x,0,z)==3);CHECK(!crosses()&&audit());
  CHECK(!df_step(n,1)&&audit());std::vector<DFItem> items(df_copy_items(n,nullptr,0));CHECK(items.size()==4&&df_copy_items(n,items.data(),int(items.size()))==4);std::set<int> ids;int kits=0;for(auto v:items){ids.insert(v.id);if(v.type==4)++kits;}CHECK(kits==3&&ids.size()==4&&ids.count(cargo));CHECK(checkpoint(n));std::cout<<"opposing bank redundancy, loss of both banks, three salvaged kits and cargo identity PASS\n";
 }
 if(thermal){
  if(repair){CHECK(!df_enable_automatic_bridge_spans(n)&&!df_set_bridge_span_intent(n,4,0,z,1));CHECK(!df_fluid_excavate(n,2,1,z-1)&&!df_set_stairs(n,2,1,z-1)&&!df_set_stairs(n,2,1,z));CHECK(!df_fluid_excavate(n,6,1,z-1)&&!df_set_stairs(n,6,1,z-1)&&!df_set_stairs(n,6,1,z));CHECK(!df_designate_structural_stockpile(n,7,2,z)&&!df_designate_structural_stockpile(n,7,3,z));}
  uint64_t failures=0,lost=0,weakened=0;CHECK(!df_get_structural_strength_stats(n,&failures,&lost,&weakened));auto prior=failures;int recipe=0,original=0;CHECK(df_get_construction_provenance(n,4,0,z,&recipe,&original)==2&&recipe==13);auto base=snap(n);World control(df_load(base.data(),uint32_t(base.size())),df_destroy);CHECK(control);
  for(int t=0;t<120&&status(n,4,0,z)==2;++t){for(int k=0;k<10;++k)CHECK(!df_add_heat(n,4,0,z));CHECK(!df_step(n,1)&&audit()&&!df_step(control.get(),1));}
  CHECK(!df_get_structural_strength_stats(n,&failures,&lost,&weakened));std::cout<<"thermal failures="<<failures-prior<<" deck="<<status(n,4,0,z)<<" control="<<status(control.get(),4,0,z)<<" ends="<<status(n,3,0,z)<<","<<status(n,5,0,z)<<"\n";
  int damaged=0;int provenance=df_get_construction_provenance(n,4,0,z,&recipe,&damaged);std::cout<<"damage provenance="<<provenance<<" original="<<original<<" current="<<damaged<<"\n";
  CHECK(failures>prior&&(provenance==3||provenance==4)&&damaged==original&&status(control.get(),4,0,z)==2&&status(n,3,0,z)==2&&status(n,5,0,z)==2&&!crosses()&&checkpoint(n)&&audit());
  if(repair){
   CHECK(provenance==3);
   // Keep repair paused until both the recovered kit and work cells are cool.
   uint32_t enthalpy=0;bool cooled=false;
   for(int t=0;t<200&&!cooled;++t){for(int x=3;x<=5;++x)for(int zz=z-1;zz<=z;++zz){DFThermalTile temp{};CHECK(!df_get_thermal_tile(n,x,0,zz,&temp));for(int k=0;k<30&&temp.temperature>300;++k){CHECK(!df_remove_heat(n,x,0,zz)&&!df_get_thermal_tile(n,x,0,zz,&temp));}}CHECK(!df_step(n,1)&&audit());CHECK(!df_get_item_enthalpy(n,original,&enthalpy));cooled=enthalpy<=330;}
   std::cout<<"cooled original heat="<<enthalpy<<"\n";CHECK(cooled&&status(n,4,0,z)==3);
   CHECK(!df_supply_structural_item(n,4,7,0,z));
   std::vector<DFItem> available(df_copy_items(n,nullptr,0));df_copy_items(n,available.data(),int(available.size()));int spare=0;bool inTransit=false;for(auto v:available){std::cout<<"pre-repair item "<<v.id<<" state="<<v.state<<" at="<<v.x<<","<<v.y<<","<<v.z<<"\n";if(v.id==original)inTransit=v.state==1||v.state==2;else if(v.type==4&&v.state==0)spare=v.id;}CHECK(inTransit&&spare>0);
   CHECK(!df_set_bridge_span_intent(n,4,0,z,0));
   for(int t=0;t<350&&status(n,4,0,z)!=2;++t)CHECK(!df_step(n,1)&&audit());int rebuilt=0;int prov=df_get_construction_provenance(n,4,0,z,&recipe,&rebuilt);std::cout<<"repair="<<prov<<" rebuilt="<<rebuilt<<" expected="<<original<<"\n";CHECK(prov==2&&rebuilt==original&&checkpoint(n));std::vector<DFItem> remaining(df_copy_items(n,nullptr,0));df_copy_items(n,remaining.data(),int(remaining.size()));bool spareRetained=false;for(auto v:remaining)if(v.id==spare&&v.type==4&&v.state!=4)spareRetained=true;CHECK(spareRetained);
  }
 }
 if(partial){
  // Remove a middle segment whose tile is the staging site of the next job.
  CHECK(!df_deconstruct_structural_construction(n,4,0,z));CHECK(status(n,3,0,z)==2&&status(n,4,0,z)==0&&status(n,5,0,z)==2);CHECK(!crosses()&&audit()&&checkpoint(n));
  std::cout<<"middle segment deconstructed; both independently supported ends retained; checkpoint PASS\n";
 }
 auto cp=snap(n);CHECK(checkpoint(n));std::vector<DFCommand> journal(df_journal_count(n));CHECK(df_journal_copy(n,journal.data(),int(journal.size()))==int(journal.size()));DFStats st{};CHECK(!df_get_stats(n,&st));World r(df_replay(initial.data(),uint32_t(initial.size()),journal.data(),int(journal.size()),st.tick),df_destroy);CHECK(r&&snap(r.get())==cp);
 if(const char* prefix=std::getenv("FE_BRIDGE_FIXTURE")){
  auto write=[&](const std::string& suffix,const std::vector<uint8_t>& bytes){std::ofstream f(std::string(prefix)+suffix,std::ios::binary);f.write(reinterpret_cast<const char*>(bytes.data()),std::streamsize(bytes.size()));return bool(f);};
  std::vector<uint8_t> wire;auto put=[&](uint32_t v){for(int k=0;k<4;++k)wire.push_back(uint8_t(v>>(8*k)));};put(st.tick);put(uint32_t(journal.size()));for(auto cmd:journal){put(cmd.tick);put(uint32_t(cmd.kind));put(uint32_t(cmd.a));put(uint32_t(cmd.b));put(uint32_t(cmd.c));}
  CHECK(write(".initial",initial)&&write(".journal",wire)&&write(".expected",cp));
 }
 std::cout<<"three physical bridge kits, sequential deck staging, crossing, original cargo delivery, checkpoint and replay PASS tick="<<st.tick<<'\n';
 return 0;
}
