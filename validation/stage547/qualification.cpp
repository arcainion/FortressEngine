#define FE_STAGE544_NO_MAIN
#include "../stage544/qualification.cpp"

static std::vector<uint8_t> wrap(const std::vector<uint8_t>& inner,uint32_t version){
 Writer a;a.u(0x46534644);a.u(version);a.u(uint32_t(inner.size()));a.b.insert(a.b.end(),inner.begin(),inner.end());a.u(checksum(a.b.data(),a.b.size()));return a.b;
}
static bool claim(DFWorld* n,int x,int y,int z,int expected){
 int uid=-1;return df_get_strict_repair_claim(n,x,y,z,&uid)==(expected?1:0)&&uid==expected;
}
static int strict_claims(){
 DFConfig cfg{8,8,8,3,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();
 auto origin=snap(n);CHECK(!origin.empty()&&!df_journal_begin(n));
 int uid=777;CHECK(df_get_strict_repair_claims(n)==0&&df_enable_strict_repair_claims(n)==-2&&df_get_strict_repair_claim(n,1,1,4,&uid)==-2&&uid==777);
 CHECK(modes(n)&&!df_enable_structural_history(n));
 auto legacy=snap(n);auto oldJ=journal_of(n);
 // Fresh recording buffer: activation allocation failure must not publish mode.
 World fault(df_load(legacy.data(),uint32_t(legacy.size())),df_destroy);CHECK(fault&&!df_journal_begin(fault.get()));
 arm_lifecycle_fault("strict_activation",0);int rc=df_enable_strict_repair_claims(fault.get());disarm_lifecycle_fault();
 CHECK(rc==-3&&snap(fault.get())==legacy&&df_journal_count(fault.get())==0);
 CHECK(!df_enable_strict_repair_claims(fault.get())&&df_journal_count(fault.get())==1);
 CHECK(!df_enable_strict_repair_claims(n)&&df_get_strict_repair_claims(n)==1&&df_journal_count(n)==int(oldJ.size()+1));
 CHECK(!df_enable_strict_repair_claims(n)&&df_journal_count(n)==int(oldJ.size()+1));
 auto enabled=snap(n);CHECK(enabled==wrap(legacy,172)&&checkpoint(n)&&replay_equal(n,origin));
 for(auto bad:{wrap(enabled,172),wrap(origin,172),wrap(enabled,171)}){
  World q(df_load(bad.data(),uint32_t(bad.size())),df_destroy);CHECK(!q);
 }
 auto broken=enabled;broken.back()^=1;World invalid(df_load(broken.data(),uint32_t(broken.size())),df_destroy);CHECK(!invalid);
 DFCommand malformed{0,210,1,0,0};World badReplay(df_replay(legacy.data(),uint32_t(legacy.size()),&malformed,1,0),df_destroy);CHECK(!badReplay);
 CHECK(!df_set_automatic_overload(n,1)&&checkpoint(n)&&!df_set_automatic_overload(n,0));
 int z=n->dwarves[0].z,x=1,y=1,a=n->index(x,y,z);
 CHECK(!df_designate_structural_infrastructure(n,x,y,z,4,1)&&!df_supply_structural_item(n,4,0,0,z)&&wait_built(n,x,y,z,11,1));
 CHECK(claim(n,x,y,z,0));
 // Competing designation is an actual admitted job, not an injected workshop.
 int bx=-1,by=-1;
 for(int yy=2;yy<7&&bx<0;++yy)for(int xx=2;xx<7;++xx)
  if(!df_designate_structural_wall(n,xx,yy,z,4)){bx=xx;by=yy;break;}
 CHECK(bx>=0&&state(n,bx,by,z,1,7,0)&&reserve_recovery_storage(n,z,16));
 for(int i=0;i<7;++i)CHECK(!df_supply_structural_item(n,7,x,y,z));
 int tile=-1;uint64_t excess=0;CHECK(get(n,tile,uid,excess)&&tile==a&&uid==1&&excess>0&&!df_apply_structural_overload(n,tile,uid));
 CHECK(claim(n,x,y,z,1)&&!df_set_reconstruction_enabled(n,x,y,z,0)&&claim(n,x,y,z,1));
 CHECK(n->strict_repair_kit_blocked(0,-1)&&checkpoint(n)&&replay_equal(n,origin));
 auto stage=n->reconstruction_stage(a);CHECK(stage>=0&&!n->strict_repair_kit_blocked(0,stage));
 for(int t=0;t<30;++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&claim(n,x,y,z,1)&&state(n,bx,by,z,1,7,0));
 auto suspended=snap(n);CHECK(!suspended.empty());
 // Permanent cancellation releases the original claim; the competing job
 // may then consume the real original physical kit (no injected material).
 World abandoned(df_load(suspended.data(),uint32_t(suspended.size())),df_destroy);CHECK(abandoned&&!df_journal_begin(abandoned.get()));
 DFPoint site{x,y,z};
 CHECK(!df_abandon_structural_construction_group(abandoned.get(),&site,1)&&claim(abandoned.get(),x,y,z,0));
 CHECK(wait_built(abandoned.get(),bx,by,z,7,1)&&checkpoint(abandoned.get())&&replay_equal(abandoned.get(),suspended));
 // Main trajectory: competing wall consumes only a new spare, repair retains
 // its original UID across suppression, a checkpoint and resumed scheduling.
 CHECK(!df_supply_structural_item(n,4,0,0,z)&&wait_built(n,bx,by,z,7,9)&&claim(n,x,y,z,1));
 CHECK(!df_set_reconstruction_enabled(n,x,y,z,1)&&wait_built(n,x,y,z,11,1)&&claim(n,x,y,z,0));
 CHECK(checkpoint(n)&&replay_equal(n,origin)&&paged_exact(n)&&!df_audit_logistics(n));
 std::cout<<"STRICT_REPAIR_CLAIMS activation_rollback=PASS malformed_wrappers=4 malformed_command=PASS suppressed_claim=PASS competitor_wait=PASS release_reuse_uid=1 competitor_spare_uid=9 restored_original_uid=1 replay=PASS\n";return 0;
}
int main(){lifecycle_diagnostics();std::cout<<std::unitbuf;std::cerr<<std::unitbuf;int rc=strict_claims();if(!rc)std::cout<<"PASS Stage547 strict claims\n";return rc;}
