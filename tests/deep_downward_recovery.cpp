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
 CHECK(argc==2||argc==3);std::string mode=argc==3?argv[2]:"";bool four=mode=="four"||mode=="fourfault",dormant=mode=="dormant",publishfault=mode=="publishfault",fourfault=mode=="fourfault";CHECK(mode.empty()||four||dormant||publishfault);unsigned depth=four?4:3;auto w=restore(read(argv[1]));CHECK(w&&w->naturalStairs.size()==12&&w->terrainAccessDig.wall<0);
 CHECK(!df_enable_multistage_downward_recovery(w.get()));
 // Prepare a supported, isolated third-level ledge before journal recording.
 auto open=[&](int a){if(!w->solid(a))return true;if(w->installed_natural_footing(a)||w->construction_owned(a)||w->itemsByTile.count(a))return false;w->tiles[a].material=w->tiles[a].hardness=w->tiles[a].ore=0;w->tiles.changed(a);w->topology_added(a);return true;};
 int wall=w->index(5,7,1),far=w->index(5,6,1),upperNeighbour=w->index(6,7,2);CHECK(open(far)&&open(upperNeighbour));CHECK(w->solid(wall));w->tiles[wall].hardness=5;w->tiles.changed(wall);w->structural_restart();w->relocate_structural_item(4,far);
 auto d=w->dwarves[1];int at=w->index(d.x,d.y,d.z);std::cout<<"wall="<<wall<<" far="<<far<<" candidate="<<w->natural_stair_candidate(wall)<<" upper="<<w->walkable(w->neighbors(wall)[5])<<" far walkable="<<w->walkable(far)<<" connected="<<w->connected(at,far)<<std::endl;
 CHECK(w->natural_stair_candidate(wall)&&w->walkable(far)&&!w->connected(at,far)&&!df_audit_logistics(w.get()));
 // The original roofed endpoint is not a valid dry destination. With the
 // new mode active the pure-descent planner must reject it before publication.
 auto control=restore(snap(w.get()));CHECK(control);CHECK(!df_enable_saturated_horizontal_recovery(control.get())&&!df_enable_mixed_direction_recovery(control.get())&&!df_enable_pinned_goal_recovery(control.get())&&!df_enable_deep_descent_recovery(control.get()));
 CHECK(!control->demolition_face(far));control->budget=20000;int left=4096;CHECK(control->find_multistage_descent(1,at,left,3).wall<0);std::cout<<"roofed remote endpoint rejected PASS"<<std::endl;
 CHECK(open(w->neighbors(far)[5]));w->structural_restart();CHECK(w->demolition_face(far));
 if(four){
  // Controlled upper platform and independent access to the repair bank.
  // The pre-existing bidirectional stair is not counted as a natural carve.
  auto fill=[&](int x,int y){int a=w->index(x,y,4);if(w->solid(a))return true;if(w->itemsByTile.count(a)||w->construction_owned(a)||w->installed_natural_footing(a)||w->tiles[a].stairs)return false;auto p=w->pos(a);return !df_place_wall(w.get(),p[0],p[1],p[2]);};
  for(int y=2;y<=6;++y)CHECK(fill(0,y));for(int x=1;x<=3;++x)CHECK(fill(x,4));CHECK(fill(1,6));
  CHECK(!df_set_stairs(w.get(),1,1,4)&&!df_set_stairs(w.get(),1,1,5));
  CHECK(fill(1,2)); // support upper transit to the x=0 platform
  auto& worker=w->dwarves[1];worker.x=0;worker.y=5;worker.z=5;w->structural_index();w->structural_restart();at=w->index(worker.x,worker.y,worker.z);
  int first=w->index(1,6,4);std::cout<<"four origin "<<at<<" first="<<first<<" candidate="<<w->natural_stair_candidate(first,1)<<" origin-stage="<<w->connected(at,387)<<" origin-chain="<<w->connected(at,470)<<std::endl;
  CHECK(w->natural_stair_candidate(first,1)&&w->connected(at,387)&&!w->connected(at,470)&&w->walkable(at)&&!df_audit_logistics(w.get()));
 }
 auto initial=snap(w.get());w=restore(initial);CHECK(w&&snap(w.get())==initial);CHECK(df_enable_deep_descent_recovery(w.get())==-2);CHECK(!df_journal_begin(w.get())&&!df_enable_saturated_horizontal_recovery(w.get())&&!df_enable_mixed_direction_recovery(w.get())&&!df_enable_pinned_goal_recovery(w.get())&&!df_enable_deep_descent_recovery(w.get()));
 auto activation=restore(initial);CHECK(activation&&!df_enable_saturated_horizontal_recovery(activation.get())&&!df_enable_mixed_direction_recovery(activation.get())&&!df_enable_pinned_goal_recovery(activation.get())&&!df_journal_begin(activation.get()));auto beforeActivation=snap(activation.get());fail_after=0;int activationRc=df_enable_deep_descent_recovery(activation.get());fail_after=-1;CHECK(activationRc==-3&&snap(activation.get())==beforeActivation&&df_journal_count(activation.get())==0);CHECK(!df_enable_deep_descent_recovery(activation.get())&&df_journal_count(activation.get())==1);
 auto n=df_journal_count(w.get());CHECK(!df_enable_deep_descent_recovery(w.get())&&df_journal_count(w.get())==n);DFCommand bad{w->s.tick,197,1,0,0};CHECK(!df_replay(initial.data(),initial.size(),&bad,1,w->s.tick));
 w->budget=20000;left=4096;auto q=w->find_multistage_descent(1,at,left,3);std::cout<<"plan "<<q.wall<<","<<q.route[1]<<","<<q.route[2]<<","<<q.route[3]<<" far="<<q.far<<" left="<<left<<std::endl;CHECK(w->staged_descent(q)&&q.route[2]>=0&&((q.route[3]>=0)==four)&&q.kit1==4);
 // The full route must fit within the global physical 16-pair bound. Test
 // both the real candidate and an independent saturated physical checkpoint.
 CHECK(w->terrain_stair_capacity(q)&&w->naturalStairs.size()+depth<=16);
 std::string filename=argv[1];auto slash=filename.find_last_of("/\\");CHECK(slash!=std::string::npos);auto full=restore(read((filename.substr(0,slash+1)+"../../stage441/fixtures/capacity_resume.expected").c_str()));CHECK(full&&full->natural_stairs_valid()&&full->naturalStairs.size()==16);
 CHECK(!df_enable_frontier_terrain_recovery(full.get())&&!df_enable_generalized_frontier_recovery(full.get())&&!df_enable_geological_degradation(full.get())&&!df_enable_downward_terrain_recovery(full.get())&&!df_enable_capacity_aware_terrain_recovery(full.get())&&!df_enable_multistage_downward_recovery(full.get())&&!df_enable_saturated_horizontal_recovery(full.get())&&!df_enable_mixed_direction_recovery(full.get())&&!df_enable_pinned_goal_recovery(full.get())&&!df_enable_deep_descent_recovery(full.get()));
 for(unsigned count=16;count>=16-depth;--count){CHECK(full->naturalStairs.size()==count&&full->natural_stairs_valid());CHECK(full->terrain_stair_capacity(q)==(count+depth<=16));if(count==16-depth)break;auto p=full->pos(*full->naturalStairs.begin());CHECK(!df_remove_stairs(full.get(),p[0],p[1],p[2]));}
 std::cout<<"physical capacity threshold "<<16-depth<<" pairs PASS"<<std::endl;
 auto active=restore(snap(w.get()));CHECK(active);active->terrainAccessDig=q;active->pinnedTerrainKit=4;auto saved=snap(active.get());CHECK(restore(saved));active->terrainAccessDig.faces[2]=q.face;CHECK(!restore(snap(active.get())));active->terrainAccessDig=q;active->pinnedTerrainKit=-1;CHECK(!restore(snap(active.get())));
 if(publishfault){auto t=restore(snap(w.get()));CHECK(t);while((t->s.tick+1)%10)++t->s.tick;int rejects=sweep(snap(t.get()),at);CHECK(rejects>0);std::cout<<"deep publication allocation rejects="<<rejects<<std::endl;return 0;}
 auto pairs=w->naturalStairs;std::set<int> descents;bool published=false,heated=false,sawDormant=false,retried=false;int previous=at;for(int i=0;i<900;++i){CHECK(!df_step(w.get(),1)&&!df_audit_logistics(w.get())&&w->natural_stairs_valid());auto now=w->terrainAccessDig;auto d=w->dwarves[1];at=w->index(d.x,d.y,d.z);if(!published&&now.wall>=0){std::cout<<"actual plan "<<now.wall<<","<<now.route[1]<<","<<now.route[2]<<","<<now.route[3]<<" mask="<<now.upward<<" kit="<<now.kit1<<std::endl;CHECK(w->staged_descent(now)&&now.route[2]>=0&&((now.route[3]>=0)==four)&&now.kit1==4);published=true;std::cout<<"published "<<now.wall<<","<<now.route[1]<<","<<now.route[2]<<" tick="<<w->s.tick<<std::endl;}
 if(dormant&&published&&!heated&&now.wall>=0){auto p=w->pos(wall);while(w->temperature(wall)<600)CHECK(!df_add_heat(w.get(),p[0],p[1],p[2]));heated=true;std::cout<<"heated final barrier tick="<<w->s.tick<<std::endl;}
 if(dormant&&heated&&!sawDormant&&now.wall<0){CHECK(w->pinnedTerrainKit==4);auto cp=snap(w.get());auto r=restore(cp);CHECK(r&&r->pinnedTerrainKit==4&&r->terrainAccessDig.wall<0&&snap(r.get())==cp);sawDormant=true;std::cout<<"dormant pin tick="<<w->s.tick<<std::endl;auto p=w->pos(wall);while(w->temperature(wall)>300)CHECK(!df_remove_heat(w.get(),p[0],p[1],p[2]));}
 if(dormant&&sawDormant&&!retried&&now.wall>=0){CHECK(now.kit1==4&&w->pinnedTerrainKit==4);retried=true;std::cout<<"autonomous retry tick="<<w->s.tick<<std::endl;}
 if(at==w->neighbors(previous)[4]&&w->naturalStairs.count(at)&&!pairs.count(at)){CHECK(w->edge(previous,at,4));if(descents.insert(at).second)std::cout<<"physical descent "<<at<<" tick="<<w->s.tick<<std::endl;}
 CHECK(std::includes(w->naturalStairs.begin(),w->naturalStairs.end(),pairs.begin(),pairs.end()));auto cp=snap(w.get());auto r=restore(cp);CHECK(r&&snap(r.get())==cp);previous=at;if(fourfault&&now.wall==wall&&now.progress==9&&now.route[1]<0){CHECK(at==now.face);int rejects=sweep(cp,at);CHECK(rejects>0);std::cout<<"fourth carve allocation rejects="<<rejects<<std::endl;return 0;}if(published&&descents.size()==depth&&w->items[4].state==4){std::cout<<"installed tick="<<w->s.tick<<std::endl;break;}}
 CHECK((!dormant||(heated&&sawDormant&&retried))&&published&&descents.size()==depth&&w->items[4].state==4&&w->pinnedTerrainKit==-1&&w->naturalStairs.size()==pairs.size()+depth);auto expected=snap(w.get());std::vector<DFCommand> cmds(df_journal_count(w.get()));CHECK(df_journal_copy(w.get(),cmds.data(),cmds.size())==int(cmds.size()));World rp(df_replay(initial.data(),initial.size(),cmds.data(),cmds.size(),w->s.tick),df_destroy);CHECK(rp&&snap(rp.get())==expected);
 if(const char* prefix=std::getenv("FE_BRIDGE_FIXTURE")){auto write=[&](const char* ext,const std::vector<uint8_t>& b){std::ofstream out(std::string(prefix)+ext,std::ios::binary);out.write(reinterpret_cast<const char*>(b.data()),b.size());return bool(out);};Writer j;j.u(w->s.tick);j.u(uint32_t(cmds.size()));for(auto c:cmds)j.words(c);CHECK(write(".initial",initial)&&write(".expected",expected)&&write(".journal",j.b));}
 std::cout<<depth<<"-stage physical recovery and replay PASS\n";
}
