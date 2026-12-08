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
static int fault_replacement(const std::vector<uint8_t>& cp,int origin){
 auto op=[&](DFWorld* a){a->budget=20000;return a->terrain_access_step(1,origin);};auto ref=restore(cp);if(!ref)return -1;auto old=ref->terrainAccessDig.wall;bool rc=op(ref.get());if(ref->pinnedTerrainKit!=4||ref->terrainAccessDig.wall==old)return -1;auto expected=snap(ref.get());if(!restore(expected))return -1;
 int rejects=0;for(int k=0;k<8192;++k){auto t=restore(cp);if(!t)return -1;bool threw=false,ok=false;fail_after=k;try{ok=op(t.get());}catch(const std::bad_alloc&){threw=true;}bool injected=fail_after<0;fail_after=-1;if(threw){if(!injected||snap(t.get())!=cp||df_audit_logistics(t.get())||op(t.get())!=rc)return -1;++rejects;}else if(ok!=rc)return -1;if(snap(t.get())!=expected||df_audit_logistics(t.get()))return -1;if(!injected)return rejects;}return -1;
}
int main(int argc,char** argv){
 CHECK(argc==2||argc==3);bool fault=argc==3&&std::string(argv[2])=="fault";CHECK(argc==2||fault);auto initial=read(argv[1]);auto w=restore(initial);CHECK(w&&w->capacityAwareTerrainRecovery&&w->terrainAccessDig.wall<0);
 CHECK(df_enable_pinned_goal_recovery(w.get())==-2);CHECK(!df_enable_multistage_downward_recovery(w.get())&&!df_enable_saturated_horizontal_recovery(w.get())&&!df_enable_mixed_direction_recovery(w.get()));
 initial=snap(w.get());CHECK(!df_journal_begin(w.get())&&!df_enable_pinned_goal_recovery(w.get()));auto n=df_journal_count(w.get());CHECK(!df_enable_pinned_goal_recovery(w.get())&&df_journal_count(w.get())==n);
 DFCommand bad{w->s.tick,196,1,0,0};CHECK(!df_replay(initial.data(),initial.size(),&bad,1,w->s.tick));
 int kit=4,first=-1,second=-1;bool heated=false,replanned=false,completed=false;std::set<int> pairs=w->naturalStairs;auto d=w->dwarves[1];int previous=w->index(d.x,d.y,d.z);std::set<int> descents;
 for(int i=0;i<500;++i){auto before=snap(w.get());CHECK(!df_step(w.get(),1)&&!df_audit_logistics(w.get()));auto q=w->terrainAccessDig;auto d=w->dwarves[1];int at=w->index(d.x,d.y,d.z);
  if(first<0&&q.wall>=0){CHECK(q.kit1==kit&&q.kit2==-1&&w->pinnedTerrainKit==kit&&q.route[1]>=0);first=q.wall;second=q.route[1];std::cout<<"published "<<first<<","<<second<<" mask="<<q.upward<<" tick="<<w->s.tick<<std::endl;
   auto cp=snap(w.get());auto control=restore(cp);CHECK(control);control->pinnedTerrainKit=-1;CHECK(!restore(snap(control.get())));control->pinnedTerrainKit=INT_MAX;CHECK(!restore(snap(control.get())));control->pinnedTerrainKit=kit;control->terrainAccessDig={};control->pinnedTerrainKit=19;CHECK(!restore(snap(control.get())));control->pinnedTerrainKit=kit;auto dormant=snap(control.get());auto restored=restore(dormant);CHECK(restored&&restored->pinnedTerrainKit==kit&&snap(restored.get())==dormant);
   CHECK(!df_journal_begin(control.get()));fail_after=0;int rc=df_cancel_terrain_access_project(control.get());fail_after=-1;CHECK(rc==-3&&snap(control.get())==dormant&&df_journal_count(control.get())==0);CHECK(!df_cancel_terrain_access_project(control.get())&&control->pinnedTerrainKit==-1&&df_journal_count(control.get())==1);std::cout<<"malformed pins, dormant persistence, cancel rollback PASS"<<std::endl;
  }
  if(first>=0&&at==w->neighbors(previous)[4]&&w->naturalStairs.count(at)&&!pairs.count(at)){CHECK(w->edge(previous,at,4));descents.insert(at);std::cout<<"descent "<<at<<" tick="<<w->s.tick<<std::endl;if(!heated&&at==first){CHECK(q.wall==second);auto p=w->pos(second);while(w->temperature(second)<500)CHECK(!df_add_heat(w.get(),p[0],p[1],p[2]));heated=true;
   // Isolated search control: test each other eligible repair goal with the same hazard and worker origin.
   auto ctl=restore(snap(w.get()));CHECK(ctl);ctl->terrainAccessDig={};for(auto e:ctl->surfaceKits){if(e.second==kit||ctl->frontier_repair_stage(e.second)<0)continue;ctl->pinnedTerrainKit=e.second;std::cout<<"candidate "<<e.second<<" stage="<<ctl->frontier_repair_stage(e.second)<<" local="<<ctl->connected(at,ctl->frontier_repair_stage(e.second))<<" kit="<<ctl->items[e.second].tile<<std::endl;ctl->budget=20000;int left=4096;auto alternative=ctl->find_terrain_access(1,at,left);std::cout<<"competing original "<<e.second<<" route="<<alternative.wall<<" remaining="<<left<<std::endl;
    // Controlled alternative: place another original on the same inaccessible ledge.
    auto comp=restore(snap(w.get()));CHECK(comp);comp->terrainAccessDig={};comp->relocate_structural_item(e.second,comp->items[kit].tile);comp->pinnedTerrainKit=e.second;comp->budget=20000;left=4096;alternative=comp->find_terrain_access(1,at,left);std::cout<<"controlled competitor "<<e.second<<" route="<<alternative.wall<<std::endl;
    if(alternative.wall>=0){CHECK(alternative.kit1==e.second);comp->pinnedTerrainKit=kit;comp->budget=20000;left=4096;auto pinned=comp->find_terrain_access(1,at,left);CHECK(pinned.wall<0||pinned.kit1==kit);std::cout<<"competing route filtered PASS"<<std::endl;}
}
  }}
  if(heated&&!replanned&&q.wall>=0&&q.wall!=second){CHECK(q.kit1==kit&&w->pinnedTerrainKit==kit);replanned=true;std::cout<<"replacement "<<q.wall<<" tick="<<w->s.tick<<std::endl;
   if(fault){auto t=restore(before);CHECK(t);++t->s.tick;int rejects=fault_replacement(snap(t.get()),previous);CHECK(rejects>0);std::cout<<"replacement preflight allocation rejects="<<rejects<<std::endl;return 0;}}
  if(first>=0&&w->items[kit].state!=4){if(w->pinnedTerrainKit!=kit){std::cerr<<"pin lost tick="<<w->s.tick<<" state="<<w->items[kit].state<<" route="<<q.wall<<" pending="<<w->terrain_goal_pending()<<"\n";for(auto e:w->surfaceKits)if(e.second==kit)std::cerr<<"target="<<e.first<<" destroyed="<<w->destroyedSurfaces.count(e.first)<<" suppressed="<<w->suppressedReconstruction.count(e.first)<<"\n";}CHECK(w->pinnedTerrainKit==kit);if(q.wall>=0)CHECK(q.kit1==kit&&q.kit2==-1);}
  auto cp=snap(w.get());auto restored=restore(cp);CHECK(restored&&snap(restored.get())==cp);previous=at;
  if(replanned&&w->items[kit].state==4){CHECK(w->pinnedTerrainKit==-1&&descents.size()>=2);completed=true;std::cout<<"installed and released tick="<<w->s.tick<<std::endl;break;}
 }
 CHECK(completed&&heated&&replanned);auto expected=snap(w.get());std::vector<DFCommand> cmds(df_journal_count(w.get()));CHECK(df_journal_copy(w.get(),cmds.data(),cmds.size())==int(cmds.size()));World rp(df_replay(initial.data(),initial.size(),cmds.data(),cmds.size(),w->s.tick),df_destroy);CHECK(rp&&snap(rp.get())==expected);
 if(const char* prefix=std::getenv("FE_BRIDGE_FIXTURE")){auto write=[&](const char* ext,const std::vector<uint8_t>& b){std::ofstream out(std::string(prefix)+ext,std::ios::binary);out.write(reinterpret_cast<const char*>(b.data()),b.size());return bool(out);};Writer j;j.u(w->s.tick);j.u(uint32_t(cmds.size()));for(auto c:cmds)j.words(c);CHECK(write(".initial",initial)&&write(".expected",expected)&&write(".journal",j.b));}
 std::cout<<"pinned goal hazard recovery and replay PASS\n";
}
