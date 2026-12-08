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
static int sweep(const std::vector<uint8_t>& before){
 auto control=restore(before);if(!control)return -1;
 control->geologicalDegradation=false;control->geologicalDamage.clear();auto disabled=snap(control.get());control->geological_strength_step();if(snap(control.get())!=disabled)return -1;
 auto cool=restore(before);if(!cool)return -1;auto prior=cool->geologicalDamage;for(int lower:cool->naturalStairs){int a=cool->neighbors(lower)[4];auto p=cool->pos(a);while(cool->temperature(a)>650)if(df_remove_heat(cool.get(),p[0],p[1],p[2]))return -1;}auto cooled=snap(cool.get());cool->geological_strength_step();if(snap(cool.get())!=cooled||cool->geologicalDamage!=prior)return -1;
 std::cout<<"disabled-mode and cooled cumulative-damage controls PASS\n";
 auto ref=restore(before);if(!ref)return -1;auto n=ref->naturalStairs.size();ref->geological_strength_step();if(ref->naturalStairs.size()>=n)return -1;auto expected=snap(ref.get());if(!restore(expected))return -1;
 int rejects=0;for(int k=0;k<8192;++k){auto t=restore(before);if(!t)return -1;bool threw=false;fail_after=k;try{t->geological_strength_step();}catch(const std::bad_alloc&){threw=true;}bool injected=fail_after<0;fail_after=-1;if(threw){if(!injected||snap(t.get())!=before||df_audit_logistics(t.get()))return -1;++rejects;t->geological_strength_step();}if(snap(t.get())!=expected||df_audit_logistics(t.get()))return -1;if(!injected)return rejects;}return -1;
}
static int downward_sweep(const std::vector<uint8_t>& before,int at){
 auto op=[&](DFWorld* a){a->budget=20000;return a->terrain_access_step(1,at);};auto ref=restore(before);if(!ref||!op(ref.get()))return -1;auto expected=snap(ref.get());if(!restore(expected))return -1;
 int rejects=0;for(int k=0;k<8192;++k){auto t=restore(before);if(!t)return -1;bool threw=false,ok=false;fail_after=k;try{ok=op(t.get());}catch(const std::bad_alloc&){threw=true;}bool injected=fail_after<0;fail_after=-1;if(threw){if(!injected||snap(t.get())!=before||df_audit_logistics(t.get())||!op(t.get())){std::cerr<<"downward allocation failure "<<k<<std::endl;return -1;}++rejects;}else if(!ok)return -1;if(snap(t.get())!=expected||df_audit_logistics(t.get()))return -1;if(!injected)return rejects;}return -1;
}
int main(int argc,char** argv){
 CHECK(argc>=2&&argc<=3);bool fault=argc==3&&std::string(argv[2])=="fault";bool downFault=argc==3&&std::string(argv[2])=="downfault";bool publicationFault=argc==3&&std::string(argv[2])=="downpublish";bool capacity=argc==3&&std::string(argv[2])=="capacity";bool slow=argc==3&&(std::string(argv[2])=="slow"||downFault||publicationFault||capacity);CHECK(argc==2||fault||slow);std::ifstream f(argv[1],std::ios::binary);std::vector<uint8_t> initial((std::istreambuf_iterator<char>(f)),{});auto w=restore(initial);CHECK(w&&w->naturalStairs.size()==14&&w->terrainAccessDig.wall<0&&!df_audit_logistics(w.get()));
 CHECK(df_enable_geological_degradation(w.get())==-2&&df_enable_downward_terrain_recovery(w.get())==-2&&df_enable_capacity_aware_terrain_recovery(w.get())==-2);CHECK(!df_journal_begin(w.get()));
 for(int i=0;i<2;++i){int a=*w->naturalStairs.begin();auto p=w->pos(a);CHECK(!df_remove_stairs(w.get(),p[0],p[1],p[2]));}
 CHECK(!df_enable_frontier_terrain_recovery(w.get())&&!df_enable_generalized_frontier_recovery(w.get())&&!df_enable_geological_degradation(w.get()));
 if(slow){CHECK(!df_enable_downward_terrain_recovery(w.get()));}
 if(capacity){CHECK(!df_enable_capacity_aware_terrain_recovery(w.get()));auto count=df_journal_count(w.get());CHECK(!df_enable_capacity_aware_terrain_recovery(w.get())&&df_journal_count(w.get())==count);DFCommand badCapacity{w->s.tick,192,1,0,0};CHECK(!df_replay(initial.data(),initial.size(),&badCapacity,1,w->s.tick));}
 DFCommand bad{w->s.tick,190,1,0,0};CHECK(!df_replay(initial.data(),initial.size(),&bad,1,w->s.tick));
 int span=w->bridgePlans.begin()->first,z=w->pos(span)[2];std::set<int> original;for(auto e:w->surfaceKits)if(w->items[e.second].uid<=7)original.insert(e.second);for(auto e:w->columnKits)if(w->items[e.second].uid<=7)original.insert(e.second);for(auto e:w->pendingInfrastructureRepair)if(w->items[e.second].uid<=7)original.insert(e.second);CHECK(original.size()==7);
 DFCommand badDown{w->s.tick,191,1,0,0};CHECK(!df_replay(initial.data(),initial.size(),&badDown,1,w->s.tick));
 int first=-1,foot=-1,replacement=-1,lossTick=-1,restoreTick=-1,ascentTick=-1,exposureTicks=0;bool partial=false,heatStarted=false,downChecked=false;int previous=-1;int elapsed=0;
 for(;elapsed<1400&&!w->clearance_span_complete(span,w->bridgePlans.at(span));++elapsed){
  for(int x=1;x<=8;++x)for(int y=0;y<=1;++y)for(int zz=z-1;zz<=z;++zz){DFThermalTile t{};CHECK(!df_get_thermal_tile(w.get(),x,y,zz,&t));for(int k=0;k<30&&t.temperature>300;++k)CHECK(!df_remove_heat(w.get(),x,y,zz)&&!df_get_thermal_tile(w.get(),x,y,zz,&t));}
  // Controlled heat-source removal and cooling after geological failure.
  if(lossTick>=0){auto center=w->pos(foot);for(int dz=-1;dz<=2;++dz)for(int dy=-3;dy<=3;++dy)for(int dx=-3;dx<=3;++dx){int a=w->index(center[0]+dx,center[1]+dy,center[2]+dz);if(a<0)continue;auto p=w->pos(a);for(int k=0;k<30&&w->temperature(a)>350;++k)CHECK(!df_remove_heat(w.get(),p[0],p[1],p[2]));}}
  if(first<0&&w->freeStockpiles.count(303)){auto p=w->pos(303);CHECK(!df_remove_structural_stockpile(w.get(),p[0],p[1],p[2]));}
  if(first>=0&&lossTick<0&&w->naturalStairs.count(first)){
   foot=w->neighbors(first)[4];CHECK(w->geological_footing_eligible(foot));auto p=w->pos(foot);
   if(!heatStarted){std::cout<<"heating footing "<<foot<<" material="<<w->tiles[foot].material<<" hardness="<<w->tiles[foot].hardness<<" temperature="<<w->temperature(foot)<<std::endl;heatStarted=true;}
   for(int k=0;k<60&&w->temperature(foot)<(slow?1300:2300);++k)CHECK(!df_add_heat(w.get(),p[0],p[1],p[2]));
   ++exposureTicks;
   if(fault&&w->geologicalDamage.count(first)&&w->geologicalDamage.at(first)+1+(w->temperature(foot)-650)/50>=DFWorld::geologicalDamageLimit){auto before=snap(w.get());int rejects=sweep(before);CHECK(rejects>0);std::cout<<"geological phase allocation rejects="<<rejects<<" unchanged checkpoint and same-world retry PASS\n";return 0;}
  }
  CHECK(!df_step(w.get(),1)&&!df_audit_logistics(w.get()));auto q=w->terrainAccessDig;auto d=w->dwarves[1];if(lossTick>=0&&elapsed%50==0){int at=w->index(d.x,d.y,d.z);std::cout<<"diag tick="<<elapsed+1<<" at="<<at<<" health="<<d.health<<" active="<<q.wall<<" kit="<<q.kit1<<" at heat="<<w->temperature(at)<<" candidate374="<<w->natural_stair_candidate(374)<<" footing="<<w->natural_stair_footing(374)<<std::endl;}
  if(first<0&&q.wall>=0&&q.kit2==-1){first=q.wall;std::cout<<"first project="<<first<<" tick="<<elapsed+1<<std::endl;}
  if(heatStarted&&lossTick<0&&!w->naturalStairs.count(first)){CHECK(!w->solid(foot)&&!w->tiles[first].stairs&&!w->tiles[w->neighbors(first)[5]].stairs&&!w->geologicalDamage.count(first));lossTick=elapsed+1;std::cout<<"environmental loss="<<lossTick<<" exposure ticks="<<exposureTicks<<" health="<<d.health<<" at="<<w->index(d.x,d.y,d.z)<<std::endl;}
  if(lossTick>=0&&replacement<0&&q.wall>=0&&(q.kit2==-1||w->downward_project(q))){if(slow)CHECK(w->downward_project(q)&&q.face==w->neighbors(q.wall)[5]);replacement=q.wall;std::cout<<"replacement="<<replacement<<" tick="<<elapsed+1<<std::endl;}
  if(replacement>=0&&restoreTick<0&&w->naturalStairs.count(replacement)){restoreTick=elapsed+1;if(slow)CHECK(w->index(d.x,d.y,d.z)==w->neighbors(replacement)[5]&&w->natural_pair_valid(replacement)&&w->gravity_landing(w->neighbors(replacement)[5])==w->neighbors(replacement)[5]);std::cout<<"replacement carved="<<restoreTick<<std::endl;}
  if(restoreTick>=0&&ascentTick<0&&d.z==(slow?z-1:z)){ascentTick=elapsed+1;if(slow)CHECK(previous==w->neighbors(replacement)[5]&&w->index(d.x,d.y,d.z)==replacement&&w->edge(previous,replacement,4));std::cout<<(slow?"physical descent=":"ascent=")<<ascentTick<<std::endl;}
  auto cp=snap(w.get());auto r=restore(cp);CHECK(r&&snap(r.get())==cp&&!df_audit_logistics(r.get()));
  if(slow&&w->downward_project(q)&&!downChecked){
   CHECK(q.wall==374&&q.face==470);if(capacity){CHECK(r->capacityAwareTerrainRecovery&&q.kit2==-1);std::cout<<"capacity mode kit="<<q.kit1<<" kit2="<<q.kit2<<" far="<<q.far<<std::endl;}auto old=r->terrainAccessDig;r->capacityAwareTerrainRecovery=false;r->downwardTerrainRecovery=false;CHECK(!restore(snap(r.get())));r->downwardTerrainRecovery=true;r->capacityAwareTerrainRecovery=capacity;r->terrainAccessDig.far=q.face;CHECK(!restore(snap(r.get())));r->terrainAccessDig=old;
   if(capacity){
    auto probe=restore(cp);CHECK(probe);probe->terrainAccessDig={};int at=probe->index(d.x,d.y,d.z);probe->budget=20000;int remaining=4096;
    // Separate synthetic competition control: add two spare kits at the verified remote landing, without modifying the main recovery run.
    auto target=probe->pos(q.far);CHECK(!df_supply_structural_item(probe.get(),4,target[0],target[1],target[2])&&!df_supply_structural_item(probe.get(),4,target[0],target[1],target[2]));
    auto spare=probe->find_downward_terrain(1,at,remaining,false,true);CHECK(spare.wall>=0&&spare.kit2>=0);std::cout<<"competing spare route wall="<<spare.wall<<" kit1="<<spare.kit1<<" kit2="<<spare.kit2<<std::endl;
    probe->budget=20000;remaining=4096;auto chosen=probe->find_terrain_access(1,at,remaining);CHECK(chosen.wall>=0&&chosen.kit1==q.kit1&&chosen.kit2==-1&&remaining>=0);std::cout<<"original repair beats feasible spare pair PASS"<<std::endl;
    // Saturation control uses a retained, physically valid 16-pair checkpoint.
    std::string filename=argv[1];auto slash=filename.find_last_of("/\\");CHECK(slash!=std::string::npos);std::ifstream fullFile(filename.substr(0,slash+1)+"capacity_resume.expected",std::ios::binary);std::vector<uint8_t> fullBytes((std::istreambuf_iterator<char>(fullFile)),{});auto full=restore(fullBytes);CHECK(full&&full->natural_stairs_valid()&&full->naturalStairs.size()==full->naturalStairLimit);
    CHECK(!df_enable_frontier_terrain_recovery(full.get())&&!df_enable_generalized_frontier_recovery(full.get())&&!df_enable_geological_degradation(full.get())&&!df_enable_downward_terrain_recovery(full.get())&&!df_enable_capacity_aware_terrain_recovery(full.get()));
    auto worker=full->dwarves[1];full->budget=20000;remaining=4096;CHECK(full->find_downward_terrain(1,full->index(worker.x,worker.y,worker.z),remaining).wall<0&&remaining==4096&&!df_audit_logistics(full.get()));std::cout<<"physical 16-pair saturation rejects new descent PASS"<<std::endl;
    probe=restore(cp);CHECK(probe);auto hot=probe->pos(q.far);while(probe->temperature(q.far)<500)CHECK(!df_add_heat(probe.get(),hot[0],hot[1],hot[2]));probe->budget=20000;remaining=4096;std::vector<int> path;CHECK(!probe->downward_live(q,at,remaining,path));
    bool worked=probe->terrain_access_step(1,at);auto alternate=probe->terrainAccessDig;CHECK(alternate.wall<0||alternate.wall!=q.wall||alternate.far!=q.far);CHECK(!df_audit_logistics(probe.get()));std::cout<<"hazard replan worked="<<worked<<" wall="<<alternate.wall<<" far="<<alternate.far<<std::endl;
   }
   // A hot lower work cell or missing foundation must prevent the carve.
   auto p=r->pos(q.wall);while(r->temperature(q.wall)<500)CHECK(!df_add_heat(r.get(),p[0],p[1],p[2]));CHECK(!r->natural_stair_candidate(q.wall,q.worker-1));
   r=restore(cp);CHECK(r);int footing=r->neighbors(q.wall)[4];r->tiles[footing].material=0;CHECK(!r->natural_stair_candidate(q.wall,q.worker-1));
   downChecked=true;std::cout<<"downward malformed record, prior envelope, hot barrier and missing footing rejection PASS"<<std::endl;
   if(publicationFault){r=restore(cp);r->terrainAccessDig={};while((r->s.tick+1)%10)++r->s.tick;int rejects=downward_sweep(snap(r.get()),w->index(d.x,d.y,d.z));CHECK(rejects>0);std::cout<<"downward publication allocation rejects="<<rejects<<std::endl;return 0;}
  }
  if(downFault&&w->downward_project(q)&&q.progress==9){CHECK(w->index(d.x,d.y,d.z)==q.face);int rejects=downward_sweep(cp,q.face);CHECK(rejects>0);std::cout<<"downward carve allocation rejects="<<rejects<<" unchanged checkpoint and same-world retry PASS"<<std::endl;return 0;}
  previous=w->index(d.x,d.y,d.z);
  if(!partial&&w->geologicalDamage.count(first)){partial=true;std::cout<<"persistent dose="<<w->geologicalDamage.at(first)<<std::endl;r->geologicalDamage[first]=DFWorld::geologicalDamageLimit;CHECK(!restore(snap(r.get())));r->geologicalDamage.erase(first);r->geologicalDamage[-1]=1;CHECK(!restore(snap(r.get())));}
 }
 std::cout<<"elapsed="<<elapsed<<" first="<<first<<" replacement="<<replacement<<" loss="<<lossTick<<" restoration="<<restoreTick<<" ascent="<<ascentTick<<" pairs="<<w->naturalStairs.size()<<" health="<<w->dwarves[1].health<<" complete="<<w->clearance_span_complete(span,w->bridgePlans.at(span))<<std::endl;
 CHECK(!fault&&!downFault&&!publicationFault&&(!slow||downChecked)&&partial&&lossTick>=0&&replacement>=0&&replacement!=first&&restoreTick>=0&&ascentTick>=0&&elapsed<1400&&w->dwarves[1].health);
 std::set<int> installed;for(auto e:w->surfaceKits)if(!w->destroyedSurfaces.count(e.first)&&original.count(e.second))installed.insert(e.second);for(auto e:w->columnKits)if(!w->destroyedColumns.count(e.first)&&original.count(e.second))installed.insert(e.second);CHECK(installed==original);for(int id:original)CHECK(w->items[id].state==4);
 auto expected=snap(w.get());std::vector<DFCommand> cmds(df_journal_count(w.get()));CHECK(df_journal_copy(w.get(),cmds.data(),cmds.size())==int(cmds.size()));for(auto c:cmds)CHECK(c.kind!=32);World rp(df_replay(initial.data(),initial.size(),cmds.data(),cmds.size(),w->s.tick),df_destroy);CHECK(rp&&snap(rp.get())==expected);
 if(const char* prefix=std::getenv("FE_BRIDGE_FIXTURE")){auto write=[&](const char* ext,const std::vector<uint8_t>& b){std::ofstream out(std::string(prefix)+ext,std::ios::binary);out.write(reinterpret_cast<const char*>(b.data()),b.size());return bool(out);};Writer j;j.u(w->s.tick);j.u(uint32_t(cmds.size()));for(auto c:cmds)j.words(c);CHECK(write(".initial",initial)&&write(".expected",expected)&&write(".journal",j.b));}
 std::cout<<"all seven original materials, checkpoint and replay PASS\n";return 0;
}
