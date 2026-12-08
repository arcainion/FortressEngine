#include "fortress.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <memory>
#include <set>
#include <string>
#include <vector>
#define CHECK(x) do{if(!(x)){std::cerr<<__LINE__<<": "<<#x<<'\n';return 1;}}while(0)
using World=std::unique_ptr<DFWorld,decltype(&df_destroy)>;
static std::vector<uint8_t> read(const std::string& path){std::ifstream f(path,std::ios::binary);return {std::istreambuf_iterator<char>(f),std::istreambuf_iterator<char>()};}
static std::vector<uint8_t> save(DFWorld* w){uint32_t n=0;if(df_save_size(w,&n))return {};std::vector<uint8_t> a(n);if(df_save(w,a.data(),n))return {};return a;}
static bool fixture(const char* dir,const std::vector<uint8_t>& initial,const std::vector<uint8_t>& expected,DFCommand cmd,uint32_t end){std::string base=std::string(dir)+"/closure_fair_population_1000";auto write=[&](const char* ext,const void* data,size_t size){std::ofstream f(base+ext,std::ios::binary);f.write(static_cast<const char*>(data),size);return bool(f);};uint32_t count=1;std::ofstream j(base+".journal",std::ios::binary);j.write(reinterpret_cast<const char*>(&end),4);j.write(reinterpret_cast<const char*>(&count),4);j.write(reinterpret_cast<const char*>(&cmd),sizeof(cmd));return bool(j)&&write(".initial",initial.data(),initial.size())&&write(".expected",expected.data(),expected.size());}
int main(int argc,char**argv){CHECK(argc==2&&df_feature_version()>=170);std::string path=argv[1];auto initial=read(path+".initial"),expected=read(path+".expected");CHECK(!initial.empty()&&!expected.empty());World old(df_load(initial.data(),uint32_t(initial.size())),df_destroy),fair(df_load(initial.data(),uint32_t(initial.size())),df_destroy);CHECK(old&&fair&&save(old.get())==initial&&save(fair.get())==initial);CHECK(!df_journal_begin(fair.get())&&!df_enable_fair_thermal_egress(fair.get()));std::vector<DFDwarf> origin(1000),a(1000),b(1000);CHECK(df_copy_dwarves(old.get(),origin.data(),1000)==1000);std::set<int> legacyMoved,fairMoved;for(int t=1;t<=64;++t){CHECK(!df_step(old.get(),1)&&!df_step(fair.get(),1));CHECK(df_copy_dwarves(old.get(),a.data(),1000)==1000&&df_copy_dwarves(fair.get(),b.data(),1000)==1000);for(size_t i=0;i<origin.size();++i){auto p=[](const DFDwarf& d){return std::array<int32_t,3>{d.x,d.y,d.z};};if(p(a[i])!=p(origin[i]))legacyMoved.insert(a[i].id);if(p(b[i])!=p(origin[i]))fairMoved.insert(b[i].id);CHECK(a[i].health>0&&b[i].health>0);}if(t==20){CHECK(save(old.get())==expected&&fairMoved.size()>legacyMoved.size());}if(t==20||t==40||t==64)std::cout<<"tick="<<t<<" legacy moved="<<legacyMoved.size()<<" fair moved="<<fairMoved.size()<<" minimum fair hp="<<std::min_element(b.begin(),b.end(),[](auto& x,auto& y){return x.health<y.health;})->health<<'\n';}
 CHECK(fairMoved.size()>=850&&fairMoved.size()>2*legacyMoved.size()&&!df_audit_logistics(fair.get())&&!df_audit_logistics(old.get()));auto out=save(fair.get());World restored(df_load(out.data(),uint32_t(out.size())),df_destroy);CHECK(restored&&save(restored.get())==out);DFStats stats{};CHECK(!df_get_stats(fair.get(),&stats));DFCommand cmd{};CHECK(df_journal_count(fair.get())==1&&df_journal_copy(fair.get(),&cmd,1)==1&&cmd.kind==153);World replay(df_replay(initial.data(),uint32_t(initial.size()),&cmd,1,stats.tick),df_destroy);CHECK(replay&&save(replay.get())==out);if(auto dir=std::getenv("FE_EXTENDED_HYDRAULIC_FIXTURES"))CHECK(fixture(dir,initial,out,cmd,stats.tick));std::cout<<"FAIR_THERMAL_EGRESS_PASS legacy bytes, all 1000 alive, canonical restore and replay\n";return 0;}
