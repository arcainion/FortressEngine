#include "burial.h"
#include "structural.h"
#include <iostream>
#define CHECK(x) do{if(!(x)){std::cerr<<"failure "<<__LINE__<<" "<<#x<<'\n';return 1;}}while(0)
int main(){using namespace fortress;StructuralGrid grid(4,4,4);grid.set(1,1,2,{1,7,3});CHECK(grid.step(1)==1);CHECK(grid.get(1,1,1)==(Rock{1,7,3}));CHECK(grid.get(1,1,2)==Rock{});BurialLedger ledger(3,64);auto solid=[&](uint32_t t){return grid.cells().at(t).material!=0;};auto pos=[](uint32_t id){return id==3?22u:21u;};CHECK(ledger.bury(2,21,solid(21)));CHECK(ledger.bury(1,21,solid(21)));CHECK(!ledger.bury(1,21,true));CHECK(!ledger.bury(3,22,solid(22)));CHECK(ledger.buried(1)&&ledger.size()==2);auto bytes=ledger.encode();auto restored=BurialLedger::decode(bytes,3,64,solid,pos);CHECK(restored.encode()==bytes);
 auto inactive=[](uint32_t){return false;};
 CHECK(BurialLedger::decode_world(bytes,3,64,solid,pos,inactive).encode()==bytes);
 auto rejects=[&](const std::vector<uint32_t>& data,auto position,auto active){try{BurialLedger::decode_world(data,3,64,solid,position,active);}catch(const std::invalid_argument&){return true;}return false;};
 CHECK(rejects({1,3,64,1,1,21},pos,inactive));
 CHECK(rejects({1,3,64,0},pos,inactive));
 CHECK(rejects(bytes,pos,[](uint32_t id){return id==2;}));
 CHECK(rejects(bytes,[](uint32_t id){return id==3?64u:21u;},inactive));
 CHECK(rejects(bytes,[](uint32_t id){return id==3?21u:22u;},inactive));
 CHECK(BurialLedger::decode_world(bytes,3,64,solid,pos,[](uint32_t id){return id==3;}).encode()==bytes);
CHECK(restored.recover(21,true).empty());CHECK(BurialLedger::damage(30)==30&&BurialLedger::damage(10000)==50);auto bad=bytes;bad[6]=1;bool rejected=false;try{BurialLedger::decode(bad,3,64,solid,pos);}catch(const std::invalid_argument&){rejected=true;}CHECK(rejected);grid.set(1,1,1,{});CHECK(restored.recover(21,solid(21))==(std::vector<uint32_t>{1,2}));CHECK(restored.size()==0);CHECK(restored.recover(21,false).empty());rejected=false;try{BurialLedger::decode(bytes,3,64,solid,pos);}catch(const std::invalid_argument&){rejected=true;}CHECK(rejected);std::cout<<"Burial ledger identity, deterministic ordering, damage, recovery and malformed-state rejection PASS\n";}
