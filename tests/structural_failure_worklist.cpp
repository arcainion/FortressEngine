#define FE_DEPENDENCY_NO_MAIN
#include "structural_dependency_propagation.cpp"
#undef FE_DEPENDENCY_NO_MAIN
#include <chrono>
#include <fstream>
#include <string>

static bool work_audit(DFWorld* w){
 if(!audit_index(w)||!w->structureWorkReady)return false;
 std::set<int> expected;
 for(auto k:w->builtKits)if(!k.second.destroyed)expected.insert(k.first);
 for(auto e:w->constructionTargets){auto it=w->structuralWorkshops.find(e.first);if(it==w->structuralWorkshops.end()||it->second.orders)continue;int r=it->second.recipe;if((r==14&&!w->destroyedColumns.count(e.second))||(r>=11&&r<=13&&!w->destroyedSurfaces.count(e.second)))expected.insert(e.second);}
 if(expected.size()!=w->structureWork.size())return false;
 for(auto e:w->structureWork){if(!expected.count(e.first))return false;int phase=w->structure_phase(e.second.recipe);if(!w->structureCertificates.count(e.first)&&!w->structurePending[phase].count(e.second.key))return false;}
 for(int p=0;p<3;++p)for(int key:w->structurePending[p]){int a=p==0?key:w->constructionTargets.at(key);auto it=w->structureWork.find(a);if(it==w->structureWork.end()||w->structure_phase(it->second.recipe)!=p||it->second.key!=key)return false;}
 return true;
}
static bool equivalent(DFWorld* a,DFWorld* b){return work_audit(a)&&!df_audit_logistics(a)&&!df_audit_logistics(b)&&snap(a)==snap(b);}
// Optional fixture export for cross-version C ABI replay qualification.
static bool export_fixture(DFWorld* w,const std::vector<uint8_t>& initial,const char* name){
 const char* dir=std::getenv("FE_WORKLIST_FIXTURES");if(!dir)return true;
 auto base=std::string(dir)+"/"+name;
 auto write=[](const std::string& path,const std::vector<uint8_t>& data){std::ofstream f(path,std::ios::binary);f.write(reinterpret_cast<const char*>(data.data()),data.size());return bool(f);};
 std::vector<DFCommand> cmds(df_journal_count(w));if(df_journal_copy(w,cmds.data(),cmds.size())!=int(cmds.size()))return false;
 Writer journal;journal.u(w->s.tick);journal.u(uint32_t(cmds.size()));for(auto c:cmds){journal.u(c.tick);journal.u(uint32_t(c.kind));journal.u(uint32_t(c.a));journal.u(uint32_t(c.b));journal.u(uint32_t(c.c));}
 return write(base+".initial",initial)&&write(base+".journal",journal.b)&&write(base+".expected",snap(w));
}
static int mixed_chain(){
 DFConfig c{16,16,8,3,42};World world(df_create(&c),df_destroy);CHECK(world);auto n=world.get();auto initial=snap(n);CHECK(!df_journal_begin(n)&&setup(n)&&!df_enable_built_kit_provenance(n)&&!df_enable_staircase_support(n));int z=n->dwarves[0].z;
 int column=n->index(7,7,z),wall=n->index(8,7,z),stair=n->index(7,7,z+1),floor=n->index(8,7,z+1),platform=n->index(11,10,z),bridge=n->index(13,10,z);
 CHECK(!df_place_wall(n,6,7,z)&&!df_place_wall(n,9,7,z)&&!df_set_stairs(n,5,7,z)&&!df_set_stairs(n,5,7,z+1));
 CHECK(infra(n,column,4)&&build(n,wall,7,true));CHECK(!df_designate_structural_stair(n,7,7,z+1,1,1));CHECK(!df_supply_structural_item(n,4,6,7,z+1));for(int t=0;t<500&&!n->builtKits.count(stair);++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));CHECK(n->builtKits.count(stair));CHECK(!df_designate_structural_infrastructure(n,8,7,z+1,2,1));CHECK(!df_supply_structural_item(n,4,9,7,z+1));for(int t=0;t<500&&!n->surfaceKits.count(floor);++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));CHECK(n->surfaceKits.count(floor));CHECK(infra(n,platform,2)&&infra(n,bridge,3));
 CHECK(!df_fluid_excavate(n,6,7,z)&&!df_fluid_excavate(n,9,7,z));CHECK(work_audit(n));auto cp=snap(n);World reference(df_load(cp.data(),cp.size()),df_destroy);CHECK(reference);reference->structureWorklistEnabled=false;
 auto excavate=[&](int x,int y,int zz){return !df_fluid_excavate(n,x,y,zz)&&!df_fluid_excavate(reference.get(),x,y,zz)&&equivalent(n,reference.get());};
 CHECK(excavate(7,7,z-1));CHECK(!n->destroyedColumns.count(column)&&!n->builtKits.at(wall).destroyed);
 CHECK(excavate(8,7,z-1));CHECK(n->destroyedColumns.count(column)&&n->builtKits.at(wall).destroyed&&n->builtKits.at(stair).destroyed&&n->destroyedSurfaces.count(floor));CHECK(!n->destroyedSurfaces.count(platform)&&!n->destroyedSurfaces.count(bridge));
 for(int t=0;t<10;++t)CHECK(!df_step(n,1)&&!df_step(reference.get(),1)&&equivalent(n,reference.get()));
 CHECK(n->items.size()==6);for(int j=0;j<4;++j)CHECK(n->items[j].uid==j+1&&n->items[j].state!=4);CHECK(n->items[4].state==4&&n->items[5].state==4);CHECK(checkpoint(n)&&replay(n,initial)&&export_fixture(n,initial,"mixed"));
 std::cout<<"mixed wall/column/stair/floor collapse; platform/bridge survive; ordered full-scan equivalence on every edit and 10 ticks PASS\n";return 0;
}
static int populated(){
 DFConfig c{64,32,8,64,73};World world(df_create(&c),df_destroy);CHECK(world);auto n=world.get();auto initial=snap(n);CHECK(!df_journal_begin(n)&&setup(n)&&!df_enable_built_kit_provenance(n)&&!df_enable_staircase_support(n));int z=n->dwarves[0].z;
 // Two structures per chunk, with distinct staging cells, 16 total.
 const int recipes[]={7,8,9,10,11,12,13,14};
 for(int cy=0;cy<2;++cy)for(int cx=0;cx<4;++cx)for(int j=0;j<2;++j){int x=cx*16+4+4*j,y=cy*16+8,r=recipes[(cy*8+cx*2+j)%8];int rc=r==7?df_designate_structural_wall(n,x,y,z,1):r<=10?df_designate_structural_stair(n,x,y,z,1,r-7):df_designate_structural_infrastructure(n,x,y,z,1,r-10);CHECK(!rc&&!df_supply_structural_item(n,4,x-1,y,z));}
 for(int t=0;t<500&&n->structureWork.size()<16;++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));
 std::cout<<"populated construction completed="<<n->structureWork.size()<<" tick="<<n->s.tick<<std::endl;
 CHECK(n->structureWork.size()==16&&n->items.size()==16);auto cp=snap(n);World reference(df_load(cp.data(),cp.size()),df_destroy);CHECK(reference);reference->structureWorklistEnabled=false;
 // Initialize both paths identically before measuring. A full invalidation is
 // deliberate here; the following edits use normal public commands.
 n->invalidate_surfaces();reference->invalidate_surfaces();CHECK(equivalent(n,reference.get()));
 auto v=n->structureCandidateVisits,rv=reference->structureCandidateVisits,bs=n->structureBootstrapVisits;uint64_t optNs=0,refNs=0;using clock=std::chrono::steady_clock;
 // One public foundation removal per chunk.
 for(int cy=0;cy<2;++cy)for(int cx=0;cx<4;++cx){int x=cx*16+4,y=cy*16+8;auto t=clock::now();int ra=df_fluid_excavate(n,x,y,z-1);optNs+=std::chrono::duration_cast<std::chrono::nanoseconds>(clock::now()-t).count();t=clock::now();int rb=df_fluid_excavate(reference.get(),x,y,z-1);refNs+=std::chrono::duration_cast<std::chrono::nanoseconds>(clock::now()-t).count();CHECK(!ra&&!rb&&equivalent(n,reference.get()));}
 auto localVisits=n->structureCandidateVisits-v,fullVisits=reference->structureCandidateVisits-rv;
 CHECK(localVisits<fullVisits&&n->structureBootstrapVisits==bs);
 for(int t=0;t<20;++t)CHECK(!df_step(n,1)&&!df_step(reference.get(),1)&&equivalent(n,reference.get()));
 CHECK(checkpoint(n)&&replay(n,initial)&&export_fixture(n,initial,"populated"));size_t alive=0;for(auto d:n->dwarves)alive+=d.health>0;
 std::cout<<"populated world 64x32x8 workers="<<n->dwarves.size()<<" alive="<<alive<<" 16 constructed structures, 8 support edits: worklist visits="<<localVisits<<" full-scan visits="<<fullVisits<<" opt_ns="<<optNs<<" ref_ns="<<refNs<<"; 20 post-edit ticks and replay equivalent PASS\n";return 0;
}
static int pending_pressure(){
 DFConfig c{64,32,8,64,73};World world(df_create(&c),df_destroy);CHECK(world);auto n=world.get();auto initial=snap(n);CHECK(!df_journal_begin(n)&&setup(n)&&!df_enable_built_kit_provenance(n)&&!df_enable_staircase_support(n));int z=n->dwarves[0].z;
 const int recipes[]={7,8,9,10,11,12,13,14};
 for(int cy=0;cy<2;++cy)for(int cx=0;cx<4;++cx)for(int j=0;j<3;++j){int x=cx*16+4+4*j,y=cy*16+8,r=recipes[(cy*12+cx*3+j)%8];int rc=r==7?df_designate_structural_wall(n,x,y,z,1):r<=10?df_designate_structural_stair(n,x,y,z,1,r-7):df_designate_structural_infrastructure(n,x,y,z,1,r-10);CHECK(!rc&&!df_supply_structural_item(n,4,x-1,y,z));}
 // Bounded scheduling pressure, not a requirement that every job complete.
 for(int t=0;t<500;++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));
 size_t completed=0,pending=0,alive=0;for(auto e:n->structuralWorkshops){if(e.second.orders)++pending;else ++completed;}for(auto d:n->dwarves)alive+=d.health>0;
 std::array<size_t,14> states{};for(auto item:n->items){CHECK(item.state>=0&&item.state<int(states.size()));++states[item.state];}
 CHECK(completed>0&&completed+pending==24&&n->structureWork.size()==completed&&n->items.size()==24&&states[4]==completed&&work_audit(n));
 CHECK(checkpoint(n)&&replay(n,initial)&&export_fixture(n,initial,"pressure"));
 std::cout<<"24-construction pressure (500 ticks): completed="<<completed<<" pending="<<pending<<" living="<<alive<<" loose="<<states[0]<<" reserved="<<states[1]<<" carried="<<states[2]<<" stored="<<states[3]<<" embedded="<<states[4]<<"; pending ownership and checkpoint/replay PASS\n";return 0;
}
int main(){return mixed_chain()||populated()||pending_pressure();}
