#define FE_EXTENDED_HYDRAULIC_NO_MAIN
#include "structural_extended_hydraulic.cpp"
#undef FE_EXTENDED_HYDRAULIC_NO_MAIN
#include <chrono>

// Controlled terrain fixtures isolate the hydraulic search from ordinary flow.
static bool enable_extended(DFWorld* n){return setup(n)&&!df_enable_unrestricted_hydrology(n)&&!df_enable_flooded_debris_impact(n)&&!df_enable_hydraulic_debris_burial(n)&&!df_enable_extended_hydraulic_displacement(n);}
static void terrain(DFWorld* n,int a,bool wall){auto& t=n->tiles[a];t.material=wall?1:0;t.hardness=wall?5:0;t.ore=0;t.stairs=0;n->tiles.changed(a);}
static void fill(DFWorld* n,int a,int depth){n->waterAdded+=depth; n->water_set(a,depth);}
static int budget_boundary(){
 DFConfig c{128,70,4,1,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();const int z=2;std::vector<int> path;
 for(int a=0;a<int(n->tiles.size());++a)terrain(n,a,true);
 for(int row=0;row<34;++row){int y=2*row;for(int k=0;k<c.width;++k){int x=row%2?c.width-1-k:k;path.push_back(n->index(x,y,z));}if(row<33)path.push_back(n->index(row%2?0:c.width-1,y+1,z));}
 for(int a:path)terrain(n,a,false);
 CHECK(enable_extended(n));
 // Capacity at the 4097th visited cell is out of budget. A partial transfer
 // at the 4096th cell must never be committed on failure.
 for(size_t i=0;i<path.size();++i)fill(n,path[i],i==0?3:i==4095?6:i==4096?0:7);
 CHECK(conserved(n));auto before=snap(n);auto p=n->plan_hydraulic_displacement(path[0]);
 CHECK(p.visited==4096&&p.budgetExhausted&&p.remaining==2&&p.used==1&&p.transfers[0].first==path[4095]&&p.transfers[0].second==1&&snap(n)==before);
 CHECK(!n->hydraulic_masonry_burial(path[0])&&snap(n)==before&&conserved(n));
 // Move two available units inside the admission boundary; exact final-cell success.
 n->water_move(path[4095],path[4096],2);CHECK(conserved(n));auto successBefore=snap(n);auto q=n->plan_hydraulic_displacement(path[0]);
 CHECK(q.visited==4096&&!q.budgetExhausted&&!q.remaining&&q.used==1&&q.transfers[0].first==path[4095]&&q.transfers[0].second==3&&snap(n)==successBefore);
 CHECK(n->hydraulic_masonry_burial(path[0])&&n->burial->buried(1)&&n->solid(path[0])&&n->tiles[path[4095]].water==7&&conserved(n)&&!df_audit_logistics(n));
 std::cout<<"budget: visits="<<p.visited<<" probes="<<p.neighborProbes<<" partial="<<p.transfers[0].second<<" unallocated="<<p.remaining<<"; failed plan byte-identical; exact final-cell success; volume="<<n->fluidVolume<<" PASS\n";
 return 0;
}
static int competing_capacity(int population){
 DFConfig c{population==2?8:64,population==2?8:32,6,population,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();const int z=3,a=n->index(2,3,z),m=a+1,b=a+2,plane=c.width*c.height;
 for(int zz=0;zz<c.levels;++zz)for(int y=0;y<8;++y)for(int x=0;x<8;++x)terrain(n,n->index(x,y,zz),true);
 // In the populated control the other 510 workers occupy the original dry surface.
 for(int i=2;i<population;++i){n->dwarves[i].x=10+(i-2)%50;n->dwarves[i].y=(i-2)/50;n->dwarves[i].z=z;}
 // Two landing columns, connected via a single receiving cell. Upper cells
 // are saturated; all other neighbors are solid. Setup is controlled.
 for(int t:{a,m,b,a+plane,b+plane})terrain(n,t,false);
 for(int i=0;i<2;++i){auto p=n->pos(i?b:a);n->dwarves[i].x=p[0];n->dwarves[i].y=p[1];n->dwarves[i].z=p[2];}
 CHECK(enable_extended(n));
 for(int t:{a,b})fill(n,t,3);fill(n,m,4);
 auto initial=snap(n);CHECK(checkpoint(n));CHECK(!df_journal_begin(n));
 // Reverse kit supply order: gravity must resolve the lower tile key first.
 CHECK(!df_supply_structural_item(n,4,4,3,z+1)&&!df_supply_structural_item(n,4,2,3,z+1));
 for(int x:{2,4})for(int k=0;k<7;++k)CHECK(!df_add_water(n,x,3,z+1));
 CHECK(!n->plan_hydraulic_displacement(a).remaining&&!n->plan_hydraulic_displacement(b).remaining);
 CHECK(!df_step(n,1)&&conserved(n)&&!df_audit_logistics(n));
 CHECK(n->burial->buried(1)&&!n->burial->buried(2)&&n->solid(a)&&!n->solid(b)&&n->impact.hits==2&&n->items.size()==2&&n->items[0].uid==1&&n->items[1].uid==2);
 CHECK(std::all_of(n->dwarves.begin(),n->dwarves.end(),[](const auto& d){return d.health>0;}));
 CHECK(checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,population==2?"competing_capacity":"competing_capacity_512"));
 std::cout<<"competing capacity population="<<population<<": first landing buried, second injury-only; volume="<<n->fluidVolume<<" hits="<<n->impact.hits<<"; original UIDs, checkpoint/replay PASS\n";
 if(population==512){
  auto cp=snap(n);World r(df_load(cp.data(),cp.size()),df_destroy);CHECK(r&&snap(r.get())==cp);
  // Open two safe approach corridors to the dry exterior, top down so no
  // unsupported roof remains. The burial tile itself is not excavated by command.
  for(int x:{2,4})for(int y=4;y<8;++y)for(int zz=c.levels-1;zz>=z;--zz){int t=n->index(x,y,zz);if(n->solid(t))CHECK(!df_fluid_excavate(n,x,y,zz)&&!df_fluid_excavate(r.get(),x,y,zz));}
  for(int x:{10,12})CHECK(!df_designate_structural_stockpile(n,x,10,z)&&!df_designate_structural_stockpile(r.get(),x,10,z));
  for(int t=0;t<250&&(n->burial->buried(1)||n->items[0].state!=3||n->items[1].state!=3);++t){CHECK(!df_step(n,1)&&!df_step(r.get(),1));if(t%10==0)CHECK(conserved(n)&&!df_audit_logistics(n)&&snap(n)==snap(r.get()));}
  std::cout<<"competing recovery tick="<<n->s.tick<<" burial="<<n->burial->buried(1)<<" rescues="<<n->rescueRecovered<<" states="<<n->items[0].state<<","<<n->items[1].state<<" volume="<<n->fluidVolume<<std::endl;
  CHECK(!n->burial->buried(1)&&n->rescueRecovered>=1&&n->items[0].uid==1&&n->items[1].uid==2&&n->items[0].state==3&&n->items[1].state==3&&conserved(n)&&n->fluidVolume==24&&!df_audit_logistics(n)&&std::all_of(n->dwarves.begin(),n->dwarves.end(),[](const auto& d){return d.health>0;}));
  CHECK(snap(n)==snap(r.get())&&checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,"competing_capacity_recovery_512"));
 }
 return 0;
}
// Reference reproduces feature 110's exact ordered search, including its
// post-limit frontier traversal. Only membership storage and early exit differ.
static DFWorld::HydraulicDisplacementPlan reference_plan(const DFWorld& n,int b){
 DFWorld::HydraulicDisplacementPlan r;r.remaining=n.tiles[b].water;
 std::set<int> visited{b};std::vector<int> frontier{b};
 for(size_t cursor=0;cursor<frontier.size()&&r.remaining;++cursor){auto ns=n.neighbors(frontier[cursor]);for(int k:{5,0,1,2,3,4}){
  ++r.neighborProbes;int a=ns[k];if(!n.water_cell(a)||n.hydraulic.count(a)||n.water_capacity(a)<=0||visited.count(a)||visited.size()>=4096)continue;
  visited.insert(a);int q=std::min(r.remaining,std::max(0,n.water_capacity(a)-n.tiles[a].water));if(q){r.transfers[r.used++]={a,q};r.remaining-=q;}if(!r.remaining)break;frontier.push_back(a);
 }}r.visited=visited.size();r.budgetExhausted=r.remaining>0&&r.visited==4096;return r;
}
static int branching_comparison(){
 DFConfig c{64,64,6,1,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();CHECK(enable_extended(n));
 int source=n->index(0,0,3);for(int a=0;a<int(n->tiles.size());++a)if(n->water_cell(a))fill(n,a,a==source?3:7);
 auto old=reference_plan(*n,source),cur=n->plan_hydraulic_displacement(source);
 CHECK(old.visited==4096&&old.budgetExhausted&&cur.visited==old.visited&&cur.remaining==old.remaining&&cur.transfers==old.transfers&&cur.neighborProbes<old.neighborProbes);
 // Deterministic varied partial capacities, including split receiving plans.
 uint32_t rng=47;int cases=0;
 for(int i=0;i<64;++i){std::vector<int> changed;for(int j=0;j<8;++j){rng=rng*1664525u+1013904223u;int a=n->index(int(rng%63),int((rng>>8)%64),3+int((rng>>16)%3));if(a==source||!n->water_cell(a)||n->tiles[a].water!=7)continue;n->water_set(a,7-int(1+(rng>>24)%7));changed.push_back(a);}
  auto r=reference_plan(*n,source),p=n->plan_hydraulic_displacement(source);CHECK(r.visited==p.visited&&r.used==p.used&&r.remaining==p.remaining&&r.transfers==p.transfers&&r.budgetExhausted==p.budgetExhausted);for(int a:changed)n->water_set(a,7);++cases;
 }
 CHECK(conserved(n));auto before=snap(n);using Clock=std::chrono::steady_clock;std::vector<double> aTimes,bTimes;size_t sink=0;
 for(int i=0;i<31;++i){auto t=Clock::now();sink+=reference_plan(*n,source).neighborProbes;auto u=Clock::now();sink+=n->plan_hydraulic_displacement(source).neighborProbes;auto v=Clock::now();aTimes.push_back(std::chrono::duration<double,std::micro>(u-t).count());bTimes.push_back(std::chrono::duration<double,std::micro>(v-u).count());}
 std::sort(aTimes.begin(),aTimes.end());std::sort(bTimes.begin(),bTimes.end());CHECK(sink==31*(old.neighborProbes+cur.neighborProbes)&&snap(n)==before);
 std::cout<<"branching: "<<cases<<" varied plans exact; saturated reference probes="<<old.neighborProbes<<" new probes="<<cur.neighborProbes<<"; median reference us="<<aTimes[15]<<" new us="<<bTimes[15]<<" PASS\n";return 0;
}
int main(){return budget_boundary()||competing_capacity(2)||competing_capacity(512)||branching_comparison();}
