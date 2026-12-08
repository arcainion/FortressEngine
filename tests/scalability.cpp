#include "fortress.h"
#include <chrono>
#include <algorithm>
#include <vector>
#include <iostream>
int main(){for(int n:{100,500,1000}){DFConfig c{128,128,32,n,42};auto w=df_create(&c);if(!w)return 1;for(int y=0;y<128;++y)if(df_designate_mine(w,127,y,16))return 2;std::vector<double> times;uint64_t expansions=0;for(int i=0;i<100;++i){auto a=std::chrono::steady_clock::now();if(df_step(w,1))return 3;times.push_back(std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-a).count());DFWorkStats s{};df_get_work_stats(w,&s);expansions+=s.expansions;}std::sort(times.begin(),times.end());double sum=0;for(auto v:times)sum+=v;std::cout<<n<<" dwarves, mean="<<sum/100<<" ms, p95="<<times[94]<<" ms, max="<<times.back()<<" ms, expansions="<<expansions<<", jobs remaining="<<df_copy_jobs(w,nullptr,0)<<'\n';df_destroy(w);}}
