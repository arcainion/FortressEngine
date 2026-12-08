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
 CHECK(argc==3||argc==4);std::string mode=argc==4?argv[3]:"";CHECK(mode.empty()||mode=="hazard"||mode=="afterhazard"||mode=="firstfault"||mode=="secondfault"||mode=="publishfault");auto base=read(argv[1]),journal=read(argv[2]);Reader jr{journal.data(),journal.size()};jr.u();auto n=jr.u();std::vector<DFCommand> commands;for(unsigned i=0;i<n;++i){DFCommand c; c.tick=jr.u();c.kind=jr.u();c.a=jr.u();c.b=jr.u();c.c=jr.u();if(c.tick<499)commands.push_back(c);}
 World w(df_replay(base.data(),base.size(),commands.data(),commands.size(),499),df_destroy);CHECK(w&&w->capacityAwareTerrainRecovery&&w->downward_project(w->terrainAccessDig));
 auto old=w->terrainAccessDig;CHECK(old.kit1==4);std::cout<<"initial project "<<old.wall<<" stage "<<w->frontier_repair_stage(old.kit1)<<" kit tile "<<w->items[old.kit1].tile<<" pairs "<<w->naturalStairs.size()<<'\n';
 CHECK(df_enable_multistage_downward_recovery(w.get())==-2);w->terrainAccessDig={};
 // Saturation control: use an independently retained physical 16-pair world.
 std::string filename=argv[1];auto slash=filename.find_last_of("/\\");CHECK(slash!=std::string::npos);auto full=restore(read((filename.substr(0,slash+1)+"../../stage441/fixtures/capacity_resume.expected").c_str()));CHECK(full&&full->natural_stairs_valid()&&full->naturalStairs.size()==16);
 CHECK(!df_enable_frontier_terrain_recovery(full.get())&&!df_enable_generalized_frontier_recovery(full.get())&&!df_enable_geological_degradation(full.get())&&!df_enable_downward_terrain_recovery(full.get())&&!df_enable_capacity_aware_terrain_recovery(full.get())&&!df_enable_multistage_downward_recovery(full.get()));
 for(unsigned size:{16u,15u}){CHECK(full->naturalStairs.size()==size&&full->natural_stairs_valid()&&!df_audit_logistics(full.get()));auto worker=full->dwarves[1];int left=4096;full->budget=20000;CHECK(full->find_multistage_descent(1,full->index(worker.x,worker.y,worker.z),left).wall<0&&left==4096);if(size==16){auto p=full->pos(*full->naturalStairs.begin());CHECK(!df_remove_stairs(full.get(),p[0],p[1],p[2]));}}
 std::cout<<"physical 16/16 and 15/16 reject two-stage search without budget use PASS"<<std::endl;

 // Controlled fixture preparation before recording: one original kit lies
 // on a deeper grounded ledge. Subsequent search and excavation are real.
 int far=w->index(5,7,2);CHECK(w->solid(far)&&!w->itemsByTile.count(far)&&!w->installed_natural_footing(far));
 w->tiles[far].material=w->tiles[far].hardness=w->tiles[far].ore=0;w->tiles.changed(far);w->topology_added(far);w->structural_restart();
 w->relocate_structural_item(old.kit1,far);
 w->tiles[280].hardness=5;w->tiles.changed(280);if(mode=="hazard"||mode=="afterhazard"){w->tiles[269].hardness=5;w->tiles.changed(269);}w->structural_restart();
 auto d=w->dwarves[1];int at=w->index(d.x,d.y,d.z);for(auto e:w->surfaceKits){int stage=w->frontier_repair_stage(e.second);if(stage>=0)std::cout<<"goal "<<e.second<<" tile="<<w->items[e.second].tile<<" stage="<<stage<<" local="<<w->connected(at,stage)<<"\n";}
 CHECK(w->walkable(far)&&w->salvage_open(far)&&!w->connected(at,far)&&!df_audit_logistics(w.get()));
 auto initial=snap(w.get());w=restore(initial);CHECK(w&&snap(w.get())==initial);CHECK(!df_journal_begin(w.get())&&!df_enable_multistage_downward_recovery(w.get()));auto count=df_journal_count(w.get());CHECK(!df_enable_multistage_downward_recovery(w.get())&&df_journal_count(w.get())==count);
 DFCommand bad{w->s.tick,193,1,0,0};CHECK(!df_replay(initial.data(),initial.size(),&bad,1,w->s.tick));
 w->budget=20000;int remaining=4096;auto q=w->find_multistage_descent(1,at,remaining);std::cout<<"planned "<<q.wall<<" face "<<q.face<<" next "<<q.route[1]<<" nextface "<<q.faces[1]<<" far "<<q.far<<" kit "<<q.kit1<<" remaining "<<remaining<<std::endl;
 CHECK(q.wall>=0&&q.route[1]>=0&&q.kit1==old.kit1&&w->staged_descent(q));std::vector<int> path;remaining=4096;w->budget=20000;CHECK(w->terrain_access_live(q,at,remaining,path));
 // Verify the complete reserved footprint and malformed record rejection.
 auto control=restore(snap(w.get()));CHECK(control);control->terrainAccessDig=q;auto active=snap(control.get());CHECK(restore(active));CHECK(control->terrain_footprint_reserved(q.route[1])&&control->terrain_footprint_reserved(q.faces[1]));control->terrainAccessDig.faces[1]=q.face;CHECK(!restore(snap(control.get())));control->terrainAccessDig=q;control->multistageDownwardRecovery=false;CHECK(!restore(snap(control.get())));
 if(mode=="publishfault"){auto t=restore(snap(w.get()));CHECK(t);while((t->s.tick+1)%10)++t->s.tick;int rejects=sweep(snap(t.get()),at);CHECK(rejects>0);std::cout<<"publication allocation rejects="<<rejects<<std::endl;return 0;}
 int first=-1,second=-1,previous=at;bool published=false,heated=false,replanned=false;std::set<int> descents;std::set<int> pairs=w->naturalStairs;
 for(int t=0;t<500;++t){CHECK(!df_step(w.get(),1)&&!df_audit_logistics(w.get()));auto now=w->terrainAccessDig;auto d=w->dwarves[1];at=w->index(d.x,d.y,d.z);if(w->staged_descent(now)&&!published){published=true;first=now.wall;second=now.route[1];std::cout<<"published "<<first<<","<<second<<" tick="<<w->s.tick<<std::endl;
   if(mode=="hazard"){auto p=w->pos(second);while(w->temperature(second)<500)CHECK(!df_add_heat(w.get(),p[0],p[1],p[2]));heated=true;std::cout<<"heated pending lower barrier "<<second<<std::endl;}
  }
  if(heated&&!replanned&&w->staged_descent(now)&&now.route[1]>=0&&now.route[1]!=second){second=now.route[1];first=now.wall;replanned=true;std::cout<<"alternative descent "<<first<<","<<second<<" tick="<<w->s.tick<<std::endl;}
  if(at==w->neighbors(previous)[4]&&w->naturalStairs.count(at)&&!pairs.count(at)){CHECK(w->edge(previous,at,4));descents.insert(at);std::cout<<"physical descent "<<at<<" tick="<<w->s.tick<<std::endl;
   if(mode=="afterhazard"&&!heated&&at==first){CHECK(now.wall==second&&now.kit1==old.kit1);auto p=w->pos(second);while(w->temperature(second)<500)CHECK(!df_add_heat(w.get(),p[0],p[1],p[2]));heated=true;std::cout<<"heated lower barrier after first physical descent "<<second<<" tick="<<w->s.tick<<std::endl;}
  }
  if(mode=="afterhazard"&&heated&&!replanned&&now.wall>=0&&now.wall!=second){CHECK(now.kit1==old.kit1&&now.kit2==-1);second=now.wall;replanned=true;std::cout<<"replacement after first descent "<<second<<" tick="<<w->s.tick<<std::endl;}
  auto cp=snap(w.get());auto r=restore(cp);CHECK(r&&snap(r.get())==cp);previous=at;
  if(now.progress==9&&w->staged_descent(now)&&((mode=="firstfault"&&now.route[1]>=0)||(mode=="secondfault"&&now.route[1]<0))){CHECK(at==now.face);int rejects=sweep(cp,at);CHECK(rejects>0);std::cout<<mode<<" allocation rejects="<<rejects<<std::endl;return 0;}
  if(published&&w->naturalStairs.count(first)&&w->naturalStairs.count(second)&&descents.size()>=2&&w->items[old.kit1].state==4){std::cout<<"original kit installed tick="<<w->s.tick<<std::endl;break;}
 }
 CHECK(((mode!="hazard"&&mode!="afterhazard")||replanned)&&published&&first>=0&&second>=0&&w->naturalStairs.count(first)&&w->naturalStairs.count(second)&&descents.size()>=2&&w->items[old.kit1].state==4);
 auto expected=snap(w.get());std::vector<DFCommand> cmds(df_journal_count(w.get()));CHECK(df_journal_copy(w.get(),cmds.data(),cmds.size())==int(cmds.size()));World rp(df_replay(initial.data(),initial.size(),cmds.data(),cmds.size(),w->s.tick),df_destroy);CHECK(rp&&snap(rp.get())==expected);
 if(const char* prefix=std::getenv("FE_BRIDGE_FIXTURE")){auto write=[&](const char* ext,const std::vector<uint8_t>& b){std::ofstream out(std::string(prefix)+ext,std::ios::binary);out.write(reinterpret_cast<const char*>(b.data()),b.size());return bool(out);};Writer j;j.u(w->s.tick);j.u(uint32_t(cmds.size()));for(auto c:cmds)j.words(c);CHECK(write(".initial",initial)&&write(".expected",expected)&&write(".journal",j.b));}
 std::cout<<"two-stage descent, original kit, persistence and replay PASS\n";
}
