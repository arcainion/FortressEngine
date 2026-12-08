#include <string>
#define FE_LIFECYCLE_NO_MAIN
#include "structural_lifecycle.cpp"
#undef FE_LIFECYCLE_NO_MAIN
static_assert(sizeof(DFDeconstructionReservationLoss)==28);
static bool advance(DFWorld* n){return !df_step(n,1)&&!df_audit_logistics(n);}
static int reservation_rescue(){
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
 DFDeconstructionReservationLoss loss{};CHECK(df_preview_structural_reservation_losses(n,x+2,y,mid,&impact,nullptr,0)==1&&impact.rescue_assignments_lost==1);
 CHECK(df_preview_structural_reservation_losses(n,x+2,y,mid,&impact,&loss,1)==1&&loss.kind==5&&loss.worker==2&&loss.subject==1&&loss.x==x&&loss.y==y&&loss.z==z&&loss.progress==n->generalDigs[0].progress);
 DFDeconstructionReservationLoss shortBuffer{};shortBuffer.kind=99;CHECK(df_preview_structural_reservation_losses(n,x+2,y,mid,&impact,&shortBuffer,0)==-1&&shortBuffer.kind==99);
 CHECK(df_operational_guarded_deconstruction(n,x+2,y,mid)==-2&&snap(n)==before&&df_journal_count(n)==count);
 World interrupted(df_load(before.data(),before.size()),df_destroy);CHECK(interrupted&&!df_deconstruct_structural_construction(interrupted.get(),x+2,y,mid)&&interrupted->generalDigs.empty());
 CHECK(df_guarded_structural_deconstruction(n,x+2,y,mid)==-2&&snap(n)==before&&df_journal_count(n)==count&&live(n,target)&&n->generalDigs.size()==1);
 for(int t=0;t<100&&n->burial->buried(1);++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));CHECK(!n->burial->buried(1)&&n->rescueRecovered==1&&live(n,target)&&checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,"operational_active_rescue"));
 std::cout<<"exact general access worker 2 victim 1 cancellation predicted and rejected; original reservation recovered victim at tick "<<n->s.tick<<"\n";return 0;
}

static int reservation_haul(){
 DFConfig c{16,16,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();CHECK(general(n));auto initial=snap(n);CHECK(!df_journal_begin(n));int x=7,y=7,z=n->dwarves[0].z,a=n->index(x,y,z+1),src=n->index(x-1,y,z+1),dest=n->index(x+1,y,z+1);
 CHECK(!df_place_wall(n,x-1,y,z)&&!df_place_wall(n,x+1,y,z)&&stairs(n,x-2,y,z)&&stairs(n,x-2,y,z+1));CHECK(!df_designate_structural_infrastructure(n,x,y,z+1,1,3)&&!df_supply_structural_item(n,4,1,1,z));
 for(int t=0;t<400&&!infra_live(n,a,3);++t)CHECK(advance(n));CHECK(infra_live(n,a,3));CHECK(!df_designate_structural_stockpile(n,x+1,y,z+1)&&!df_supply_structural_item(n,1,x-1,y,z+1));
 for(int t=0;t<100&&!(n->items[1].state==2&&n->items[1].tile==src);++t)CHECK(advance(n));CHECK(n->items[1].state==2&&n->items[1].tile==src&&n->items[1].destination==dest);uint32_t worker=n->items[1].worker;int at=n->s.tick;
 auto before=snap(n);auto count=df_journal_count(n);DFDeconstructionImpact impact{},legacy{};CHECK(!df_preview_structural_deconstruction(n,x,y,z+1,&legacy)&&!legacy.dependent_losses&&!legacy.workers_affected&&!legacy.rescue_assignments_lost);
 int num=df_preview_structural_reservation_losses(n,x,y,z+1,&impact,nullptr,0);std::cout<<"haul preview count "<<num<<" at tick "<<at<<std::endl;CHECK(num==1&&!std::memcmp(&impact,&legacy,sizeof impact));DFDeconstructionReservationLoss loss{};
 CHECK(df_preview_structural_reservation_losses(n,x,y,z+1,&impact,&loss,1)==1&&loss.kind==6&&loss.worker==worker&&loss.subject==2&&loss.x==x+1&&loss.y==y&&loss.z==z+1&&loss.progress==2);
 CHECK(df_preview_structural_reservation_losses(n,x,y,z+1,&impact,nullptr,1)==-1&&df_preview_structural_reservation_losses(n,x,y,z+1,&impact,&loss,-1)==-1);
 CHECK(df_operational_guarded_deconstruction(n,x,y,z+1)==-2&&snap(n)==before&&df_journal_count(n)==count);
 World branch(df_load(before.data(),before.size()),df_destroy);CHECK(branch);CHECK(!df_guarded_structural_deconstruction(branch.get(),x,y,z+1)&&advance(branch.get())&&branch->hauling[worker-1]<0&&branch->items[1].state==0&&branch->items[1].uid==2);
 for(int t=0;t<100&&n->items[1].state!=3;++t)CHECK(advance(n));CHECK(n->items[1].state==3&&n->items[1].tile==dest&&infra_live(n,a,3));int delivered=n->s.tick;
 CHECK(!df_preview_structural_reservation_losses(n,x,y,z+1,&impact,nullptr,0)&&!df_operational_guarded_deconstruction(n,x,y,z+1)&&!infra_live(n,a,3)&&n->items[1].uid==2&&n->items[1].state==3&&checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,"operational_haul_protection"));
 std::cout<<"natural carried cargo UID 2 worker "<<worker<<" protected tick "<<at<<"; delivered "<<delivered<<"; safe demolition after delivery; actual counterfactual cancellation confirmed\n";return 0;
}
int main(int argc,char** argv){return argc>1&&std::string(argv[1])=="haul"?reservation_haul():reservation_rescue();}
