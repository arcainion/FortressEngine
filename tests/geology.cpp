#include "fortress.h"
#include <vector>
#include <queue>
#include <memory>
#include <set>
#include <cstring>
#include <iostream>
#include <chrono>
#include <random>
#define CHECK(x) do{if(!(x)){std::cerr<<#x<<" line "<<__LINE__<<'\n';return 1;}}while(0)
using World=std::unique_ptr<DFWorld,decltype(&df_destroy)>;
std::vector<uint8_t> save(DFWorld* w){uint32_t n=0;if(df_save_size(w,&n))return {};std::vector<uint8_t> b(n);if(df_save(w,b.data(),n))return {};return b;}
void put(std::vector<uint8_t>& b,size_t at,uint32_t v){for(int i=0;i<4;++i)b[at+i]=uint8_t(v>>(8*i));}
void checksum(std::vector<uint8_t>& b){uint32_t h=2166136261u;for(size_t i=0;i<b.size()-4;++i)h=(h^b[i])*16777619u;put(b,b.size()-4,h);}
int main(){std::set<uint32_t> hashes;std::mt19937 rng(938);int comparisons=0;
 for(uint32_t seed=42;seed<52;++seed){DFConfig c{65,49,24,100,seed};int n=c.width*c.height*c.levels,area=c.width*c.height,base=c.levels/2,cx=c.width/2,cy=c.height/2;
  auto idx=[&](int x,int y,int z){return z*area+y*c.width+x;};World w(df_create_profile(&c,1),df_destroy),same(df_create_profile(&c,1),df_destroy);CHECK(w&&same);uint32_t profile=0;CHECK(!df_get_generation_profile(w.get(),&profile)&&profile==1);auto b=save(w.get());CHECK(!b.empty()&&b==save(same.get()));World restored(df_load(b.data(),uint32_t(b.size())),df_destroy);CHECK(restored&&save(restored.get())==b);CHECK(!df_get_generation_profile(restored.get(),&profile)&&profile==1);
  std::vector<DFTile> t(n);for(int z=0;z<c.levels;++z)CHECK(df_copy_layer(w.get(),z,t.data()+z*area,area)==area);uint32_t hash=2166136261u;for(auto& a:t)for(size_t k=0;k<sizeof(a);++k)hash=(hash^reinterpret_cast<unsigned char*>(&a)[k])*16777619u;CHECK(hashes.insert(hash).second);
  int iron=0,coal=0,cavern=0;std::set<int> elevations,hardness;for(int y=0;y<c.height;++y)for(int x=0;x<c.width;++x){int top=-1;for(int z=0;z<c.levels;++z){auto a=t[idx(x,y,z)];CHECK(a.material>=0&&a.material<=2&&a.water==0);CHECK((a.material==0)==(a.hardness==0));CHECK(!a.ore||a.material==1);CHECK(!a.stairs||a.material==0);if(a.material)top=z;if(a.material==1)hardness.insert(a.hardness);iron+=a.ore==1;coal+=a.ore==2;}elevations.insert(top);for(int z=1;z<top-1;++z)if(t[idx(x,y,z)].material==0&&!t[idx(x,y,z)].stairs)++cavern;}
  CHECK(iron>0&&coal>0&&cavern>0&&elevations.size()>1&&hardness.size()>=2);
  std::vector<DFDwarf> dwarves(c.dwarves);CHECK(df_copy_dwarves(w.get(),dwarves.data(),c.dwarves)==c.dwarves);for(auto& d:dwarves){CHECK(d.z==base&&t[idx(d.x,d.y,d.z)].material==0);CHECK(df_connected(w.get(),d.x,d.y,d.z,cx,cy,base-3)==1);}
  CHECK(t[idx(cx+1,cy,base-2)].ore==2&&t[idx(cx+1,cy,base-3)].ore==1);
  std::vector<int> label(n,-1);int components=0;for(int i=0;i<n;++i)if(!t[i].material&&label[i]<0){std::queue<int> q;q.push(i);label[i]=components;while(!q.empty()){int v=q.front();q.pop();int x=v%c.width,y=v/c.width%c.height,z=v/area;int ns[]={x?v-1:-1,x<c.width-1?v+1:-1,y?v-c.width:-1,y<c.height-1?v+c.width:-1,z?v-area:-1,z<c.levels-1?v+area:-1};for(int k=0;k<6;++k){int u=ns[k];if(u>=0&&!t[u].material&&label[u]<0&&(k<4||(t[v].stairs&&t[u].stairs))){label[u]=components;q.push(u);}}}++components;}
  DFNavStats stats{};CHECK(!df_get_nav_stats(w.get(),&stats)&&stats.components==uint32_t(components));for(int k=0;k<200;++k){int u=rng()%n,v=rng()%n;CHECK(df_connected(w.get(),u%c.width,u/c.width%c.height,u/area,v%c.width,v/c.width%c.height,v/area)==(label[u]>=0&&label[u]==label[v]));++comparisons;}
  if(seed==42){auto invalid=b;put(invalid,8,99);checksum(invalid);CHECK(!df_load(invalid.data(),uint32_t(invalid.size())));invalid=b;put(invalid,12,0);checksum(invalid);CHECK(!df_load(invalid.data(),uint32_t(invalid.size())));
   CHECK(!df_journal_begin(w.get()));CHECK(!df_designate_stockpile(w.get(),cx-2,cy,base));CHECK(!df_designate_mine(w.get(),cx+1,cy,base-2));CHECK(!df_designate_mine(w.get(),cx+1,cy,base-3));CHECK(!df_step(w.get(),500));int count=df_copy_items(w.get(),nullptr,0);CHECK(count==2);std::vector<DFItem> items(count);CHECK(df_copy_items(w.get(),items.data(),count)==count);std::set<int> types;for(auto& a:items)types.insert(a.type);CHECK(types==std::set<int>({2,5}));auto end=save(w.get());CHECK(!end.empty());World again(df_load(end.data(),uint32_t(end.size())),df_destroy);CHECK(again&&save(again.get())==end);std::vector<DFCommand> commands(df_journal_count(w.get()));CHECK(df_journal_copy(w.get(),commands.data(),int(commands.size()))==int(commands.size()));World replay(df_replay(b.data(),uint32_t(b.size()),commands.data(),int(commands.size()),500),df_destroy);CHECK(replay&&save(replay.get())==end);CHECK(!df_step(w.get(),100)&&!df_step(again.get(),100)&&save(w.get())==save(again.get()));}
  std::cout<<"seed="<<seed<<" iron="<<iron<<" coal="<<coal<<" cavern_tiles="<<cavern<<" elevations="<<elevations.size()<<" components="<<components<<'\n';
 }
 DFConfig small{16,16,8,1000,0};World minimum(df_create_profile(&small,1),df_destroy);CHECK(minimum);auto b=save(minimum.get());World restored(df_load(b.data(),uint32_t(b.size())),df_destroy);CHECK(restored&&save(restored.get())==b);CHECK(!df_create_profile(&small,2));small.width=15;CHECK(!df_create_profile(&small,1));World legacy(df_create(&small),df_destroy),legacyProfile(df_create_profile(&small,0),df_destroy);CHECK(legacy&&legacyProfile&&save(legacy.get())==save(legacyProfile.get()));
 DFConfig large{256,256,64,1000,42};auto start=std::chrono::steady_clock::now();World maximum(df_create_profile(&large,1),df_destroy);CHECK(maximum);auto elapsed=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();CHECK(df_connected(maximum.get(),64,64,32,128,128,29)==1);std::cout<<"maximum_tiles="<<256*256*64<<" generation_and_connectivity_ms="<<elapsed<<'\n';
 std::cout<<"10 distinct deterministic seeds, 1000 spawn checks, "<<comparisons<<" flood-fill comparisons, physical ore/coal extraction, profile persistence and replay passed\n";
}
