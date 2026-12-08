#include <string>
#define FE_LIFECYCLE_NO_MAIN
#include "structural_lifecycle.cpp"
#undef FE_LIFECYCLE_NO_MAIN
static bool advance65(DFWorld* n){return !df_step(n,1)&&!df_audit_logistics(n);}
static bool production_modes(DFWorld* n){return !df_enable_structural_history(n)&&!df_enable_scheduled_demolition(n)&&!df_enable_resilient_demolition(n)&&!df_enable_demolition_evacuation(n)&&!df_enable_region_evacuation(n)&&!df_enable_operational_demolition(n)&&!df_enable_production_demolition(n);}
static bool bridge65(DFWorld* n,int x,int y,int z){int a=n->index(x,y,z+1);if(df_place_wall(n,x-1,y,z)||df_place_wall(n,x+1,y,z)||!stairs(n,x-2,y,z)||!stairs(n,x-2,y,z+1)||df_designate_structural_infrastructure(n,x,y,z+1,1,3)||df_supply_structural_item(n,4,1,1,z))return false;for(int t=0;t<400&&!infra_live(n,a,3);++t)if(!advance65(n))return false;return infra_live(n,a,3);}
static void stage66(DFWorld* n,size_t i,int x,int y,int z){n->release(i);n->drop_haul(i);n->release_build(i);n->release_nutrition(i);auto& d=n->dwarves[i];d.x=x;d.y=y;d.z=z;d.food=d.drink=d.sleep=d.social=d.stamina=10000;}
static int egress66(bool single,bool scheduled=false){
 DFConfig c{16,16,8,single?1:2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();CHECK(general(n)&&production_modes(n));int x=7,y=7,z=n->dwarves[0].z,a=n->index(x,y,z+1),left=n->index(x-1,y,z+1),right=n->index(x+1,y,z+1),stock=n->index(x-3,y,z);
 CHECK(bridge65(n,x,y,z));CHECK(!df_designate_structural_stockpile(n,x-3,y,z));CHECK(!df_designate_structural_workshop(n,4,x+1,y,z+1));
 stage66(n,0,x+1,y,z+1);if(!single)stage66(n,1,x-1,y,z+1);CHECK(n->connected(left,right)&&n->connected(right,stock));auto initial=snap(n);CHECK(checkpoint(n));w.reset(df_load(initial.data(),initial.size()));CHECK(w);n=w.get();CHECK(!df_journal_begin(n));
 DFDeconstructionImpact impact{};CHECK(df_preview_structural_reservation_losses(n,x,y,z+1,&impact,nullptr,0)==0);
 CHECK(!df_enable_egress_demolition(n));auto cp=snap(n);int jc=df_journal_count(n);CHECK(cp[4]==108&&checkpoint(n));std::vector<DFDeconstructionReservationLoss> rows(single?1:4);int count=df_preview_structural_reservation_losses(n,x,y,z+1,&impact,rows.data(),rows.size());std::cout<<"egress rows "<<count<<" at "<<n->s.tick<<"\n";for(auto r:rows)std::cout<<r.kind<<" "<<r.worker<<" "<<r.subject<<" "<<r.x<<","<<r.y<<","<<r.z<<"\n";
 CHECK(count==int(rows.size())&&!impact.dependent_losses&&!impact.workers_affected&&!impact.rescue_assignments_lost);if(single){CHECK(rows[0].kind==11&&rows[0].worker==1&&rows[0].subject==uint32_t(stock+1));}else{CHECK(rows[0].kind==10&&rows[0].worker==1&&rows[0].subject==2&&rows[1].kind==10&&rows[1].worker==2&&rows[1].subject==1&&rows[2].kind==11&&rows[2].worker==1&&rows[2].subject==uint32_t(stock+1)&&rows[3].kind==12&&rows[3].worker==2&&rows[3].subject==uint32_t(right+1));}
 CHECK(df_operational_guarded_deconstruction(n,x,y,z+1)==-2&&snap(n)==cp&&df_journal_count(n)==jc);
 World old(df_load(initial.data(),initial.size()),df_destroy);CHECK(old&&!df_operational_guarded_deconstruction(old.get(),x,y,z+1)&&!old->connected(left,right)&&!old->connected(right,stock));
 if(scheduled){CHECK(!df_queue_structural_demolition(n,x,y,z+1));int start=n->s.tick;for(int t=0;t<10;++t){CHECK(advance65(n)&&infra_live(n,a,3)&&n->demolitionJobs.count(a));}CHECK(n->s.tick==start+10&&checkpoint(n));std::cout<<"scheduled demolition retained for ten ticks until redundant egress added\n";}
 // Add a redundant route on the far bank through public terrain commands.
 CHECK(!df_place_wall(n,x+2,y,z)&&stairs(n,x+3,y,z)&&stairs(n,x+3,y,z+1));CHECK(n->connected(right,stock));
 CHECK(df_preview_structural_reservation_losses(n,x,y,z+1,&impact,nullptr,0)==0);
 if(scheduled){for(int t=0;t<80&&infra_live(n,a,3);++t)CHECK(advance65(n));CHECK(n->demolitionJobs.empty());std::cout<<"scheduled demolition completed at "<<n->s.tick<<"\n";}else CHECK(!df_operational_guarded_deconstruction(n,x,y,z+1));
 CHECK(!infra_live(n,a,3)&&n->connected(left,right)&&n->connected(right,stock)&&n->items[0].uid==1&&checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,scheduled?"egress_scheduled_service":single?"egress_single_service":"egress_peers_services"));return 0;
}
static int activation66(){DFConfig c{16,16,8,1,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();CHECK(df_enable_egress_demolition(nullptr)==-1&&df_enable_egress_demolition(n)==-2&&general(n));auto initial=snap(n);CHECK(!df_journal_begin(n)&&production_modes(n)&&!df_enable_egress_demolition(n));int count=df_journal_count(n);CHECK(!df_enable_egress_demolition(n)&&df_journal_count(n)==count&&snap(n)[4]==108&&checkpoint(n));DFCommand bad{n->s.tick,139,1,0,0};CHECK(!df_replay(initial.data(),initial.size(),&bad,1,n->s.tick));auto cp=snap(n);auto corrupt=cp;overwrite(corrupt,12,65);CHECK(!df_load(corrupt.data(),corrupt.size())&&replay(n,initial)&&write_extended_fixture(n,initial,"egress_activation"));return 0;}
int main(int argc,char** argv){std::string mode=argc>1?argv[1]:"peers";return mode=="activation"?activation66():egress66(mode=="single"||mode=="scheduled",mode=="scheduled");}
