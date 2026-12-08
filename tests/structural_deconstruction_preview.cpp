#include <string>
#define FE_LIFECYCLE_NO_MAIN
#include "structural_lifecycle.cpp"
#undef FE_LIFECYCLE_NO_MAIN
static_assert(sizeof(DFDeconstructionImpact)==16);
static bool same_impact(const DFDeconstructionImpact& a,const DFDeconstructionImpact& b){return a.dependent_losses==b.dependent_losses&&a.workers_affected==b.workers_affected&&a.rescue_assignments_lost==b.rescue_assignments_lost&&a.falling_items==b.falling_items;}
static int column_preview(){
 DFConfig c{16,16,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();CHECK(general(n));auto initial=snap(n);CHECK(!df_journal_begin(n));int x=7,y=7,z=n->dwarves[0].z,a=n->index(x,y,z),upper=n->index(x,y,z+1);
 CHECK(!df_place_wall(n,x-1,y,z)&&stairs(n,x-2,y,z)&&stairs(n,x-2,y,z+1));CHECK(!df_designate_structural_infrastructure(n,x,y,z,3,4)&&!df_supply_structural_item(n,4,1,1,z));
 for(int t=0;t<300&&!infra_live(n,a,4);++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));CHECK(infra_live(n,a,4));
 CHECK(!df_designate_structural_infrastructure(n,x,y,z+1,1,1)&&!df_supply_structural_item(n,4,1,1,z));for(int t=0;t<400&&!infra_live(n,upper,1);++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));CHECK(infra_live(n,upper,1));
 CHECK(!df_designate_structural_stockpile(n,x+1,y,z)&&!df_designate_structural_stockpile(n,x+2,y,z));auto before=snap(n);auto journal=df_journal_count(n);DFDeconstructionImpact impact{},restored{};
 CHECK(!df_preview_structural_deconstruction(n,x,y,z,&impact)&&impact.dependent_losses==1&&snap(n)==before&&df_journal_count(n)==journal);
 World r(df_load(before.data(),before.size()),df_destroy);CHECK(r&&snap(r.get())==before);CHECK(!df_preview_structural_deconstruction(r.get(),x,y,z,&restored)&&same_impact(impact,restored));
 CHECK(df_guarded_structural_deconstruction(n,x,y,z)==-2&&snap(n)==before&&df_journal_count(n)==journal);
 // Independent staged exposure check; the primary scenario stays public-only.
 for(size_t j=0;j<r->dwarves.size();++j){r->release(j);r->drop_haul(j);r->release_build(j);r->release_nutrition(j);}auto& worker=r->dwarves[0];worker.x=x;worker.y=y;worker.z=z+1;
 auto occupied=snap(r.get());World staged(df_load(occupied.data(),occupied.size()),df_destroy);CHECK(staged&&snap(staged.get())==occupied);
 CHECK(!df_preview_structural_deconstruction(staged.get(),x,y,z,&restored)&&restored.dependent_losses==1&&restored.workers_affected>=1&&snap(staged.get())==occupied);
 CHECK(df_guarded_structural_deconstruction(staged.get(),x,y,z)==-2&&snap(staged.get())==occupied);
 std::cout<<"staged worker on dependent floor: predicted affected workers="<<restored.workers_affected<<"\n";

 // Remove the dependent floor first, then the unsupported-dependency rejection clears.
 CHECK(!df_preview_structural_deconstruction(n,x,y,z+1,&impact)&&!impact.dependent_losses&&!impact.workers_affected&&!impact.rescue_assignments_lost);
 CHECK(!df_guarded_structural_deconstruction(n,x,y,z+1)&&provenance(n,upper,0,0,0)&&infra_live(n,a,4));
 CHECK(!df_preview_structural_deconstruction(n,x,y,z,&impact)&&!impact.dependent_losses&&!impact.workers_affected&&!impact.rescue_assignments_lost);
 CHECK(!df_guarded_structural_deconstruction(n,x,y,z)&&provenance(n,a,0,0,0)&&n->items.size()==2&&n->items[0].state!=4&&n->items[1].state!=4);
 CHECK(df_journal_count(n)==journal+2&&checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,"guarded_column_sequence"));
 std::cout<<"dependent loss predicted=1; guard rejected unchanged; ordered floor then column deconstruction conserved both UIDs\n";return 0;
}
static int bridge_preview(){
 DFConfig c{16,16,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();CHECK(general(n));auto initial=snap(n);CHECK(!df_journal_begin(n));int x=7,y=7,z=n->dwarves[0].z,a=n->index(x,y,z+1);
 CHECK(!df_place_wall(n,x-1,y,z)&&!df_place_wall(n,x+1,y,z)&&stairs(n,x-2,y,z)&&stairs(n,x-2,y,z+1));CHECK(!df_designate_structural_infrastructure(n,x,y,z+1,1,3)&&!df_supply_structural_item(n,4,1,1,z));
 for(int t=0;t<400&&!infra_live(n,a,3);++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));CHECK(infra_live(n,a,3));CHECK(!df_designate_structural_stockpile(n,x-1,y+1,z));
 auto before=snap(n);auto journal=df_journal_count(n);DFDeconstructionImpact p{};CHECK(!df_preview_structural_deconstruction(n,x,y,z+1,&p)&&!p.dependent_losses&&!p.workers_affected&&!p.rescue_assignments_lost&&p.falling_items==1&&snap(n)==before&&df_journal_count(n)==journal);
 World r(df_load(before.data(),before.size()),df_destroy);CHECK(r);CHECK(!df_deconstruct_structural_construction(r.get(),x,y,z+1)&&!df_guarded_structural_deconstruction(n,x,y,z+1)&&snap(r.get())==snap(n)&&df_journal_count(n)==journal+1&&!n->walkable(a));
 for(int t=0;t<10;++t)CHECK(!df_step(n,1)&&!df_step(r.get(),1)&&snap(n)==snap(r.get())&&!df_audit_logistics(n));CHECK(n->items.size()==1&&n->items[0].uid==1&&n->items[0].state!=4);
 CHECK(checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,"guarded_bridge_salvage"));std::cout<<"bridge preview one falling item, zero predicted worker or dependent losses; guard matched legacy command and salvage tick continuation\n";return 0;
}
static int occupancy_preview(){
 DFConfig c{16,16,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();DFDeconstructionImpact p{};CHECK(df_preview_structural_deconstruction(nullptr,0,0,0,&p)==-1&&df_preview_structural_deconstruction(n,0,0,0,nullptr)==-1&&df_preview_structural_deconstruction(n,0,0,0,&p)==-2);CHECK(general(n));auto initial=snap(n);CHECK(!df_journal_begin(n));int x=7,y=7,z=n->dwarves[0].z,a=n->index(x,y,z+1);
 CHECK(!df_place_wall(n,x-1,y,z)&&!df_place_wall(n,x+1,y,z)&&stairs(n,x-2,y,z)&&stairs(n,x-2,y,z+1));CHECK(!df_designate_structural_infrastructure(n,x,y,z+1,1,3)&&!df_supply_structural_item(n,4,1,1,z));
 for(int t=0;t<400&&!infra_live(n,a,3);++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));CHECK(infra_live(n,a,3));CHECK(!df_designate_structural_stockpile(n,x+1,y,z+1)&&!df_supply_structural_item(n,1,x-1,y,z+1));
 bool traversed=false;for(int t=0;t<100&&n->items[1].state!=3;++t){CHECK(!df_step(n,1)&&!df_audit_logistics(n));auto& v=n->items[1];if(v.state==2&&v.worker>0){auto& d=n->dwarves[v.worker-1];if(n->index(d.x,d.y,d.z)==a){traversed=true;auto before=snap(n);auto journal=df_journal_count(n);CHECK(df_preview_structural_deconstruction(n,x,y,z+1,&p)==-2&&df_guarded_structural_deconstruction(n,x,y,z+1)==-2&&snap(n)==before&&df_journal_count(n)==journal);}}}
 CHECK(traversed&&n->items[1].state==3&&provenance(n,a,2,13,1)&&checkpoint(n)&&replay(n,initial));std::cout<<"actual occupied bridge preview and guard rejected; cargo delivered\n";return 0;
}
static int rescue_preview(){
 DFConfig c{32,32,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();int x=14,y=14,z=n->dwarves[0].z,mid=z+1,sz=z+2;
 CHECK(general(n));auto start=snap(n);CHECK(!df_journal_begin(n));
 for(int i=x+2;i<=x+6;++i)CHECK(!df_place_wall(n,i,y+1,z));
 for(int i=x+3;i<=x+6;++i)CHECK(!df_place_wall(n,i,y,z));
 CHECK(!df_place_wall(n,x+6,y-1,z)&&!df_place_wall(n,x+6,y-1,mid));
 for(int l=z;l<=sz;++l)CHECK(stairs(n,x+6,y-2,l));
 for(int i=x+2;i<=x+6;++i)CHECK(stairs(n,i,y+2,mid));CHECK(stairs(n,x+6,y+2,z));
 std::array<std::array<int,4>,4> sites{{{{x+2,z,1,0}},{{x+2,mid,2,4}},{{x+6,mid,1,4}},{{x+6,sz,2,3}}}};
 for(auto p:sites){int a=n->index(p[0],y,p[1]);CHECK(!df_designate_structural_stair(n,p[0],y,p[1],p[3],p[2])&&!df_supply_structural_item(n,4,1,1,z));for(int t=0;t<500&&!live(n,a);++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));CHECK(live(n,a));}
 CHECK(checkpoint(n)&&replay(n,start));
 // Stage workers only before the initial emergency checkpoint; subsequent motion is autonomous.
 for(size_t j=0;j<2;++j){n->release(j);n->drop_haul(j);n->release_build(j);n->release_nutrition(j);auto& d=n->dwarves[j];d.x=x+(j?6:0);d.y=y;d.z=j?sz:z;}
 auto initial=snap(n);w.reset(df_load(initial.data(),initial.size()));CHECK(w&&snap(w.get())==initial);n=w.get();CHECK(!df_journal_begin(n)&&disaster(n,x,y,z));
 CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&n->burial->buried(1)&&n->generalDigs.size()==1&&n->dwarves[1].z==mid);
 int target=n->index(x+2,y,mid);auto before=snap(n);auto count=df_journal_count(n);DFDeconstructionImpact impact{};
 CHECK(!df_preview_structural_deconstruction(n,x+2,y,mid,&impact)&&impact.rescue_assignments_lost==1&&snap(n)==before&&df_journal_count(n)==count);
 CHECK(df_guarded_structural_deconstruction(n,x+2,y,mid)==-2&&snap(n)==before&&df_journal_count(n)==count&&live(n,target)&&n->generalDigs.size()==1);
 for(int t=0;t<100&&n->burial->buried(1);++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));CHECK(!n->burial->buried(1)&&n->rescueRecovered==1&&live(n,target)&&checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,"guarded_active_rescue"));
 std::cout<<"active rescue cancellation predicted and rejected; original reservation recovered victim at tick "<<n->s.tick<<"\n";return 0;
}
int main(int argc,char** argv){std::string mode=argc>1?argv[1]:"column";return mode=="rescue"?rescue_preview():mode=="bridge"?bridge_preview():mode=="occupancy"?occupancy_preview():column_preview();}
