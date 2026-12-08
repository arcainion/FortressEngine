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
static int sweep(const std::vector<uint8_t>& before,int at){
 auto op=[&](DFWorld* a){a->budget=20000;return a->terrain_access_step(1,at);};auto ref=restore(before);if(!ref||!op(ref.get()))return -1;auto expected=snap(ref.get());if(!restore(expected))return -1;
 int rejects=0;for(int k=0;k<8192;++k){auto t=restore(before);if(!t)return -1;bool threw=false,ok=false;fail_after=k;try{ok=op(t.get());}catch(const std::bad_alloc&){threw=true;}bool injected=fail_after<0;fail_after=-1;if(threw){if(!injected||snap(t.get())!=before||df_audit_logistics(t.get())||!op(t.get()))return -1;++rejects;}else if(!ok)return -1;if(snap(t.get())!=expected||df_audit_logistics(t.get()))return -1;if(!injected)return rejects;}return -1;
}
int main(int argc,char**argv){
 CHECK(argc==2||argc==3);std::string mode=argc==3?argv[2]:"";CHECK(mode.empty()||mode=="publishfault"||mode=="carvefault"||mode=="two");auto w=restore(read(argv[1]));CHECK(w&&w->naturalStairs.size()==16&&w->natural_stairs_valid()&&w->bridge_disaster_pending()&&w->terrainAccessDig.wall<0&&!df_audit_logistics(w.get()));
 CHECK(df_enable_saturated_horizontal_recovery(w.get())==-2);
 CHECK(!df_enable_frontier_terrain_recovery(w.get())&&!df_enable_generalized_frontier_recovery(w.get())&&!df_enable_geological_degradation(w.get())&&!df_enable_downward_terrain_recovery(w.get())&&!df_enable_capacity_aware_terrain_recovery(w.get())&&!df_enable_multistage_downward_recovery(w.get()));
 std::set<int> originals;for(auto e:w->surfaceKits)if(w->items[e.second].uid<=7)originals.insert(e.second);for(auto e:w->columnKits)if(w->items[e.second].uid<=7)originals.insert(e.second);for(auto e:w->pendingInfrastructureRepair)if(w->items[e.second].uid<=7)originals.insert(e.second);CHECK(originals.size()==7);auto allInstalled=[&](){for(int id:originals)if(w->items[id].state!=4)return false;for(auto e:w->bridgePlans)if(!w->clearance_span_complete(e.first,e.second))return false;std::set<int> installed;for(auto e:w->surfaceKits)if(!w->destroyedSurfaces.count(e.first)&&originals.count(e.second))installed.insert(e.second);for(auto e:w->columnKits)if(!w->destroyedColumns.count(e.first)&&originals.count(e.second))installed.insert(e.second);return installed==originals;};auto pairs=w->naturalStairs;auto d=w->dwarves[1];int at=w->index(d.x,d.y,d.z);
 // Controlled fixture: a grounded bank-to-bank horizontal corridor, with one
 // natural barrier. No physical material identity or worker is moved.
 int y=6,wall=w->index(4,y,4),wall2=w->index(3,y,4);
 for(int x=3;x<=6;++x){int a=w->index(x,y,3),b=w->index(x,y,4);std::cout<<"setup "<<a<<" solid="<<w->solid(a)<<" owned="<<w->construction_owned(a)<<" items="<<w->itemsByTile.count(a)<<" pile="<<w->structuralStockpiles.count(a)<<" footing="<<w->installed_natural_footing(a)<<" stair="<<int(w->tiles[a].stairs)<<" upper solid="<<w->solid(b)<<std::endl;CHECK(!w->solid(a)&&!w->itemsByTile.count(a)&&!w->construction_owned(a)&&!w->structuralStockpiles.count(a)&&!w->installed_natural_footing(a)&&!w->tiles[a].stairs&&!w->solid(b)&&!w->tiles[b].stairs);
  w->tiles[a].material=2;w->tiles[a].hardness=2;w->tiles[a].ore=0;w->tiles.changed(a);w->topology_removed(a);w->tiles.changed(b);w->topology_added(b);
 }
 for(int a:{wall,wall2}){if(a==wall2&&mode!="two")continue;w->tiles[a].material=2;w->tiles[a].hardness=2;w->tiles[a].ore=0;w->tiles.changed(a);w->topology_removed(a);}w->structural_restart();
 CHECK(w->natural_stairs_valid()&&w->naturalStairs==pairs&&w->terrain_access_barrier(wall));
 for(auto e:w->surfaceKits){int st=w->frontier_repair_stage(e.second);std::cout<<"goal "<<e.second<<" stage="<<st<<" localStage="<<(st>=0&&w->connected(at,st))<<" localKit="<<w->connected(at,w->items[e.second].tile)<<"\n";}
 for(int x=2;x<=7;++x){int a=w->index(x,y,4);std::cout<<"corridor "<<a<<" walk="<<w->walkable(a)<<" local="<<w->connected(at,a)<<" safe="<<w->salvage_open(a)<<"\n";}
 auto initial=snap(w.get());w=restore(initial);CHECK(w&&snap(w.get())==initial&&!df_audit_logistics(w.get()));CHECK(!df_journal_begin(w.get())&&!df_enable_saturated_horizontal_recovery(w.get()));auto count=df_journal_count(w.get());CHECK(!df_enable_saturated_horizontal_recovery(w.get())&&df_journal_count(w.get())==count);DFCommand bad{w->s.tick,194,1,0,0};CHECK(!df_replay(initial.data(),initial.size(),&bad,1,w->s.tick));
 int remaining=4096;w->budget=20000;auto q=w->find_saturated_horizontal(1,at,remaining);std::cout<<"planned "<<q.wall<<" face="<<q.face<<" far="<<q.far<<" kit="<<q.kit1<<" remaining="<<remaining<<std::endl;CHECK(q.wall==wall&&q.kit2==-1&&q.upward==0&&(mode=="two"?q.route[1]==wall2:q.route[1]<0));int kit=q.kit1;std::vector<int> path;CHECK(w->terrain_access_live(q,at,remaining,path));
 if(mode=="publishfault"){auto t=restore(snap(w.get()));CHECK(t);while((t->s.tick+1)%10)++t->s.tick;int rejects=sweep(snap(t.get()),at);CHECK(rejects>0);std::cout<<"publication allocation rejects="<<rejects<<std::endl;return 0;}
 bool published=false,carved=false,crossed=false,crossedSecond=false,firstInstalled=false;int originalWall=wall;
 for(int i=0;i<1000;++i){CHECK(!df_step(w.get(),1)&&!df_audit_logistics(w.get())&&w->naturalStairs==pairs&&w->natural_stairs_valid());auto q=w->terrainAccessDig;auto d=w->dwarves[1];at=w->index(d.x,d.y,d.z);
  if(i%50==0)std::cout<<"tick "<<w->s.tick<<" at="<<at<<" health="<<d.health<<" activity="<<d.activity<<" task="<<w->tasks[1].target<<" haul="<<w->hauling[1]<<" delivery="<<w->deliveryKit<<" salvage="<<w->salvageProject.lower<<" q="<<q.wall<<" kitstate="<<w->items[kit].state<<std::endl;
  if(!published&&q.wall==wall){CHECK(q.kit1==kit&&q.kit2==-1&&!q.upward);published=true;std::cout<<"published "<<w->s.tick<<std::endl;}
  auto cp=snap(w.get());auto r=restore(cp);CHECK(r&&snap(r.get())==cp&&r->saturatedHorizontalRecovery);if(mode=="two"&&q.wall==wall2){CHECK(q.kit1==kit&&q.upward==0&&q.route[0]==wall2&&q.route[1]<0);}
  if(mode=="two"&&!crossedSecond&&!w->solid(wall2)&&at==wall2){crossedSecond=true;std::cout<<"second physical horizontal traversal "<<w->s.tick<<std::endl;}
  if(mode=="carvefault"&&q.wall==wall&&q.progress==9){CHECK(at==q.face);int rejects=sweep(cp,at);CHECK(rejects>0);std::cout<<"carve allocation rejects="<<rejects<<std::endl;return 0;}
  if(!carved&&!w->solid(wall)){carved=true;std::cout<<"carved "<<w->s.tick<<std::endl;}
  if(carved&&!crossed&&at==originalWall){crossed=true;std::cout<<"physical horizontal traversal "<<w->s.tick<<std::endl;}
  if(published&&carved&&crossed&&!firstInstalled&&w->items[kit].state==4){firstInstalled=true;std::cout<<"original kit "<<kit<<" installed "<<w->s.tick<<std::endl;}
  if(firstInstalled&&allInstalled()){std::cout<<"all seven originals installed "<<w->s.tick<<std::endl;break;}
 }
 CHECK((mode.empty()||mode=="two")&&published&&carved&&crossed&&(mode!="two"||crossedSecond)&&w->items[kit].state==4&&allInstalled()&&w->dwarves[1].health);
 auto expected=snap(w.get());std::vector<DFCommand> cmds(df_journal_count(w.get()));CHECK(df_journal_copy(w.get(),cmds.data(),cmds.size())==int(cmds.size()));World rp(df_replay(initial.data(),initial.size(),cmds.data(),cmds.size(),w->s.tick),df_destroy);CHECK(rp&&snap(rp.get())==expected);
 if(const char* prefix=std::getenv("FE_BRIDGE_FIXTURE")){auto write=[&](const char* ext,const std::vector<uint8_t>& b){std::ofstream out(std::string(prefix)+ext,std::ios::binary);out.write(reinterpret_cast<const char*>(b.data()),b.size());return bool(out);};Writer j;j.u(w->s.tick);j.u(uint32_t(cmds.size()));for(auto c:cmds)j.words(c);CHECK(write(".initial",initial)&&write(".expected",expected)&&write(".journal",j.b));}
 std::cout<<"full capacity original material and checkpoint replay PASS\n";
}
