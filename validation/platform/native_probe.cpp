#include "abi_layout.generated.h"
#include "abi_exports.generated.h"
#ifdef _WIN32
 #define NOMINMAX
 #include <windows.h>
#else
 #include <dlfcn.h>
#endif
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>
namespace fs=std::filesystem;
using Bytes=std::vector<uint8_t>;
using World=std::unique_ptr<DFWorld,decltype(&df_destroy)>;
static void check(bool x,const char* why){if(!x)throw std::runtime_error(why);}
static void exports(){
#ifdef _WIN32
 auto module=GetModuleHandleW(L"FortressEngine.dll");check(module!=nullptr,"FortressEngine.dll not loaded");
 wchar_t file[32808];auto len=GetModuleFileNameW(module,file,32808);check(len&&len<32808,"DLL path");std::wcout<<L"Loaded DLL: "<<file<<std::endl;
 for(auto name:expectedExports)if(!GetProcAddress(module,name))throw std::runtime_error(std::string("missing export ")+name);
#else
 for(auto name:expectedExports)if(!dlsym(RTLD_DEFAULT,name))throw std::runtime_error(std::string("missing export ")+name);
#endif
 std::cout<<"ALL_NATIVE_EXPORTS_PASS "<<sizeof(expectedExports)/sizeof(expectedExports[0])<<std::endl;
}
static World load(const Bytes& b){World w(df_load(b.data(),static_cast<uint32_t>(b.size())),df_destroy);check(bool(w),"load");return w;}
static Bytes save(const DFWorld* w){uint32_t n=0;check(df_save_size(w,&n)==0&&n>0,"save size");Bytes b(n);check(df_save(w,b.data(),n)==0,"save");return b;}
static uint32_t u32(const Bytes& b,size_t p){check(p<=b.size()&&b.size()-p>=4,"truncated journal");return uint32_t(b[p])|(uint32_t(b[p+1])<<8)|(uint32_t(b[p+2])<<16)|(uint32_t(b[p+3])<<24);}
static int32_t i32(const Bytes& b,size_t p){uint32_t u=u32(b,p);int32_t i;std::memcpy(&i,&u,4);return i;}
static Bytes read(const fs::path& p){std::ifstream f(p,std::ios::binary);check(bool(f),"fixture open");Bytes b((std::istreambuf_iterator<char>(f)),{});check(!f.bad()&&!b.empty(),"fixture read");return b;}
static fs::path ext(fs::path p,const char* s){p.replace_extension(s);return p;}
static void fixtures(const fs::path& root){
 std::vector<fs::path> paths;for(auto& e:fs::recursive_directory_iterator(root))if(e.is_regular_file()&&e.path().extension()==".initial")paths.push_back(e.path());std::sort(paths.begin(),paths.end());check(paths.size()==433,"retained fixture count differs from frozen corpus");
 size_t passed=0;for(auto& p:paths){try{auto a=read(p),j=read(ext(p,".journal")),expected=read(ext(p,".expected"));uint32_t tick=u32(j,0),n=u32(j,4);check(n<=1000000&&j.size()==8+size_t(n)*20,"journal size");std::vector<DFCommand> cmds(n);for(size_t i=0;i<n;++i){size_t s=8+i*20;cmds[i]={u32(j,s),i32(j,s+4),i32(j,s+8),i32(j,s+12),i32(j,s+16)};}World w(df_replay(a.data(),static_cast<uint32_t>(a.size()),cmds.data(),static_cast<int32_t>(n),tick),df_destroy);check(bool(w),"replay");check(save(w.get())==expected,"replay bytes");check(df_audit_logistics(w.get())==0,"replay logistics");auto restored=load(expected);check(save(restored.get())==expected,"canonical restore");check(df_audit_logistics(restored.get())==0,"restore logistics");++passed;std::cout<<"PASS "<<fs::relative(p,root).generic_string()<<std::endl;}catch(const std::exception& e){std::cerr<<"FAIL "<<p.string()<<": "<<e.what()<<std::endl;throw;}}
 std::cout<<"RETAINED_REPLAY_PASS "<<passed<<"/"<<paths.size()<<std::endl;
}
int main(int argc,char**argv){try{
 check(df_abi_version()==1&&df_feature_version()>=225,"ABI/feature mismatch");
 check(sizeof(void*)==8,"x64 process");exports();DFConfig c{32,32,12,10,42};World w(df_create(&c),df_destroy);check(bool(w),"create");DFConfig got{};check(df_get_config(w.get(),&got)==0&&got.width==c.width&&got.height==c.height&&got.levels==c.levels&&got.dwarves==c.dwarves&&got.seed==c.seed,"config");
 std::vector<DFTile> layer(c.width*c.height),chunk(4096);std::vector<DFDwarf> dwarves(c.dwarves);std::vector<uint64_t> revisions(4);
 check(df_copy_layer(w.get(),c.levels/2,layer.data(),static_cast<int32_t>(layer.size()))==int(layer.size()),"layer copy");check(df_copy_dwarves(w.get(),dwarves.data(),c.dwarves)==c.dwarves,"dwarf copy");check(df_copy_chunk(w.get(),0,0,0,chunk.data(),4096)==4096,"chunk copy");check(df_chunk_revisions(w.get(),revisions.data(),4)==4,"revisions copy");check(df_copy_dwarves(w.get(),dwarves.data(),c.dwarves-1)==-1,"short buffer");check(std::strcmp(df_material_name(4),"Masonry kit")==0,"borrowed material name");
 DFPoint point{dwarves[0].x,dwarves[0].y,dwarves[0].z}, route{};DFRouteStats routeStats{};check(df_plan_route(w.get(),point,point,512,nullptr,0,&routeStats)==1&&routeStats.required==1,"by-value route count");check(df_plan_route(w.get(),point,point,512,&route,1,&routeStats)==1&&route.x==point.x&&route.y==point.y&&route.z==point.z,"by-value route and output");
 int32_t candidate=17,uid=19;uint64_t excess=23;check(df_get_structural_overload(w.get(),&candidate,&uid,&excess)==-2&&candidate==17&&uid==19&&excess==23,"overload query disabled");check(df_apply_structural_overload(w.get(),0,1)==-2,"overload apply disabled");check(df_get_automatic_overload(w.get())==0&&df_set_automatic_overload(w.get(),1)==-2&&df_set_automatic_overload(w.get(),2)==-1,"automatic overload opt-in");std::cout<<"ADDITIVE_OVERLOAD_ABI_PASS"<<std::endl;
 auto initial=save(w.get());auto restored=load(initial);check(save(restored.get())==initial,"initial canonical");auto invalid=initial;invalid[0]^=1;World bad(df_load(invalid.data(),static_cast<uint32_t>(invalid.size())),df_destroy);check(!bad,"invalid magic accepted");check(save(w.get())==initial,"rejection changed original");
 check(df_journal_begin(w.get())==0,"journal begin");bool mined=false;for(int z=0;z<c.levels&&!mined;++z)for(int y=0;y<c.height&&!mined;++y)for(int x=0;x<c.width&&!mined;++x){DFTile t{};check(df_get_tile(w.get(),x,y,z,&t)==0,"tile query");if(t.material==1||t.material==2)mined=df_designate_mine(w.get(),x,y,z)==0;}check(mined,"no accepted command");check(df_step(w.get(),100)==0,"step");DFStats stats{};check(df_get_stats(w.get(),&stats)==0&&stats.tick==100,"stats");int n=df_journal_count(w.get());check(n>0,"journal empty");std::vector<DFCommand> journal(n);check(df_journal_copy(w.get(),journal.data(),n)==n,"journal copy");World replay(df_replay(initial.data(),static_cast<uint32_t>(initial.size()),journal.data(),n,100),df_destroy);check(bool(replay)&&save(replay.get())==save(w.get()),"public command replay");
 auto start=std::chrono::steady_clock::now();uint32_t total=0;for(int i=0;i<100;++i){auto a=load(initial),b=load(initial);check(df_step(a.get(),100)==0,"batch step");for(int t=0;t<100;++t)check(df_step(b.get(),1)==0,"single step");auto bytes=save(a.get());check(bytes==save(b.get()),"tick partition changed bytes");auto r=load(bytes);check(save(r.get())==bytes,"sustained canonical");total+=200;}
 auto continuous=load(initial);check(df_step(continuous.get(),5000)==0,"continuous first 5000");auto midpoint=save(continuous.get());auto branch=load(midpoint);check(df_step(continuous.get(),5000)==0,"continuous second 5000");for(int i=0;i<5;++i)check(df_step(branch.get(),1000)==0,"continuous restored continuation");check(save(continuous.get())==save(branch.get()),"continuous restore mismatch");DFStats end{};check(df_get_stats(continuous.get(),&end)==0&&end.tick==10000,"continuous tick count");std::cout<<"CONTINUOUS_SIMULATION_PASS 10000 ticks"<<std::endl;
 std::cout<<"NATIVE_ABI_SMOKE_PASS feature="<<df_feature_version()<<" abi="<<df_abi_version()<<" x64; command replay, array buffers, 100 checkpoint cycles, "<<total<<" simulated ticks across paired worlds, seconds="<<std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count()<<std::endl;
 if(argc==3&&std::string(argv[1])=="--fixtures")fixtures(argv[2]);else check(argc==1,"usage: native_probe [--fixtures validation-root]");return 0;
 }catch(const std::exception& e){std::cerr<<"NATIVE_PLATFORM_FAIL "<<e.what()<<std::endl;return 1;}}
