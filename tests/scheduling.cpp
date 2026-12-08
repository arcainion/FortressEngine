#include "fortress.h"
#include <vector>
#include <set>
#include <iostream>
#define CHECK(x) do{if(!(x)){std::cerr<<#x<<" line "<<__LINE__<<'\n';return 1;}}while(0)
std::vector<uint8_t> save(DFWorld* w){uint32_t n;if(df_save_size(w,&n))return {};std::vector<uint8_t>b(n);if(df_save(w,b.data(),n))return {};return b;}
int main(){DFConfig c{64,64,16,100,42};auto w=df_create(&c);CHECK(w);for(int y=0;y<64;++y)CHECK(!df_designate_mine(w,63,y,8));CHECK(df_copy_jobs(w,nullptr,0)==64);DFJob dummy;CHECK(df_copy_jobs(w,&dummy,1)==-1);int assigned=0;for(int t=0;t<20;++t){CHECK(!df_step(w,1));DFWorkStats s{};CHECK(!df_get_work_stats(w,&s)&&s.expansions<=20000);int n=df_copy_jobs(w,nullptr,0);std::vector<DFJob> jobs(n);CHECK(df_copy_jobs(w,jobs.data(),n)==n);std::set<int> workers;for(auto j:jobs)if(j.worker){CHECK(workers.insert(j.worker).second);CHECK(j.progress>=0&&j.progress<j.total);}assigned=int(workers.size());}CHECK(assigned>0);auto b=save(w);auto r=df_load(b.data(),b.size());CHECK(r);CHECK(!df_step(w,100));for(int i=0;i<100;++i)CHECK(!df_step(r,1));CHECK(save(w)==save(r));CHECK(df_copy_jobs(w,nullptr,0)<64);df_destroy(w);df_destroy(r);std::cout<<"Reservation uniqueness, navigation budget, save continuation and mining passed\n";}
