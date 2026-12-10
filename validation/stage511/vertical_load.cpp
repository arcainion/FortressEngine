#include <cstdlib>
#include <new>
#include <iostream>
#include <fstream>
#include <iterator>
static bool forbid_alloc=false;
void* operator new(std::size_t n){if(forbid_alloc)throw std::bad_alloc();if(void* p=std::malloc(n?n:1))return p;throw std::bad_alloc();}
void operator delete(void* p) noexcept{std::free(p);}
void operator delete(void* p,std::size_t) noexcept{std::free(p);}
#include "../../src/engine.cpp"
#define CHECK(x) do{if(!(x)){std::cerr<<__LINE__<<": "<<#x<<"\n";return 1;}}while(0)
using namespace fortress::load;
using World=std::unique_ptr<DFWorld,decltype(&df_destroy)>;
static std::vector<uint8_t> snap(DFWorld* w){uint32_t n=0;if(df_save_size(w,&n))return {};std::vector<uint8_t> b(n);if(df_save(w,b.data(),n))return {};return b;}
static bool equal(const ColumnSnapshot& a,const ColumnSnapshot& b){
 if(std::tie(a.levels,a.input,a.foundation,a.unresolved)!=std::tie(b.levels,b.input,b.foundation,b.unresolved))return false;
 for(int z=0;z<a.levels;++z){auto& x=a.cells[z];auto& y=b.cells[z];
  if(std::tie(x.kind,x.rating,x.verticalFoundation,x.self,x.worker,x.resource,x.transferred,x.total,x.capacity)!=std::tie(y.kind,y.rating,y.verticalFoundation,y.self,y.worker,y.resource,y.transferred,y.total,y.capacity))return false;}
 return true;
}
int main(int argc,char** argv){
 CHECK(classify(30,19)==Stable&&classify(30,20)==HighlyLoaded&&classify(30,30)==HighlyLoaded&&classify(30,31)==Overloaded&&classify(0,0)==NotStructural);
 CHECK(classify(UINT64_MAX,UINT64_MAX)==HighlyLoaded&&resource_weight(1,3)==6);
 ColumnSnapshot p{};p.levels=5;p.cells[0].kind=Stone;p.cells[1].kind=Column;p.cells[3].kind=Surface;p.cells[3].worker=8;p.cells[3].resource=21;p.cells[4].worker=8;
 resolve(p);CHECK(p.input==79&&p.foundation==28&&p.unresolved==51&&p.cells[1].verticalFoundation&&!p.cells[3].verticalFoundation&&p.cells[3].total==43);
 p.cells[2].kind=Wall;resolve(p);CHECK(p.input==93&&p.foundation==85&&p.unresolved==8&&p.cells[3].verticalFoundation&&p.cells[0].total==85);
 // The retained integrated fixture supplies real, valid structural state
 // including physical workers, items and completed construction ownership.
 CHECK(argc==2);std::ifstream f(argv[1],std::ios::binary);std::vector<uint8_t> cp((std::istreambuf_iterator<char>(f)),{});
 World w(df_load(cp.data(),uint32_t(cp.size())),df_destroy);CHECK(w&&w->structuralEnabled&&snap(w.get())==cp);
 CHECK(!df_journal_begin(w.get()));
 uint64_t workers=0,resources=0,input=0,ground=0,unresolved=0;unsigned columns=0,solids=0,overloaded=0;
 for(int y=0;y<w->c.height;++y)for(int x=0;x<w->c.width;++x){
  ColumnSnapshot a{},b{};forbid_alloc=true;bool ok=w->inspect_vertical_loads(x,y,a);forbid_alloc=false;
  CHECK(ok&&w->inspect_vertical_loads(x,y,b)&&equal(a,b)&&a.input==a.foundation+a.unresolved);++columns;
  input+=a.input;ground+=a.foundation;unresolved+=a.unresolved;
  for(int z=0;z<a.levels;++z){auto& c=a.cells[z];workers+=c.worker;resources+=c.resource;
   CHECK(c.total==c.self+c.worker+c.resource+c.transferred);if(c.kind!=Empty)++solids;if(c.rating==Overloaded)++overloaded;}
 }
 uint64_t expectedWorkers=0,expectedResources=0;
 for(const auto& d:w->dwarves)if(d.health)expectedWorkers+=worker_weight;
 for(const auto& v:w->items)if(v.state!=4&&v.tile>=0&&v.tile<int(w->tiles.size()))expectedResources+=resource_weight(v.type,v.basaltUnits);
 CHECK(workers==expectedWorkers&&workers>0&&resources==expectedResources&&resources>0&&solids>0&&input==ground+unresolved);
 CHECK(snap(w.get())==cp&&df_journal_count(w.get())==0);
 ColumnSnapshot unchanged{};unchanged.input=123;CHECK(!w->inspect_vertical_loads(-1,0,unchanged)&&unchanged.input==123);
 World restored(df_load(cp.data(),uint32_t(cp.size())),df_destroy);CHECK(restored);
 for(int y=0;y<w->c.height;++y)for(int x=0;x<w->c.width;++x){ColumnSnapshot a{},b{};CHECK(w->inspect_vertical_loads(x,y,a)&&restored->inspect_vertical_loads(x,y,b)&&equal(a,b));}
 std::cout<<"VERTICAL_LOAD_SNAPSHOT columns="<<columns<<" solid_nodes="<<solids<<" worker_weight="<<workers<<" resource_weight="<<resources<<" input="<<input<<" foundation="<<ground<<" unresolved="<<unresolved<<" overloaded="<<overloaded<<" allocation_free=PASS checkpoint=PASS journal_silent=PASS\n";
 // Exercise a public physical supply command on an ordinary newly created
 // populated structural world; query before/after and replay that command.
 DFConfig config{8,8,6,1,42};World q(df_create(&config),df_destroy);CHECK(q&&!df_enable_populated_structural(q.get()));
 auto initial=snap(q.get());CHECK(!initial.empty()&&!df_journal_begin(q.get()));
 ColumnSnapshot a{},b{};CHECK(q->inspect_vertical_loads(0,0,a)&&a.cells[3].worker==8&&a.cells[2].total==15&&a.cells[2].rating==Stable);
 CHECK(!df_supply_structural_item(q.get(),2,0,0,3));
 CHECK(q->inspect_vertical_loads(0,0,b)&&b.cells[3].resource==21&&b.cells[2].total==36&&b.cells[2].rating==Overloaded&&b.foundation==a.foundation+21);
 std::vector<DFCommand> commands(df_journal_count(q.get()));CHECK(commands.size()==1&&df_journal_copy(q.get(),commands.data(),int(commands.size()))==int(commands.size()));
 World replay(df_replay(initial.data(),uint32_t(initial.size()),commands.data(),int(commands.size()),q->s.tick),df_destroy);CHECK(replay&&snap(replay.get())==snap(q.get()));
 ColumnSnapshot c{};CHECK(replay->inspect_vertical_loads(0,0,c)&&equal(b,c));
 std::cout<<"VERTICAL_LOAD_PUBLIC_SUPPLY worker=8 ore=21 soil_before=15 soil_after=36 overload=PASS replay=PASS\n";
 std::cout<<"PASS vertical load inspection\n";return 0;
}
