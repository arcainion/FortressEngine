#define FE_STAGE552_NO_MAIN
#include "../stage552/qualification.cpp"

// Real original construction, public destruction, actual hauling admission,
// then a controlled carrier co-location/health checkpoint. The original
// is NEVER placed in the remote chamber. Public excavation plus gravity
// must move the carried UID two levels, then the surviving workers must
// autonomously carve and retrieve it. No claim of unprepared positioning.
static int stage559_deep_carrier(const std::string& mode){
 DFConfig cfg{12,12,8,3,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();auto fresh=snap(n);
 CHECK(!fresh.empty()&&!df_journal_begin(n)&&modes(n)&&!df_enable_structural_history(n)&&!df_enable_strict_repair_claims(n));
 int z=n->dwarves[0].z,x=8,y=7,a=n->index(x,y,z),recipe=0;
 CHECK(z>=3);
 if(mode=="wall"){recipe=7;CHECK(!df_designate_structural_wall(n,x,y,z,4));}
 else if(mode=="column"){recipe=14;CHECK(!df_designate_structural_infrastructure(n,x,y,z,4,4));}
 else if(mode=="stair"){recipe=8;CHECK(!df_designate_structural_stair(n,x,y,z,4,1));}
 else return 1;
 CHECK(!df_supply_structural_item(n,4,0,0,z)&&wait_built(n,x,y,z,recipe,1)&&reserve_recovery_storage(n,z,16));
 if(mode=="stair"){
  CHECK(!df_fluid_excavate(n,x,y,z-1)&&claim_at(n,x,y,z,1));
  CHECK(!df_place_wall(n,x,y,z-1));
 }else CHECK(!df_fluid_excavate(n,x,y,z)&&claim_at(n,x,y,z,1));
 CHECK(claim_at(n,x,y,z,1)&&full_access(n));
 int stage=n->reconstruction_stage(a);
 CHECK(stage>=0&&n->construction_terrain_clear(stage));
 auto carried=[&](){const auto& v=n->items[0];return v.state==2&&v.worker>0&&v.destination==stage;};
 for(int t=0;t<500&&!carried();++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));
 CHECK(carried()&&claim_at(n,x,y,z,1)&&checkpoint(n)&&replay_equal(n,fresh));
 int worker=n->items[0].worker;
 CHECK(worker<=int(n->dwarves.size())&&n->hauling[worker-1]==0);
 // Use the same previously qualified two-level shaft and outward ledge
 // geometry as Stage558. At checkpoint both shaft cells remain solid.
 int px=3,py=3,tx=-1,ty=-1;
 int top=n->index(px,py,z),upper=n->index(px,py,z-1),pit=n->index(px,py,z-2);
 CHECK(top!=a&&top!=stage&&n->walkable(top)&&n->solid(upper)&&n->solid(pit)&&!n->tiles[top].stairs&&
  !n->construction_owned(top)&&!n->structuralStockpiles.count(top)&&!n->itemsByTile.count(top)&&n->connected(top,stage));
 for(int k=0;k<4&&tx<0;++k){
  int b=n->neighbors(pit)[k];auto p=n->pos(b);
  if(b>=0&&n->tiles[b].material==1&&n->tiles[b].hardness==5&&!n->tiles[b].ore&&n->natural_stair_footing(b)){tx=p[0];ty=p[1];}
 }
 CHECK(tx>=0);
 int ex=2*tx-px,ey=2*ty-py,extra=n->index(ex,ey,z-1),ledge=n->index(tx,ty,z-1);
 CHECK(extra>=0&&n->natural_stair_footing(extra));
 CHECK(!df_fluid_excavate(n,tx,ty,z-1)&&!df_fluid_excavate(n,ex,ey,z-1));
 CHECK(n->walkable(ledge)&&n->walkable(extra)&&n->natural_stair_footing(extra)&&carried());
 // Preserve real hauling ownership. Only the surface co-location of the
 // carrier and carried item and its health are prepared, as in Stage554.
 // No item is teleported to the lower landing or assigned to another worker.
 for(auto peer:n->dwarves)if(peer.id!=worker)CHECK(n->index(peer.x,peer.y,peer.z)!=top);
 auto p=n->pos(top);auto& d=n->dwarves[worker-1];
 d.x=p[0];d.y=p[1];d.z=p[2];d.health=500;d.food=d.drink=10000;
 n->relocate_structural_item(0,top);n->routes[worker-1].reset();
 auto origin=snap(n);CHECK(!origin.empty());World prepared(df_load(origin.data(),uint32_t(origin.size())),df_destroy);
 CHECK(prepared&&snap(prepared.get())==origin&&!df_audit_logistics(prepared.get()));
 w=std::move(prepared);n=w.get();CHECK(!df_journal_begin(n)&&carried()&&n->items[0].tile==top);
 CHECK(!df_fluid_excavate(n,px,py,z-2)&&!df_fluid_excavate(n,px,py,z-1));
 CHECK(!df_step(n,1)&&!df_audit_logistics(n));
 const auto& fallen=n->dwarves[worker-1];
 std::cout<<"DEEP_CARRIER_BOUNDARY mode="<<mode<<" tick="<<n->s.tick<<" worker="<<worker
  <<" worker_z="<<fallen.z<<" health="<<fallen.health<<" item="<<n->items[0].tile
  <<" item_state="<<n->items[0].state<<" pit="<<pit<<" stage="<<stage<<"\n";
 CHECK(!fallen.health&&fallen.z==z-2&&n->hauling[worker-1]<0);
 CHECK(n->logistics[worker-1].phase==4&&n->logistics[worker-1].reason==4&&n->logistics[worker-1].uid==1);
 CHECK(n->items[0].state==0&&n->items[0].tile==pit&&!n->items[0].worker&&n->items[0].destination==-1&&
  n->freeStockpiles.count(stage)&&claim_at(n,x,y,z,1)&&n->walkable(pit)&&!n->connected(pit,stage));
 auto commands=journal_of(n);CHECK(commands.size()==2&&commands[0].kind==32&&commands[1].kind==32&&checkpoint(n)&&replay_equal(n,origin));
 int fatal=n->s.tick,project=-1,pickup=-1,replacement=-1,installed=-1;
 bool multi=false;std::set<int> carves;
 for(int t=0;t<1500;++t){
  auto first=n->terrainAccessDig,second=n->secondaryTerrainDig;
  CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&command_equal(commands,journal_of(n))&&!n->dwarves[worker-1].health);
  for(auto q:{first,second})if(q.wall>=0&&!n->solid(q.wall))carves.insert(q.wall);
  for(auto q:{n->terrainAccessDig,n->secondaryTerrainDig})if(q.wall>=0){
   CHECK(q.kit1==0&&q.kit2==-1&&q.worker!=worker&&n->strict_terrain_claim_valid(q));
   if(project<0)project=n->s.tick;
   if(n->staged_descent(q)&&q.route[1]>=0&&!multi){multi=true;CHECK(checkpoint(n));}
  }
  const auto& v=n->items[0];
  if(v.state==2&&pickup<0){replacement=v.worker;pickup=n->s.tick;CHECK(replacement!=worker&&v.destination==stage&&checkpoint(n));}
  if(state(n,x,y,z,2,recipe,1)){installed=n->s.tick;break;}
  CHECK(claim_at(n,x,y,z,1));
  if(t%50==0){CHECK(checkpoint(n));std::cout<<"DEEP_CARRIER_PROGRESS mode="<<mode<<" tick="<<n->s.tick<<" item="<<v.tile
   <<" state="<<v.state<<" stairs="<<n->naturalStairs.size()<<" slots="<<n->terrainAccessDig.kit1<<","<<n->secondaryTerrainDig.kit1<<"\n";}
 }
 std::cout<<"DEEP_CARRIER_RESULT mode="<<mode<<" fatal="<<fatal<<" project="<<project<<" multi="<<multi
  <<" carves="<<carves.size()<<" replacement="<<replacement<<" pickup="<<pickup<<" installed="<<installed<<"\n";
 CHECK(project>fatal&&multi&&carves.size()>=2&&replacement>0&&replacement!=worker&&pickup>project&&installed>=pickup);
 CHECK(n->naturalStairs.size()>=2&&n->items.size()==1&&claim_at(n,x,y,z,0)&&state(n,x,y,z,2,recipe,1)&&checkpoint(n)&&replay_equal(n,origin));
 std::cout<<"STRICT_DEEP_CARRIER mode="<<mode<<" prepared_surface_carrier=YES actual_two_level_fall=PASS original_uid=1 replacement=PASS replay=PASS\n";return 0;
}
int main(int argc,char** argv){lifecycle_diagnostics();std::cout<<std::unitbuf;std::cerr<<std::unitbuf;
 std::string mode=argc>1?argv[1]:"wall";int rc=stage559_deep_carrier(mode);if(!rc)std::cout<<"PASS Stage559 "<<mode<<"\n";return rc;}
