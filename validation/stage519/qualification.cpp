#define FE_STAGE517_NO_MAIN
#include "../stage517/qualification.cpp"
static bool matches_reference(DFWorld* n,int expected){
 WorldSnapshot s;if(n->inspect_world_loads(s))return false;
 const auto ref=fortress::load::select_constructed_overload(s);
 int tile=-2,uid=-1;uint64_t excess=0;
 return s.selected.tile==ref.tile&&s.selected.excess==ref.excess&&
        get(n,tile,uid,excess)&&tile==ref.tile&&excess==ref.excess&&tile==expected&&
        (tile<0?uid==0:uid>0);
}
static int differential(){
 DFConfig cfg{8,8,8,1,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();auto initial=snap(n);
 CHECK(!df_journal_begin(n)&&modes(n));int z=n->dwarves[0].z;
 CHECK(matches_reference(n,-1));
 // Deliberately designate higher tile first; tile order, not build order,
 // must own a tie. Construction proceeds through actual production jobs.
 for(int x:{5,1}){
  CHECK(!df_designate_structural_wall(n,x,1,z,4)&&!df_supply_structural_item(n,4,0,0,z)&&wait_built(n,x,1,z,7,x==5?1:2));
  CHECK(!df_set_reconstruction_enabled(n,x,1,z,0));
 }
 int lo=n->index(1,1,z),hi=n->index(5,1,z);
 CHECK(matches_reference(n,-1));
 for(int x:{1,5})for(int i=0;i<5;++i)CHECK(!df_supply_structural_item(n,7,x,1,z+1));
 // Compare the exact computed loads before choosing a root.
 WorldSnapshot both;CHECK(!n->inspect_world_loads(both));
 auto ref=fortress::load::select_constructed_overload(both);
 CHECK(ref.tile==lo||ref.tile==hi);CHECK(matches_reference(n,ref.tile));
 if(both.cells[lo].total()==both.cells[hi].total())CHECK(ref.tile==lo);
 for(int i=0;i<3;++i)CHECK(!df_supply_structural_item(n,7,5,1,z+1));
 CHECK(matches_reference(n,hi)&&!df_set_automatic_overload(n,1));
 CHECK(!df_step(n,1)&&!n->solid(hi)&&n->solid(lo)&&matches_reference(n,lo));
 CHECK(!df_step(n,1)&&!n->solid(lo)&&matches_reference(n,-1));
 CHECK(checkpoint(n)&&replay_equal(n,initial)&&!df_audit_logistics(n));
 std::cout<<"FUSED_SELECTION reference=PASS stronger_root=PASS removal=PASS canonical=PASS replay=PASS\n";return 0;
}
int main(int argc,char** argv){
 std::cout<<std::unitbuf;std::cerr<<std::unitbuf;
 std::string mode=argc>1?argv[1]:"differential";
 int rc=mode=="differential"?differential():mode=="cascade"?cascade():mode=="tie"?scheduled():1;
 if(!rc)std::cout<<"PASS Stage519 "<<mode<<'\n';return rc;
}
