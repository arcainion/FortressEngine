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
int main(int argc,char** argv){
 CHECK(argc==2||argc==3);std::string mode=argc==3?argv[2]:"";CHECK(mode.empty()||mode=="three"||mode=="thirdfault"||mode=="publishfault"||mode=="firstfault"||mode=="secondfault");auto w=restore(read(argv[1]));CHECK(w&&w->capacityAwareTerrainRecovery&&w->terrainAccessDig.wall<0&&w->naturalStairs.size()==12);
 CHECK(df_enable_mixed_direction_recovery(w.get())==-2);CHECK(!df_enable_multistage_downward_recovery(w.get())&&!df_enable_saturated_horizontal_recovery(w.get()));
 int kit=4,far=w->index(4,7,3),wall=w->index(3,7,3),block=w->index(4,6,3),roof=w->index(3,7,4);
 CHECK(!w->solid(far)&&!w->solid(wall)&&!w->solid(block)&&!w->solid(roof));
 for(int a:{wall,block}){CHECK(!w->construction_owned(a)&&!w->itemsByTile.count(a)&&!w->installed_natural_footing(a)&&!w->tiles[a].stairs);w->tiles[a].material=2;w->tiles[a].hardness=a==wall?2:9;w->tiles[a].ore=0;w->tiles.changed(a);w->topology_removed(a);int top=w->neighbors(a)[5];if(top>=0){w->tiles.changed(top);w->topology_added(top);}}
 bool three=mode=="three"||mode=="thirdfault";
 if(three){
  // One further independently supported upward pair, with an isolated upper landing.
  int support=w->index(5,6,3),goal=w->neighbors(support)[5];CHECK(!w->solid(support)&&!w->solid(goal)&&!w->itemsByTile.count(support)&&!w->construction_owned(support)&&!w->installed_natural_footing(support));
  w->tiles[block].hardness=2;w->tiles.changed(block);w->tiles[support].material=2;w->tiles[support].hardness=9;w->tiles[support].ore=0;w->tiles.changed(support);w->topology_removed(support);w->tiles.changed(goal);w->topology_added(goal);far=goal;
  w->relocate_structural_item(5,far);w->relocate_structural_item(6,far);
 }
 w->structural_restart();w->relocate_structural_item(kit,far);
 std::cout<<"prepared wall "<<wall<<" barrier "<<w->terrain_access_barrier(wall)<<" down "<<w->natural_stair_candidate(374,1)<<" far "<<far<<std::endl;
 auto d=w->dwarves[1];int at=w->index(d.x,d.y,d.z);CHECK(w->walkable(far)&&w->salvage_open(far)&&!w->connected(at,far)&&!df_audit_logistics(w.get()));
 auto initial=snap(w.get());w=restore(initial);CHECK(w&&snap(w.get())==initial);CHECK(!df_journal_begin(w.get())&&!df_enable_mixed_direction_recovery(w.get()));auto count=df_journal_count(w.get());CHECK(!df_enable_mixed_direction_recovery(w.get())&&df_journal_count(w.get())==count);
 DFCommand bad{w->s.tick,195,1,0,0};CHECK(!df_replay(initial.data(),initial.size(),&bad,1,w->s.tick));
 w->budget=20000;int remaining=4096;auto q=w->find_mixed_terrain(1,at,remaining);std::cout<<"plan "<<q.wall<<" face "<<q.face<<" next "<<q.route[1]<<" face "<<q.faces[1]<<" far "<<q.far<<" kit "<<q.kit1<<" mask "<<q.upward<<" remaining "<<remaining<<std::endl;
 CHECK(q.wall>=0&&w->mixed_project(q)&&q.route[1]>=0);CHECK(q.kit1==kit);if(three)CHECK(q.route[2]>=0&&(q.upward&15u));std::vector<int> path;remaining=4096;w->budget=20000;CHECK(w->terrain_access_live(q,at,remaining,path));
 // Independent physically saturated checkpoint. Only the capacity predicate
 // is tested with q from the mixed fixture; no foreign geometry is published.
 if(three){std::string filename=argv[1];auto slash=filename.find_last_of("/\\");CHECK(slash!=std::string::npos);auto full=restore(read((filename.substr(0,slash+1)+"../../stage441/fixtures/capacity_resume.expected").c_str()));CHECK(full&&full->natural_stairs_valid()&&full->naturalStairs.size()==16);
  CHECK(!df_enable_frontier_terrain_recovery(full.get())&&!df_enable_generalized_frontier_recovery(full.get())&&!df_enable_geological_degradation(full.get())&&!df_enable_downward_terrain_recovery(full.get())&&!df_enable_capacity_aware_terrain_recovery(full.get())&&!df_enable_multistage_downward_recovery(full.get())&&!df_enable_saturated_horizontal_recovery(full.get())&&!df_enable_mixed_direction_recovery(full.get()));
  auto worker=full->dwarves[1];int left=4096;full->budget=20000;CHECK(!full->terrain_stair_capacity(q)&&full->find_mixed_terrain(1,full->index(worker.x,worker.y,worker.z),left).wall<0&&left==4096);
  auto point=full->pos(*full->naturalStairs.begin());CHECK(!df_remove_stairs(full.get(),point[0],point[1],point[2])&&full->naturalStairs.size()==15&&full->natural_stairs_valid()&&!full->terrain_stair_capacity(q));auto one=q;one.upward&=~4u;CHECK(full->terrain_stair_capacity(one));CHECK(!df_audit_logistics(full.get()));std::cout<<"physical 16/16 and 15/16 mixed vertical capacity predicate PASS"<<std::endl;
 }
 auto control=restore(snap(w.get()));CHECK(control);control->terrainAccessDig=q;auto active=snap(control.get());CHECK(restore(active));CHECK(control->terrain_footprint_reserved(q.route[1])&&control->terrain_footprint_reserved(q.faces[1]));control->terrainAccessDig.upward|=1u|32u;CHECK(!restore(snap(control.get())));control->terrainAccessDig=q;control->terrainAccessDig.upward|=256u;CHECK(!restore(snap(control.get())));control->terrainAccessDig=q;control->terrainAccessDig.upward|=16u;CHECK(!restore(snap(control.get())));control->terrainAccessDig=q;control->mixedDirectionRecovery=false;CHECK(!restore(snap(control.get())));
 if(mode=="publishfault"){auto t=restore(snap(w.get()));CHECK(t);while((t->s.tick+1)%10)++t->s.tick;int rejects=sweep(snap(t.get()),at);CHECK(rejects>0);std::cout<<"publication allocation rejects="<<rejects<<std::endl;return 0;}
 bool published=false;int previous=at;std::set<int> descents,horizontals,ascents;std::set<int> pairs=w->naturalStairs;std::vector<int> walls;uint32_t mask=0;
 for(int t=0;t<500;++t){CHECK(!df_step(w.get(),1)&&!df_audit_logistics(w.get())&&w->natural_stairs_valid());auto now=w->terrainAccessDig;auto d=w->dwarves[1];at=w->index(d.x,d.y,d.z);
  if(w->mixed_project(now)&&!published){published=true;CHECK(now.kit1==kit);mask=now.upward;for(int a:now.route)if(a>=0)walls.push_back(a);std::cout<<"published "<<now.wall<<","<<now.route[1]<<" mask="<<mask<<" tick="<<w->s.tick<<std::endl;}
  if(at==w->neighbors(previous)[4]&&w->naturalStairs.count(at)&&!pairs.count(at)){CHECK(w->edge(previous,at,4));descents.insert(at);std::cout<<"physical descent "<<at<<" tick="<<w->s.tick<<std::endl;}
  if(at==w->neighbors(previous)[5]&&w->naturalStairs.count(previous)&&!pairs.count(previous)){CHECK(w->edge(previous,at,5));if(ascents.insert(previous).second)std::cout<<"physical ascent "<<at<<" tick="<<w->s.tick<<std::endl;}
  CHECK(std::includes(w->naturalStairs.begin(),w->naturalStairs.end(),pairs.begin(),pairs.end()));if(w->mixed_project(now))CHECK(w->terrain_stair_capacity(now));
  if(published)for(unsigned j=0;j<walls.size();++j)if(!(mask&(1u<<j))&&!(mask&(32u<<j))&&at==walls[j]&&!w->solid(at)&&horizontals.insert(at).second)std::cout<<"physical horizontal "<<at<<" tick="<<w->s.tick<<std::endl;
  auto cp=snap(w.get());auto r=restore(cp);CHECK(r&&snap(r.get())==cp&&r->mixedDirectionRecovery);previous=at;
  if(now.progress==9&&w->mixed_project(now)&&((mode=="firstfault"&&now.route[1]>=0)||(mode=="secondfault"&&now.route[1]<0)||(mode=="thirdfault"&&now.route[1]<0&&(now.upward&1u)))){CHECK(at==now.face);int rejects=sweep(cp,at);CHECK(rejects>0);std::cout<<mode<<" allocation rejects="<<rejects<<std::endl;return 0;}
  if(published&&!descents.empty()&&!horizontals.empty()&&(!three||!ascents.empty())&&w->items[kit].state==4){std::cout<<"original kit installed tick="<<w->s.tick<<std::endl;break;}
 }
 CHECK(published&&!descents.empty()&&!horizontals.empty()&&(!three||!ascents.empty())&&w->items[kit].state==4&&w->naturalStairs.size()==pairs.size()+(three?2:1));
 auto expected=snap(w.get());std::vector<DFCommand> cmds(df_journal_count(w.get()));CHECK(df_journal_copy(w.get(),cmds.data(),cmds.size())==int(cmds.size()));World rp(df_replay(initial.data(),initial.size(),cmds.data(),cmds.size(),w->s.tick),df_destroy);CHECK(rp&&snap(rp.get())==expected);
 if(const char* prefix=std::getenv("FE_BRIDGE_FIXTURE")){auto write=[&](const char* ext,const std::vector<uint8_t>& b){std::ofstream out(std::string(prefix)+ext,std::ios::binary);out.write(reinterpret_cast<const char*>(b.data()),b.size());return bool(out);};Writer j;j.u(w->s.tick);j.u(uint32_t(cmds.size()));for(auto c:cmds)j.words(c);CHECK(write(".initial",initial)&&write(".expected",expected)&&write(".journal",j.b));}
 std::cout<<"mixed physical descent/horizontal original kit, persistence and replay PASS\n";
}
