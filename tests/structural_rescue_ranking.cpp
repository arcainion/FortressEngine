// White-box regression: exercises actual DFWorld candidate selection with controlled geometry.
#include "../src/engine.cpp"
#include <iostream>
#define CHECK(x) do{if(!(x)){std::cerr<<"line "<<__LINE__<<": "<<#x<<'\n';return 1;}}while(0)
static void place(DFWorld& w,int i,int x,int y,int health,bool buried){auto& d=w.dwarves[i];d.x=x;d.y=y;d.z=4;d.health=health;if(buried){int t=w.index(x,y,4);w.tiles[t].material=1;w.tiles[t].hardness=5;if(!w.burial->bury(i+1,t,true))throw std::runtime_error("fixture");}}
static void setup(DFWorld& w){w.burial=std::make_unique<fortress::BurialLedger>(w.dwarves.size(),w.tiles.size());w.persistentRescue=true;w.concurrentRescue=true;}
int main(){
 {DFWorld w({16,16,8,3,42});setup(w);place(w,0,0,0,10000,false);place(w,1,5,6,10000,false);place(w,2,6,6,9000,true);w.rescue_path_step();CHECK(w.rescueWorker==2&&w.rescueVictim==3);}
 {DFWorld w({16,16,8,3,42});setup(w);place(w,0,5,6,10000,false);place(w,1,7,6,10000,false);place(w,2,6,6,9000,true);w.rescue_path_step();CHECK(w.rescueWorker==1&&w.rescueVictim==3);}
 {DFWorld w({16,16,8,3,42});setup(w);place(w,0,5,6,10000,false);place(w,1,12,12,100,true);place(w,2,6,6,1000,true);w.rescue_path_step();CHECK(w.rescueVictim==3&&w.rescueWorker==1);}
 {DFWorld w({16,16,8,3,42});setup(w);place(w,0,5,6,10000,false);place(w,1,4,6,1000,true);place(w,2,6,6,1000,true);w.rescue_path_step();CHECK(w.rescueVictim==2&&w.rescueWorker==1);}
 {DFWorld w({16,16,8,3,42});setup(w);place(w,0,0,0,10000,false);place(w,1,5,6,10000,false);place(w,2,6,6,9000,true);w.rescue_path_step(3,1);CHECK(w.rescueWorker==1&&w.rescueVictim==3);}
 std::cout<<"nearest face, feasible deadline, worker tie, victim tie, existing reservation PASS\n";
}
