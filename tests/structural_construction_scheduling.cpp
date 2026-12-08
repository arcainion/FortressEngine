#include <string>
#define FE_DEPENDENCY_NO_MAIN
#include "structural_dependency_propagation.cpp"
#undef FE_DEPENDENCY_NO_MAIN
#include <chrono>

// Reproduce exactly the feature-97 pressure fixture when workers=64 and jobs=24.
static int pressure(int workers,int jobs,bool enabled){
 const int width=64,height=jobs==64?64:32,perChunk=jobs==24?3:4;
 DFConfig c{width,height,8,workers,73};World world(df_create(&c),df_destroy);CHECK(world);auto n=world.get();auto initial=snap(n);
 CHECK(df_enable_fair_construction_scheduling(n)==-2);
 CHECK(!df_journal_begin(n)&&setup(n)&&!df_enable_built_kit_provenance(n)&&!df_enable_staircase_support(n));
 if(enabled)CHECK(!df_enable_fair_construction_scheduling(n)&&!df_enable_fair_construction_scheduling(n));
 std::vector<std::pair<int,int>> targets;int z=n->dwarves[0].z;const int recipes[]={7,8,9,10,11,12,13,14};int j=0;
 for(int cy=0;cy<height/16;++cy)for(int cx=0;cx<4;++cx)for(int k=0;k<perChunk;++k){int x=cx*16+(perChunk==3?4:2)+4*k,y=cy*16+8,r=recipes[j++%8];int rc=r==7?df_designate_structural_wall(n,x,y,z,1):r<=10?df_designate_structural_stair(n,x,y,z,1,r-7):df_designate_structural_infrastructure(n,x,y,z,1,r-10);CHECK(!rc&&!df_supply_structural_item(n,4,x-1,y,z));targets.emplace_back(n->index(x,y,z),r);}
 CHECK(j==jobs);auto cp=snap(n);CHECK(cp[4]==(enabled?70:69));CHECK(checkpoint(n));if(enabled){CHECK(reject(cp,8,1)&&reject(cp,16,68));}
 auto start=std::chrono::steady_clock::now();int firstComplete=-1;
 for(int t=0;t<500;++t){CHECK(!df_step(n,1)&&!df_audit_logistics(n));if(n->structureWork.size()==size_t(jobs)){firstComplete=int(n->s.tick);break;}}
 auto ms=std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now()-start).count();
 size_t completed=0,pending=0,alive=0;for(auto e:n->structuralWorkshops){if(e.second.orders)++pending;else ++completed;}for(auto d:n->dwarves)alive+=d.health>0;
 std::array<size_t,14> states{};for(auto item:n->items){CHECK(item.state>=0&&item.state<int(states.size()));++states[item.state];}
 std::cout<<"mode="<<enabled<<" workers="<<workers<<" jobs="<<jobs<<" completed="<<completed<<" pending="<<pending<<" alive="<<alive<<" embedded="<<states[4]<<" loose="<<states[0]<<" tick="<<n->s.tick<<" first_all_complete="<<firstComplete<<" elapsed_ms="<<ms<<std::endl;
 CHECK(completed+pending==size_t(jobs)&&n->structureWork.size()==completed&&n->items.size()==size_t(jobs)&&states[4]==completed&&audit_index(n));
 for(size_t k=0;k<n->items.size();++k)CHECK(n->items[k].uid==int(k+1));
 if(!enabled){CHECK(completed==16&&pending==8);size_t ready=0,readyInLegacyWindow=0;for(auto e:n->structuralWorkshops){if(e.second.orders&&n->freeStockpiles.count(e.first)&&n->construction_clear(e.first))++ready;}auto ws=n->structuralWorkshops.lower_bound(int((uint64_t(n->s.tick)+1)%n->tiles.size()));if(ws==n->structuralWorkshops.end())ws=n->structuralWorkshops.begin();for(int k=0;k<16;++k){if(ws->second.orders&&n->freeStockpiles.count(ws->first)&&n->construction_clear(ws->first))++readyInLegacyWindow;if(++ws==n->structuralWorkshops.end())ws=n->structuralWorkshops.begin();}std::cout<<"legacy ready pending="<<ready<<" ready in first 16 probe window="<<readyInLegacyWindow<<std::endl;CHECK(ready==8&&readyInLegacyWindow==0);}
 CHECK(checkpoint(n)&&replay(n,initial));
 // Restore and compare a continuation, not merely an immediate re-save.
 cp=snap(n);World restored(df_load(cp.data(),cp.size()),df_destroy);CHECK(restored);for(int t=0;t<5;++t)CHECK(!df_step(n,1)&&!df_step(restored.get(),1)&&!df_audit_logistics(n)&&snap(n)==snap(restored.get()));
 if(enabled){CHECK(completed==size_t(jobs)&&alive==size_t(workers));for(size_t k=0;k<targets.size();++k){auto [a,r]=targets[k];int item=r<=10?n->builtKits.at(a).item:r==14?n->columnKits.at(a):n->surfaceKits.at(a);CHECK(item==int(k));}std::cout<<"exact staging-kit provenance "<<targets.size()<<"/"<<targets.size()<<" PASS\n";}
 return 0;
}
static int interruption(){
 DFConfig c{32,16,8,2,42};World world(df_create(&c),df_destroy);CHECK(world);auto n=world.get();auto initial=snap(n);
 CHECK(!df_journal_begin(n)&&setup(n)&&!df_enable_built_kit_provenance(n)&&!df_enable_staircase_support(n)&&!df_enable_fair_construction_scheduling(n));int z=n->dwarves[0].z;
 int wall=n->index(7,7,z),stair=n->index(23,10,z);CHECK(!df_designate_structural_wall(n,7,7,z,1));
 // Earlier UID is distant; the second kit is at the exact staging tile.
 CHECK(!df_supply_structural_item(n,4,1,1,z)&&!df_supply_structural_item(n,4,6,7,z));
 for(int t=0;t<300&&!n->builtKits.count(wall);++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));
 CHECK(record(n,wall,2,1)&&n->items[0].state!=4);
 // Only the distant original UID remains for the new job. Observe a live reservation.
 CHECK(!df_designate_structural_stair(n,23,10,z,1,1));for(int t=0;t<300&&n->items[0].state!=1&&n->items[0].state!=2;++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));
 CHECK(n->items[0].state==1||n->items[0].state==2);auto cp=snap(n);World restored(df_load(cp.data(),cp.size()),df_destroy);CHECK(restored&&snap(restored.get())==cp);
 CHECK(!df_fluid_excavate(n,23,10,z-1)&&!df_fluid_excavate(restored.get(),23,10,z-1));
 for(int t=0;t<10;++t)CHECK(!df_step(n,1)&&!df_step(restored.get(),1)&&!df_audit_logistics(n)&&!df_audit_logistics(restored.get())&&snap(n)==snap(restored.get()));
 CHECK(!n->builtKits.count(stair)&&n->items[0].state==0&&n->items[0].destination==-1);
 CHECK(!df_place_wall(n,23,10,z-1)&&!df_place_wall(restored.get(),23,10,z-1));
 for(int t=0;t<500&&!n->builtKits.count(stair);++t)CHECK(!df_step(n,1)&&!df_step(restored.get(),1)&&!df_audit_logistics(n)&&snap(n)==snap(restored.get()));
 CHECK(record(n,stair,1,1)&&n->items.size()==2&&checkpoint(n)&&replay(n,initial));
 std::cout<<"staging preference selected UID 2 over distant UID 1; support loss released active UID 1, checkpoint continuation and autonomous reuse after repair PASS tick="<<n->s.tick<<std::endl;return 0;
}
int main(int argc,char** argv){if(argc==4)return pressure(std::stoi(argv[1]),std::stoi(argv[2]),std::stoi(argv[3])!=0);return pressure(64,24,false)||pressure(64,24,true)||pressure(128,32,true)||pressure(256,64,true)||pressure(512,64,true)||interruption();}
