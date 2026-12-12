#define FE_STAGE551_NO_MAIN
#include "../stage551/qualification.cpp"

// Actual carried original from a public floor overload, then a controlled
// carrier position/health checkpoint for a fatal one-level gravity fall.
// The public excavation and all recovery occur after this checkpoint.
static int stage554_fatal_fall(){
 DFConfig cfg{8,8,8,3,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();auto fresh=snap(n);
 CHECK(!fresh.empty()&&!df_journal_begin(n)&&modes(n)&&!df_enable_structural_history(n)&&!df_enable_strict_repair_claims(n));
 int z=n->dwarves[0].z,x=1,y=1,a=n->index(x,y,z);
 CHECK(!df_designate_structural_infrastructure(n,x,y,z,4,1)&&!df_supply_structural_item(n,4,0,0,z)&&wait_built(n,x,y,z,11,1)&&reserve_recovery_storage(n,z,16));
 for(int k=0;k<7;++k)CHECK(!df_supply_structural_item(n,7,x,y,z));
 int tile=-1,uid=0;uint64_t excess=0;CHECK(get(n,tile,uid,excess)&&tile==a&&uid==1&&excess>0&&!df_apply_structural_overload(n,tile,uid));
 auto active=[&](){int stage=n->reconstruction_stage(a);return stage>=0&&state(n,x,y,z,4,11,1)&&n->pendingInfrastructureRepair.count(a)&&n->items[0].state==2&&n->items[0].destination==stage;};
 for(int t=0;t<500&&!active();++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));
 CHECK(active()&&claim_at(n,x,y,z,1)&&checkpoint(n)&&replay_equal(n,fresh));
 CHECK(!df_supply_structural_item(n,4,0,0,z)&&full_access(n));int spare=int(n->items.size()-1);
 int worker=n->items[0].worker,stage=n->items[0].destination;
 CHECK(worker>0&&worker<=int(n->dwarves.size())&&z>=2);
 // Choose an unobstructed natural floor, with an adjacent legal stair
 // footprint, away from the actual reconstruction target and stage.
 int top=-1,lower=-1;
 for(int yy=2;yy<n->c.height-1&&top<0;++yy)for(int xx=2;xx<n->c.width-1&&top<0;++xx){
  int b=n->index(xx,yy,z),p=n->neighbors(b)[4];
  if(!n->walkable(b)||!n->connected(b,stage)||n->tiles[b].stairs||n->construction_owned(b)||n->structuralStockpiles.count(b)||n->itemsByTile.count(b)||!n->solid(p)||!n->solid(n->neighbors(p)[4])||n->construction_owned(p))continue;
  bool occupied=false;for(auto d:n->dwarves)if(n->index(d.x,d.y,d.z)==b)occupied=true;
  if(occupied)continue;
  for(int k=0;k<4;++k){int wall=n->neighbors(p)[k];if(n->natural_stair_candidate(wall)){top=b;lower=p;break;}}
 }
 CHECK(top>=0&&lower>=0);
 auto pos=n->pos(top);auto& d=n->dwarves[worker-1];
 d.x=pos[0];d.y=pos[1];d.z=pos[2];d.health=250;d.food=d.drink=10000;
 n->relocate_structural_item(0,top);n->routes[worker-1].reset();
 auto origin=snap(n);CHECK(!origin.empty());World prepared(df_load(origin.data(),uint32_t(origin.size())),df_destroy);
 CHECK(prepared&&snap(prepared.get())==origin&&!df_audit_logistics(prepared.get()));
 w=std::move(prepared);n=w.get();CHECK(!df_journal_begin(n));
 auto p=n->pos(lower);
 CHECK(!df_fluid_excavate(n,p[0],p[1],p[2]));
 CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&!n->dwarves[worker-1].health&&n->dwarves[worker-1].z==z-1);
 CHECK(n->hauling[worker-1]<0&&n->logistics[worker-1].phase==4&&n->logistics[worker-1].reason==4&&n->logistics[worker-1].uid==1);
 CHECK(n->items[0].state==0&&n->items[0].tile==lower&&!n->items[0].worker&&n->items[0].destination==-1&&n->freeStockpiles.count(stage)&&claim_at(n,x,y,z,1)&&!n->connected(lower,stage));
 CHECK(checkpoint(n)&&replay_equal(n,origin));
 int fatal=n->s.tick,project=-1,pickup=-1,installed=-1,replacement=-1;bool carved=false;auto j=journal_of(n);
 for(int t=0;t<800;++t){
  auto q1=n->terrainAccessDig,q2=n->secondaryTerrainDig;
  CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&command_equal(j,journal_of(n))&&n->items[spare].state!=4);
  for(auto q:{q1,q2})if(q.wall>=0&&!n->solid(q.wall))carved=true;
  for(auto q:{n->terrainAccessDig,n->secondaryTerrainDig})if(q.wall>=0){CHECK(q.kit1==0&&q.kit2==-1&&q.worker!=worker);if(project<0){project=n->s.tick;CHECK(checkpoint(n));}}
  if(n->items[0].state==2&&pickup<0){replacement=n->items[0].worker;pickup=n->s.tick;CHECK(replacement!=worker&&n->items[0].destination==n->reconstruction_stage(a));}
  if(state(n,x,y,z,2,11,1)){installed=n->s.tick;break;}
  CHECK(claim_at(n,x,y,z,1));
 }
 std::cout<<"FATAL_FALL_PROGRESS fatal="<<fatal<<" access="<<project<<" carved="<<carved<<" pickup="<<pickup<<" installed="<<installed<<" stairs="<<n->naturalStairs.size()<<"\n";
 CHECK(project>fatal&&carved&&pickup>project&&replacement>0&&installed>=pickup&&n->naturalStairs.size()>0&&claim_at(n,x,y,z,0)&&n->items.size()==9&&checkpoint(n)&&replay_equal(n,origin));
 std::cout<<"STRICT_FATAL_FALL prepared_carrier_position=YES physical_excavation=PASS dead_worker="<<worker<<" replacement="<<replacement<<" original_uid=1 isolated_landing=PASS autonomous_access=PASS spare_preserved=PASS replay=PASS\n";return 0;
}
int main(){lifecycle_diagnostics();std::cout<<std::unitbuf;std::cerr<<std::unitbuf;int rc=stage554_fatal_fall();if(!rc)std::cout<<"PASS Stage554 fatal_fall\n";return rc;}
