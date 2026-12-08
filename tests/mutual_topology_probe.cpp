// Bounded diagnostic, not a proof of global conflict liveness. Enumerates
// single-horizontal-stage candidates from a retained dual-project checkpoint.
#include "../src/engine.cpp"
#include <iostream>
#include <fstream>
#include <iterator>
#include <memory>
using World=std::unique_ptr<DFWorld,decltype(&df_destroy)>;
using Project=DFWorld::TerrainAccessDig;
static int at(DFWorld& w,int uid){auto d=w.dwarves[uid-1];return w.index(d.x,d.y,d.z);}
static void place(DFWorld& w,int uid,int cell){auto p=w.pos(cell);auto& d=w.dwarves[uid-1];d.x=p[0];d.y=p[1];d.z=p[2];}
static bool live(DFWorld& w,const Project& q){w.budget=20000;int n=4096;std::vector<int> path;return w.terrain_access_live(q,at(w,q.worker),n,path);}
static bool safe(DFWorld& w,const Project& q){w.budget=20000;int n=4096;return w.terrain_peer_carve_safe(q,false,n);}
static std::vector<Project> candidates(DFWorld& w,int uid,int kit){
 std::vector<Project> result;
 for(int wall=0;wall<int(w.tiles.size());++wall){if(!w.terrain_access_barrier(wall))continue;auto ns=w.neighbors(wall);int top=ns[5];if(top<0||!w.walkable(top)||w.tiles[top].stairs)continue;
  for(int a=0;a<4;++a)for(int b=0;b<4;++b){if(a==b||ns[a]<0||ns[b]<0)continue;Project q;q.wall=wall;q.face=ns[a];q.far=ns[b];q.kit1=kit;q.worker=uid;q.progress=9;q.route[0]=wall;q.faces[0]=q.face;
   if(live(w,q))result.push_back(q);
  }
 }return result;
}
int main(int argc,char** argv){
 if(argc<2)return 2;
 for(int f=1;f<argc;++f){std::ifstream in(argv[f],std::ios::binary);std::vector<uint8_t> bytes{std::istreambuf_iterator<char>(in),{}};World w(df_load(bytes.data(),uint32_t(bytes.size())),df_destroy);
  if(!w||!w->concurrentTopologyRecovery||w->terrainAccessDig.wall<0||w->secondaryTerrainDig.wall<0||df_audit_logistics(w.get()))return 3;
  auto a=w->terrainAccessDig,b=w->secondaryTerrainDig;
  if(w->hauling[a.worker-1]>=0||w->hauling[b.worker-1]>=0)return 4;
  w->terrainAccessDig={};w->secondaryTerrainDig={};
  auto ca=candidates(*w,a.worker,a.kit1);w->swap_terrain_slots();auto cb=candidates(*w,b.worker,b.kit1);w->swap_terrain_slots();
  uint64_t disjoint=0,ready=0,onlyA=0,onlyB=0,mutual=0,neither=0;int originA=at(*w,a.worker),originB=at(*w,b.worker);
  for(auto p:ca)for(auto q:cb){if(!w->terrain_footprints_disjoint(p,q))continue;++disjoint;
   w->terrainAccessDig=p;w->secondaryTerrainDig=q;place(*w,p.worker,p.face);place(*w,q.worker,q.face);
   bool va=live(*w,p);w->swap_terrain_slots();bool vb=live(*w,q);w->swap_terrain_slots();
   if(va&&vb&&w->terrain_access_record_valid()&&!df_audit_logistics(w.get())){++ready;bool sa=safe(*w,p);w->swap_terrain_slots();bool sb=safe(*w,q);w->swap_terrain_slots();
    if(!sa&&!sb){++mutual;std::cout<<"MUTUAL candidate walls="<<p.wall<<','<<q.wall<<" faces="<<p.face<<','<<q.face<<"\n";}else if(!sa)++onlyA;else if(!sb)++onlyB;else ++neither;
   }
   place(*w,p.worker,originA);place(*w,q.worker,originB);w->terrainAccessDig={};w->secondaryTerrainDig={};
  }
  std::cout<<argv[f]<<" candidatesA="<<ca.size()<<" candidatesB="<<cb.size()<<" disjoint="<<disjoint<<" ready="<<ready<<" A_blocked="<<onlyA<<" B_blocked="<<onlyB<<" both_blocked="<<mutual<<" neither_blocked="<<neither<<std::endl;
  // Separately inspect the unmodified, recorded recovery trajectory. Only
  // call the production guard when both live workers are at their faces and
  // have reached the commit-progress boundary. Readiness is checked before
  // inspecting the peer guard. No speculative excavation or override.
  w.reset(df_load(bytes.data(),uint32_t(bytes.size())));if(!w)return 5;
  unsigned dual=0,bothReady=0,primaryBlocked=0,secondaryBlocked=0,mutualReady=0;
  for(unsigned tick=0;tick<1000;++tick){auto p=w->terrainAccessDig,q=w->secondaryTerrainDig;
   if(p.wall>=0&&q.wall>=0){++dual;World probe(new DFWorld(*w),df_destroy);bool pa=p.progress==9&&at(*probe,p.worker)==p.face&&live(*probe,p);probe->swap_terrain_slots();bool qb=q.progress==9&&at(*probe,q.worker)==q.face&&live(*probe,q);probe->swap_terrain_slots();
    bool sa=true,sb=true;if(pa){bool vertical=probe->stage_vertical(p,0)||probe->downward_project(p);sa=vertical||safe(*probe,p);if(!sa)++primaryBlocked;}
    if(qb){probe->swap_terrain_slots();bool vertical=probe->stage_vertical(q,0)||probe->downward_project(q);sb=vertical||safe(*probe,q);probe->swap_terrain_slots();if(!sb)++secondaryBlocked;}
    if(pa&&qb){++bothReady;if(!sa&&!sb)++mutualReady;}
   }
   if(w->items[a.kit1].state==4&&w->items[b.kit1].state==4)break;
   if(df_step(w.get(),1)||df_audit_logistics(w.get()))return 6;
  }
  std::cout<<"trajectory "<<argv[f]<<" dual_active_ticks="<<dual<<" both_ready_ticks="<<bothReady<<" primary_blocked_ticks="<<primaryBlocked<<" secondary_blocked_ticks="<<secondaryBlocked<<" mutual_ready_ticks="<<mutualReady<<" end_tick="<<w->s.tick<<" installed="<<(w->items[a.kit1].state==4)<<','<<(w->items[b.kit1].state==4)<<std::endl;
 }
 return 0;
}
