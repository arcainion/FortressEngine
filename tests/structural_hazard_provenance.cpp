#include <string>
#define FE_SCHEDULED_DEMOLITION_NO_MAIN
#include "structural_scheduled_demolition.cpp"
#undef FE_SCHEDULED_DEMOLITION_NO_MAIN
static_assert(sizeof(DFDeconstructionDetail)==32);
static int causes(){
 DFConfig c{16,16,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();CHECK(df_enable_structural_history_causes(n)==-2&&general(n));auto initial=snap(n);CHECK(!df_journal_begin(n)&&!df_enable_structural_history(n));int x=7,y=7,z=n->dwarves[0].z,a=n->index(x,y,z),upper=n->index(x,y,z+1);
 CHECK(!df_place_wall(n,x-1,y,z)&&stairs(n,x-2,y,z)&&stairs(n,x-2,y,z+1));
 CHECK(!df_designate_structural_wall(n,x,y,z,3)&&!df_supply_structural_item(n,4,1,1,z));for(int t=0;t<300&&!live(n,a);++t)CHECK(run_ticks(n,1));CHECK(live(n,a));
 CHECK(!df_designate_structural_stair(n,x,y,z+1,1,1)&&!df_supply_structural_item(n,4,1,1,z));for(int t=0;t<400&&!live(n,upper);++t)CHECK(run_ticks(n,1));CHECK(live(n,upper));
 CHECK(!df_designate_structural_stockpile(n,x+1,y,z)&&!df_designate_structural_stockpile(n,x+2,y,z));auto before=snap(n);World old(df_load(before.data(),before.size()),df_destroy);CHECK(old);int j=df_journal_count(n);CHECK(!df_enable_structural_history_causes(n)&&!df_enable_structural_history_causes(n)&&df_journal_count(n)==j+1&&snap(n)[4]==105&&checkpoint(n));
 CHECK(!df_fluid_excavate(old.get(),x,y,z)&&history(old.get(),a,{1,2,3})&&history(old.get(),upper,{1,2,3}));
 CHECK(!df_fluid_excavate(n,x,y,z)&&history(n,a,{1,2,7})&&history(n,upper,{1,2,9})&&!live(n,a)&&!live(n,upper)&&checkpoint(n));
 auto cp=snap(n);auto bad=cp; // event 3 = upper destruction or wall destruction depending on ordering: edit known wall record by lookup
 for(size_t k=0;k<n->structuralEvents.size();++k)if(n->structuralEvents[k].kind==7){bad=cp;overwrite(bad,20+28*k+4,8);CHECK(!df_load(bad.data(),bad.size()));bad=cp;overwrite(bad,20+28*k+4,10);CHECK(!df_load(bad.data(),bad.size()));}
 bad=cp;overwrite(bad,4,100);CHECK(!df_load(bad.data(),bad.size()));
 DFCommand malformed{uint32_t(n->s.tick),136,1,0,0};CHECK(!df_replay(cp.data(),cp.size(),&malformed,1,n->s.tick));
 World r(df_load(cp.data(),cp.size()),df_destroy);CHECK(r);int wallTick=-1;for(int t=0;t<400&&!live(n,upper);++t){CHECK(run_ticks(n,1)&&run_ticks(r.get(),1)&&snap(n)==snap(r.get()));if(wallTick<0&&live(n,a))wallTick=n->s.tick;}
 CHECK(live(n,a)&&live(n,upper)&&provenance(n,a,2,7,1)&&provenance(n,upper,2,8,2)&&history(n,a,{1,2,7,4})&&history(n,upper,{1,2,9,4}));int stairTick=n->s.tick;
 CHECK(!df_remove_stairs(n,x,y,z+1)&&history(n,upper,{1,2,9,4,8})&&!df_abandon_structural_construction(n,x,y,z+1)&&history(n,upper,{1,2,9,4,8,5}));
 CHECK(!df_enable_scheduled_demolition(n)&&!df_enable_resilient_demolition(n)&&!df_enable_demolition_evacuation(n)&&!df_enable_region_evacuation(n)&&checkpoint(n));
 CHECK(!df_guarded_structural_deconstruction(n,x,y,z)&&history(n,a,{1,2,7,4,6,5})&&checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,"cause_foundation_history"));
 std::cout<<"direct excavation 7, dependent loss 9, stair removal 8, intentional demolition 6; original foundation/stair UIDs rebuilt ticks "<<wallTick<<","<<stairTick<<"; nested history 105 in envelope 104\n";return 0;
}
static int detailed(){
 DFConfig c{16,16,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();CHECK(init(n));auto initial=snap(n);CHECK(!df_journal_begin(n)&&!df_enable_structural_history_causes(n));int x=7,y=7,z=n->dwarves[0].z,a=n->index(x,y,z),upper=n->index(x,y,z+1);
 CHECK(!df_place_wall(n,x-1,y,z)&&stairs(n,x-2,y,z)&&stairs(n,x-2,y,z+1));CHECK(!df_designate_structural_infrastructure(n,x,y,z,3,4)&&!df_supply_structural_item(n,4,1,1,z));for(int t=0;t<300&&!infra_live(n,a,4);++t)CHECK(run_ticks(n,1));CHECK(infra_live(n,a,4));
 CHECK(!df_designate_structural_infrastructure(n,x,y,z+1,1,1)&&!df_supply_structural_item(n,4,1,1,z));for(int t=0;t<400&&!infra_live(n,upper,1);++t)CHECK(run_ticks(n,1));CHECK(infra_live(n,upper,1));
 CHECK(!df_designate_structural_stockpile(n,x+1,y,z)&&!df_designate_structural_stockpile(n,x+2,y,z));CHECK(replay(n,initial));
 // Staged worker exposure fixture, no internal movement after checkpoint.
 for(size_t j=0;j<n->dwarves.size();++j){n->release(j);n->drop_haul(j);n->release_build(j);n->release_nutrition(j);}auto& d=n->dwarves[0];d.x=x;d.y=y;d.z=z+1;
 auto start=snap(n);w.reset(df_load(start.data(),start.size()));CHECK(w);n=w.get();CHECK(!df_journal_begin(n));DFDeconstructionImpact impact{},aggregate{};
 int count=df_preview_structural_deconstruction_details(n,x,y,z,&impact,nullptr,0);CHECK(count>=3&&impact.dependent_losses==1&&impact.workers_affected==1&&impact.falling_items>=1);CHECK(!df_preview_structural_deconstruction(n,x,y,z,&aggregate)&&!std::memcmp(&impact,&aggregate,sizeof impact));
 std::vector<DFDeconstructionDetail> records(count);CHECK(df_preview_structural_deconstruction_details(n,x,y,z,&impact,records.data(),count)==count);CHECK(records[0].kind==1&&records[0].id==2&&records[0].z==z+1&&records[1].kind==2&&records[1].id==1&&records[1].z==z+1&&records[1].to_z==z);
 std::vector<DFDeconstructionDetail> sentinel(count);sentinel[0].kind=99;CHECK(df_preview_structural_deconstruction_details(n,x,y,z,&impact,sentinel.data(),count-1)==-1&&sentinel[0].kind==99);CHECK(df_preview_structural_deconstruction_details(n,x,y,z,&impact,nullptr,1)==-1);
 CHECK(snap(n)==start&&df_journal_count(n)==0&&df_guarded_structural_deconstruction(n,x,y,z)==-2&&snap(n)==start);
 CHECK(df_preview_structural_deconstruction_details(n,x,y,z+1,&impact,nullptr,0)==-2&&snap(n)==start);CHECK(df_preview_structural_deconstruction_details(n,0,0,0,&impact,nullptr,0)==-2);
 CHECK(!df_deconstruct_structural_construction(n,x,y,z)&&run_ticks(n,1)&&!infra_live(n,a,4)&&!infra_live(n,upper,1)&&n->dwarves[0].z==z&&n->dwarves[0].health>0&&history(n,a,{1,2,6,5})&&history(n,upper,{1,2,9})&&checkpoint(n)&&replay(n,start)&&write_extended_fixture(n,start,"hazard_dependent_impact"));
 std::cout<<"predicted "<<count<<" details, dependent floor UID 2, worker 1 fall one level; actual collapse and fall confirmed\n";return 0;
}
static int foundation_rescue(){
 DFConfig c{32,32,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();int x=14,y=14,z=n->dwarves[0].z,mid=z+1,sz=z+2;
 CHECK(general(n)&&!df_enable_structural_history(n)&&!df_enable_structural_history_causes(n));auto start=snap(n);CHECK(!df_journal_begin(n));int foundation=n->index(x+6,y,z),low=n->index(x+6,y,mid),high=n->index(x+6,y,sz);
 CHECK(!df_designate_structural_wall(n,x+6,y,z,2)&&!df_supply_structural_item(n,4,1,1,z));for(int t=0;t<400&&!live(n,foundation);++t)CHECK(run_ticks(n,1));CHECK(live(n,foundation));
 for(int i=x+2;i<=x+6;++i)CHECK(!df_place_wall(n,i,y+1,z));for(int i=x+3;i<x+6;++i)CHECK(!df_place_wall(n,i,y,z));
 CHECK(!df_place_wall(n,x+6,y-1,z)&&!df_place_wall(n,x+6,y-1,mid));for(int l=z;l<=sz;++l)CHECK(stairs(n,x+6,y-2,l));for(int i=x+2;i<=x+6;++i)CHECK(stairs(n,i,y+2,mid));CHECK(stairs(n,x+6,y+2,z));
 std::array<std::array<int,4>,4> sites{{{{x+2,z,1,0}},{{x+2,mid,2,4}},{{x+6,mid,1,4}},{{x+6,sz,2,3}}}};
 for(auto p:sites){int a=n->index(p[0],y,p[1]);CHECK(!df_designate_structural_stair(n,p[0],y,p[1],p[3],p[2])&&!df_supply_structural_item(n,4,1,1,z));for(int t=0;t<500&&!live(n,a);++t)CHECK(run_ticks(n,1));CHECK(live(n,a));}
 CHECK(checkpoint(n)&&replay(n,start));CHECK(!df_designate_structural_stockpile(n,x+7,y+1,z)&&!df_designate_structural_stockpile(n,x+8,y,z)&&!df_designate_structural_stockpile(n,x+8,y+1,z));
 for(size_t j=0;j<2;++j){n->release(j);n->drop_haul(j);n->release_build(j);n->release_nutrition(j);auto& d=n->dwarves[j];d.x=x+(j?6:0);d.y=y;d.z=j?sz:z;}
 auto initial=snap(n);w.reset(df_load(initial.data(),initial.size()));CHECK(w);n=w.get();CHECK(!df_journal_begin(n)&&disaster(n,x,y,z));CHECK(run_ticks(n,1)&&n->burial->buried(1)&&n->generalDigs.size()==1&&n->dwarves[1].z==mid);int rescueTick=n->s.tick;std::cout<<"rescue active at "<<rescueTick<<" worker "<<n->dwarves[1].x<<","<<n->dwarves[1].y<<","<<n->dwarves[1].z<<" foundation "<<x+6<<","<<y<<","<<z<<std::endl;
 auto before=snap(n);DFDeconstructionImpact impact{};int count=df_preview_structural_deconstruction_details(n,x+6,y,z,&impact,nullptr,0);std::cout<<"preview "<<count<<" losses "<<impact.dependent_losses<<" workers "<<impact.workers_affected<<" rescue "<<impact.rescue_assignments_lost<<std::endl;CHECK(count==5&&impact.dependent_losses==2&&impact.workers_affected==1&&impact.rescue_assignments_lost==1&&snap(n)==before);
 CHECK(!df_fluid_excavate(n,x+6,y,z)&&!live(n,foundation)&&!live(n,low)&&!live(n,high)&&n->generalDigs.empty()&&history(n,foundation,{1,2,7})&&history(n,low,{1,2,9})&&history(n,high,{1,2,9}));int previousZ=n->dwarves[1].z;auto cp=snap(n);World r(df_load(cp.data(),cp.size()),df_destroy);CHECK(r);int recovered=-1,wallTick=-1,stairsTick=-1;bool fell=false;
 for(int t=0;t<250;++t){CHECK(run_ticks(n,1)&&run_ticks(r.get(),1)&&snap(n)==snap(r.get()));if(n->dwarves[1].z<previousZ)fell=true;if(recovered<0&&!n->burial->buried(1))recovered=n->s.tick;if(wallTick<0&&live(n,foundation))wallTick=n->s.tick;if(stairsTick<0&&live(n,low)&&live(n,high))stairsTick=n->s.tick;if(recovered>=0&&stairsTick>=0)break;}
 std::cout<<"actual fall="<<fell<<" recovered="<<recovered<<" foundation="<<wallTick<<" stairs="<<stairsTick<<" health="<<n->dwarves[0].health<<","<<n->dwarves[1].health<<std::endl;
 CHECK(fell&&recovered>=0&&wallTick>recovered&&stairsTick>wallTick&&n->rescueRecovered==1&&n->dwarves[0].health&&n->dwarves[1].health&&history(n,foundation,{1,2,7,4})&&history(n,low,{1,2,9,4})&&history(n,high,{1,2,9,4})&&n->items.size()==6&&std::count_if(n->items.begin(),n->items.end(),[](const auto& i){return i.state==4;})==5&&checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,"active_rescue_physical_foundation"));return 0;
}
int main(int argc,char** argv){std::string m=argc>1?argv[1]:"causes";return m=="details"?detailed():m=="rescue"?foundation_rescue():causes();}
