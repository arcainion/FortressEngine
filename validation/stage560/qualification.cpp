#define FE_STAGE552_NO_MAIN
#include "../stage552/qualification.cpp"

// Construct a monotonic stepped underground chamber by public excavation.
// Distinct stair columns keep every installed footing intact. The remote
// original drops down a separate vertical shaft; it is never relocated by
// the fixture. Every subsequent access and haul uses the ordinary scheduler.
static int stage560_deep_deck(unsigned depth){
 CHECK(depth==3||depth==4);
 DFConfig cfg{16,12,12,3,42};
 World w(nullptr,df_destroy);int start=-1,row=-1,z=6;
 // Choose an unmodified seeded row whose required natural barriers are
 // ore-free and have the accepted hardness. Bounded deterministic search,
 // not a terrain/material edit. Keep the chosen seed in evidence.
 for(uint32_t seed=42;seed<170&&!w;++seed){
  cfg.seed=seed;World candidate(df_create(&cfg),df_destroy);CHECK(candidate);
  for(int y=3;y<=8&&start<0;++y)for(int x=3;x+int(depth)<=12&&start<0;++x){
   bool legal=true;
   for(unsigned j=0;j<depth;++j){
    int a=candidate->index(x+int(j),y,z-1-int(j));
    const auto& t=candidate->tiles[a];
    if(t.ore||!candidate->natural_stair_footing(a)||
       (j==0?(t.material!=2||t.hardness!=2):(t.material!=1||t.hardness!=5)))legal=false;
   }
   if(legal){start=x;row=y;}
  }
  if(start>=0)w=std::move(candidate);
 }
 CHECK(w&&start>=0);
 auto n=w.get();auto fresh=snap(n);
 CHECK(!fresh.empty()&&n->dwarves[0].z==z&&!df_journal_begin(n)&&modes(n)&&!df_enable_structural_history(n)&&!df_enable_strict_repair_claims(n));
 int x=start+int(depth),y=row,target=n->index(x,y,z),pit=n->index(x,y,z-int(depth));
 auto open=[&](int xx,int yy,int low){
  for(int level=low;level<z;++level)if(n->solid(n->index(xx,yy,level))&&df_fluid_excavate(n,xx,yy,level))return false;
  return true;
 };
 // Each intermediate face sits on its own future stair wall. Its lateral
 // neighbour is grounded to the same level and has open headroom, so the
 // existing candidate validator never depends on a hypothetical carve.
 for(unsigned j=1;j<depth;++j){
  int xx=start+int(j),faceZ=z-int(j);
  CHECK(open(xx,y,faceZ)&&open(xx,y+1,faceZ));
 }
 CHECK(open(x,y,z-int(depth)));
 CHECK(n->walkable(pit)&&!n->connected(n->index(start,y,z),pit));
 CHECK(!df_designate_structural_infrastructure(n,x,y,z,4,3)&&!df_supply_structural_item(n,4,0,0,z)&&wait_built(n,x,y,z,13,1));
 CHECK(reserve_recovery_storage(n,z,24)&&overload_one(n,x,y,z,1)&&claim_at(n,x,y,z,1));
 CHECK(n->items[0].tile==pit&&full_access(n)&&checkpoint(n)&&replay_equal(n,fresh));
 int stage=n->reconstruction_stage(target);
 CHECK(stage>=0&&n->construction_terrain_clear(stage)&&n->freeStockpiles.count(stage)&&!n->connected(pit,stage));
 std::cout<<"EXTENDED_DEEP_FIXTURE depth="<<depth<<" seed="<<cfg.seed<<" start="<<start<<" row="<<row
  <<" pit="<<pit<<" stage="<<stage<<" source_z="<<z-int(depth)<<" tick="<<n->s.tick<<"\n";
 auto origin=snap(n);CHECK(!origin.empty());
 // Check the intended exact geometry on a clone for diagnosis; the
 // scheduler may choose another equally valid route. No publication here.
 bool direct=false;
 for(size_t i=0;i<n->dwarves.size();++i){
  World probe(df_load(origin.data(),uint32_t(origin.size())),df_destroy);CHECK(probe);
  const auto& d=probe->dwarves[i];int at=probe->index(d.x,d.y,d.z);
  DFWorld::TerrainAccessDig p; p.kit1=0;p.kit2=-1;p.worker=int(i+1);p.upward=16;p.far=pit;
  for(unsigned j=0;j<depth;++j){
   int xx=start+int(j),level=z-1-int(j);p.route[j]=probe->index(xx,y,level);p.faces[j]=probe->neighbors(p.route[j])[5];
   std::cout<<"EXTENDED_DEEP_GEOMETRY depth="<<depth<<" worker="<<i+1<<" stage_index="<<j
    <<" wall="<<p.route[j]<<" face="<<p.faces[j]<<" candidate="<<probe->natural_stair_candidate(p.route[j],j==0?int(i):-1)
    <<" footing="<<probe->natural_stair_footing(p.route[j])<<" face_open="<<probe->walkable(p.faces[j])<<"\n";
  }
  p.wall=p.route[0];p.face=p.faces[0];int left=4096;probe->budget=4096;std::vector<int> route;
  bool live=probe->terrain_access_live(p,at,left,route);
  left=4096;probe->budget=4096;std::vector<int> goals{0};
  auto chosen=probe->find_multistage_descent(i,at,left,depth,&goals);
  std::cout<<"EXTENDED_DEEP_PROBE depth="<<depth<<" worker="<<i+1<<" intended_live="<<live
   <<" selected="<<chosen.wall<<" route="<<chosen.route[0]<<","<<chosen.route[1]<<","<<chosen.route[2]<<","<<chosen.route[3]
   <<" used="<<4096-left<<"\n";
  if(chosen.wall>=0){
   CHECK(chosen.kit1==0&&chosen.kit2==-1&&probe->staged_descent(chosen)&&probe->terrain_stair_required(chosen)==depth);
   direct=true;
  }
 }
 CHECK(direct&&snap(n)==origin);
 auto journal=journal_of(n);std::set<int> carves,descents,remainingCounts;
 bool published=false,pickup=false;int first=-1,installed=-1;
 for(int t=0;t<2000;++t){
  auto before=n->naturalStairs;
  std::vector<int> prior;for(const auto& d:n->dwarves)prior.push_back(n->index(d.x,d.y,d.z));
  CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&command_equal(journal,journal_of(n))&&n->natural_stairs_valid()&&n->global_stair_capacity_valid());
  for(int a:n->naturalStairs)if(!before.count(a)){
   carves.insert(a);CHECK(checkpoint(n)&&replay_equal(n,fresh));
   std::cout<<"EXTENDED_DEEP_CARVE depth="<<depth<<" tick="<<n->s.tick<<" wall="<<a<<" count="<<carves.size()<<"\n";
  }
  for(size_t j=0;j<n->dwarves.size();++j){
   const auto& d=n->dwarves[j];int at=n->index(d.x,d.y,d.z);
   if(at==n->neighbors(prior[j])[4]&&carves.count(at)&&n->edge(prior[j],at,4))descents.insert(at);
  }
  for(auto p:{n->terrainAccessDig,n->secondaryTerrainDig})if(p.wall>=0){
   CHECK(p.kit1==0&&p.kit2==-1&&n->strict_terrain_claim_valid(p));
   int count=int(n->terrain_stair_required(p));
   if(n->staged_descent(p)&&count==int(depth)&&!published){published=true;first=n->s.tick;}
   if(n->staged_descent(p)&&remainingCounts.insert(count).second)CHECK(checkpoint(n)&&replay_equal(n,fresh));
  }
  if(n->items[0].state==2&&carves.size()>=depth&&!pickup){
   pickup=true;CHECK(n->items[0].destination==stage&&checkpoint(n));
  }
  if(state(n,x,y,z,2,13,1)){installed=n->s.tick;break;}
  CHECK(claim_at(n,x,y,z,1));
  if(t%50==0)std::cout<<"EXTENDED_DEEP_PROGRESS depth="<<depth<<" tick="<<n->s.tick<<" stairs="<<n->naturalStairs.size()
   <<" item="<<n->items[0].tile<<" slots="<<n->terrainAccessDig.kit1<<","<<n->secondaryTerrainDig.kit1<<"\n";
 }
 std::cout<<"EXTENDED_DEEP_RESULT depth="<<depth<<" admission="<<first<<" carves="<<carves.size()
  <<" descents="<<descents.size()<<" installed="<<installed<<" pickup="<<pickup<<" tails="<<remainingCounts.size()<<"\n";
 CHECK(published&&first>=0&&carves.size()==depth&&descents.size()==depth&&remainingCounts.size()==depth&&pickup&&installed>=0);
 CHECK(n->naturalStairs.size()==depth&&claim_at(n,x,y,z,0)&&state(n,x,y,z,2,13,1)&&checkpoint(n)&&replay_equal(n,fresh));
 std::cout<<"STRICT_EXTENDED_DEEP depth="<<depth<<" actual_fall=PASS original_uid=1 staged_checkpoint=PASS replay_from_fresh=PASS\n";return 0;
}
int main(int argc,char** argv){lifecycle_diagnostics();std::cout<<std::unitbuf;std::cerr<<std::unitbuf;
 std::string mode=argc>1?argv[1]:"three";unsigned depth=mode=="three"?3:mode=="four"?4:0;
 int rc=stage560_deep_deck(depth);if(!rc)std::cout<<"PASS Stage560 "<<mode<<"\n";return rc;}
