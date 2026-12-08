#include <string>
#define FE_SCHEDULED_DEMOLITION_NO_MAIN
#include "structural_scheduled_demolition.cpp"
#undef FE_SCHEDULED_DEMOLITION_NO_MAIN
static int fatal_foundation(){
 DFConfig c{32,32,8,3,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();int x=14,y=14,z=n->dwarves[0].z,mid=z+1,sz=z+2;
 CHECK(general(n)&&!df_enable_structural_history(n)&&!df_enable_structural_history_causes(n));auto start=snap(n);CHECK(!df_journal_begin(n));int foundation=n->index(x+6,y,z),low=n->index(x+6,y,mid),high=n->index(x+6,y,sz);
 CHECK(!df_designate_structural_wall(n,x+6,y,z,2)&&!df_supply_structural_item(n,4,1,1,z));for(int t=0;t<400&&!live(n,foundation);++t)CHECK(run_ticks(n,1));CHECK(live(n,foundation));
 for(int i=x+2;i<=x+6;++i)CHECK(!df_place_wall(n,i,y+1,z));for(int i=x+3;i<x+6;++i)CHECK(!df_place_wall(n,i,y,z));
 CHECK(!df_place_wall(n,x+6,y-1,z)&&!df_place_wall(n,x+6,y-1,mid));for(int l=z;l<=sz;++l)CHECK(stairs(n,x+6,y-2,l));for(int i=x+2;i<=x+6;++i)CHECK(stairs(n,i,y+2,mid));CHECK(stairs(n,x+6,y+2,z));
 std::array<std::array<int,4>,4> sites{{{{x+2,z,1,0}},{{x+2,mid,2,4}},{{x+6,mid,1,4}},{{x+6,sz,2,3}}}};
 for(auto p:sites){int a=n->index(p[0],y,p[1]);CHECK(!df_designate_structural_stair(n,p[0],y,p[1],p[3],p[2])&&!df_supply_structural_item(n,4,1,1,z));for(int t=0;t<500&&!live(n,a);++t)CHECK(run_ticks(n,1));CHECK(live(n,a));}
 CHECK(checkpoint(n)&&replay(n,start));CHECK(!df_designate_structural_stockpile(n,x+7,y+1,z)&&!df_designate_structural_stockpile(n,x+8,y,z)&&!df_designate_structural_stockpile(n,x+8,y+1,z));
 for(int i=2;i<=6;++i)CHECK(stairs(n,x-i,y,mid));CHECK(stairs(n,x-6,y,sz)&&stairs(n,x-2,y,z));
 for(size_t j=0;j<3;++j){n->release(j);n->drop_haul(j);n->release_build(j);n->release_nutrition(j);auto& d=n->dwarves[j];d.x=x+(j==1?6:j==2?-6:0);d.y=y;d.z=j?sz:z;if(j==1)d.health=200;}
 auto initial=snap(n);w.reset(df_load(initial.data(),initial.size()));CHECK(w);n=w.get();CHECK(!df_journal_begin(n)&&disaster(n,x,y,z));CHECK(run_ticks(n,1)&&n->burial->buried(1)&&n->generalDigs.size()==1&&n->generalDigs[0].worker==2&&n->dwarves[1].z==mid);int rescueTick=n->s.tick;std::cout<<"rescue active at "<<rescueTick<<" worker "<<n->dwarves[1].x<<","<<n->dwarves[1].y<<","<<n->dwarves[1].z<<" foundation "<<x+6<<","<<y<<","<<z<<std::endl;
 auto before=snap(n);World old(df_load(before.data(),before.size()),df_destroy);CHECK(old);CHECK(!df_enable_fatal_recovery(n)&&!df_enable_fatal_recovery(n)&&snap(n)[4]==109&&checkpoint(n));before=snap(n);DFDeconstructionImpact impact{};int count=df_preview_structural_deconstruction_details(n,x+6,y,z,&impact,nullptr,0);std::cout<<"preview "<<count<<" losses "<<impact.dependent_losses<<" workers "<<impact.workers_affected<<" rescue "<<impact.rescue_assignments_lost<<std::endl;CHECK(count==5&&impact.dependent_losses==2&&impact.workers_affected==1&&impact.rescue_assignments_lost==1&&snap(n)==before);
 CHECK(!df_fluid_excavate(old.get(),x+6,y,z));CHECK(!df_fluid_excavate(n,x+6,y,z)&&!live(n,foundation)&&!live(n,low)&&!live(n,high)&&n->generalDigs.empty()&&history(n,foundation,{1,2,7})&&history(n,low,{1,2,9})&&history(n,high,{1,2,9}));int previousZ=n->dwarves[1].z;auto cp=snap(n);World r(df_load(cp.data(),cp.size()),df_destroy);CHECK(r);int recovered=-1,wallTick=-1,stairsTick=-1,replacementTick=-1;bool fell=false;
 for(int t=0;t<250;++t){CHECK(run_ticks(old.get(),1)&&run_ticks(n,1)&&run_ticks(r.get(),1)&&snap(n)==snap(r.get()));if(n->dwarves[1].z<previousZ)fell=true;for(auto& g:n->generalDigs)if(g.worker==3&&g.victim==1&&replacementTick<0)replacementTick=n->s.tick;for(auto& g:n->rescueJobs.jobs())if(g.second.worker==3&&g.second.victim==1&&replacementTick<0)replacementTick=n->s.tick;if(recovered<0&&!n->burial->buried(1))recovered=n->s.tick;if(wallTick<0&&live(n,foundation))wallTick=n->s.tick;if(stairsTick<0&&live(n,low)&&live(n,high))stairsTick=n->s.tick;if(recovered>=0&&stairsTick>=0)break;}
 std::cout<<"actual fall="<<fell<<" recovered="<<recovered<<" replacement="<<replacementTick<<" foundation="<<wallTick<<" stairs="<<stairsTick<<" health="<<n->dwarves[0].health<<","<<n->dwarves[1].health<<std::endl;
 CHECK(!live(old.get(),foundation)&&!old->dwarves[1].health&&!old->burial->buried(1));
 CHECK(fell&&replacementTick>rescueTick&&recovered>replacementTick&&wallTick>0&&stairsTick>wallTick&&n->rescueRecovered==1&&n->dwarves[0].health&&!n->dwarves[1].health&&n->dwarves[2].health);
 for(int a:{foundation,low,high}){std::cout<<"site "<<a<<" events";for(auto v:n->structuralEvents)if(n->index(v.x,v.y,v.z)==a)std::cout<<" "<<v.kind<<":"<<v.uid;std::cout<<std::endl;}
 CHECK(history(n,foundation,{1,2,7,4}));CHECK(history(n,low,{1,2,9,4}));CHECK(history(n,high,{1,2,9,4}));CHECK(n->items.size()==6);CHECK(std::count_if(n->items.begin(),n->items.end(),[](const auto& i){return i.state==4;})==5);CHECK(n->burial->buried(2)&&n->solid(foundation)&&n->index(n->dwarves[1].x,n->dwarves[1].y,n->dwarves[1].z)==foundation);CHECK(checkpoint(n));CHECK(replay(n,initial));CHECK(write_extended_fixture(n,initial,"fatal_physical_foundation_replacement"));
 // Clearing a deceased occupancy must not register a successful living rescue.
 auto repaired=snap(n);World cleared(df_load(repaired.data(),repaired.size()),df_destroy);CHECK(cleared&&!df_fluid_excavate(cleared.get(),x+6,y,z)&&!cleared->burial->buried(2)&&cleared->rescueRecovered==1&&checkpoint(cleared.get()));return 0;
}
static int dependent_repair(){
 const bool dependent=true;
 DFConfig c{32,32,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();int x=14,y=14,z=n->dwarves[0].z,mid=z+1,sz=z+2;
 CHECK(general(n)&&!df_enable_structural_history(n)&&!df_enable_structural_history_causes(n));auto start=snap(n);CHECK(!df_journal_begin(n));
 // Grounded staging floors and a separate primitive access shaft.
 // The four final endpoints themselves are never primitive stairs.
 for(int i=x+2;i<=x+6;++i)CHECK(!df_place_wall(n,i,y+1,z));
 for(int i=x+3;i<=x+6;++i)CHECK(!df_place_wall(n,i,y,z));
 CHECK(!df_place_wall(n,x+6,y-1,z)&&!df_place_wall(n,x+6,y-1,mid));
 for(int l=z;l<=sz;++l)CHECK(stairs(n,x+6,y-2,l));
 for(int i=x+2;i<=x+6;++i)CHECK(stairs(n,i,y+2,mid));
 CHECK(stairs(n,x+6,y+2,z));
 // Build lower endpoints before upper ones: physical stairs carry the load.
 std::array<std::array<int,4>,4> sites{{{{x+2,z,1,0}},{{x+2,mid,2,4}},{{x+6,mid,1,4}},{{x+6,sz,2,3}}}};
 for(auto p:sites){int a=n->index(p[0],y,p[1]);int rc=df_designate_structural_stair(n,p[0],y,p[1],p[3],p[2]);std::cout<<"designation "<<p[0]<<","<<p[1]<<" rc="<<rc<<" supported="<<n->staircase_supported(a)<<std::endl;CHECK(!rc&&!df_supply_structural_item(n,4,1,1,z));for(int t=0;t<500&&!n->builtKits.count(a);++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));std::cout<<"construction site "<<p[0]<<","<<p[1]<<" tick="<<n->s.tick<<" built="<<n->builtKits.count(a)<<std::endl;CHECK(n->builtKits.count(a)&&!n->builtKits.at(a).destroyed);}
 CHECK(n->access_vertical_edge(n->index(x+6,y,sz),n->index(x+6,y,mid))&&n->access_vertical_edge(n->index(x+2,y,mid),n->index(x+2,y,z)));
 if(dependent){CHECK(!df_remove_stairs(n,x+6,y-2,z)&&!df_remove_stairs(n,x+6,y+2,z));CHECK(!df_supply_structural_item(n,4,x+2,y+1,mid));}
 CHECK(checkpoint(n)&&replay(n,start)&&write_extended_fixture(n,start,"closure_dependent_construction"));
 for(size_t j=0;j<2;++j){n->release(j);n->drop_haul(j);n->release_build(j);n->release_nutrition(j);auto& d=n->dwarves[j];d.x=x+(j?6:0);d.y=y;d.z=j?sz:z;}
 auto initial=snap(n);w.reset(df_load(initial.data(),initial.size()));CHECK(w&&snap(w.get())==initial);n=w.get();CHECK(!df_journal_begin(n)&&disaster(n,x,y,z));
 CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&n->burial->buried(1)&&n->generalDigs.size()==1&&n->dwarves[1].z==mid);
 int destroyed=n->index(x+2,y,mid);auto kit=n->builtKits.at(destroyed).item;
 CHECK(!df_remove_stairs(n,x+2,y,mid)&&n->builtKits.at(destroyed).destroyed&&n->generalDigs.empty());CHECK(!df_set_reconstruction_enabled(n,x+2,y,mid,1));
 auto cp=snap(n);World disabled(df_load(cp.data(),cp.size()),df_destroy);CHECK(disabled&& !df_set_reconstruction_enabled(disabled.get(),x+2,y,mid,0));World r(df_load(cp.data(),cp.size()),df_destroy);CHECK(r&&snap(r.get())==cp);
 int rebuilt=-1,recovered=-1;bool usedRebuiltEdge=false;for(int t=0;t<110&&(n->builtKits.at(destroyed).destroyed||n->burial->buried(1));++t){CHECK(!df_step(n,1)&&!df_step(r.get(),1)&&snap(n)==snap(r.get())&&!df_audit_logistics(n)&&n->accessSearchOps<=4096);CHECK(run_ticks(disabled.get(),1)&&disabled->burial->buried(1)&&!live(disabled.get(),destroyed)&&disabled->dwarves[0].health);if(dependent&&n->builtKits.at(destroyed).destroyed)CHECK(n->generalDigs.empty()&&n->burial->buried(1));if(rebuilt<0&&!n->builtKits.at(destroyed).destroyed)rebuilt=n->s.tick;if(rebuilt>0&&n->dwarves[1].x==x+2&&n->dwarves[1].y==y&&n->dwarves[1].z==z&&!n->generalDigs.empty())usedRebuiltEdge=true;if(recovered<0&&!n->burial->buried(1))recovered=n->s.tick;if(t%5==0)std::cout<<"tick="<<n->s.tick<<" health="<<n->dwarves[0].health<<" kit state="<<n->items[kit].state<<" tile="<<n->items[kit].tile<<" worker="<<n->dwarves[1].x<<","<<n->dwarves[1].y<<","<<n->dwarves[1].z<<" routes="<<n->generalDigs.size()<<std::endl;}
 std::cout<<"rebuilt="<<rebuilt<<" recovered="<<recovered<<" original kit="<<kit<<" final kit="<<n->builtKits.at(destroyed).item<<std::endl;
 CHECK(rebuilt>0&&recovered>0&&n->rescueRecovered==1&&n->dwarves[0].health&&n->dwarves[1].health);
 if(dependent){CHECK(usedRebuiltEdge&&rebuilt<recovered&&n->builtKits.at(destroyed).item==4&&n->items[kit].state!=4&&n->items[kit].uid==kit+1&&n->items.size()==6);}else CHECK(n->builtKits.at(destroyed).item==kit&&n->items.size()==5);
 CHECK(checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,"closure_dependent_emergency"));return 0;
}
static int closure_activation(){
 DFConfig c{16,16,8,2,42};World w(df_create(&c),df_destroy);CHECK(w&&df_enable_fatal_recovery(nullptr)==-1&&df_enable_fatal_recovery(w.get())==-2&&general(w.get()));auto n=w.get();auto initial=snap(n);CHECK(!df_journal_begin(n)&&!df_enable_fatal_recovery(n)&&!df_enable_fatal_recovery(n)&&df_journal_count(n)==1&&snap(n)[4]==109&&checkpoint(n));
 auto cp=snap(n);for(auto e:std::array<std::pair<int,uint32_t>,3>{{{8,UINT32_MAX},{16,109},{16,98}}}){auto bad=cp;overwrite(bad,e.first,e.second);CHECK(!df_load(bad.data(),bad.size()));}
 DFCommand malformed{0,140,1,0,0};CHECK(!df_replay(initial.data(),initial.size(),&malformed,1,0));
 CHECK(!df_enable_structural_history(n)&&!df_enable_scheduled_demolition(n)&&!df_enable_resilient_demolition(n)&&!df_enable_demolition_evacuation(n)&&!df_enable_region_evacuation(n)&&!df_enable_operational_demolition(n)&&!df_enable_production_demolition(n)&&!df_enable_egress_demolition(n)&&checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,"fatal_recovery_activation"));
 std::cout<<"envelope 109, nested egress 108, malformed envelopes and command rejected; activation idempotent\n";return 0;
}
int main(int argc,char** argv){std::string m=argc>1?argv[1]:"fatal";return m=="dependent"?dependent_repair():m=="activation"?closure_activation():fatal_foundation();}
