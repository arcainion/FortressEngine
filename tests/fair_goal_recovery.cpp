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
static int origin(DFWorld* w){auto d=w->dwarves[1];return w->index(d.x,d.y,d.z);}
static bool enable(DFWorld* w){return !df_enable_saturated_horizontal_recovery(w)&&!df_enable_mixed_direction_recovery(w)&&!df_enable_pinned_goal_recovery(w)&&!df_enable_deep_descent_recovery(w);}
static bool replay(DFWorld* w,const std::vector<uint8_t>& initial){auto expected=snap(w);std::vector<DFCommand> cmds(df_journal_count(w));if(df_journal_copy(w,cmds.data(),cmds.size())!=int(cmds.size()))return false;World rp(df_replay(initial.data(),initial.size(),cmds.data(),cmds.size(),w->s.tick),df_destroy);if(!rp||snap(rp.get())!=expected)return false;if(const char* prefix=std::getenv("FE_BRIDGE_FIXTURE")){auto write=[&](const char* ext,const std::vector<uint8_t>& b){std::ofstream out(std::string(prefix)+ext,std::ios::binary);out.write(reinterpret_cast<const char*>(b.data()),b.size());return bool(out);};Writer j;j.u(w->s.tick);j.u(uint32_t(cmds.size()));for(auto c:cmds)j.words(c);return write(".initial",initial)&&write(".expected",expected)&&write(".journal",j.b);}return true;}
static bool heat(DFWorld* w,int a,int target){auto p=w->pos(a);while(w->temperature(a)<target)if(df_add_heat(w,p[0],p[1],p[2]))return false;return true;}
static bool cool(DFWorld* w,int a,int target){auto p=w->pos(a);while(w->temperature(a)>target)if(df_remove_heat(w,p[0],p[1],p[2]))return false;return true;}
int main(int argc,char**argv){CHECK(argc==2||argc==3);std::string mode=argc==3?argv[2]:"";auto w=restore(read(argv[1]));CHECK(w&&w->naturalStairs.size()==12&&w->terrainAccessDig.wall<0);
 if(mode=="competition"||mode=="replacement"){
  // Before recording, expose the opposite-bank repair frontage and build
  // an independent supported bank connection outside the damaged span.
  bool connectedBanks=false;for(int y=1;y<=5&&!connectedBanks;++y){auto candidate=restore(snap(w.get()));CHECK(candidate);bool ok=true;for(int x=2;x<=7;++x){int a=candidate->index(x,y,3);if(!candidate->solid(a)){auto p=candidate->pos(a);int rc=df_place_wall(candidate.get(),p[0],p[1],p[2]);if(rc){std::cout<<"rejected support "<<a<<" rc="<<rc<<" items="<<candidate->itemsByTile.count(a)<<" stairs="<<candidate->tiles[a].stairs<<std::endl;ok=false;break;}}}if(ok&&candidate->connected(origin(candidate.get()),391)){w=std::move(candidate);connectedBanks=true;std::cout<<"connected banks row="<<y<<std::endl;}}CHECK(connectedBanks);
  int old=389,stage=391;CHECK(w->construction_target(old)==390&&w->bridge_bank(stage)&&!w->structuralStockpiles.count(stage)&&!w->itemsByTile.count(old));
  w->free_destination_insert(stage);w->free_destination_erase(old);auto stock=w->structuralStockpiles.extract(old);stock.value()=stage;w->structuralStockpiles.insert(std::move(stock));auto job=w->structuralWorkshops.extract(old);job.key()=stage;w->structuralWorkshops.insert(std::move(job));auto mapping=w->constructionTargets.extract(old);mapping.key()=stage;w->constructionTargets.insert(std::move(mapping));w->pending_membership_changed(old);w->pending_membership_changed(stage);w->destinationIndexValid=false;w->structural_restart();
  auto cp=snap(w.get());w=restore(cp);CHECK(w&&snap(w.get())==cp&&!df_audit_logistics(w.get()));CHECK(enable(w.get()));
  int at=origin(w.get());for(int id:{4,5}){auto c=restore(snap(w.get()));c->pinnedTerrainKit=id;c->budget=20000;int left=4096;auto q=c->find_terrain_access(1,at,left);std::cout<<"competition id="<<id<<" stage="<<c->frontier_repair_stage(id)<<" stage local="<<c->connected(at,c->frontier_repair_stage(id))<<" item="<<c->items[id].tile<<" route="<<q.wall<<" remaining="<<left<<std::endl;CHECK(q.wall>=0&&q.kit1==id&&q.kit2==-1);}
  // Restart with the recorded baseline (activation above was a search control).
  w=restore(cp);CHECK(w);auto initial=snap(w.get());CHECK(!df_journal_begin(w.get())&&enable(w.get())&&!df_enable_fair_goal_recovery(w.get()));
  if(mode=="replacement"){
   bool published=false,replaced=false,proof=false;int first=-1;
   for(int i=0;i<800;++i){CHECK(!df_step(w.get(),1)&&!df_audit_logistics(w.get()));auto q=w->terrainAccessDig;int at=origin(w.get());
    if(!published&&q.wall>=0){CHECK(q.kit1==4);first=q.wall;published=true;CHECK(heat(w.get(),first,600));
     auto c=restore(snap(w.get()));CHECK(c);c->terrainAccessDig={};for(int id:{4,5}){c->pinnedTerrainKit=id;c->budget=20000;int left=4096;auto alt=c->find_terrain_access(1,at,left);std::cout<<"replacement control id="<<id<<" wall="<<alt.wall<<" tick="<<w->s.tick<<std::endl;CHECK(alt.wall>=0&&alt.kit1==id&&alt.wall!=first);}proof=true;
    }
    if(published&&!replaced&&q.wall>=0&&q.wall!=first){CHECK(q.kit1==4&&w->pinnedTerrainKit==4&&w->deferredTerrainKit==-1);replaced=true;std::cout<<"pinned replacement wall="<<q.wall<<" tick="<<w->s.tick<<std::endl;}
    auto cp2=snap(w.get());auto t=restore(cp2);CHECK(t&&snap(t.get())==cp2);
    if(replaced&&w->items[4].state==4){std::cout<<"pinned original installed tick="<<w->s.tick<<std::endl;break;}
   }
   CHECK(published&&proof&&replaced&&w->items[4].state==4&&replay(w.get(),initial));std::cout<<"competing viable alternate route preserves active goal PASS\n";return 0;
  }
  bool published=false,deferred=false,competitor=false,installed=false,proof=false;int blocked=w->items[4].tile;int firstRoute=-1;uint32_t deferTick=0;
  for(int i=0;i<1000;++i){CHECK(!df_step(w.get(),1)&&!df_audit_logistics(w.get())&&w->natural_stairs_valid());auto q=w->terrainAccessDig;int at=origin(w.get());
   if(!published&&q.wall>=0){std::cout<<"initial competition goal="<<q.kit1<<" wall="<<q.wall<<" tick="<<w->s.tick<<std::endl;CHECK(q.kit1==4&&w->pinnedTerrainKit==4);firstRoute=q.wall;published=true;}
   if(published&&!installed){CHECK(heat(w.get(),blocked,600));}
   if(published&&!deferred&&w->terrainAccessDig.wall<0){CHECK(w->pinnedTerrainKit==4||w->deferredTerrainKit==4);if(!proof&&w->pinnedTerrainKit==4&&w->terrainGoalMisses==1){proof=true;auto c=restore(snap(w.get()));CHECK(c);c->pinnedTerrainKit=5;c->terrainGoalMisses=0;c->budget=20000;int left=4096;auto alt=c->find_terrain_access(1,at,left);std::cout<<"post-hazard competing route="<<alt.wall<<" tick="<<w->s.tick<<std::endl;CHECK(alt.wall>=0&&alt.kit1==5);}}
   if(!deferred&&w->deferredTerrainKit==4){CHECK(w->pinnedTerrainKit==-1&&w->deferredTerrainSearches==6);deferred=true;deferTick=w->s.tick;std::cout<<"competition deferred tick="<<deferTick<<std::endl;}
   if(deferred&&!competitor&&q.wall>=0){std::cout<<"competition published goal="<<q.kit1<<" wall="<<q.wall<<" tick="<<w->s.tick<<std::endl;CHECK(q.kit1==5&&w->pinnedTerrainKit==5&&w->deferredTerrainKit==4&&q.wall!=firstRoute);competitor=true;}
   if(competitor&&!installed&&w->items[5].state==4){CHECK(w->items[4].state!=4&&w->deferredTerrainKit==4&&w->pinnedTerrainKit==-1);installed=true;std::cout<<"competing original installed tick="<<w->s.tick<<std::endl;CHECK(cool(w.get(),blocked,300));}
   auto cp2=snap(w.get());auto t=restore(cp2);CHECK(t&&snap(t.get())==cp2);
   if(installed&&w->items[4].state==4){CHECK(w->deferredTerrainKit==-1&&w->pinnedTerrainKit==-1);std::cout<<"original deferred goal installed tick="<<w->s.tick<<std::endl;break;}
  }
  CHECK(published&&deferred&&competitor&&installed&&proof&&w->items[5].state==4&&w->items[4].state==4&&replay(w.get(),initial));std::cout<<"competing original repair fairness and replay PASS\n";return 0;
 }
 CHECK(df_enable_fair_goal_recovery(w.get())==-2);auto initial=snap(w.get());CHECK(!df_journal_begin(w.get())&&enable(w.get()));auto before=snap(w.get());int n=df_journal_count(w.get());fail_after=0;int rc=df_enable_fair_goal_recovery(w.get());fail_after=-1;CHECK(rc==-3&&snap(w.get())==before&&df_journal_count(w.get())==n);CHECK(!df_enable_fair_goal_recovery(w.get())&&df_journal_count(w.get())==n+1);CHECK(!df_enable_fair_goal_recovery(w.get())&&df_journal_count(w.get())==n+1);DFCommand bad{w->s.tick,198,1,0,0};CHECK(!df_replay(before.data(),before.size(),&bad,1,w->s.tick));
 CHECK(mode.empty()||mode=="fault");bool published=false,deferred=false,expired=false,retried=false;int wall=w->index(5,7,1);unsigned previousMiss=0;uint32_t deferredTick=0;
 for(int i=0;i<900;++i){
  if(mode=="fault"&&w->terrainGoalMisses==2&&(w->s.tick+2)%10==0){
   auto base=restore(snap(w.get()));CHECK(base);++base->s.tick;auto cp=snap(base.get());int at=origin(base.get());auto op=[&](DFWorld* a){a->budget=20000;return a->terrain_access_step(1,at);};CHECK(!op(base.get())&&base->deferredTerrainKit==4&&base->pinnedTerrainKit==-1);auto expected=snap(base.get());CHECK(restore(expected));int rejects=0;bool complete=false;
   for(int k=0;k<8192;++k){auto t=restore(cp);CHECK(t);bool threw=false,ok=false;fail_after=k;try{ok=op(t.get());}catch(const std::bad_alloc&){threw=true;}bool injected=fail_after<0;fail_after=-1;if(threw){CHECK(injected&&snap(t.get())==cp&&!df_audit_logistics(t.get())&&!op(t.get()));++rejects;}else CHECK(!ok);CHECK(snap(t.get())==expected&&!df_audit_logistics(t.get()));if(!injected){complete=true;break;}}
   CHECK(complete&&rejects>0);std::cout<<"deferral preflight allocation rejections="<<rejects<<std::endl;return 0;
  }
  CHECK(!df_step(w.get(),1)&&!df_audit_logistics(w.get())&&w->natural_stairs_valid());auto q=w->terrainAccessDig;
  if(!published&&q.wall>=0){CHECK(q.kit1==4&&q.route[2]==wall&&w->pinnedTerrainKit==4);published=true;std::cout<<"published tick="<<w->s.tick<<std::endl;}
  if(published&&!deferred){CHECK(heat(w.get(),wall,600));if(w->terrainGoalMisses!=previousMiss){std::cout<<"miss "<<w->terrainGoalMisses<<" tick="<<w->s.tick<<std::endl;previousMiss=w->terrainGoalMisses;}}
  if(!deferred&&w->deferredTerrainKit>=0){CHECK(w->deferredTerrainKit==4&&w->pinnedTerrainKit==-1&&q.wall<0&&w->deferredTerrainSearches==6);deferred=true;deferredTick=w->s.tick;std::cout<<"deferred tick="<<deferredTick<<std::endl;
   auto cp=snap(w.get());auto t=restore(cp);CHECK(t&&snap(t.get())==cp);t->deferredTerrainSearches=7;CHECK(!restore(snap(t.get())));t->deferredTerrainSearches=6;t->pinnedTerrainKit=4;CHECK(!restore(snap(t.get())));t->pinnedTerrainKit=-1;t->terrainGoalMisses=1;CHECK(!restore(snap(t.get())));t->terrainGoalMisses=0;t->deferredTerrainKit=INT_MAX;CHECK(!restore(snap(t.get())));
   t=restore(cp);CHECK(t&&df_journal_begin(t.get())==0);fail_after=0;rc=df_cancel_terrain_access_project(t.get());fail_after=-1;CHECK(rc==-3&&snap(t.get())==cp&&df_journal_count(t.get())==0);CHECK(!df_cancel_terrain_access_project(t.get())&&t->deferredTerrainKit==-1&&t->pinnedTerrainKit==-1&&!t->deferredTerrainSearches&&df_journal_count(t.get())==1);
   CHECK(cool(w.get(),wall,300));
  }
  if(deferred&&!expired){CHECK(w->pinnedTerrainKit==-1&&q.wall<0&&w->deferredTerrainKit==4);if(!w->deferredTerrainSearches){expired=true;std::cout<<"deferred cooldown exhausted tick="<<w->s.tick<<std::endl;}}
  if(expired&&!retried&&q.wall>=0){CHECK(q.kit1==4&&w->pinnedTerrainKit==4&&w->deferredTerrainKit==-1);retried=true;std::cout<<"retried tick="<<w->s.tick<<std::endl;}
  auto cp=snap(w.get());auto t=restore(cp);CHECK(t&&snap(t.get())==cp);if(retried&&w->items[4].state==4){CHECK(w->pinnedTerrainKit==-1&&w->deferredTerrainKit==-1);std::cout<<"installed tick="<<w->s.tick<<std::endl;break;}
 }
 CHECK(mode.empty()&&published&&deferred&&expired&&retried&&w->items[4].state==4&&replay(w.get(),initial));std::cout<<"fair deferral, retry, physical installation, replay PASS\n";
}
