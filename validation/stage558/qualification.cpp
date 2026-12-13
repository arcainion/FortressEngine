#define FE_STAGE552_NO_MAIN
#include "../stage552/qualification.cpp"

// Actual two-level deck fall, or real wall/column/stair destruction followed
// by controlled placement of the same released original in the deep chamber.
// Never fabricate claim records or active terrain projects.
static int stage558_deep_original(const std::string& mode){
 DFConfig cfg{12,12,8,3,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();auto fresh=snap(n);
 CHECK(!fresh.empty()&&!df_journal_begin(n)&&modes(n)&&!df_enable_structural_history(n)&&!df_enable_strict_repair_claims(n));
 int z=n->dwarves[0].z,px=3,py=3,tx=-1,ty=-1;
 CHECK(z>=3);
 // A side ledge on the intermediate layer must stand on a legal natural
 // stone candidate for the second descent. Choose deterministically.
 for(int k=0;k<4&&tx<0;++k){
  int b=n->neighbors(n->index(px,py,z-2))[k];auto p=n->pos(b);
  if(b>=0&&n->tiles[b].material==1&&n->tiles[b].hardness==5&&!n->tiles[b].ore&&n->natural_stair_footing(b)){tx=p[0];ty=p[1];}
 }
 CHECK(tx>=0);
 // The next stair's upper face must have an EXISTING grounded side
 // neighbour, not just the hypothetical first carve. Preserve a third
 // adjacent solid cell for the first stair, and open an outward ledge.
 int ex=2*tx-px,ey=2*ty-py,extra=n->index(ex,ey,z-1);
 CHECK(extra>=0&&n->natural_stair_footing(extra));
 CHECK(!df_fluid_excavate(n,px,py,z-2)&&!df_fluid_excavate(n,px,py,z-1)&&!df_fluid_excavate(n,tx,ty,z-1)&&!df_fluid_excavate(n,ex,ey,z-1));
 int pit=n->index(px,py,z-2),ledge=n->index(tx,ty,z-1),lower=n->index(tx,ty,z-2);
 CHECK(n->walkable(extra)&&n->natural_stair_footing(extra));
 int x=mode=="deck"?px:8,y=mode=="deck"?py:7,recipe=0;
 if(mode=="deck"){recipe=13;CHECK(!df_designate_structural_infrastructure(n,x,y,z,4,3));}
 else if(mode=="wall"){recipe=7;CHECK(!df_designate_structural_wall(n,x,y,z,4));}
 else if(mode=="column"){recipe=14;CHECK(!df_designate_structural_infrastructure(n,x,y,z,4,4));}
 else if(mode=="stair"){recipe=8;CHECK(!df_designate_structural_stair(n,x,y,z,4,1));}
 else return 1;
 CHECK(!df_supply_structural_item(n,4,0,0,z)&&wait_built(n,x,y,z,recipe,1)&&reserve_recovery_storage(n,z,16));
 if(mode=="deck")CHECK(overload_one(n,x,y,z,1)&&n->items[0].tile==pit);
 else if(mode=="stair"){
  CHECK(!df_fluid_excavate(n,x,y,z-1)&&claim_at(n,x,y,z,1));
  CHECK(!df_place_wall(n,x,y,z-1));
 }else CHECK(!df_fluid_excavate(n,x,y,z)&&claim_at(n,x,y,z,1));
 CHECK(claim_at(n,x,y,z,1)&&full_access(n));
 if(mode!="deck"){
  // Scope: actual release; prepared remote source, not a physical fall.
  CHECK(n->items[0].state==0&&!n->items[0].worker);
  n->relocate_structural_item(0,pit);
 }
 int stage=n->reconstruction_stage(n->index(x,y,z));
 CHECK(stage>=0&&n->items[0].tile==pit&&n->walkable(pit)&&n->walkable(ledge)&&!n->connected(pit,stage));
 CHECK(n->construction_terrain_clear(stage)&&n->freeStockpiles.count(stage)&&n->terrain_goal_pending(0));
 auto origin=snap(n);CHECK(!origin.empty());
 if(mode=="deck")CHECK(checkpoint(n)&&replay_equal(n,fresh));
 World prepared(df_load(origin.data(),uint32_t(origin.size())),df_destroy);
 CHECK(prepared&&snap(prepared.get())==origin&&!df_audit_logistics(prepared.get()));
 w=std::move(prepared);n=w.get();CHECK(!df_journal_begin(n));
 // Direct search diagnostics on independent clones. The authoritative
 // trajectory below still uses scheduled production search only.
 for(size_t i=0;i<n->dwarves.size();++i){
  World probe(df_load(origin.data(),uint32_t(origin.size())),df_destroy);CHECK(probe);
  const auto& d=probe->dwarves[i];int at=probe->index(d.x,d.y,d.z),remaining=4096;
  probe->budget=4096;std::vector<int> goals{0};
  std::cout<<"DEEP_LEDGE mode="<<mode<<" worker="<<i+1<<" ledge="<<ledge<<" extra="<<extra
   <<" second_wall="<<lower<<" second_barrier="<<probe->terrain_access_barrier(lower)
   <<" second_candidate="<<probe->natural_stair_candidate(lower)<<" source_safe="<<probe->demolition_face(pit)
   <<" source_available="<<probe->materialAvailable[4].count(0)<<" allowed="<<probe->terrain_goal_allowed(0)<<"\n";
  // Enumerate both existing intermediate faces' neighbouring first
  // barriers. This diagnostic is independent of search order and budget.
  std::set<int> roots;
  for(int f:{ledge,extra})for(int k=0;k<4;++k){int a=probe->neighbors(f)[k];if(a>=0&&probe->solid(a))roots.insert(a);}
  for(int a:roots){
   int face=probe->neighbors(a)[5];DFWorld::TerrainAccessDig candidate{a,face,pit,0,-1,int(i+1),0};
   candidate.upward=16;candidate.route[0]=a;candidate.route[1]=lower;candidate.faces[0]=face;candidate.faces[1]=ledge;
   probe->budget=4096;int left=4096;std::vector<int> route;
   bool shape=probe->staged_descent_shape(candidate),safe=probe->terrain_turning_safe(candidate);
   bool footprint=probe->terrain_footprint_clear(candidate),reverse=probe->reverse_frontier_live(candidate,at,left);
   left=4096;probe->budget=4096;bool live=probe->terrain_access_live(candidate,at,left,route);
   std::cout<<"DEEP_GEOMETRY mode="<<mode<<" worker="<<i+1<<" first_wall="<<a<<" first_face="<<face
    <<" shape="<<shape<<" safe="<<safe<<" footprint="<<footprint<<" reverse="<<reverse<<" live="<<live<<"\n";
  }
  probe->budget=4096;
  auto p=probe->find_multistage_descent(i,at,remaining,2,&goals);
  std::cout<<"DEEP_PROBE mode="<<mode<<" worker="<<i+1<<" source="<<pit<<" ledge="<<ledge
   <<" stage="<<stage<<" wall="<<p.wall<<" second="<<p.route[1]<<" remaining="<<remaining<<"\n";
 }
 bool multi=false;std::set<int> carves;int installed=-1;auto j=journal_of(n);
 for(int t=0;t<1500;++t){
  auto first=n->terrainAccessDig,second=n->secondaryTerrainDig;
  CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&command_equal(j,journal_of(n)));
  for(auto p:{first,second})if(p.wall>=0&&!n->solid(p.wall))carves.insert(p.wall);
  for(auto p:{n->terrainAccessDig,n->secondaryTerrainDig})if(p.wall>=0){
   CHECK(p.kit1==0&&p.kit2==-1&&n->strict_terrain_claim_valid(p));
   if(n->staged_descent(p)&&p.route[1]>=0&&!multi){multi=true;CHECK(checkpoint(n));}
  }
  if(state(n,x,y,z,2,recipe,1)){installed=n->s.tick;break;}
  CHECK(claim_at(n,x,y,z,1));
  if(t%50==0){CHECK(checkpoint(n));std::cout<<"DEEP_PROGRESS mode="<<mode<<" tick="<<n->s.tick
   <<" item="<<n->items[0].tile<<" state="<<n->items[0].state<<" stairs="<<n->naturalStairs.size()
   <<" slots="<<n->terrainAccessDig.kit1<<","<<n->secondaryTerrainDig.kit1<<" pin="<<n->pinnedTerrainKit<<"\n";}
 }
 std::cout<<"DEEP_RESULT mode="<<mode<<" multi="<<multi<<" carves="<<carves.size()<<" installed="<<installed
  <<" stairs="<<n->naturalStairs.size()<<" prepared_source="<<(mode!="deck")<<"\n";
 CHECK(multi&&carves.size()>=2&&installed>=0&&n->naturalStairs.size()>=2&&claim_at(n,x,y,z,0));
 CHECK(checkpoint(n)&&replay_equal(n,origin)&&state(n,x,y,z,2,recipe,1));
 std::cout<<"STRICT_DEEP_ORIGINAL mode="<<mode<<" original_uid=1 multi_stage=PASS replay=PASS\n";return 0;
}
int main(int argc,char** argv){lifecycle_diagnostics();std::cout<<std::unitbuf;std::cerr<<std::unitbuf;
 std::string mode=argc>1?argv[1]:"deck";int rc=stage558_deep_original(mode);if(!rc)std::cout<<"PASS Stage558 "<<mode<<"\n";return rc;}
