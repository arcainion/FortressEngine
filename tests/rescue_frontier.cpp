#include "rescue_frontier.h"
#include <array>
#include <iostream>
#include <cstdlib>
#define CHECK(x) do{if(!(x)){std::cerr<<"failed "<<#x<<" line "<<__LINE__<<'\n';return 1;}}while(0)
int main(){using F=fortress::RescueFrontier;auto nb=[](int a){return std::array<int,2>{a-1,a+1};};auto safe=[](int a){return a>=0&&a<6000;};auto goal=[](int a){return a==5999;};F f(0);uint32_t used=0;CHECK(f.advance(used,4096,nb,safe,goal)==F::Status::pending);CHECK(used==4096);auto words=f.encode();auto restored=F::decode(words,6000,nb,safe,goal);used=0;CHECK(restored.advance(used,4096,nb,safe,goal)==F::Status::found);CHECK(used==1904);auto p=restored.route();CHECK(p.size()==5999&&p.front()==1&&p.back()==5999);used=0;CHECK(restored.advance(used,4096,nb,safe,goal)==F::Status::found&&used==0);words.back()=42;bool rejected=false;try{F::decode(words,6000,nb,safe,goal);}catch(const std::invalid_argument&){rejected=true;}CHECK(rejected);F blocked(0);used=0;CHECK(blocked.advance(used,4096,nb,[](int a){return a>=0&&a<10;},goal)==F::Status::unreachable);CHECK(used==10);std::cout<<"PASS: 6000 expansions across two ticks, cached 5999-step route, malformed state rejected, unreachable distinguished\n";}
