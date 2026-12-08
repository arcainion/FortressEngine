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
int main(int argc,char** argv){CHECK(argc==3);std::string mode=argv[2];auto initial=read(argv[1]);auto w=restore(initial);CHECK(w&&w->naturalStairs.size()==12&&w->terrainAccessDig.wall<0);CHECK(df_enable_global_stair_reservations(w.get())==-2&&df_get_natural_stair_available(w.get())==-2&&df_set_natural_stair_reservation(w.get(),1,1)==-2);CHECK(!df_journal_begin(w.get())&&enable(w.get())&&!df_enable_global_stair_reservations(w.get()));CHECK(df_get_natural_stair_available(w.get())==4);
 if(mode=="fault"){
  for(int op=0;op<3;++op){auto t=restore(initial);CHECK(t&&enable(t.get()));if(op)CHECK(!df_enable_global_stair_reservations(t.get()));if(op==2)CHECK(!df_set_natural_stair_reservation(t.get(),1,2));CHECK(!df_journal_begin(t.get()));auto before=snap(t.get());auto change=[&](){return op==0?df_enable_global_stair_reservations(t.get()):df_set_natural_stair_reservation(t.get(),1,op==1?2:0);};fail_after=0;int rc=change();fail_after=-1;CHECK(rc==-3&&df_journal_count(t.get())==0&&snap(t.get())==before&&!df_audit_logistics(t.get()));CHECK(!change()&&df_journal_count(t.get())==1&&!df_audit_logistics(t.get()));}
  std::cout<<"activation/admission/release allocation rollback PASS (3 rejections)\n";return 0;
 }
 if(mode=="admission"){
  CHECK(!df_set_natural_stair_reservation(w.get(),1,2)&&!df_set_natural_stair_reservation(w.get(),2,2)&&df_get_natural_stair_available(w.get())==0);auto before=snap(w.get());int n=df_journal_count(w.get());CHECK(df_set_natural_stair_reservation(w.get(),3,1)==-2&&df_set_natural_stair_reservation(w.get(),1,3)==-2&&df_set_natural_stair_reservation(w.get(),0,1)==-1&&df_set_natural_stair_reservation(w.get(),17,1)==-1&&df_set_natural_stair_reservation(w.get(),1,5)==-1&&df_set_natural_stair_reservation(w.get(),1,-1)==-1&&df_journal_count(w.get())==n&&snap(w.get())==before);
  auto r=restore(before);CHECK(r&&snap(r.get())==before&&df_get_natural_stair_available(r.get())==0);r->stairClaims[2]=1;CHECK(!restore(snap(r.get())));r->stairClaims[2]=5;CHECK(!restore(snap(r.get())));
  DFCommand bad{w->s.tick,200,3,1,0};CHECK(!df_replay(before.data(),before.size(),&bad,1,w->s.tick));bad={w->s.tick,200,1,0,1};CHECK(!df_replay(before.data(),before.size(),&bad,1,w->s.tick));
  w->budget=20000;int left=4096;CHECK(w->find_multistage_descent(1,origin(w.get()),left,3).wall<0&&left==4096);CHECK(!df_set_natural_stair_reservation(w.get(),1,0)&&df_get_natural_stair_available(w.get())==2);CHECK(!df_set_natural_stair_reservation(w.get(),2,0)&&df_get_natural_stair_available(w.get())==4);std::cout<<"12 installed + 2 + 2 claims = 16; oversubscription rejected; both released PASS\n";
 }else CHECK(mode=="physical"||mode=="cancel"||mode=="hazard");
 if(mode!="admission")CHECK(!df_set_natural_stair_reservation(w.get(),1,1));
 bool published=false,replaced=false;int originalWall=-1;auto pairs=w->naturalStairs;std::set<int> descents;int previous=origin(w.get());unsigned depth=mode=="admission"?4:3;
 for(int i=0;i<900;++i){CHECK(!df_step(w.get(),1)&&!df_audit_logistics(w.get())&&w->global_stair_capacity_valid());auto q=w->terrainAccessDig;int at=origin(w.get());auto cp=snap(w.get());auto r=restore(cp);CHECK(r&&snap(r.get())==cp&&df_get_natural_stair_available(r.get())==df_get_natural_stair_available(w.get()));
  if(!published&&q.wall>=0){published=true;originalWall=q.wall;CHECK(q.kit1==4);std::cout<<"published tick="<<w->s.tick<<" wall="<<q.wall<<" required="<<w->terrain_stair_required(q)<<" available="<<df_get_natural_stair_available(w.get())<<std::endl;
   {CHECK(w->terrain_stair_required(q)==depth&&df_get_natural_stair_available(w.get())==0);auto b=snap(w.get());int n=df_journal_count(w.get());CHECK(df_set_natural_stair_reservation(w.get(),2,1)==-2&&snap(w.get())==b&&df_journal_count(w.get())==n);auto malformed=restore(b);CHECK(malformed);malformed->stairClaims[1]=1;CHECK(!restore(snap(malformed.get())));}
   if(mode=="cancel"){CHECK(!df_cancel_terrain_access_project(w.get())&&df_get_natural_stair_available(w.get())==3&&w->stairClaims[0]==1);CHECK(!df_set_natural_stair_reservation(w.get(),2,3)&&df_get_natural_stair_available(w.get())==0&&replay(w.get(),initial));std::cout<<"active route cancellation releases three pairs to competing owner PASS\n";return 0;}
   if(mode=="hazard"){auto p=w->pos(q.wall);while(w->temperature(q.wall)<600)CHECK(!df_add_heat(w.get(),p[0],p[1],p[2]));}
  }
  if(mode=="hazard"&&published&&!replaced&&q.wall>=0&&q.wall!=originalWall){CHECK(q.kit1==4&&w->stairClaims[0]==1&&w->terrain_stair_required(q)==3&&df_get_natural_stair_available(w.get())==0);replaced=true;std::cout<<"replacement tick="<<w->s.tick<<" wall="<<q.wall<<" required="<<w->terrain_stair_required(q)<<" available="<<df_get_natural_stair_available(w.get())<<std::endl;}
  if(at==w->neighbors(previous)[4]&&w->naturalStairs.count(at)&&!pairs.count(at)&&descents.insert(at).second)std::cout<<"descent "<<at<<" tick="<<w->s.tick<<std::endl;
  if(published)CHECK(df_get_natural_stair_available(w.get())==0);
  previous=at;if(published&&w->items[4].state==4){std::cout<<"installed tick="<<w->s.tick<<" pairs="<<w->naturalStairs.size()<<std::endl;break;}
 }
 CHECK(published&&w->items[4].state==4&&w->pinnedTerrainKit==-1&&std::includes(w->naturalStairs.begin(),w->naturalStairs.end(),pairs.begin(),pairs.end()));if(mode=="hazard")CHECK(replaced&&w->stairClaims[0]==1);CHECK(descents.size()==depth&&w->naturalStairs.size()==12+depth&&df_get_natural_stair_available(w.get())==0);CHECK(replay(w.get(),initial));std::cout<<"physical recovery, capacity invariant and canonical replay PASS\n";
}
