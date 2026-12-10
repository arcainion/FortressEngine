#define FE_STAGE517_NO_MAIN
#include "../stage517/qualification.cpp"
static bool no_scan(DFWorld* n){
 size_t count=scalar_allocations;fail_after=0;int rc=automatic_overload_boundary(n);fail_after=-1;
 return rc==0&&scalar_allocations==count;
}
static int sparse(bool large){
 DFConfig cfg=large?DFConfig{256,256,64,1,42}:DFConfig{8,8,8,1,42};
 World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();
 auto initial=large?std::vector<uint8_t>{}:snap(n);
 CHECK(!df_journal_begin(n)&&modes(n)&&!df_set_automatic_overload(n,1));
 int z=n->dwarves[0].z;CHECK(!df_designate_structural_wall(n,1,1,z,4));
 if(large)while(n->s.tick%10)CHECK(!df_step(n,1));
 CHECK(!has_load_construction(n)&&no_scan(n));int tile=-1,uid=0;uint64_t excess=0;
 CHECK(get(n,tile,uid,excess)&&tile==-1&&uid==0&&excess==0);
 CHECK(!df_supply_structural_item(n,4,0,0,z)&&wait_built(n,1,1,z,7,1));
 CHECK(has_load_construction(n)&&!df_set_reconstruction_enabled(n,1,1,z,0));
 if(large)while(n->s.tick%10)CHECK(!df_step(n,1));
 CHECK(get(n,tile,uid,excess)&&tile==-1);
 // A live member must still require the exact graph, even when not overloaded.
 fail_after=0;int rc=automatic_overload_boundary(n);fail_after=-1;CHECK(rc==-3);
 for(int i=0;i<5;++i)CHECK(!df_supply_structural_item(n,7,1,1,z+1));
 CHECK(get(n,tile,uid,excess)&&tile==n->index(1,1,z)&&uid==1&&excess>0);
 int j=df_journal_count(n);uint32_t tick=n->s.tick;auto before=snap(n);CHECK(!before.empty());
 fail_after=0;rc=df_step(n,1);fail_after=-1;
 CHECK(rc==-3&&n->s.tick==tick&&snap(n)==before&&df_journal_count(n)==j);
 std::vector<uint8_t>().swap(before);
 auto start=std::chrono::steady_clock::now();auto peakBefore=peak_rss();
 CHECK(!df_step(n,1)&&n->s.tick==tick+1&&!n->solid(tile)&&df_journal_count(n)==j);
 double dueMs=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
 auto peakAfter=peak_rss();
 int r=0,id=0;CHECK(df_get_construction_provenance(n,1,1,z,&r,&id)==3&&r==7&&id==1);
 CHECK(!has_load_construction(n)&&!df_audit_logistics(n));
 if(large)while(n->s.tick%10)CHECK(!df_step(n,1));
 CHECK(!has_load_construction(n)&&no_scan(n));
 CHECK(get(n,tile,uid,excess)&&tile==-1&&uid==0&&excess==0);
 if(!large){CHECK(checkpoint(n)&&replay_equal(n,initial));}
 else {auto after=snap(n);CHECK(!after.empty());w.reset();World restored(df_load(after.data(),uint32_t(after.size())),df_destroy);
  CHECK(restored&&snap(restored.get())==after&&!has_load_construction(restored.get())&&no_scan(restored.get())&&!df_audit_logistics(restored.get()));}
 std::cout<<"SPARSE_ADMISSION cells="<<size_t(cfg.width)*cfg.height*cfg.levels<<" pending=PASS destroyed=PASS zero_alloc=PASS live_dense=PASS due_ms="<<dueMs<<" peak_before="<<peakBefore<<" peak_after="<<peakAfter<<" fault=PASS canonical=PASS replay="<<(large?"not_run":"PASS")<<"\n";return 0;
}
int main(int argc,char** argv){
 std::cout<<std::unitbuf;std::cerr<<std::unitbuf;std::string mode=argc>1?argv[1]:"sparse";
 int rc=mode=="sparse"?sparse(false):mode=="maximum"?sparse(true):1;
 if(!rc)std::cout<<"PASS Stage518 "<<mode<<'\n';return rc;
}
