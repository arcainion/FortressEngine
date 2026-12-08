#define FE_BASALT_PROVENANCE_NO_MAIN
#include "structural_basalt_provenance.cpp"
#undef FE_BASALT_PROVENANCE_NO_MAIN
static int phase_atomic(bool fullDepth){
 DFConfig c{16,16,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();CHECK(item_modes(n));int x=10,y=10,z=4,b=n->index(x,y,z),a=n->index(x,y,z+1);
 CHECK(basin(n,x,y,z)&&!df_place_wall(n,x+1,y,z+1)&&!df_place_wall(n,x,y,z+1));
 if(fullDepth){for(int k=0;k<7;++k)CHECK(!df_add_water(n,x,y,z));}
 else{for(int k=0;k<2;++k)CHECK(!df_add_water(n,x,y,z));for(int k=0;k<3;++k)CHECK(!df_add_magma(n,x,y,z));for(int k=0;k<20;++k)CHECK(!df_add_heat(n,x,y,z));CHECK(itick(n)&&n->magma[b]&&n->steam[b]);}
 auto cp=snap(n);int rejected=0;bool success=false;
 for(int f=0;f<32;++f){World q(df_load(cp.data(),cp.size()),df_destroy);CHECK(q&&snap(q.get())==cp);auto wet=q->wet,thermal=q->thermalActive,dirty=q->dirtyChunks,flood=q->floodChangedTiles;auto rev=q->tiles.mutationRevision;auto volume=q->fluidVolume;auto energy=q->thermalEnergy;int depth=q->tiles[b].water;auto heat=q->heat;auto steam=q->steam,magma=q->magma,rock=q->rock;
  bool failed=false;fail_after=f;try{q->coupled_phase_fall(a,b);}catch(const std::bad_alloc&){failed=true;}fail_after=-1;
  if(failed){++rejected;CHECK(snap(q.get())==cp&&q->wet==wet&&q->thermalActive==thermal&&q->dirtyChunks==dirty&&q->floodChangedTiles==flood&&q->tiles.mutationRevision==rev&&item_audit(q.get()));}
  else{CHECK(q->heat[a]==heat[b]&&q->heat[b]==heat[a]&&q->steam[a]==steam[b]&&q->magma[a]==magma[b]&&q->rock[a]==rock[b]&&q->tiles[a].water==depth&&!q->tiles[b].water&&q->fluidVolume==volume&&q->thermalEnergy==energy);success=true;break;}
 }
 CHECK(success&&rejected>0);std::cout<<"phase swap rejected allocations="<<rejected<<" fullDepth="<<fullDepth<<std::endl;return 0;
}
int main(int argc,char** argv){if(argc!=2)return 1;std::string mode=argv[1];return mode=="mixed"?phase_atomic(false):mode=="full"?phase_atomic(true):1;}
