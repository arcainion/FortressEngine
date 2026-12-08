#include "fortress.h"
#include <vector>
#include <iostream>
#include <memory>
#include <random>
#include <cstdlib>
#include <cstring>
#define CHECK(x) do{if(!(x)){std::cerr<<#x<<" line "<<__LINE__<<'\n';return 1;}}while(0)
int main(){DFConfig c{35,33,34,0,42};std::unique_ptr<DFWorld,decltype(&df_destroy)> w(df_create(&c),df_destroy);CHECK(w);auto p=w.get();
 DFPoint a{0,0,17},b{30,30,17};DFRouteStats st{};
 for(int y=0;y<c.height;++y)CHECK(!df_place_wall(p,16,y,17));
 CHECK(df_plan_route(p,a,b,1000000,nullptr,0,&st)==-2);
 for(int x:{15,17})for(int z:{17,18})CHECK(!df_set_stairs(p,x,0,z));
 CHECK(df_plan_route(p,a,b,1,nullptr,0,&st)==-4&&st.operations==1);
 std::mt19937 rng(123);int successes=0;
 for(int round=0;round<10;++round){df_place_wall(p,int(rng()%35),int(rng()%33),17+int(rng()%2));
 for(int j=0;j<50;++j){DFPoint u{int(rng()%35),int(rng()%33),17+int(rng()%2)},v{int(rng()%35),int(rng()%33),17+int(rng()%2)};
 int connected=df_connected(p,u.x,u.y,u.z,v.x,v.y,v.z);CHECK(connected>=0);
 int n=df_plan_route(p,u,v,1000000,nullptr,0,&st);if(!connected){CHECK(n==-2);continue;}CHECK(n>0&&st.required==uint32_t(n));++successes;
 std::vector<DFPoint> route(n),again(n);CHECK(df_plan_route(p,u,v,1000000,route.data(),n,&st)==n);CHECK(df_plan_route(p,u,v,1000000,again.data(),n,&st)==n);CHECK(!std::memcmp(route.data(),again.data(),n*sizeof(DFPoint)));
 CHECK(!std::memcmp(&route.front(),&u,sizeof u)&&!std::memcmp(&route.back(),&v,sizeof v));
 for(int i=0;i<n;++i){auto t=route[i];DFTile tile{};CHECK(!df_get_tile(p,t.x,t.y,t.z,&tile)&&tile.material==0&&tile.water<7);if(i){auto q=route[i-1];CHECK(std::abs(t.x-q.x)+std::abs(t.y-q.y)+std::abs(t.z-q.z)==1);if(t.z!=q.z){DFTile old{};CHECK(!df_get_tile(p,q.x,q.y,q.z,&old)&&old.stairs&&tile.stairs);}}}
 DFPoint sentinel{-1,-1,-1};CHECK(df_plan_route(p,u,v,1000000,&sentinel,0,&st)==-1&&sentinel.x==-1);
 }}
 CHECK(successes>0);CHECK(!df_remove_stairs(p,15,0,18));CHECK(df_plan_route(p,a,b,1000000,nullptr,0,&st)==-2);
 std::cout<<"500 route comparisons; "<<successes<<" reachable, valid and repeatable; budget and removal checks passed\n";
}
