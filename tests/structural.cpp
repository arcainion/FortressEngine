#include "structural.h"
#include <iostream>
#include <map>
#include <tuple>
using namespace fortress;
#define CHECK(x) do{if(!(x)){std::cerr<<"failure line "<<__LINE__<<"\n";return 1;}}while(0)
static auto inventory(const StructuralGrid& g){std::map<std::tuple<int,int,int>,size_t> m;for(auto r:g.cells())if(r.material)++m[{r.material,r.hardness,r.ore}];return m;}
int main(){StructuralGrid g(8,8,8);g.set(1,1,0,{1,8,0});g.set(1,1,1,{1,8,0});g.set(2,1,1,{2,12,5});g.set(5,5,6,{2,9,7});g.set(5,5,7,{1,4,0});auto s=g.supported();CHECK(s[0]==0);CHECK(s[64+8+2]);CHECK(!s[6*64+5*8+5]);auto before=inventory(g);auto copy=g;CHECK(g.step(0)==0);CHECK(g.cells()==copy.cells());for(int i=0;i<20;++i){CHECK(g.step(1)<=1);copy.step(1);CHECK(g.cells()==copy.cells());CHECK(inventory(g)==before);}CHECK(g.get(5,5,0).ore==7);CHECK(g.get(5,5,1).hardness==4);CHECK(g.get(2,1,1).ore==5);CHECK(g.step(10)==0);g.set(1,1,0,{});before=inventory(g);CHECK(g.step(10)>0);CHECK(inventory(g)==before);bool bad=false;try{g.set(0,0,0,{0,1,0});}catch(const std::invalid_argument&){bad=true;}CHECK(bad);std::cout<<"Structural support, deterministic bounded displacement, inventory and anchor removal PASS\n";}
