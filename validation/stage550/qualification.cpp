#define FE_STAGE544_NO_MAIN
#include "../stage544/qualification.cpp"
#include <fstream>
#include <iterator>

static std::vector<uint8_t> read_fixture(const char* file){
 std::ifstream in(file,std::ios::binary);return {std::istreambuf_iterator<char>(in),{}};
}
static World load_strict_fixture(const char* file){
 auto legacy=read_fixture(file);
 // Test-only creation of a strict checkpoint from a retained, independently
 // qualified disaster fixture. Not a public migration API or tick-zero claim.
 Writer w;w.u(0x46534644);w.u(172);w.u(uint32_t(legacy.size()));w.b.insert(w.b.end(),legacy.begin(),legacy.end());w.u(checksum(w.b.data(),w.b.size()));
 return World(df_load(w.b.data(),uint32_t(w.b.size())),df_destroy);
}
static int at(DFWorld* n,int worker){const auto& d=n->dwarves[worker-1];return n->index(d.x,d.y,d.z);}
static bool activate_liveness(DFWorld* n){
 if(!n->concurrentTopologyRecovery)return false;
 if(!n->concurrentDisasterRecovery&&df_enable_concurrent_disaster_recovery(n))return false;
 return !df_enable_cross_level_recovery(n)&&!df_enable_recovery_liveness(n);
}
static bool original_installed(DFWorld* n,int target,int id){
 auto k=n->surfaceKits.find(target);
 return k!=n->surfaceKits.end()&&k->second==id&&!n->destroyedSurfaces.count(target)&&n->items[id].state==4;
}
static int target_of(DFWorld* n,int id){
 for(auto e:n->surfaceKits)if(e.second==id&&n->destroyedSurfaces.count(e.first))return e.first;
 for(auto e:n->pendingInfrastructureRepair)if(e.second==id)return e.first;
 return -1;
}
static bool owned(DFWorld* n,int target,int id){
 auto p=n->pos(target);int uid=-1;
 return df_get_strict_repair_claim(n,p[0],p[1],p[2],&uid)==1&&uid==n->public_id(id);
}
static int disaster(bool death){
 const char* path=death?"validation/stage459/fixtures/liveness_death.initial":"validation/stage459/fixtures/liveness_collapse.initial";
 auto w=load_strict_fixture(path);CHECK(w);auto n=w.get();
 CHECK(df_get_strict_repair_claims(n)==1&&!df_audit_logistics(n)&&n->items.size()>5);
 int a=target_of(n,4),b=target_of(n,5);CHECK(a>=0&&b>=0&&a!=b&&owned(n,a,4)&&owned(n,b,5));
 auto initial=snap(n);CHECK(!initial.empty()&&!df_journal_begin(n)&&activate_liveness(n)&&checkpoint(n));
 bool dead=false,buried=false,replacement=false,overlap=false;unsigned carves=0;std::set<int> carved;
 int installedA=-1,installedB=-1;
 for(int t=0;t<1000;++t){
  auto primary=n->terrainAccessDig,secondary=n->secondaryTerrainDig;
  CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&n->global_stair_capacity_valid());
  for(auto q:{primary,secondary})if(q.wall>=0&&!n->solid(q.wall)&&carved.insert(q.wall).second)++carves;
  for(auto q:{n->terrainAccessDig,n->secondaryTerrainDig})if(q.wall>=0){CHECK(q.kit2==-1&&n->strict_terrain_claim_valid(q));if(q.worker==2&&q.kit1==4)replacement=true;}
  dead|=!n->dwarves[0].health;buried|=n->burial->buried(1);
  overlap|=owned(n,a,4)&&owned(n,b,5);
  CHECK(owned(n,a,4)||original_installed(n,a,4));CHECK(owned(n,b,5)||original_installed(n,b,5));
  if(installedA<0&&original_installed(n,a,4))installedA=n->s.tick;
  if(installedB<0&&original_installed(n,b,5))installedB=n->s.tick;
  if(t%25==0||installedA>=0&&installedB>=0)CHECK(checkpoint(n));
  if(installedA>=0&&installedB>=0)break;
 }
 CHECK(installedA>=0&&installedB>=0&&overlap&&replacement&&carves>0);
 if(death)CHECK(dead&&carves>=4&&n->naturalStairs.size()==16);else CHECK(buried);
 CHECK(replay_equal(n,initial)&&checkpoint(n));
 std::cout<<"STRICT_AUTONOMOUS_DISASTER death="<<death<<" buried="<<buried<<" dead="<<dead<<" replacement=PASS distinct_carves="<<carves<<" simultaneous_claims=PASS installed_ticks="<<installedA<<","<<installedB<<" original_uids=PASS replay=PASS\n";return 0;
}
static int suppress_access(){
 auto w=load_strict_fixture("validation/stage459/fixtures/liveness_collapse.initial");CHECK(w);auto n=w.get();
 auto origin=snap(n);CHECK(!origin.empty()&&!df_journal_begin(n)&&activate_liveness(n));
 int id=-1,target=-1;DFWorld::TerrainAccessDig active;
 for(int t=0;t<200;++t){
  for(auto q:{n->terrainAccessDig,n->secondaryTerrainDig})if(q.wall>=0&&q.kit2==-1&&target_of(n,q.kit1)>=0){id=q.kit1;target=target_of(n,id);active=q;break;}
  if(id>=0)break;
  CHECK(!df_step(n,1)&&!df_audit_logistics(n));
 }
 CHECK(id>=0&&target>=0&&owned(n,target,id)&&n->strict_terrain_claim_valid(active));
 auto p=n->pos(target);auto before=snap(n);
 // A two-material excavation project may not reserve an original repair kit,
 // even when all IDs and its geometry were inherited from a valid connector.
 auto invalid=active;invalid.kit2=id;CHECK(!n->strict_terrain_claim_valid(invalid));
 auto apply=[&](DFWorld* q){return df_set_reconstruction_enabled(q,p[0],p[1],p[2],0);};
 CHECK(!group_faults(n,apply,"strict_terrain_suppression",1,true));
 CHECK(!apply(n)&&owned(n,target,id)&&!n->terrain_goal_pending(id));
 for(auto q:{n->terrainAccessDig,n->secondaryTerrainDig})CHECK(q.wall<0||q.kit1!=id);
 CHECK(n->pinnedTerrainKit!=id&&n->deferredTerrainKit!=id&&n->secondaryPinnedKit!=id&&n->secondaryDeferredKit!=id);
 CHECK(checkpoint(n)&&replay_equal(n,origin));
 CHECK(!df_set_reconstruction_enabled(n,p[0],p[1],p[2],1)&&owned(n,target,id)&&checkpoint(n)&&replay_equal(n,origin));
 std::cout<<"STRICT_TERRAIN_SUPPRESSION original_uid="<<n->public_id(id)<<" retired_connector=PASS retained_claim=PASS spare_pair_conflict=REJECT rollback=PASS resume=PASS replay=PASS\n";return 0;
}
int main(int argc,char** argv){
 lifecycle_diagnostics();std::cout<<std::unitbuf;std::cerr<<std::unitbuf;std::string mode=argc>1?argv[1]:"collapse";
 int rc=mode=="collapse"?disaster(false):mode=="death"?disaster(true):mode=="suppression"?suppress_access():1;
 if(!rc)std::cout<<"PASS Stage550 "<<mode<<"\n";return rc;
}
