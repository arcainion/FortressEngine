#include "fortress.h"
#include <iostream>
#include <memory>
#include <vector>
#include <queue>
#include <random>
#define CHECK(x) do{if(!(x)){std::cerr<<#x<<" line "<<__LINE__<<'\n';return 1;}}while(0)
int main(){DFConfig c{35,33,34,0,42};std::unique_ptr<DFWorld,decltype(&df_destroy)> w(df_create(&c),df_destroy);CHECK(w);auto p=w.get();DFGraphStats a{},b{};CHECK(!df_get_graph_stats(p,&a));CHECK(a.tiles_relabelled==35u*33*34);for(int y=0;y<33;++y)CHECK(!df_place_wall(p,16,y,17));CHECK(df_connected(p,0,0,17,30,0,17)==0);CHECK(!df_get_graph_stats(p,&b));CHECK(b.chunks_rebuilt-a.chunks_rebuilt==3);CHECK(b.tiles_relabelled-a.tiles_relabelled==16u*33*16);CHECK(!df_set_stairs(p,15,0,17));CHECK(!df_set_stairs(p,15,0,18));CHECK(!df_set_stairs(p,17,0,17));CHECK(!df_set_stairs(p,17,0,18));CHECK(df_connected(p,0,0,17,30,0,17)==1);CHECK(!df_remove_stairs(p,15,0,18));CHECK(df_connected(p,0,0,17,30,0,17)==0);CHECK(!df_set_stairs(p,15,0,18));CHECK(df_connected(p,0,0,17,30,0,17)==1);
// Independent tile flood fill oracle with deterministic random terrain removals.
std::mt19937 rng(123);for(int round=0;round<20;++round){int x=rng()%35,y=rng()%33,z=17+rng()%17;df_place_wall(p,x,y,z);int n=35*33*34;std::vector<DFTile> t(n);for(int k=0;k<34;++k)CHECK(df_copy_layer(p,k,t.data()+k*35*33,35*33)==35*33);std::vector<int> labels(n,-1);int comp=0;auto pass=[&](int i){return t[i].material==0&&t[i].water<7;};for(int i=0;i<n;++i)if(pass(i)&&labels[i]<0){std::queue<int> q;q.push(i);labels[i]=comp;while(!q.empty()){int v=q.front();q.pop();int xx=v%35,yy=v/35%33,zz=v/(35*33);int ns[]={xx?v-1:-1,xx<34?v+1:-1,yy?v-35:-1,yy<32?v+35:-1,zz?v-35*33:-1,zz<33?v+35*33:-1};for(int k=0;k<6;++k){int u=ns[k];if(u>=0&&pass(u)&&labels[u]<0&&(k<4||(t[v].stairs&&t[u].stairs))){labels[u]=comp;q.push(u);}}}++comp;}for(int j=0;j<100;++j){int u=rng()%n,v=rng()%n;CHECK(df_connected(p,u%35,u/35%33,u/(35*33),v%35,v/35%33,v/(35*33))==(labels[u]>=0&&labels[u]==labels[v]));}DFNavStats stats{};CHECK(!df_get_nav_stats(p,&stats)&&stats.components==uint32_t(comp));}
std::cout<<"Multi-chunk split/rejoin and 2000 oracle comparisons passed; three chunks relabelled\n";
}
