#include "construction_projects.h"
#include <iostream>
#define CHECK(x) do{if(!(x)){std::cerr<<__LINE__<<": "<<#x<<'\n';return 1;}}while(0)
using Registry=fortress::ConstructionProjects;
static bool stage581_reject_registry(const std::vector<uint32_t>& v){try{(void)Registry::decode(v,128);return false;}catch(const std::invalid_argument&){return true;}}
int main(){
 Registry r(128);
 CHECK(r.create(1,{8,4})==1);auto legacy=r.encode();
 CHECK((legacy==std::vector<uint32_t>{1,128,2,1,1,1,0,2,0,4,8}));
 CHECK(Registry::decode(legacy,128).encode()==legacy&&legacy.size()==r.encoded_words());
 CHECK(!r.create(1,{10,9},{},{8,9})&&!r.create(1,{9},{},{15})&&!r.create(1,{9,10},{},{8})&&r.encode()==legacy);
 CHECK(r.create(2,{9,10},{1},{8,14})==2);auto typed=r.encode();CHECK(typed[0]==2&&typed.size()==r.encoded_words());
 auto q=Registry::decode(typed,128);CHECK(q.encode()==typed&&q.find(1)->recipe_at(0)==7&&q.find(2)->recipe_at(0)==8&&q.find(2)->recipe_at(1)==14);
 for(size_t i=0;i<typed.size();++i){auto bad=typed;bad.resize(i);CHECK(stage581_reject_registry(bad));}
 auto bad=typed;bad.back()=15;CHECK(stage581_reject_registry(bad));bad=typed;bad[bad.size()-1]=7;bad[bad.size()-2]=7;CHECK(stage581_reject_registry(bad));
 bad=typed;bad[0]=1;CHECK(stage581_reject_registry(bad));bad=typed;bad.push_back(7);CHECK(stage581_reject_registry(bad));
 CHECK(q.cancel(2)&&Registry::decode(q.encode(),128).find(2)->recipe_at(1)==14);
 Registry all(128);CHECK(all.create(7,{20,21,22,23,24,25,26,27},{},{7,8,9,10,11,12,13,14})==1);
 CHECK(all.activate(1)&&all.complete(1));auto frozen=all.encode();auto restored=Registry::decode(frozen,128);
 CHECK(restored.encode()==frozen&&frozen.size()==all.encoded_words());
 for(size_t i=0;i<8;++i){CHECK(restored.find(1)->recipe_at(i)==i+7);bad=frozen;bad[bad.size()-8+i]=6;CHECK(stage581_reject_registry(bad));}
 std::cout<<"PASS Stage581 codec v1_exact=PASS v2_roundtrip=PASS recipe_bounds=PASS terminal_recipe=PASS all_recipes=8 truncations="<<typed.size()<<"\n";return 0;
}
