#include "../src/engine.cpp"
#include <iostream>
#define CHECK(x) do{if(!(x)){std::cerr<<__LINE__<<": "<<#x<<'\n';return 1;}}while(0)
int main(){
 DFWorld w({8,8,8,2,42});w.burial=std::make_unique<fortress::BurialLedger>(2,w.tiles.size());w.persistentRescue=true;w.concurrentRescue=true;
 for(int z=4;z<=7;++z)for(int y=0;y<8;++y)for(int x=0;x<8;++x){auto& t=w.tiles[w.index(x,y,z)];t={};}
 auto& a=w.dwarves[0];a.x=2;a.y=2;a.z=5;a.health=10000;
 auto& b=w.dwarves[1];b.x=5;b.y=2;b.z=4;b.health=9000;int target=w.index(5,2,4);w.tiles[target].material=1;w.tiles[target].hardness=5;CHECK(w.burial->bury(2,target,true));
 w.rescue_path_step();CHECK(!w.rescueWorker); // no stairs
 w.structuralEnabled=true;CHECK(!df_set_stairs(&w,2,2,5));CHECK(!df_set_stairs(&w,2,2,4));CHECK(df_designate_mine(&w,5,2,4)<0);w.rescueSearchOps=0;
 w.rescue_path_step();CHECK(w.rescueWorker==1&&w.rescueVictim==2);CHECK(a.z==4);
 for(int i=0;i<30&&w.burial->buried(2);++i){w.rescueSearchOps=0;w.rescue_path_step(2,1);CHECK(w.rescueSearchOps<=4096);}
 CHECK(!w.burial->buried(2));CHECK(w.rescueRecovered==1);CHECK(w.tiles[target].material==0);std::cout<<"missing stair rejection, vertical movement, excavation and recovery PASS\n";
}
