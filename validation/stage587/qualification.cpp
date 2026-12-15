#define FE_STAGE584_NO_MAIN
#include "../stage584/qualification.cpp"
static int stage587_handover(){
 DFConfig cfg{16,16,8,2,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();auto origin=snap(n);
 CHECK(!origin.empty()&&!df_journal_begin(n)&&stage584_modes(n)&&!enable_shared_staging(n));
 int z=n->dwarves[0].z,a=n->index(7,7,z),b=n->index(9,7,z),stage=n->index(8,7,z),c=n->index(11,7,z),cs=n->index(12,7,z);
 CHECK(!construction_pair_preflight(n,a,stage,7,false,false)&&!construction_pair_preflight(n,b,stage,7,false,false));
 uint32_t first=0,peer=0,child=0,bad=999;
 CHECK(!enqueue_shared_staging(n,10,a,stage,0,&first)&&first==1);
 CHECK(!enqueue_shared_staging(n,5,b,stage,0,&peer)&&peer==2);
 CHECK(!enqueue_shared_staging(n,255,c,cs,first,&child)&&child==3);
 CHECK(n->structuralWorkshops.empty()&&n->sharedStaging->next_ready(stage)==first&&stage584_clean(n));
 auto cp=snap(n);auto j=journal_of(n);
 CHECK(cp[4]==174&&checkpoint(n)&&acquire_shared_staging(n,peer)==-2&&acquire_shared_staging(n,child)==-2&&df_activate_construction_project(n,first)==-2);
 CHECK(df_designate_structural_wall(n,7,7,z,2)==-2&&enqueue_shared_staging(n,1,a,stage,0,&bad)==-2&&bad==999&&snap(n)==cp&&command_equal(journal_of(n),j));
 CHECK(!acquire_shared_staging(n,first)&&n->explicit_construction_stage(a)==stage&&n->explicit_construction_stage(b)<0&&n->sharedStaging->lease(stage)==first);
 CHECK(!df_activate_construction_project(n,first)&&!df_supply_structural_item(n,4,1,1,z));
 for(int t=0;t<300&&!stage584_held(n,0);++t)CHECK(!df_step(n,1)&&stage584_clean(n));
 CHECK(n->items.size()==1&&stage584_held(n,0)&&n->items[0].destination==stage);
 auto active=snap(n);auto prefix=journal_of(n);World clone(df_load(active.data(),uint32_t(active.size())),df_destroy);CHECK(clone&&snap(clone.get())==active);
 arm_lifecycle_fault("shared_cancel",0);int rc=cancel_shared_staging(n,first);disarm_lifecycle_fault();
 CHECK(rc==-3&&snap(n)==active&&command_equal(journal_of(n),prefix));
 int physical=n->items[0].tile;
 CHECK(!cancel_shared_staging(n,first)&&!cancel_shared_staging(clone.get(),first)&&snap(n)==snap(clone.get()));
 CHECK(released_site(n,a,stage)&&n->items[0].uid==1&&n->items[0].state==0&&n->items[0].tile==physical&&n->sharedStaging->next_ready(stage)==peer);
 CHECK(acquire_shared_staging(n,child)==-2&&!cancel_shared_staging(n,child)&&!cancel_shared_staging(clone.get(),child));
 CHECK(!acquire_shared_staging(n,peer)&&!acquire_shared_staging(clone.get(),peer)&&!df_activate_construction_project(n,peer)&&!df_activate_construction_project(clone.get(),peer));
 for(int t=0;t<500&&!stage584_built(n,b,7);++t)CHECK(!df_step(n,1)&&!df_step(clone.get(),1)&&stage584_clean(n)&&snap(n)==snap(clone.get()));
 int uid=0;CHECK(stage584_built(n,b,7,&uid)&&uid==1&&!df_complete_construction_project(n,peer)&&!df_complete_construction_project(clone.get(),peer));
 CHECK(n->sharedStaging->lease(stage)==peer&&cancel_shared_staging(n,peer)==-2&&stage584_clean(n)&&snap(n)==snap(clone.get())&&checkpoint(n)&&replay_equal(n,origin));
 auto final=snap(n);auto commands=journal_of(n);
 for(auto& cmd:commands)if(cmd.kind==220){cmd.b=1;break;}
 World invalid(df_replay(origin.data(),uint32_t(origin.size()),commands.data(),int(commands.size()),n->s.tick),df_destroy);CHECK(!invalid&&snap(n)==final);
 std::cout<<"PASS Stage587 handover original_uid=1 shared_stage=PASS dependency=PASS cancellation_rollback=PASS retained_completed_lease=PASS checkpoint_replay=PASS malformed_frame=PASS tick="<<n->s.tick<<"\n";return 0;
}
int main(){lifecycle_diagnostics();std::cout<<std::unitbuf;std::cerr<<std::unitbuf;return stage587_handover();}
