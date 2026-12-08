#include <cstdlib>
#include <new>
static long fail_after=-1;
void* operator new(std::size_t n){if(fail_after==0){fail_after=-1;throw std::bad_alloc();}if(fail_after>0)--fail_after;if(void* p=std::malloc(n?n:1))return p;throw std::bad_alloc();}
void operator delete(void* p) noexcept{std::free(p);}
void operator delete(void* p,std::size_t) noexcept{std::free(p);}
#include "../src/engine.cpp"
#include <fstream>
#include <iostream>
#include <iterator>
#include <memory>
#define CHECK(x) do{if(!(x)){std::cerr<<__LINE__<<": "<<#x<<'\n';return 1;}}while(0)
using World=std::unique_ptr<DFWorld,decltype(&df_destroy)>;
static std::vector<uint8_t> snap(DFWorld* w){uint32_t n=0;if(df_save_size(w,&n))return {};std::vector<uint8_t> b(n);if(df_save(w,b.data(),n))return {};return b;}
static World restore(const std::vector<uint8_t>& b){return World(df_load(b.data(),uint32_t(b.size())),df_destroy);}
static std::vector<uint8_t> read(const char* f){std::ifstream in(f,std::ios::binary);return {std::istreambuf_iterator<char>(in),{}};}
static bool replay(DFWorld* w,const std::vector<uint8_t>& initial){auto expected=snap(w);std::vector<DFCommand> cmds(df_journal_count(w));if(df_journal_copy(w,cmds.data(),cmds.size())!=int(cmds.size()))return false;World rp(df_replay(initial.data(),initial.size(),cmds.data(),cmds.size(),w->s.tick),df_destroy);if(!rp||snap(rp.get())!=expected)return false;if(const char* prefix=std::getenv("FE_BRIDGE_FIXTURE")){auto write=[&](const char* ext,const std::vector<uint8_t>& b){std::ofstream out(std::string(prefix)+ext,std::ios::binary);out.write(reinterpret_cast<const char*>(b.data()),b.size());return bool(out);};Writer j;j.u(w->s.tick);j.u(uint32_t(cmds.size()));for(auto c:cmds)j.words(c);return write(".initial",initial)&&write(".expected",expected)&&write(".journal",j.b);}return true;}
static int at(DFWorld* w,int uid){auto d=w->dwarves[uid-1];return w->index(d.x,d.y,d.z);}
static bool step(DFWorld* w){return !df_step(w,1)&&!df_audit_logistics(w);}
int main(int argc,char** argv){
 CHECK(argc==3);auto w=restore(read(argv[1]));CHECK(w&&w->concurrentTopologyRecovery);const std::string mode=argv[2];CHECK(mode=="primary"||mode=="secondary"||mode=="primary_hold"||mode=="secondary_hold");const bool secondary=mode.find("secondary")==0;const bool hold=mode.find("_hold")!=std::string::npos;auto initial=snap(w.get());CHECK(!df_journal_begin(w.get()));CHECK(!df_enable_concurrent_disaster_recovery(w.get())&&!df_enable_cross_level_recovery(w.get())&&!df_enable_recovery_liveness(w.get()));
 const auto target=secondary?w->secondaryTerrainDig:w->terrainAccessDig;const auto peer=secondary?w->terrainAccessDig:w->secondaryTerrainDig;CHECK(target.wall>=0&&peer.wall>=0&&target.worker!=peer.worker);
 auto p=w->pos(target.wall);while(w->temperature(target.wall)<600)CHECK(!df_add_heat(w.get(),p[0],p[1],p[2]));
 bool replaced=false,peerCarve=false,targetCarve=false;unsigned install4=0,install5=0;int a=-2,b=-2;
 for(int i=0;i<1000;++i){if(hold&&i<30){CHECK(w->solid(target.wall));while(w->temperature(target.wall)<600)CHECK(!df_add_heat(w.get(),p[0],p[1],p[2]));}auto q=w->terrainAccessDig,r=w->secondaryTerrainDig;CHECK(step(w.get())&&w->global_stair_capacity_valid());auto x=w->terrainAccessDig,y=w->secondaryTerrainDig;
 if(!i){auto kept=secondary?x:y;CHECK(kept.worker==peer.worker&&kept.kit1==peer.kit1&&kept.wall==peer.wall);CHECK((secondary?y:x).wall!=target.wall);}
 for(auto v:{x,y})if(v.wall>=0&&v.kit1==target.kit1&&v.wall!=target.wall)replaced=true;
 for(auto v:{q,r})if(v.wall>=0&&!w->solid(v.wall)){if(v.kit1==peer.kit1)peerCarve=true;if(v.kit1==target.kit1)targetCarve=true;}
 if(x.wall!=a||y.wall!=b){a=x.wall;b=y.wall;std::cout<<"tick="<<w->s.tick<<" A="<<a<<" B="<<b<<" heat="<<w->temperature(target.wall)<<std::endl;}
 auto cp=snap(w.get());auto t=restore(cp);CHECK(t&&snap(t.get())==cp);
 if(!install4&&w->items[4].state==4)install4=w->s.tick;if(!install5&&w->items[5].state==4)install5=w->s.tick;
 if(install4&&install5)break;
 }
 std::cout<<"target="<<target.kit1<<" peer="<<peer.kit1<<" replaced="<<replaced<<" peerCarve="<<peerCarve<<" targetCarve="<<targetCarve<<" kit4="<<install4<<" kit5="<<install5<<" tick="<<w->s.tick<<std::endl;
 CHECK(replaced&&install4&&install5);if(mode!="primary_hold")CHECK(peerCarve);if(!secondary)CHECK(targetCarve);CHECK(replay(w.get(),initial));return 0;
}
