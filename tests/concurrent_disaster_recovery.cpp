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
static bool enable(DFWorld* w){return !df_enable_saturated_horizontal_recovery(w)&&!df_enable_mixed_direction_recovery(w)&&!df_enable_pinned_goal_recovery(w)&&!df_enable_deep_descent_recovery(w)&&!df_enable_fair_goal_recovery(w);}
static bool replay(DFWorld* w,const std::vector<uint8_t>& initial){auto expected=snap(w);std::vector<DFCommand> cmds(df_journal_count(w));if(df_journal_copy(w,cmds.data(),cmds.size())!=int(cmds.size()))return false;World rp(df_replay(initial.data(),initial.size(),cmds.data(),cmds.size(),w->s.tick),df_destroy);if(!rp||snap(rp.get())!=expected)return false;if(const char* prefix=std::getenv("FE_BRIDGE_FIXTURE")){auto write=[&](const char* ext,const std::vector<uint8_t>& b){std::ofstream out(std::string(prefix)+ext,std::ios::binary);out.write(reinterpret_cast<const char*>(b.data()),b.size());return bool(out);};Writer j;j.u(w->s.tick);j.u(uint32_t(cmds.size()));for(auto c:cmds)j.words(c);return write(".initial",initial)&&write(".expected",expected)&&write(".journal",j.b);}return true;}
static int origin(DFWorld* w){auto d=w->dwarves[1];return w->index(d.x,d.y,d.z);}
static int at(DFWorld* w,int uid){auto d=w->dwarves[uid-1];return w->index(d.x,d.y,d.z);}
static bool step(DFWorld* w){return !df_step(w,1)&&!df_audit_logistics(w);}
int main(int argc,char** argv){CHECK(argc==3);auto w=restore(read(argv[1]));CHECK(w);std::string mode=argv[2];
 CHECK(w->concurrentTopologyRecovery&&w->terrainAccessDig.wall>=0&&w->secondaryTerrainDig.wall>=0);
 auto a=w->terrainAccessDig,b=w->secondaryTerrainDig;CHECK(a.worker!=b.worker);std::cout<<"initial tick="<<w->s.tick<<" A="<<a.wall<<" B="<<b.wall<<" origin="<<at(w.get(),a.worker)<<" peer="<<at(w.get(),b.worker)<<std::endl;
 if(mode=="death_secondary") { std::swap(a,b); }
 if(mode=="death"||mode=="death_secondary"){
  auto& d=w->dwarves[a.worker-1];d.health=1;d.food=0;d.drink=0;
  auto initial=snap(w.get());w=restore(initial);CHECK(w&&!df_journal_begin(w.get())&&!df_enable_concurrent_disaster_recovery(w.get()));
  CHECK(step(w.get()));CHECK(!w->dwarves[a.worker-1].health);auto interrupted=mode=="death"?w->terrainAccessDig:w->secondaryTerrainDig;auto peer=mode=="death"?w->secondaryTerrainDig:w->terrainAccessDig;CHECK(interrupted.worker!=a.worker&&(mode=="death"?w->pinnedTerrainKit:w->secondaryPinnedKit)==a.kit1);CHECK(peer.worker==b.worker&&peer.kit1==b.kit1);std::cout<<"same tick release tick="<<w->s.tick<<" peer progress="<<w->secondaryTerrainDig.progress<<std::endl;
  bool reassigned=false;for(int i=0;i<650;++i){CHECK(step(w.get()));if(((w->terrainAccessDig.kit1==a.kit1&&w->terrainAccessDig.worker==b.worker)||(w->secondaryTerrainDig.kit1==a.kit1&&w->secondaryTerrainDig.worker==b.worker))&&!reassigned){reassigned=true;std::cout<<"replacement tick="<<w->s.tick<<std::endl;}if(w->items[a.kit1].state==4&&w->items[b.kit1].state==4)break;}
  std::cout<<"end tick="<<w->s.tick<<" reassigned="<<reassigned<<" kitA="<<w->items[a.kit1].state<<" kitB="<<w->items[b.kit1].state<<std::endl;CHECK(w->items[b.kit1].state==4);if(mode=="death_secondary")CHECK(w->items[a.kit1].state==4);CHECK(replay(w.get(),initial));return 0;
 }
 if(mode=="collapse"){
  int cell=at(w.get(),a.worker);std::set<int> roof;roof.insert(w->neighbors(cell)[5]);for(int j=0;j<4;++j){int n=w->neighbors(cell)[j];if(n>=0&&w->walkable(n))roof.insert(w->neighbors(n)[5]);}
  for(int r:roof){CHECK(r>=0&&!w->solid(r)&&!w->tiles[r].stairs&&!w->terrain_footprint_reserved(r));auto& t=w->tiles[r];t.material=1;t.hardness=1;t.ore=0;w->tiles.changed(r);w->topology_removed(r);}
  w->structural_restart();auto initial=snap(w.get());w=restore(initial);CHECK(w&&!df_journal_begin(w.get())&&!df_enable_concurrent_disaster_recovery(w.get()));
  bool buried=false;for(int i=0;i<30;++i){CHECK(step(w.get()));std::cout<<"tick="<<w->s.tick<<" at="<<at(w.get(),a.worker)<<" roof="<<w->solid(cell+96)<<" cell="<<w->solid(cell)<<" buried="<<w->burial->buried(a.worker)<<" A="<<w->terrainAccessDig.wall<<" B="<<w->secondaryTerrainDig.wall<<" pin="<<w->pinnedTerrainKit<<std::endl;if(w->burial->buried(a.worker)){buried=true;break;}}CHECK(buried);CHECK(w->terrainAccessDig.worker!=a.worker&&w->pinnedTerrainKit==a.kit1);CHECK(w->secondaryPinnedKit==b.kit1);std::cout<<"actual structural burial tick="<<w->s.tick<<" health="<<w->dwarves[a.worker-1].health<<std::endl;
  bool recovered=false,replacement=false;for(int i=0;i<650;++i){CHECK(step(w.get()));if(!w->burial->buried(a.worker)&&w->dwarves[a.worker-1].health)recovered=true;if(!replacement&&((w->terrainAccessDig.kit1==a.kit1&&w->terrainAccessDig.worker==b.worker)||(w->secondaryTerrainDig.kit1==a.kit1&&w->secondaryTerrainDig.worker==b.worker))){replacement=true;std::cout<<"replacement excavation assigned tick="<<w->s.tick<<std::endl;}if(w->items[a.kit1].state==4&&w->items[b.kit1].state==4)break;}
  std::cout<<"end tick="<<w->s.tick<<" recovered="<<recovered<<" replacement="<<replacement<<" kitA="<<w->items[a.kit1].state<<" kitB="<<w->items[b.kit1].state<<std::endl;CHECK(replacement&&w->items[a.kit1].state==4);CHECK(replay(w.get(),initial));return 0;
 }
 if(mode=="burial"){
  // Scoped actual impact operation, with controlled rock placement before recording.
  CHECK(!df_enable_concurrent_disaster_recovery(w.get()));int cell=at(w.get(),a.worker);CHECK(w->burial&&!w->burial->buried(a.worker));
  w->structural_index();CHECK(w->structuralOccupancy.count(cell));CHECK(!w->structural_impact(cell));CHECK(w->burial->buried(a.worker));
  auto& t=w->tiles[cell];t.material=1;t.hardness=1;t.ore=0;w->tiles.changed(cell);w->topology_removed(cell);w->structural_restart();
  w->reconcile_interrupted_terrain_workers();CHECK(w->terrainAccessDig.worker==0&&w->pinnedTerrainKit==a.kit1&&w->secondaryTerrainDig.worker==b.worker&&w->secondaryTerrainDig.kit1==b.kit1);
  CHECK(!df_audit_logistics(w.get()));auto initial=snap(w.get());w=restore(initial);CHECK(w&&!df_journal_begin(w.get()));
  bool replacement=false;for(int i=0;i<650;++i){CHECK(step(w.get()));if(w->terrainAccessDig.kit1==a.kit1&&w->terrainAccessDig.worker==b.worker)replacement=true;if(w->items[a.kit1].state==4&&w->items[b.kit1].state==4)break;}
  std::cout<<"end tick="<<w->s.tick<<" replacement="<<replacement<<" kitA="<<w->items[a.kit1].state<<" kitB="<<w->items[b.kit1].state<<" buried="<<w->burial->buried(a.worker)<<std::endl;CHECK(!w->burial->buried(a.worker)&&w->items[a.kit1].state==4&&w->items[b.kit1].state==4);CHECK(replay(w.get(),initial));return 0;
 }
 if(mode=="footing"){
  CHECK(w->geologicalDegradation&&!df_enable_concurrent_disaster_recovery(w.get()));auto base=snap(w.get());bool proven=false;
  for(int lower:w->naturalStairs){auto t=restore(base);CHECK(t);int foot=t->neighbors(lower)[4];std::cout<<"candidate lower="<<lower<<" foot="<<foot<<" eligible="<<t->geological_footing_eligible(foot)<<" reserved="<<t->terrain_footprint_reserved(foot)<<std::endl;if(!t->geological_footing_eligible(foot))continue;
   auto pos=t->pos(foot);while(t->temperature(foot)<=650){CHECK(!df_add_heat(t.get(),pos[0],pos[1],pos[2]));}t->geologicalDamage[lower]=DFWorld::geologicalDamageLimit-1;
   auto before=snap(t.get());CHECK(restore(before));t->geological_strength_step();std::cout<<"remaining pair="<<t->naturalStairs.count(lower)<<" A="<<t->terrainAccessDig.wall<<" B="<<t->secondaryTerrainDig.wall<<std::endl;if(t->naturalStairs.count(lower)||t->terrainAccessDig.wall!=a.wall||t->secondaryTerrainDig.wall!=b.wall)continue;
   CHECK(!t->solid(foot)&&t->pinnedTerrainKit==a.kit1&&t->secondaryPinnedKit==b.kit1&&!df_audit_logistics(t.get()));auto after=snap(t.get());CHECK(restore(after));std::cout<<"geological footing "<<foot<<" failed; both route records retained, active live checks still required\n";proven=true;break;
  }CHECK(proven);return 0;
 }
 if(mode=="publication"){
  CHECK(!df_enable_concurrent_disaster_recovery(w.get()));w->secondaryTerrainDig={};auto cp=snap(w.get());auto ref=restore(cp);CHECK(ref);ref->budget=20000;
  CHECK(ref->terrain_access_step(b.worker-1,at(ref.get(),b.worker)));CHECK(ref->secondaryTerrainDig.worker==b.worker&&ref->secondaryTerrainDig.kit1==b.kit1&&ref->terrainAccessDig.wall==a.wall);auto expected=snap(ref.get());CHECK(!df_audit_logistics(ref.get()));
  unsigned rejects=0;bool finished=false;for(long f=0;f<4096;++f){auto probe=restore(cp);CHECK(probe);probe->budget=20000;bool threw=false;fail_after=f;try{probe->terrain_access_step(b.worker-1,at(probe.get(),b.worker));}catch(const std::bad_alloc&){threw=true;}bool injected=fail_after<0;fail_after=-1;if(threw){++rejects;probe->reservation_preflight_failed();CHECK(snap(probe.get())==cp&&!df_audit_logistics(probe.get()));probe->budget=20000;CHECK(probe->terrain_access_step(b.worker-1,at(probe.get(),b.worker)));}CHECK(snap(probe.get())==expected&&!df_audit_logistics(probe.get()));if(!injected){finished=true;break;}}
  CHECK(finished&&rejects>0);std::cout<<"concurrent secondary publication allocation rejections="<<rejects<<std::endl;return 0;
 }
 if(mode=="fault"){
  CHECK(!df_journal_begin(w.get()));auto cp=snap(w.get());fail_after=0;int rc=df_enable_concurrent_disaster_recovery(w.get());fail_after=-1;CHECK(rc==-3&&snap(w.get())==cp&&!df_journal_count(w.get()));CHECK(!df_enable_concurrent_disaster_recovery(w.get()));
  bool ready=false;for(int i=0;i<120;++i){auto q=w->terrainAccessDig;if(q.wall>=0&&q.progress==9&&at(w.get(),q.worker)==q.face&&w->secondaryTerrainDig.wall>=0){ready=true;break;}CHECK(step(w.get()));}CHECK(ready);cp=snap(w.get());auto ref=restore(cp);CHECK(ref);ref->budget=20000;auto q=ref->terrainAccessDig;CHECK(ref->terrain_access_step_slot(q.worker-1,q.face));auto expected=snap(ref.get());CHECK(expected!=cp&&!ref->solid(q.wall)&&!df_audit_logistics(ref.get()));
  unsigned rejects=0;bool finished=false;for(long f=0;f<4096;++f){auto probe=restore(cp);CHECK(probe);probe->budget=20000;bool threw=false;fail_after=f;try{probe->terrain_access_step_slot(q.worker-1,q.face);}catch(const std::bad_alloc&){threw=true;}bool injected=fail_after<0;fail_after=-1;if(threw){++rejects;probe->reservation_preflight_failed();CHECK(snap(probe.get())==cp&&!df_audit_logistics(probe.get()));probe->budget=20000;CHECK(probe->terrain_access_step_slot(q.worker-1,q.face));}CHECK(snap(probe.get())==expected&&!df_audit_logistics(probe.get()));if(!injected){finished=true;break;}}
  CHECK(finished&&rejects>0);std::cout<<"concurrent physical carve allocation rejections="<<rejects<<std::endl;return 0;
 }
 return 1;
}
