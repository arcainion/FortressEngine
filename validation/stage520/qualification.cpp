#define FE_STAGE517_NO_MAIN
#include "../stage517/qualification.cpp"
static bool allocation_free_hit(DFWorld* n){
 auto count=scalar_allocations;fail_after=0;int rc=automatic_overload_boundary(n);fail_after=-1;
 return !rc&&scalar_allocations==count&&n->load_negative_matches();
}
static bool dense_negative(DFWorld* n){
 int tile=-2,uid=-1;uint64_t excess=1;
 return get(n,tile,uid,excess)&&tile==-1&&!uid&&!excess;
}
static int certificate(bool large){
 DFConfig cfg=large?DFConfig{256,256,64,1,42}:DFConfig{8,8,8,1,42};
 World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();
 auto initial=large?std::vector<uint8_t>{}:snap(n);
 CHECK(!df_journal_begin(n)&&modes(n));int z=n->dwarves[0].z;
 CHECK(!df_designate_structural_wall(n,1,1,z,4)&&!df_supply_structural_item(n,4,0,0,z)&&wait_built(n,1,1,z,7,1));
 CHECK(!df_set_reconstruction_enabled(n,1,1,z,0));
 if(large)while(n->s.tick%10)CHECK(!df_step(n,1));
 CHECK(!df_set_automatic_overload(n,1)&&!n->loadNegativeCertificate&&dense_negative(n));
 auto start=std::chrono::steady_clock::now();CHECK(!automatic_overload_boundary(n)&&n->load_negative_matches());
 double cold=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
 auto before=snap(n);CHECK(!before.empty());int j=df_journal_count(n);
 auto key=n->loadNegativeCertificate;start=std::chrono::steady_clock::now();
 CHECK(allocation_free_hit(n)&&n->loadNegativeCertificate==key);
 double warm=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
 CHECK(snap(n)==before&&df_journal_count(n)==j);
 if(!large){
  World restored(df_load(before.data(),uint32_t(before.size())),df_destroy);
  CHECK(restored&&!restored->loadNegativeCertificate&&snap(restored.get())==before&&dense_negative(restored.get()));
  CHECK(!automatic_overload_boundary(restored.get())&&allocation_free_hit(restored.get())&&snap(restored.get())==before);
  // Controlled dependency perturbations, immediately restored. These test
  // equality independently of public mutation/invalidation hooks.
  auto& d=n->dwarves[0];auto oldx=d.x;d.x=(d.x+1)%cfg.width;
  CHECK(!n->load_negative_matches());d.x=oldx;CHECK(n->load_negative_matches());
  auto oldHealth=d.health;d.health=0;CHECK(!n->load_negative_matches());d.health=oldHealth;
  int a=n->index(7,7,z);auto material=n->tiles[a].material;n->tiles[a].material=material==1?0:1;
  CHECK(!n->load_negative_matches());n->tiles[a].material=material;CHECK(n->load_negative_matches());
  auto stairs=n->tiles[a].stairs;n->tiles[a].stairs=!stairs;CHECK(!n->load_negative_matches());n->tiles[a].stairs=stairs;
  CHECK(n->load_negative_matches()&&snap(n)==before);
  // Real public terrain edit. The miss must take the dense path, even
  // if the resulting state is still not overloaded.
  CHECK(!df_set_stairs(n,0,0,z)&&!n->load_negative_matches()&&dense_negative(n));
  auto edited=snap(n);fail_after=0;int rc=automatic_overload_boundary(n);fail_after=-1;
  CHECK(rc==-3&&snap(n)==edited&&!n->loadNegativeCertificate);
  CHECK(!automatic_overload_boundary(n)&&allocation_free_hit(n));
 }
 std::vector<uint8_t>().swap(before);
 // Physical load admission must invalidate the negative certificate.
 for(int i=0;i<5;++i)CHECK(!df_supply_structural_item(n,7,1,1,z+1));
 CHECK(!n->load_negative_matches());
 int tile=-1,uid=0;uint64_t excess=0;CHECK(get(n,tile,uid,excess)&&tile==n->index(1,1,z)&&uid==1&&excess>0);
 auto loaded=snap(n);auto tick=n->s.tick;j=df_journal_count(n);
 fail_after=0;int rc=df_step(n,1);fail_after=-1;
 CHECK(rc==-3&&n->s.tick==tick&&snap(n)==loaded&&df_journal_count(n)==j);
 std::vector<uint8_t>().swap(loaded);
 CHECK(!df_step(n,1)&&!n->solid(tile)&&n->s.tick==tick+1&&!n->loadNegativeCertificate&&df_journal_count(n)==j&&!df_audit_logistics(n));
 int recipe=0,id=0;CHECK(df_get_construction_provenance(n,1,1,z,&recipe,&id)==3&&recipe==7&&id==1);
 if(!large)CHECK(checkpoint(n)&&replay_equal(n,initial));
 else {auto after=snap(n);CHECK(!after.empty());w.reset();World restored(df_load(after.data(),uint32_t(after.size())),df_destroy);CHECK(restored&&!restored->loadNegativeCertificate&&snap(restored.get())==after&&!df_audit_logistics(restored.get()));}
 std::cout<<"NEGATIVE_CERTIFICATE cells="<<size_t(cfg.width)*cfg.height*cfg.levels<<" cold_ms="<<cold<<" warm_ms="<<warm<<" terrain_bytes="<<key->terrain_key().size()<<" sparse_words="<<key->sparse.size()<<" hit_zero_alloc=PASS invalidation=PASS rollback=PASS kit=PASS canonical=PASS replay="<<(large?"not_run":"PASS")<<"\n";return 0;
}
int main(int argc,char** argv){
 std::cout<<std::unitbuf;std::cerr<<std::unitbuf;std::string mode=argc>1?argv[1]:"small";
 int rc=mode=="small"?certificate(false):mode=="maximum"?certificate(true):1;
 if(!rc)std::cout<<"PASS Stage520 "<<mode<<'\n';return rc;
}
