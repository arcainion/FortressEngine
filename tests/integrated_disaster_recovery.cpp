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
int main(int argc,char** argv){CHECK(argc==3);auto w=restore(read(argv[1]));CHECK(w);std::string mode=argv[2];
 CHECK(w->concurrentTopologyRecovery);auto initial=snap(w.get());CHECK(!df_journal_begin(w.get()));
 if(!w->concurrentDisasterRecovery){CHECK(df_enable_cross_level_recovery(w.get())==-2);CHECK(!df_enable_concurrent_disaster_recovery(w.get()));}
 auto pre=snap(w.get());auto act=restore(pre);CHECK(act&&!df_journal_begin(act.get()));fail_after=0;int rc=df_enable_cross_level_recovery(act.get());fail_after=-1;CHECK(rc==-3&&snap(act.get())==pre&&!df_journal_count(act.get()));CHECK(!df_enable_cross_level_recovery(act.get()));
 CHECK(!df_enable_cross_level_recovery(w.get()));auto activated=snap(w.get());CHECK(activated[4]==169&&activated.size()==pre.size());auto bad=activated;bad[4]=171;uint32_t sum=checksum(bad.data(),bad.size()-4);for(int k=0;k<4;++k)bad[bad.size()-4+k]=uint8_t(sum>>(8*k));CHECK(!restore(bad));DFCommand invalid{w->s.tick,204,1,0,0};CHECK(!df_replay(pre.data(),pre.size(),&invalid,1,w->s.tick));
 if(mode=="resume"||mode=="collapse"||mode=="death"){
  bool buried=false,replacement=false,disconnected=false,stageConnected=false;unsigned carves=0;auto previous=w->naturalStairs.size();int priorWall=-1;unsigned firstInstall=w->items[4].state==4?w->s.tick:0,secondInstall=w->items[5].state==4?w->s.tick:0;
  for(int i=0;i<1000;++i){auto a=w->terrainAccessDig,b=w->secondaryTerrainDig;CHECK(step(w.get()));CHECK(w->global_stair_capacity_valid());auto cp=snap(w.get());auto round=restore(cp);CHECK(round&&snap(round.get())==cp);
   buried|=w->burial->buried(1);if((w->terrainAccessDig.worker==2&&w->terrainAccessDig.kit1==4)||(w->secondaryTerrainDig.worker==2&&w->secondaryTerrainDig.kit1==4))replacement=true;
   for(auto q:{a,b})if(q.wall>=0&&!w->solid(q.wall)&&q.wall!=priorWall){++carves;priorWall=q.wall;std::cout<<"carve tick="<<w->s.tick<<" wall="<<q.wall<<" kit="<<q.kit1<<" worker="<<q.worker<<" stairs="<<w->naturalStairs.size()<<std::endl;}
   int st=w->frontier_repair_stage(5);if(st>=0&&w->dwarves[1].health&&!w->burial->buried(2)){int at2=at(w.get(),2);bool loc=w->connected(at2,st),kit=w->connected(at2,w->items[5].tile);disconnected|=!loc&&!kit;stageConnected|=loc&&!kit;}
   if(!firstInstall&&w->items[4].state==4){firstInstall=w->s.tick;std::cout<<"kit4 installed tick="<<firstInstall<<std::endl;}
   if(!secondInstall&&w->items[5].state==4){secondInstall=w->s.tick;std::cout<<"kit5 installed tick="<<secondInstall<<std::endl;}
   if(firstInstall&&secondInstall)break;
  }
  std::cout<<"final tick="<<w->s.tick<<" buried="<<buried<<" replacement="<<replacement<<" disconnected="<<disconnected<<" stageConnected="<<stageConnected<<" carves="<<carves<<" stairs="<<previous<<"->"<<w->naturalStairs.size()<<std::endl;
  CHECK(firstInstall&&secondInstall);if(mode=="collapse")CHECK(buried&&replacement&&disconnected&&stageConnected&&carves>=8&&w->naturalStairs.size()==16);if(mode=="resume")CHECK(disconnected&&stageConnected&&carves>=2);CHECK(replay(w.get(),initial));return 0;
 }
 if(mode=="secondary_carve"||mode=="resume_publication"||mode=="hazard"){
  bool ready=false;std::vector<uint8_t> cp,expected;int worker=0,face=-1,oldWall=-1;
  if(mode=="resume_publication"){
   CHECK(w->terrainAccessDig.wall<0&&w->secondaryTerrainDig.wall<0&&w->secondaryPinnedKit==5);while((w->s.tick+1)%10!=0)++w->s.tick; // scoped worker-phase scheduling precondition, not a whole-tick test
   cp=snap(w.get());auto r=restore(cp);CHECK(r);worker=2;face=at(r.get(),worker);r->budget=20000;CHECK(r->terrain_access_step(worker-1,face)&&r->secondaryTerrainDig.wall>=0&&r->secondaryTerrainDig.kit1==5);expected=snap(r.get());ready=true;
  }else if(mode=="hazard"){
   auto q=w->terrainAccessDig;CHECK(q.wall>=0&&w->secondaryTerrainDig.wall>=0);auto p=w->pos(q.wall);while(w->temperature(q.wall)<600)CHECK(!df_add_heat(w.get(),p[0],p[1],p[2]));
   cp=snap(w.get());auto r=restore(cp);CHECK(r);worker=q.worker;face=at(r.get(),worker);r->budget=20000;r->terrain_access_step(worker-1,face);std::cout<<"hazard old="<<q.wall<<" new="<<r->terrainAccessDig.wall<<" peer="<<r->secondaryTerrainDig.wall<<std::endl;CHECK(r->terrainAccessDig.wall>=0&&r->terrainAccessDig.wall!=q.wall&&r->terrainAccessDig.kit1==q.kit1&&r->secondaryTerrainDig.wall==w->secondaryTerrainDig.wall);expected=snap(r.get());ready=true;
  }else for(int n=0;n<150;++n){auto q=w->secondaryTerrainDig;auto peer=w->terrainAccessDig;
   if(q.wall>=0&&q.progress==9&&at(w.get(),q.worker)==q.face&&peer.wall>=0){
    cp=snap(w.get());auto r=restore(cp);CHECK(r);worker=q.worker;face=at(r.get(),worker);r->budget=20000;bool ok=r->terrain_access_step(worker-1,face);
    if(ok&&!r->solid(q.wall)&&r->terrainAccessDig.wall==peer.wall&&r->terrainAccessDig.progress==peer.progress){oldWall=q.wall;expected=snap(r.get());CHECK(!df_audit_logistics(r.get()));ready=true;break;}
   }CHECK(step(w.get()));
  }
  CHECK(ready&&expected!=cp);std::cout<<"preflight tick="<<w->s.tick<<" worker="<<worker<<" wall="<<oldWall<<std::endl;
  unsigned rejects=0;bool finished=false;for(long f=0;f<(mode=="hazard"?64:4096);++f){auto probe=restore(cp);CHECK(probe);probe->budget=20000;bool threw=false;fail_after=f;try{probe->terrain_access_step(worker-1,face);}catch(const std::bad_alloc&){threw=true;}bool injected=fail_after<0;fail_after=-1;
   if(threw){++rejects;probe->reservation_preflight_failed();CHECK(snap(probe.get())==cp&&!df_audit_logistics(probe.get()));probe->budget=20000;probe->terrain_access_step(worker-1,face);}CHECK(snap(probe.get())==expected&&!df_audit_logistics(probe.get()));if(!injected){finished=true;break;}}
  CHECK((finished||mode=="hazard")&&rejects>0);std::cout<<"exhaustive="<<finished<<" "<<mode<<" allocation rejections="<<rejects<<std::endl;return 0;
 }
 return 1;
}
