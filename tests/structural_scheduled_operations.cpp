#include <string>
#define FE_LIFECYCLE_NO_MAIN
#include "structural_lifecycle.cpp"
#undef FE_LIFECYCLE_NO_MAIN
static bool ticks(DFWorld* n){return !df_step(n,1)&&!df_audit_logistics(n);}
static bool scheduling(DFWorld* n){return !df_enable_structural_history(n)&&!df_enable_scheduled_demolition(n)&&!df_enable_resilient_demolition(n)&&!df_enable_demolition_evacuation(n)&&!df_enable_region_evacuation(n);}
static bool bridge_build(DFWorld* n,int x,int y,int z){int a=n->index(x,y,z+1);if(df_place_wall(n,x-1,y,z)||df_place_wall(n,x+1,y,z)||!stairs(n,x-2,y,z)||!stairs(n,x-2,y,z+1)||df_designate_structural_infrastructure(n,x,y,z+1,1,3)||df_supply_structural_item(n,4,1,1,z))return false;for(int t=0;t<400&&!infra_live(n,a,3);++t)if(!ticks(n))return false;return infra_live(n,a,3);}
static int scheduled_haul(){
 DFConfig c{16,16,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();CHECK(df_enable_operational_demolition(nullptr)==-1&&df_enable_operational_demolition(n)==-2&&general(n)&&scheduling(n));int x=7,y=7,z=n->dwarves[0].z,a=n->index(x,y,z+1),src=n->index(x-1,y,z+1),dest=n->index(x+1,y,z+1);
 CHECK(bridge_build(n,x,y,z)&&!df_designate_structural_stockpile(n,x+1,y,z+1)&&!df_supply_structural_item(n,1,x-1,y,z+1));
 for(int t=0;t<100&&!(n->items[1].state==2&&n->items[1].tile==src);++t)CHECK(ticks(n));CHECK(n->items[1].state==2&&n->items[1].tile==src);unsigned carrier=n->items[1].worker,demolisher=3-carrier;
 // Controlled commit boundary. The carrier's sleep pause preserves the actual
 // active haul while the other worker reaches the last demolition service tick.
 n->dwarves[carrier-1].sleep=2800;auto i=demolisher-1;n->release(i);n->drop_haul(i);n->release_build(i);n->release_nutrition(i);auto& d=n->dwarves[i];d.x=x-1;d.y=y;d.z=z+1;d.food=d.drink=d.sleep=d.social=d.stamina=10000;
 CHECK(!df_queue_structural_demolition(n,x,y,z+1));auto& job=n->demolitionJobs.at(a);job.worker=demolisher;job.progress=4;job.face=src;
 auto initial=snap(n);CHECK(checkpoint(n));World old(df_load(initial.data(),initial.size()),df_destroy);CHECK(old);w.reset(df_load(initial.data(),initial.size()));CHECK(w);n=w.get();CHECK(!df_journal_begin(n)&&!df_enable_operational_demolition(n)&&!df_enable_operational_demolition(n)&&df_journal_count(n)==1&&snap(n)[4]==106);
 DFCommand malformed{n->s.tick,137,1,0,0};CHECK(!df_replay(initial.data(),initial.size(),&malformed,1,n->s.tick));auto cp=snap(n);auto bad=cp;overwrite(bad,12,65);CHECK(!df_load(bad.data(),bad.size()));
 DFDeconstructionImpact impact{};CHECK(df_preview_structural_reservation_losses(n,x,y,z+1,&impact,nullptr,0)==1&&!impact.workers_affected&&!impact.dependent_losses&&!impact.rescue_assignments_lost);
 CHECK(ticks(old.get())&&!infra_live(old.get(),a,3));CHECK(ticks(n)&&infra_live(n,a,3)&&n->demolitionJobs.count(a)&&n->demolitionJobs.at(a).progress==0&&n->items[1].state==2);CHECK(ticks(old.get())&&old->items[1].state!=2);
 int delivered=-1,completed=-1;for(int t=0;t<150&&infra_live(n,a,3);++t){CHECK(ticks(n));if(n->items[1].state==3&&delivered<0)delivered=n->s.tick;CHECK(infra_live(n,a,3)||delivered>=0);}completed=n->s.tick;
 CHECK(delivered>0&&!infra_live(n,a,3)&&n->demolitionJobs.empty()&&n->items[1].uid==2&&n->items[1].tile==dest&&n->items[1].state==3&&checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,"scheduled_operational_haul"));
 std::cout<<"old scheduled commit interrupted active haul; operational mode deferred at tick "<<old->s.tick-1<<"; delivery "<<delivered<<" demolition "<<completed<<"\n";return 0;
}
static int nutrition_losses(){
 DFConfig c{16,16,8,3,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();CHECK(general(n)&&scheduling(n)&&!df_enable_operational_demolition(n));CHECK(!df_enable_structural_nutrition(n)&&!df_enable_structural_nutrition_reservations(n));int x=7,y=7,z=n->dwarves[0].z,a=n->index(x,y,z+1),src=n->index(x-1,y,z+1),dest=n->index(x+1,y,z+1);
 CHECK(bridge_build(n,x,y,z));CHECK(!df_designate_structural_stockpile(n,x+1,y,z+1));
 // Stage initial worker positions and thirst, not reservations. Both workers
 // acquire separate physical drinks through ordinary simulation ticks.
 for(size_t i=0;i<3;++i){n->release(i);n->drop_haul(i);n->release_build(i);n->release_nutrition(i);auto& d=n->dwarves[i];d.x=x-2;d.y=y;d.z=z+1;d.food=d.sleep=d.social=d.stamina=10000;d.drink=i<2?2000:10000;if(i==2)d.sleep=0;}
 auto initial=snap(n);CHECK(checkpoint(n));w.reset(df_load(initial.data(),initial.size()));CHECK(w);n=w.get();CHECK(!df_journal_begin(n)&&!df_supply_structural_item(n,11,x+1,y,z+1)&&!df_supply_structural_item(n,11,x+1,y,z+1)&&ticks(n));
 CHECK(n->items[1].state==9&&n->items[2].state==9&&n->items[1].worker!=n->items[2].worker);for(int i=0;i<2;++i)CHECK(n->index(n->dwarves[i].x,n->dwarves[i].y,n->dwarves[i].z)==src);
 auto cp=snap(n);DFDeconstructionImpact impact{},legacy{};CHECK(!df_preview_structural_deconstruction(n,x,y,z+1,&legacy)&&!legacy.workers_affected&&!legacy.dependent_losses&&!legacy.rescue_assignments_lost);CHECK(df_preview_structural_reservation_losses(n,x,y,z+1,&impact,nullptr,0)==2&&!std::memcmp(&impact,&legacy,sizeof impact));
 DFDeconstructionReservationLoss rows[2]{};CHECK(df_preview_structural_reservation_losses(n,x,y,z+1,&impact,rows,1)==-1&&rows[0].kind==0);CHECK(df_preview_structural_reservation_losses(n,x,y,z+1,&impact,rows,2)==2);for(int i=0;i<2;++i)CHECK(rows[i].kind==7&&rows[i].worker==unsigned(i+1)&&rows[i].progress==9&&rows[i].x==x+1&&rows[i].y==y&&rows[i].z==z+1&&rows[i].subject==uint32_t(n->public_id(n->nutrition[i])));
 int count=df_journal_count(n);CHECK(df_operational_guarded_deconstruction(n,x,y,z+1)==-2&&snap(n)==cp&&df_journal_count(n)==count);World old(df_load(cp.data(),cp.size()),df_destroy);CHECK(old&&!df_guarded_structural_deconstruction(old.get(),x,y,z+1)&&ticks(old.get()));CHECK(old->nutrition[0]<0&&old->nutrition[1]<0);
 int reserved=n->s.tick;for(int t=0;t<20&&(n->items[1].state!=4||n->items[2].state!=4);++t)CHECK(ticks(n));CHECK(n->items[1].state==4&&n->items[2].state==4&&n->dwarves[0].drink==10000&&n->dwarves[1].drink==10000&&infra_live(n,a,3));int consumed=n->s.tick;
 CHECK(!df_preview_structural_reservation_losses(n,x,y,z+1,&impact,nullptr,0)&&!df_operational_guarded_deconstruction(n,x,y,z+1)&&!infra_live(n,a,3)&&checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,"operational_nutrition_losses"));std::cout<<"two actual nutrition reservations at "<<reserved<<" protected, consumed "<<consumed<<"; old guard cancelled both\n";return 0;
}
static int mixed_losses(){
 DFConfig c{16,16,8,3,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();CHECK(general(n)&&scheduling(n)&&!df_enable_structural_history_causes(n)&&!df_enable_operational_demolition(n));CHECK(!df_enable_structural_nutrition(n)&&!df_enable_structural_nutrition_reservations(n));int x=7,y=7,z=n->dwarves[0].z,a=n->index(x,y,z+1),dest=n->index(x+1,y,z+1);
 CHECK(bridge_build(n,x,y,z)&&!df_designate_structural_stockpile(n,x+1,y,z+1));
 for(size_t i=0;i<3;++i){n->release(i);n->drop_haul(i);n->release_build(i);n->release_nutrition(i);auto& d=n->dwarves[i];d.x=x-2;d.y=y;d.z=z+1;d.food=d.sleep=d.social=d.stamina=10000;d.drink=i<2?2000:10000;}
 auto initial=snap(n);CHECK(initial[4]==106&&checkpoint(n));w.reset(df_load(initial.data(),initial.size()));CHECK(w);n=w.get();CHECK(!df_journal_begin(n)&&!df_supply_structural_item(n,11,x+1,y,z+1)&&!df_supply_structural_item(n,11,x+1,y,z+1)&&ticks(n));
 CHECK(n->items[1].state==9&&n->items[2].state==1&&n->items[1].worker==1&&n->items[2].worker==3);
 auto cp=snap(n);DFDeconstructionImpact impact{};DFDeconstructionReservationLoss rows[2]{};
 CHECK(df_preview_structural_reservation_losses(n,x,y,z+1,&impact,nullptr,0)==2);
 CHECK(df_preview_structural_reservation_losses(n,x,y,z+1,&impact,rows,2)==2&&rows[0].kind==6&&rows[0].worker==3&&rows[0].subject==3&&rows[0].progress==1&&rows[1].kind==7&&rows[1].worker==1&&rows[1].subject==2&&rows[1].progress==9);
 CHECK(!impact.dependent_losses&&!impact.workers_affected&&!impact.rescue_assignments_lost);int count=df_journal_count(n);CHECK(df_operational_guarded_deconstruction(n,x,y,z+1)==-2&&snap(n)==cp&&df_journal_count(n)==count);
 World old(df_load(cp.data(),cp.size()),df_destroy);CHECK(old&&!df_guarded_structural_deconstruction(old.get(),x,y,z+1)&&ticks(old.get())&&old->hauling[2]<0&&old->nutrition[0]<0);
 int reserved=n->s.tick;for(int t=0;t<40&&(n->nutrition[0]>=0||n->hauling[2]>=0||n->nutrition[1]>=0||n->items[1].state!=4);++t){CHECK(ticks(n));}
 CHECK(n->items[1].state==4&&n->nutrition[0]<0&&n->hauling[2]<0&&n->items[2].uid==3&&infra_live(n,a,3));
 // Both reservations have ended; if the remaining worker still needs the
 // bridge for a provision, wait until the direct operational preview permits it.
 for(int t=0;t<100;++t){int rc=df_operational_guarded_deconstruction(n,x,y,z+1);if(rc==0)break;CHECK(rc==-2&&ticks(n));}
 CHECK(!infra_live(n,a,3)&&checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,"operational_mixed_reservation_losses"));std::cout<<"mixed losses at "<<reserved<<": haul worker 3 UID 3 and nutrition worker 1 UID 2; demolition after service at "<<n->s.tick<<"\n";return 0;
}
int main(int argc,char** argv){std::string mode=argc>1?argv[1]:"haul";return mode=="nutrition"?nutrition_losses():mode=="mixed"?mixed_losses():scheduled_haul();}
