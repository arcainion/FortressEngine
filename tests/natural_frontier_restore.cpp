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
static bool sweep(const std::vector<uint8_t>& before,int at,const char* label){
 auto op=[&](DFWorld* a){a->budget=20000;return a->terrain_access_step(1,at);};auto ref=restore(before);if(!ref||!op(ref.get()))return false;auto expected=snap(ref.get());if(!restore(expected))return false;
 int rejects=0,absorbed=0;for(int k=0;k<8192;++k){auto t=restore(before);if(!t)return false;bool threw=false,ok=false;fail_after=k;try{ok=op(t.get());}catch(const std::bad_alloc&){threw=true;}bool injected=fail_after<0;fail_after=-1;if(threw){if(!injected||snap(t.get())!=before||df_audit_logistics(t.get())||!op(t.get())){std::cerr<<label<<" failure at allocation "<<k<<"\n";return false;}++rejects;}else{if(!ok)return false;if(injected)++absorbed;}if(snap(t.get())!=expected||df_audit_logistics(t.get())){std::cerr<<label<<" retry differs at allocation "<<k<<"\n";return false;}if(!injected){std::cout<<label<<" allocation rejections="<<rejects<<" absorbed="<<absorbed<<" unchanged checkpoint and retry PASS"<<std::endl;return rejects>0;}}
 return false;
}
int main(int argc,char** argv){
 CHECK(argc>=2&&argc<=4);bool mixed=argc>=3&&std::string(argv[2])=="mixed";std::string fault=argc==4?argv[3]:"";CHECK(fault.empty()||(mixed&&(fault=="publication"||fault=="horizontal"||fault=="vertical")));std::ifstream f(argv[1],std::ios::binary);std::vector<uint8_t> initial((std::istreambuf_iterator<char>(f)),{});auto w=restore(initial);CHECK(w&&w->naturalStairs.size()==14&&w->terrainAccessDig.wall<0&&!df_audit_logistics(w.get()));
 if(mixed){
  // Advance the unchanged scenario to the original project-selection boundary.
  int span=w->bridgePlans.begin()->first,z=w->pos(span)[2];
  for(int tick=0;tick<88;++tick){for(int x=1;x<=8;++x)for(int y=0;y<=1;++y)for(int zz=z-1;zz<=z;++zz){DFThermalTile t{};CHECK(!df_get_thermal_tile(w.get(),x,y,zz,&t));for(int k=0;k<30&&t.temperature>300;++k)CHECK(!df_remove_heat(w.get(),x,y,zz)&&!df_get_thermal_tile(w.get(),x,y,zz,&t));}CHECK(!df_step(w.get(),1));}
  CHECK(w->terrainAccessDig.wall<0&&w->naturalStairs.size()==14);
  int a=375;CHECK(!w->solid(a)&&w->walkable(a)&&!w->itemsByTile.count(a)&&!w->construction_owned(a)&&!w->structuralStockpiles.count(a));
  w->tiles[a].material=2;w->tiles[a].hardness=2;w->tiles.changed(a);w->topology_removed(a);w->structural_restart();
  auto hot=w->pos(471);for(int k=0;k<20&&w->temperature(471)<460;++k)CHECK(!df_add_heat(w.get(),hot[0],hot[1],hot[2]));
  std::cout<<"hot landing 471 temp="<<w->temperature(471)<<" wall temp="<<w->temperature(375)<<" natural375="<<w->natural_stair_candidate(375)<<std::endl;
  CHECK(!w->natural_stair_candidate(375));
  auto& d=w->dwarves[1];int origin=w->index(d.x,d.y,d.z);std::cout<<"mixed setup origin="<<origin<<" barrier="<<w->terrain_access_barrier(a)<<" candidate374="<<w->natural_stair_candidate(374)<<" connected376="<<w->connected(origin,376)<<std::endl;
  CHECK(w->terrain_access_barrier(a)&&w->natural_stair_candidate(374));
  // The starting worker is placed within its existing safe component before
  // journal recording; all subsequent excavation and movement are simulated.
  CHECK(w->connected(origin,376)&&w->salvage_open(376)&&w->hauling[1]<0);auto p=w->pos(376);d.x=p[0];d.y=p[1];d.z=p[2];
  initial=snap(w.get());w=restore(initial);CHECK(w&&snap(w.get())==initial&&!df_audit_logistics(w.get()));
 }
 CHECK(!df_journal_begin(w.get()));
 // Prepare two available bank approaches, and remove two unrelated stairs to
 // exercise the generalized goal policy below the historical 14-pair threshold.
 auto p=w->pos(303);std::cout<<"initial pile 303="<<w->structuralStockpiles.count(303)<<" free="<<w->freeStockpiles.count(303)<<std::endl;
 for(int i=0;i<(mixed?0:2);++i){int a=*w->naturalStairs.begin();p=w->pos(a);CHECK(!df_remove_stairs(w.get(),p[0],p[1],p[2]));}
 CHECK(w->naturalStairs.size()==(mixed?14:12)&&!df_enable_frontier_terrain_recovery(w.get())&&!df_enable_generalized_frontier_recovery(w.get()));
 DFCommand bad{w->s.tick,189,1,0,0};CHECK(!df_replay(initial.data(),initial.size(),&bad,1,w->s.tick));
 int span=w->bridgePlans.begin()->first,z=w->pos(span)[2];std::set<int> original;for(auto e:w->surfaceKits)if(w->items[e.second].uid<=7)original.insert(e.second);for(auto e:w->columnKits)if(w->items[e.second].uid<=7)original.insert(e.second);for(auto e:w->pendingInfrastructureRepair)if(w->items[e.second].uid<=7)original.insert(e.second);CHECK(original.size()==7);
 int first=-1,replacement=-1,lossTick=-1,restoreTick=-1,ascentTick=-1,horizontalTick=-1;bool lost=false,checkedMalformed=false,publicationSwept=false;std::set<int> swept;int elapsed=0;
 for(;elapsed<1400&&!w->clearance_span_complete(span,w->bridgePlans.at(span));++elapsed){
  for(int x=1;x<=8;++x)for(int y=0;y<=1;++y)for(int zz=z-1;zz<=z;++zz){DFThermalTile t{};CHECK(!df_get_thermal_tile(w.get(),x,y,zz,&t));for(int k=0;k<30&&t.temperature>300;++k)CHECK(!df_remove_heat(w.get(),x,y,zz)&&!df_get_thermal_tile(w.get(),x,y,zz,&t));}
  if(!mixed&&first<0&&w->freeStockpiles.count(303)){p=w->pos(303);CHECK(!df_remove_structural_stockpile(w.get(),p[0],p[1],p[2]));std::cout<<"pre-loss alternate approach cleared at "<<elapsed<<std::endl;}
  CHECK(!df_step(w.get(),1)&&!df_audit_logistics(w.get()));auto q=w->terrainAccessDig;auto d=w->dwarves[1];int at=w->index(d.x,d.y,d.z);
  if(q.wall>=0&&q.kit2==-1){if(first<0){first=q.wall;if(mixed){std::cout<<"mixed selected wall="<<q.wall<<" face="<<q.face<<" far="<<q.far<<" next="<<q.route[1]<<" up="<<q.upward<<std::endl;CHECK(q.route[1]>=0&&q.upward&&q.route[0]==375&&q.route[1]==374);std::cout<<"autonomous mixed frontier stages "<<q.route[0]<<","<<q.route[1]<<" upward mask "<<q.upward<<std::endl;}std::cout<<"first frontier "<<first<<" landing "<<q.far<<" tick "<<elapsed+1<<std::endl;}else if(lost&&replacement<0){replacement=q.wall;std::cout<<"replacement frontier "<<replacement<<" landing "<<q.far<<" tick "<<elapsed+1<<std::endl;}}
  if(!mixed&&first>=0&&!lost&&w->naturalStairs.count(first)){CHECK(w->terrainAccessDig.wall<0&&d.z<z);int foot=w->neighbors(first)[4],top=w->neighbors(first)[5];p=w->pos(foot);CHECK(w->solid(foot)&&!df_fluid_excavate(w.get(),p[0],p[1],p[2]));CHECK(!w->solid(foot)&&!w->naturalStairs.count(first)&&!w->tiles[first].stairs&&!w->tiles[top].stairs);lost=true;lossTick=elapsed+1;std::cout<<"actual footing removed "<<foot<<" invalidated pair "<<first<<"/"<<top<<" tick "<<lossTick<<std::endl;}
  if(mixed&&horizontalTick<0&&!w->solid(375)){horizontalTick=elapsed+1;std::cout<<"horizontal barrier physically removed "<<horizontalTick<<std::endl;}
  if(mixed&&restoreTick<0&&w->naturalStairs.count(374)){restoreTick=elapsed+1;std::cout<<"mixed stair carved "<<restoreTick<<std::endl;}
  if(replacement>=0&&restoreTick<0&&w->naturalStairs.count(replacement)){restoreTick=elapsed+1;std::cout<<"replacement carved "<<restoreTick<<std::endl;}
  if(restoreTick>=0&&ascentTick<0&&d.z==z){ascentTick=elapsed+1;std::cout<<"worker ascent "<<ascentTick<<std::endl;}
  auto cp=snap(w.get());auto r=restore(cp);CHECK(r&&snap(r.get())==cp&&!df_audit_logistics(w.get()));
  if(mixed&&q.wall>=0&&q.route[1]>=0&&q.kit2==-1&&!checkedMalformed){r->generalizedFrontierRecovery=false;CHECK(!restore(snap(r.get())));r->generalizedFrontierRecovery=true;r->terrainAccessDig.route[1]=q.route[0];CHECK(!restore(snap(r.get())));checkedMalformed=true;}
  if(fault=="publication"&&q.wall>=0&&q.route[1]>=0&&q.kit2==-1&&!publicationSwept){auto candidate=restore(cp);CHECK(candidate);candidate->terrainAccessDig={};while((candidate->s.tick+1)%10)++candidate->s.tick;CHECK(sweep(snap(candidate.get()),at,"mixed frontier publication"));publicationSwept=true;return 0;}
  if((fault=="horizontal"&&q.wall==375||fault=="vertical"&&q.wall==374)&&q.kit2==-1&&q.progress==9&&!swept.count(q.wall)){CHECK(at==q.face&&sweep(cp,at,q.wall==375?"mixed horizontal carve":"mixed vertical carve"));swept.insert(q.wall);return 0;}
 }
 std::cout<<"elapsed="<<elapsed<<" first="<<first<<" replacement="<<replacement<<" loss="<<lossTick<<" restoration="<<restoreTick<<" ascent="<<ascentTick<<" pairs="<<w->naturalStairs.size()<<" health="<<w->dwarves[1].health<<" complete="<<w->clearance_span_complete(span,w->bridgePlans.at(span))<<std::endl;
 CHECK(fault.empty());if(mixed)CHECK(checkedMalformed&&first==375&&horizontalTick>0&&restoreTick>horizontalTick&&ascentTick>=restoreTick&&!w->solid(375)&&w->naturalStairs.count(374)&&elapsed<1400&&w->dwarves[1].health);else CHECK(lost&&replacement>=0&&replacement!=first&&restoreTick>=0&&ascentTick>=0&&elapsed<1400&&w->dwarves[1].health);
 std::set<int> installed;for(auto e:w->surfaceKits)if(!w->destroyedSurfaces.count(e.first)&&original.count(e.second))installed.insert(e.second);for(auto e:w->columnKits)if(!w->destroyedColumns.count(e.first)&&original.count(e.second))installed.insert(e.second);CHECK(installed==original);for(int id:original)CHECK(w->items[id].state==4);
 auto expected=snap(w.get());std::vector<DFCommand> cmds(df_journal_count(w.get()));CHECK(df_journal_copy(w.get(),cmds.data(),cmds.size())==int(cmds.size()));World rp(df_replay(initial.data(),initial.size(),cmds.data(),cmds.size(),w->s.tick),df_destroy);CHECK(rp&&snap(rp.get())==expected);
 if(const char* prefix=std::getenv("FE_BRIDGE_FIXTURE")){auto write=[&](const char* ext,const std::vector<uint8_t>& b){std::ofstream out(std::string(prefix)+ext,std::ios::binary);out.write(reinterpret_cast<const char*>(b.data()),b.size());return bool(out);};Writer j;j.u(w->s.tick);j.u(uint32_t(cmds.size()));for(auto c:cmds)j.words(c);CHECK(write(".initial",initial)&&write(".expected",expected)&&write(".journal",j.b));}
 std::cout<<"all seven original materials, checkpoint and replay PASS\n";return 0;
}
