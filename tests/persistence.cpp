#include "fortress.h"
#include <vector>
#include <cstring>
#include <iostream>
#define CHECK(x) do{if(!(x)){std::cerr<<#x<<" line "<<__LINE__<<'\n';return 1;}}while(0)
std::vector<uint8_t> save(DFWorld* w){uint32_t n=0;if(df_save_size(w,&n))return {};std::vector<uint8_t> b(n);if(df_save(w,b.data(),n))return {};return b;}
int main(){DFConfig c{19,17,19,4,42};auto a=df_create(&c);CHECK(a);CHECK(df_feature_version()>=2);CHECK(df_designate_mine(a,18,0,9)==0);CHECK(df_queue_production(a,0,2)==0);CHECK(df_step(a,27)==0);auto bytes=save(a);CHECK(!bytes.empty());auto b=df_load(bytes.data(),bytes.size());CHECK(b);CHECK(save(b)==bytes);CHECK(!df_load(bytes.data(),bytes.size()-1));auto bad=bytes;bad[100]^=1;CHECK(!df_load(bad.data(),bad.size()));CHECK(df_save(a,bad.data(),1)==-1);
std::vector<DFTile> chunk(4096);for(int cz=0;cz<2;++cz)for(int cy=0;cy<2;++cy)for(int cx=0;cx<2;++cx){CHECK(df_copy_chunk(a,cx,cy,cz,chunk.data(),4096)==4096);for(int z=0;z<16;++z)for(int y=0;y<16;++y)for(int x=0;x<16;++x){DFTile t{};int gx=cx*16+x,gy=cy*16+y,gz=cz*16+z;if(gx<c.width&&gy<c.height&&gz<c.levels)CHECK(df_get_tile(a,gx,gy,gz,&t)==0);CHECK(!memcmp(&t,&chunk[(z*16+y)*16+x],sizeof t));}}
CHECK(df_copy_chunk(a,2,0,0,chunk.data(),4096)==-1);CHECK(df_copy_chunk(a,0,0,0,chunk.data(),4095)==-1);
for(auto w:{a,b}){CHECK(df_designate_mine(w,18,1,9)==0);CHECK(df_queue_production(w,2,2)==0);}CHECK(df_step(a,500)==0);for(int i=0;i<500;++i)CHECK(df_step(b,1)==0);CHECK(save(a)==save(b));df_destroy(a);df_destroy(b);std::cout<<"Canonical save, resumed replay, malformed input, chunk parity and edge padding passed\n";}
