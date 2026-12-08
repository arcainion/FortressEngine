#include <cstdlib>
#include <new>
#include <iostream>
#include <chrono>
#include <cstdint>
static bool measure_allocations=false;
static uint64_t measured_bytes=0,measured_calls=0;
static long fail_after=-1;
void* operator new(std::size_t n){if(fail_after==0){fail_after=-1;throw std::bad_alloc();}if(fail_after>0)--fail_after;if(void* p=std::malloc(n?n:1)){if(measure_allocations){measured_bytes+=n;++measured_calls;}return p;}throw std::bad_alloc();}
void operator delete(void* p) noexcept{std::free(p);}
void operator delete(void* p,std::size_t) noexcept{std::free(p);}
#include "../src/engine.cpp"
#include <memory>
#include <fstream>
#include <iterator>
#define CHECK(x) do{if(!(x)){std::cerr<<__LINE__<<": "<<#x<<'\n';return 1;}}while(0)
using World=std::unique_ptr<DFWorld,decltype(&df_destroy)>;
static std::vector<uint8_t> snap(DFWorld* w){uint32_t n=0;if(df_save_size(w,&n))return {};std::vector<uint8_t> b(n);if(df_save(w,b.data(),n))return {};return b;}
static World restore(const std::vector<uint8_t>& b){return World(df_load(b.data(),uint32_t(b.size())),df_destroy);}
static bool modes(DFWorld* n){return !df_enable_populated_structural(n)&&!df_enable_incremental_structural(n)&&!df_enable_structural_evacuation(n)&&!df_enable_structural_hauling(n)&&!df_enable_structural_nutrition(n)&&!df_enable_destructible_stockpiles(n)&&!df_enable_dynamic_construction_staging(n)&&!df_enable_resilient_logistics(n)&&!df_enable_logistics_audit(n)&&!df_enable_surface_navigation(n)&&!df_enable_surface_gravity(n)&&!df_enable_foundation_support(n)&&!df_enable_support_graph(n)&&!df_enable_structural_debris(n)&&!df_enable_surface_debris(n);}
int main(int argc,char** argv){
 if(argc==3&&(std::string(argv[1])=="capacity_frontier"||std::string(argv[1])=="capacity_protection"||std::string(argv[1])=="capacity_complete"||std::string(argv[1])=="undermined_collapse"||std::string(argv[1])=="replacement_complete"||std::string(argv[1])=="natural_geometry_atomic")){
  const std::string mode=argv[1];std::ifstream f(argv[2],std::ios::binary);std::vector<uint8_t> initial((std::istreambuf_iterator<char>(f)),{});auto w=restore(initial);CHECK(w&&w->transitTerrainRecovery&&!df_audit_logistics(w.get())&&snap(w.get())==initial);CHECK(!df_journal_begin(w.get()));
  bool frontier=mode=="capacity_frontier";if(frontier){CHECK(w->naturalStairs.size()==14&&!df_enable_frontier_terrain_recovery(w.get()));CHECK(df_feature_version()==221);DFCommand bad{w->s.tick,188,1,0,0};CHECK(!df_replay(initial.data(),initial.size(),&bad,1,w->s.tick));}
  auto emit=[&](){auto expected=snap(w.get());std::vector<DFCommand> cmds(df_journal_count(w.get()));if(df_journal_copy(w.get(),cmds.data(),cmds.size())!=int(cmds.size()))return false;World rp(df_replay(initial.data(),initial.size(),cmds.data(),cmds.size(),w->s.tick),df_destroy);if(!rp||snap(rp.get())!=expected)return false;if(const char* prefix=std::getenv("FE_BRIDGE_FIXTURE")){auto write=[&](const char* ext,const std::vector<uint8_t>& b){std::ofstream out(std::string(prefix)+ext,std::ios::binary);out.write(reinterpret_cast<const char*>(b.data()),b.size());return bool(out);};Writer j;j.u(w->s.tick);j.u(uint32_t(cmds.size()));for(auto c:cmds)j.words(c);return write(".initial",initial)&&write(".expected",expected)&&write(".journal",j.b);}return true;};
  if(mode=="natural_geometry_atomic"){
   CHECK(w->naturalStairs.size()==16&&w->terrainAccessDig.wall<0);int lower=*w->naturalStairs.begin(),upper=w->neighbors(lower)[5];
   for(int target:{lower,upper}){auto p=w->pos(target);auto op=[&](DFWorld* a){return df_remove_stairs(a,p[0],p[1],p[2]);};auto ref=restore(initial);CHECK(ref&&!df_journal_begin(ref.get())&&!op(ref.get())&&!ref->naturalStairs.count(lower)&&!ref->tiles[lower].stairs&&!ref->tiles[upper].stairs&&!df_audit_logistics(ref.get()));auto expected=snap(ref.get());CHECK(restore(expected));int rejects=0;bool done=false;for(int k=0;k<8192;++k){auto t=restore(initial);CHECK(t&&!df_journal_begin(t.get()));fail_after=k;int rc=op(t.get());bool injected=fail_after<0;fail_after=-1;if(rc){CHECK(rc==-3&&injected&&snap(t.get())==initial&&df_journal_count(t.get())==0&&!df_audit_logistics(t.get()));++rejects;CHECK(!op(t.get()));}CHECK(snap(t.get())==expected&&df_journal_count(t.get())==1&&!df_audit_logistics(t.get()));if(!injected){done=true;break;}}CHECK(done&&rejects>0);std::cout<<"natural stair geometry target="<<target<<" allocation rejections="<<rejects<<" unchanged checkpoint/journal and retry PASS\n";}
   auto p=w->pos(upper);CHECK(!df_remove_stairs(w.get(),p[0],p[1],p[2])&&emit());return 0;
  }
  if(mode=="undermined_collapse"){
   // Prepare a natural column isolated horizontally at z1/z2; it remains
   // physically grounded through z0 until a public excavation removes it.
   int lower=-1;std::vector<int> clear;
   for(int y=4;y<w->c.height-1&&lower<0;++y)for(int x=5;x<w->c.width-1&&lower<0;++x){int a=w->index(x,y,3),b=w->neighbors(a)[5];if(!w->solid(a)||!w->natural_stair_footing(a)||b<0)continue;std::vector<int> v{a,b};for(int z=1;z<=2;++z){auto ns=w->neighbors(w->index(x,y,z));v.insert(v.end(),ns.begin(),ns.begin()+4);}bool safe=true;for(int k:v)if(k<0||w->tiles[k].stairs||w->tiles[k].water||w->tiles[k].designation||w->magma[k]||w->steam[k]||w->rock[k]||w->itemsByTile.count(k)||w->bridge_footprint(k)||w->bridge_column_site(k)||w->construction_owned(k)||w->structuralStockpiles.count(k)||w->structuralWorkshops.count(k)||w->installed_natural_footing(k))safe=false;for(auto d:w->dwarves)if(std::find(v.begin(),v.end(),w->index(d.x,d.y,d.z))!=v.end())safe=false;if(safe){lower=a;clear=v;}}
   CHECK(lower>=0);int upper=w->neighbors(lower)[5],foot=w->index(w->pos(lower)[0],w->pos(lower)[1],0);for(int a:clear)if(w->solid(a)){auto p=w->pos(a);CHECK(!df_fluid_excavate(w.get(),p[0],p[1],p[2]));}w->tiles[lower].stairs=2;w->tiles[upper].stairs=3;w->naturalStairs.insert(lower);w->tiles.changed(lower);w->tiles.changed(upper);w->topology_added(lower);w->topology_added(upper);w->structural_restart();CHECK(w->natural_pair_valid(lower));initial=snap(w.get());CHECK(restore(initial)&&!df_journal_begin(w.get()));auto fp=w->pos(foot);CHECK(!df_fluid_excavate(w.get(),fp[0],fp[1],fp[2])&&!w->naturalStairs.count(lower)&&!w->tiles[lower].stairs&&!w->tiles[upper].stairs&&!w->solid(foot));auto before=snap(w.get());CHECK(restore(before));auto moves=w->structuralMoves;
   // Run ordinary structural phase directly to qualify rollback of a real fall.
   auto ref=restore(before);CHECK(ref);ref->structural_step();auto expected=snap(ref.get());CHECK(ref->structuralMoves>moves&&ref->solid(foot)&&restore(expected));int rejects=0;bool done=false;
   for(int k=0;k<8192;++k){auto t=restore(before);CHECK(t);bool threw=false;fail_after=k;try{t->structural_step();}catch(const std::bad_alloc&){threw=true;}bool injected=fail_after<0;fail_after=-1;if(threw){CHECK(injected&&snap(t.get())==before&&!df_audit_logistics(t.get()));++rejects;t->structural_step();}CHECK(snap(t.get())==expected&&!df_audit_logistics(t.get()));if(!injected){done=true;break;}}CHECK(done&&rejects>0);std::cout<<"undermined column lower="<<lower<<" upper="<<upper<<" footing="<<foot<<" actual fall moves="<<ref->structuralMoves-moves<<" allocation rejections="<<rejects<<" unchanged and retry PASS\n";
   int elapsed=0;while(!w->solid(foot)&&elapsed++<20){CHECK(!df_step(w.get(),1)&&!df_audit_logistics(w.get()));auto cp=snap(w.get());CHECK(restore(cp)&&snap(restore(cp).get())==cp);}CHECK(w->solid(foot)&&w->structuralMoves>moves&&!w->naturalStairs.count(lower)&&emit());std::cout<<"public footing removal followed by actual environmental gravity collapse and replay PASS ticks="<<elapsed<<"\n";return 0;
  }
  CHECK(w->bridge_disaster_pending());std::set<int> originals;for(auto k:w->pendingInfrastructureRepair)originals.insert(k.second);for(auto k:w->destroyedSurfaces)if(w->surfaceKits.count(k))originals.insert(w->surfaceKits.at(k));for(auto k:w->destroyedColumns)if(w->columnKits.count(k))originals.insert(w->columnKits.at(k));// Some original kits were reinstalled before the replacement checkpoint.
  for(auto k:w->columnKits)if(w->items[k.second].uid>=1&&w->items[k.second].uid<=7)originals.insert(k.second);
  for(auto k:w->surfaceKits)if(w->items[k.second].uid>=1&&w->items[k.second].uid<=7)originals.insert(k.second);
  CHECK(originals.size()==7);int span=w->bridgePlans.begin()->first,z=w->pos(span)[2];
  bool cap=mode!="replacement_complete",protectedPair=false,sawFrontier=false,sawCarve=false,sawAscent=false,publicationSwept=false,carveSwept=false;int frontierLower=-1;
  auto sweep=[&](const std::vector<uint8_t>& before,int at,const char* label){auto op=[&](DFWorld* a){a->budget=20000;return a->terrain_access_step(1,at);};auto ref=restore(before);if(!ref||!op(ref.get()))return false;auto expected=snap(ref.get());if(!restore(expected))return false;int rejects=0,absorbed=0;bool done=false;
   for(int k=0;k<8192;++k){auto t=restore(before);if(!t)return false;bool threw=false,ok=false;fail_after=k;try{ok=op(t.get());}catch(const std::bad_alloc&){threw=true;}bool injected=fail_after<0;fail_after=-1;if(threw){if(!injected||snap(t.get())!=before||df_audit_logistics(t.get())||!op(t.get()))return false;++rejects;}else{if(!ok)return false;if(injected)++absorbed;}if(snap(t.get())!=expected||df_audit_logistics(t.get()))return false;if(!injected){done=true;break;}}
   std::cout<<label<<" allocation rejections="<<rejects<<" absorbed="<<absorbed<<" unchanged checkpoint and retry PASS\n";return done&&rejects>0;};int ticks=0;for(;ticks<1400&&!w->clearance_span_complete(span,w->bridgePlans.at(span));++ticks){
   for(int x=1;x<=8;++x)for(int y=0;y<=1;++y)for(int zz=z-1;zz<=z;++zz){DFThermalTile temp{};CHECK(!df_get_thermal_tile(w.get(),x,y,zz,&temp));for(int k=0;k<30&&temp.temperature>300;++k)CHECK(!df_remove_heat(w.get(),x,y,zz)&&!df_get_thermal_tile(w.get(),x,y,zz,&temp));}
   CHECK(!df_step(w.get(),1)&&!df_audit_logistics(w.get()));auto cp=snap(w.get());auto r=restore(cp);CHECK(r&&snap(r.get())==cp);
   if(frontier){auto q=w->terrainAccessDig;auto d=w->dwarves[1];int at=w->index(d.x,d.y,d.z);
    if(q.wall>=0&&q.kit2==-1&&!sawFrontier){sawFrontier=true;frontierLower=q.wall;CHECK(q.wall==374&&q.far==470&&w->items[q.kit1].uid==4&&w->frontier_repair_stage(q.kit1)==386);std::cout<<"frontier publication tick="<<ticks+1<<" lower="<<q.wall<<" upper="<<q.far<<" original UID="<<w->items[q.kit1].uid<<" stage=386\n";
     auto malformed=restore(cp);CHECK(malformed);for(size_t i=0;i<malformed->items.size();++i)if(malformed->items[i].uid==8)malformed->terrainAccessDig.kit1=int(i);CHECK(!restore(snap(malformed.get())));
     auto candidate=restore(cp);CHECK(candidate);candidate->terrainAccessDig={};while((candidate->s.tick+1)%10)++candidate->s.tick;auto before=snap(candidate.get());CHECK(sweep(before,at,"frontier publication"));publicationSwept=true;
    }
    if(q.wall==frontierLower&&q.wall>=0&&q.kit2==-1&&q.progress==9&&!carveSwept){CHECK(at==q.face&&sweep(cp,at,"frontier final carve"));carveSwept=true;}
    if(frontierLower>=0&&w->naturalStairs.count(frontierLower)&&!sawCarve){sawCarve=true;CHECK(w->naturalStairs.size()==15);std::cout<<"frontier carve completed tick="<<ticks+1<<"\n";}
    if(sawCarve&&d.z==z&&!sawAscent){sawAscent=true;std::cout<<"actual worker ascent tick="<<ticks+1<<"\n";}
   }
   if(cap&&!protectedPair&&w->terrainAccessDig.wall>=0&&!w->naturalStairs.empty()){for(int lower:w->naturalStairs){int upper=w->neighbors(lower)[5];for(int a:{lower,upper}){auto p=w->pos(a);CHECK(w->terrain_footprint_reserved(a)&&df_remove_stairs(w.get(),p[0],p[1],p[2])==-2&&snap(w.get())==cp);}}protectedPair=true;std::cout<<"active natural stair geometry protected at tick "<<ticks+1<<"\n";}
   if(mode=="capacity_protection"&&protectedPair&&w->naturalStairs.size()==16){CHECK(emit());std::cout<<"capacity refilled at "<<ticks+1<<" ticks; geometry protection and replay PASS\n";return 0;}
  }
  std::cout<<mode<<" elapsed="<<ticks<<" complete="<<w->clearance_span_complete(span,w->bridgePlans.at(span))<<" stair pairs="<<w->naturalStairs.size()<<" health="<<w->dwarves[1].health<<"\n";CHECK(ticks<1400&&w->dwarves[1].health&&(!cap||(protectedPair&&w->naturalStairs.size()==(frontier?15:16))));
  if(frontier)CHECK(sawFrontier&&sawCarve&&sawAscent&&publicationSwept&&carveSwept);
  std::set<int> installed;for(auto k:w->columnKits)if(!w->destroyedColumns.count(k.first)&&originals.count(k.second))installed.insert(k.second);for(auto k:w->surfaceKits)if(!w->destroyedSurfaces.count(k.first)&&originals.count(k.second))installed.insert(k.second);CHECK(installed==originals);for(int id:originals)CHECK(w->items[id].state==4);CHECK(emit());std::cout<<"original 7 materials, checkpoint restoration and replay PASS\n";return 0;
 }
return 2;
}
