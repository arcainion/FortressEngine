// Independent prepared support-loss topology component experiment.
// Not a scheduler-admitted bridge reconstruction checkpoint. Never publish
// these synthetic project records or commit a forced carve to production.
#include "../../src/engine.cpp"
#include <iostream>
#include <memory>
#define CHECK(x) do{if(!(x)){std::cerr<<"line "<<__LINE__<<": "<<#x<<std::endl;return 1;}}while(0)
using World=std::unique_ptr<DFWorld,decltype(&df_destroy)>;
using Project=DFWorld::TerrainAccessDig;
static void rebuild(DFWorld& w){w.connectivityDirty=true;for(int k=0;k<int(w.tiles.chunks.size());++k)w.dirtyChunks.insert(k);w.ensure_connectivity();}
static void open(DFWorld& w,int x,int y,int z,int stairs=0){auto& t=w.tiles[w.index(x,y,z)];t={};t.stairs=stairs;t.temperature=20;}
static void place(DFWorld& w,int id,int cell){auto p=w.pos(cell);auto& d=w.dwarves[id];d.x=p[0];d.y=p[1];d.z=p[2];}
static bool safe(DFWorld& w,Project p,bool second){if(second)w.swap_terrain_slots();w.budget=4096;int left=4096;bool ok=w.terrain_peer_carve_safe(p,false,left);if(second)w.swap_terrain_slots();return ok;}
int main(){
 for(int mask=0;mask<4;++mask){
  DFConfig c{16,16,8,2,42};World world(df_create(&c),df_destroy);CHECK(world);auto& w=*world;
  // Isolate navigation component from economic and persistence prerequisites.
  w.surfaceNavigation=true;w.concurrentTopologyRecovery=true;
  for(size_t i=0;i<w.tiles.size();++i){auto& t=w.tiles[i];t={};t.material=1;t.hardness=8;t.temperature=20;}
  for(int y=3;y<=10;++y)open(w,2,y,3);
  for(int y:{4,10}){
   for(int x=2;x<=5;++x)open(w,x,y-1,3);
   open(w,2,y,3,2);open(w,2,y,4,3);
   for(int x=3;x<=8;++x)open(w,x,y,4);
   open(w,5,y+1,3);
   int bit=y==4?1:2;
   if(mask&bit){for(int x:{4,6})open(w,x,y+1,4);for(int x=4;x<=6;++x)open(w,x,y+2,4);}
  }
  // The real dry routing policy also requires open headroom. These cells
  // are unsupported air, not alternative walking surfaces.
  for(int z=3;z<=4;++z)for(int y=0;y<16;++y)for(int x=0;x<16;++x)
   if(!w.solid(w.index(x,y,z))&&w.solid(w.index(x,y,z+1)))open(w,x,y,z+1);
  Project a,b;a.wall=w.index(5,4,3);b.wall=w.index(5,10,3);
  a.face=w.index(5,3,3);b.face=w.index(5,9,3);
  a.far=w.index(5,5,3);b.far=w.index(5,11,3);
  a.worker=1;b.worker=2;a.kit1=0;b.kit1=1;a.progress=b.progress=9;
  a.route[0]=a.wall;b.route[0]=b.wall;a.faces[0]=a.face;b.faces[0]=b.face;
  place(w,0,a.face);place(w,1,b.face);
  const int itemA=w.index(8,10,4),itemB=w.index(8,4,4);
  w.items.clear();w.items.push_back({4,itemA,0,0,-1,101});w.items.push_back({4,itemB,0,0,-1,102});
  w.terrainAccessDig=a;w.secondaryTerrainDig=b;rebuild(w);
  CHECK(w.terrain_footprints_disjoint(a,b)&&w.solid(a.wall)&&w.solid(b.wall));
  CHECK(w.connected(a.face,itemA)&&w.connected(b.face,itemB));
  const int topA=w.neighbors(a.wall)[5],topB=w.neighbors(b.wall)[5];
  CHECK(w.walkable(topA)&&w.walkable(topB));
  bool sa=safe(w,a,false),sb=safe(w,b,true);
  CHECK(sa==bool(mask&1)&&sb==bool(mask&2));
  // Independent actual topology loss oracle: remove the supporting solid in
  // separate copies and rebuild connectivity. Never call an unsafe commit.
  for(int i=0;i<2;++i){World q(new DFWorld(w),df_destroy);auto p=i?b:a;auto& t=q->tiles[p.wall];t.material=t.hardness=t.ore=0;rebuild(*q);
   int top=q->neighbors(p.wall)[5];CHECK(!q->walkable(top));
   CHECK(q->connected(i?a.face:b.face,i?itemA:itemB)==(i?sb:sa));
  }
  CHECK(w.solid(a.wall)&&w.solid(b.wall)&&w.connected(a.face,itemA)&&w.connected(b.face,itemB));
  std::cout<<"SUPPORT_GEOMETRY mask="<<mask<<" primary_safe="<<sa<<" secondary_safe="<<sb<<" physical_oracle=PASS"<<std::endl;
 }
 std::cout<<"PASS independent two-way support-loss guard geometry (component scope)"<<std::endl;return 0;
}
