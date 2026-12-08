#include <string>
#define FE_LIFECYCLE_NO_MAIN
#include "structural_lifecycle.cpp"
#undef FE_LIFECYCLE_NO_MAIN
static_assert(sizeof(DFStructuralHistoryEvent)==28);
static bool event_at(DFWorld* n,size_t i,int tile,int kind,int recipe,int uid){
 if(i>=n->structuralEvents.size())return false;const auto& e=n->structuralEvents[i];return e.kind==uint32_t(kind)&&n->index(e.x,e.y,e.z)==tile&&e.recipe==recipe&&e.uid==uid;
}
static bool count_events(DFWorld* n,int count){uint32_t omitted=UINT32_MAX;int size=df_copy_structural_history(n,nullptr,0,&omitted);if(size!=count||omitted)return false;std::vector<DFStructuralHistoryEvent> v(size);return df_copy_structural_history(n,v.data(),size,&omitted)==size&&!omitted&&(!size||!std::memcmp(v.data(),n->structuralEvents.data(),size*sizeof(v[0])));}
static int history_wall(){
 DFConfig c{16,16,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();CHECK(general(n));auto initial=snap(n);CHECK(!df_journal_begin(n)&&!df_enable_structural_history(n));int x=7,y=7,z=n->dwarves[0].z,a=n->index(x,y,z);
 CHECK(!df_designate_structural_wall(n,x,y,z,2)&&!df_abandon_structural_construction(n,x,y,z)&&count_events(n,2)&&event_at(n,0,a,1,7,0)&&event_at(n,1,a,5,7,0));
 CHECK(!df_designate_structural_wall(n,x,y,z,2)&&!df_supply_structural_item(n,4,1,1,z));for(int t=0;t<300&&!live(n,a);++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));CHECK(live(n,a)&&count_events(n,4)&&event_at(n,3,a,2,7,1));
 CHECK(!df_designate_structural_stockpile(n,x-1,y,z));CHECK(!df_fluid_excavate(n,x,y,z)&&event_at(n,4,a,3,7,1)&&count_events(n,5));CHECK(checkpoint(n));
 for(int t=0;t<300&&!live(n,a);++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));CHECK(live(n,a)&&count_events(n,6)&&event_at(n,5,a,4,7,1));
 auto before=snap(n);DFDeconstructionImpact preview{};CHECK(!df_preview_structural_deconstruction(n,x,y,z,&preview)&&snap(n)==before&&count_events(n,6));
 CHECK(!df_guarded_structural_deconstruction(n,x,y,z)&&count_events(n,8)&&event_at(n,6,a,6,7,1)&&event_at(n,7,a,5,7,1)&&provenance(n,a,0,0,0));
 CHECK(!df_abandon_structural_construction(n,x,y,z)&&count_events(n,8));CHECK(checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,"history_wall_lifecycle"));
 std::cout<<"eight retained events across initial cancellation, wall build, disaster repair, guarded demolition and permanent release; UID 1 conserved tick "<<n->s.tick<<"\n";return 0;
}
static int history_dependents(){
 DFConfig c{16,16,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();CHECK(general(n));auto initial=snap(n);CHECK(!df_journal_begin(n)&&!df_enable_structural_history(n));int x=7,y=7,z=n->dwarves[0].z,a=n->index(x,y,z),upper=n->index(x,y,z+1);
 CHECK(!df_place_wall(n,x-1,y,z)&&stairs(n,x-2,y,z)&&stairs(n,x-2,y,z+1));CHECK(!df_designate_structural_infrastructure(n,x,y,z,3,4)&&!df_supply_structural_item(n,4,1,1,z));
 for(int t=0;t<300&&!infra_live(n,a,4);++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));CHECK(infra_live(n,a,4));
 CHECK(!df_designate_structural_infrastructure(n,x,y,z+1,1,1)&&!df_supply_structural_item(n,4,1,1,z));for(int t=0;t<400&&!infra_live(n,upper,1);++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));CHECK(infra_live(n,upper,1)&&count_events(n,4));auto concurrent=snap(n);auto forged=concurrent;overwrite(forged,20+28*3+24,1);CHECK(!df_load(forged.data(),forged.size()));
 CHECK(!df_designate_structural_stockpile(n,x+1,y,z)&&!df_designate_structural_stockpile(n,x+2,y,z));auto cp=snap(n);auto j=df_journal_count(n);CHECK(df_guarded_structural_deconstruction(n,x,y,z)==-2&&snap(n)==cp&&df_journal_count(n)==j&&count_events(n,4));
 CHECK(!df_deconstruct_structural_construction(n,x,y,z)&&count_events(n,7)&&event_at(n,4,a,6,14,1)&&event_at(n,5,upper,3,11,2)&&event_at(n,6,a,5,14,1));CHECK(checkpoint(n));
 for(int t=0;t<10;++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));CHECK(!df_designate_structural_infrastructure(n,x,y,z,3,4));for(int t=0;t<500&&!infra_live(n,upper,1);++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));for(const auto& e:n->structuralEvents)std::cout<<"event "<<e.tick<<" "<<e.kind<<" "<<e.x<<","<<e.y<<","<<e.z<<" recipe="<<e.recipe<<" uid="<<e.uid<<"\n";std::cout<<"live "<<infra_live(n,a,4)<<" "<<infra_live(n,upper,1)<<" tick "<<n->s.tick<<std::endl;CHECK(infra_live(n,a,4)&&infra_live(n,upper,1)&&count_events(n,10)&&event_at(n,7,a,1,14,0)&&event_at(n,8,a,2,14,2)&&event_at(n,9,upper,4,11,1)&&provenance(n,a,2,14,2)&&provenance(n,upper,2,11,1)&&n->items.size()==2);
 CHECK(checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,"history_dependent_demolition"));std::cout<<"intentional column demolition distinguished from dependent floor collapse; new column and autonomous floor rebuild; swapped original kit identities recorded; 10 events tick "<<n->s.tick<<"\n";return 0;
}
static int history_malformed(){
 DFConfig c{16,16,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();uint32_t omitted=0;CHECK(df_enable_structural_history(n)==-2&&df_copy_structural_history(n,nullptr,0,&omitted)==-2&&general(n));auto initial=snap(n);CHECK(!df_journal_begin(n)&&!df_enable_structural_history(n)&&!df_enable_structural_history(n)&&df_journal_count(n)==1&&count_events(n,0));
 CHECK(checkpoint(n)&&replay(n,initial));int x=7,y=7,z=n->dwarves[0].z;CHECK(!df_designate_structural_wall(n,x,y,z,2)&&!df_abandon_structural_construction(n,x,y,z)&&count_events(n,2));auto cp=snap(n);CHECK(cp[4]==100&&checkpoint(n));DFStructuralHistoryEvent v{};CHECK(df_copy_structural_history(n,&v,1,&omitted)==-1&&df_copy_structural_history(n,nullptr,-1,&omitted)==-1&&df_copy_structural_history(n,nullptr,0,nullptr)==-1);
 for(auto edit:std::array<std::pair<int,uint32_t>,8>{{{8,UINT32_MAX},{12,UINT32_MAX},{16,1},{20,UINT32_MAX},{24,2},{28,UINT32_MAX},{44,1},{48,1}}}){auto bad=cp;overwrite(bad,edit.first,edit.second);CHECK(!df_load(bad.data(),bad.size()));}
 DFCommand malformed{0,129,1,0,0};CHECK(!df_replay(initial.data(),initial.size(),&malformed,1,0));CHECK(write_extended_fixture(n,initial,"history_activation_cancel"));
 // Boundary fixture: generate a complete, valid retained sequence with no terrain edits.
 n->structuralEvents.clear();for(size_t i=0;i<DFWorld::historyLimit/2;++i){n->history_event(1,n->index(x,y,z),7,0);n->history_event(5,n->index(x,y,z),7,0);}CHECK(n->structuralEvents.size()==DFWorld::historyLimit);CHECK(!df_designate_structural_wall(n,x,y,z,2)&&!df_abandon_structural_construction(n,x,y,z));CHECK(df_copy_structural_history(n,nullptr,0,&omitted)==65536&&omitted==2&&checkpoint(n));
 std::cout<<"valid-checksum malformed records rejected; retained 65536 events and reported 2 omitted at capacity (staged boundary fixture)\n";return 0;
}
static int physical_bank(){
 DFConfig c{16,16,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();CHECK(general(n));auto initial=snap(n);CHECK(!df_journal_begin(n)&&!df_enable_structural_history(n));int x=7,y=7,z=n->dwarves[0].z,a=n->index(x,y,z+1),bank=n->index(x+1,y,z);
 CHECK(!df_place_wall(n,x-1,y,z)&&stairs(n,x-2,y,z)&&stairs(n,x-2,y,z+1));CHECK(!df_designate_structural_wall(n,x+1,y,z,2)&&!df_supply_structural_item(n,4,1,1,z));for(int t=0;t<300&&!live(n,bank);++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));CHECK(live(n,bank));
 CHECK(!df_designate_structural_infrastructure(n,x,y,z+1,1,3)&&!df_supply_structural_item(n,4,1,1,z));for(int t=0;t<400&&!infra_live(n,a,3);++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));CHECK(infra_live(n,a,3)&&count_events(n,4));
 CHECK(!df_designate_structural_stockpile(n,x+1,y+1,z)&&!df_designate_structural_stockpile(n,x,y+1,z));CHECK(!df_fluid_excavate(n,x+1,y,z)&&!live(n,bank)&&!infra_live(n,a,3)&&count_events(n,6));CHECK(checkpoint(n));
 int bankTick=-1;for(int t=0;t<600&&!infra_live(n,a,3);++t){CHECK(!df_step(n,1)&&!df_audit_logistics(n));if(bankTick<0&&live(n,bank))bankTick=n->s.tick;}
 CHECK(live(n,bank)&&infra_live(n,a,3)&&bankTick>0&&n->s.tick>uint32_t(bankTick)&&provenance(n,bank,2,7,1)&&provenance(n,a,2,13,2)&&count_events(n,8)&&event_at(n,6,bank,4,7,1)&&event_at(n,7,a,4,13,2));int bridgeTick=n->s.tick;
 CHECK(!df_remove_structural_stockpile(n,x+1,y+1,z)&&!df_remove_structural_stockpile(n,x,y+1,z)&&!df_designate_structural_stockpile(n,x+1,y,z+1)&&!df_supply_structural_item(n,1,x-1,y,z+1));bool crossed=false;for(int t=0;t<200&&n->items[2].state!=3;++t){CHECK(!df_step(n,1)&&!df_audit_logistics(n));if(n->items[2].state==2&&n->items[2].tile==a)crossed=true;}
 CHECK(crossed&&n->items[2].state==3&&n->items[2].tile==n->index(x+1,y,z+1)&&count_events(n,8)&&checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,"history_physical_bridge_bank"));std::cout<<"autonomous original-kit bank repair tick "<<bankTick<<", bridge repair "<<bridgeTick<<", physical cargo delivered "<<n->s.tick<<"\n";return 0;
}
static int history_stair_foundation(){
 DFConfig c{16,16,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();CHECK(general(n));auto initial=snap(n);CHECK(!df_journal_begin(n)&&!df_enable_structural_history(n));int x=7,y=7,z=n->dwarves[0].z,a=n->index(x,y,z),upper=n->index(x,y,z+1);
 CHECK(!df_place_wall(n,x-1,y,z)&&stairs(n,x-2,y,z)&&stairs(n,x-2,y,z+1));
 CHECK(!df_designate_structural_wall(n,x,y,z,3)&&!df_supply_structural_item(n,4,1,1,z));for(int t=0;t<300&&!live(n,a);++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));CHECK(live(n,a));
 CHECK(!df_designate_structural_stair(n,x,y,z+1,1,1)&&!df_supply_structural_item(n,4,1,1,z));for(int t=0;t<400&&!live(n,upper);++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));CHECK(live(n,upper)&&count_events(n,4));
 CHECK(!df_designate_structural_stockpile(n,x+1,y,z)&&!df_designate_structural_stockpile(n,x+2,y,z));CHECK(!df_fluid_excavate(n,x,y,z)&&!live(n,a)&&!live(n,upper)&&count_events(n,6)&&event_at(n,4,a,3,7,1)&&event_at(n,5,upper,3,8,2));
 CHECK(!df_step(n,1)&&checkpoint(n));auto cp=snap(n);World r(df_load(cp.data(),cp.size()),df_destroy);CHECK(r);int wallTick=-1;for(int t=0;t<400&&!live(n,upper);++t){CHECK(!df_step(n,1)&&!df_step(r.get(),1)&&snap(n)==snap(r.get())&&!df_audit_logistics(n));if(wallTick<0&&live(n,a))wallTick=n->s.tick;}
 CHECK(live(n,a)&&live(n,upper)&&wallTick>0&&count_events(n,8)&&event_at(n,6,a,4,7,1)&&event_at(n,7,upper,4,8,2));int stairTick=n->s.tick;
 // Intentional removal through the legacy stair command is a generic destruction
 // event, not a command-128 intentional demolition. Abandon then releases ownership.
 CHECK(!df_remove_stairs(n,x,y,z+1)&&!live(n,upper)&&event_at(n,8,upper,3,8,2)&&!df_abandon_structural_construction(n,x,y,z+1)&&event_at(n,9,upper,5,8,2)&&count_events(n,10)&&live(n,a)&&checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,"history_stair_foundation"));
 std::cout<<"physical wall restored tick "<<wallTick<<", directional staircase "<<stairTick<<", original UIDs tracked after legacy stair removal and abandonment\n";return 0;
}
int main(int argc,char** argv){std::string m=argc>1?argv[1]:"wall";return m=="dependents"?history_dependents():m=="malformed"?history_malformed():m=="bank"?physical_bank():m=="stairs"?history_stair_foundation():history_wall();}
