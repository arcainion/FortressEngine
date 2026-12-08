#include "fortress.h"
#include <vector>
#include <set>
#include <algorithm>
#include <chrono>
#include <iostream>
#include <cstdint>
static void put(std::vector<uint8_t>& b,size_t i,uint32_t v){for(int k=0;k<4;++k)b[i+k]=uint8_t(v>>(8*k));}
int main(){DFConfig c{128,128,8,1000,42};auto w=df_create(&c);if(!w)return 1;uint32_t n;if(df_save_size(w,&n))return 2;std::vector<uint8_t>b(n);if(df_save(w,b.data(),n))return 3;df_destroy(w);std::vector<std::pair<int,int>> jobs;
// Pillars start beyond the initial dwarf spawn rows; every pillar has a reachable face.
for(int y=10;y<127&&jobs.size()<1000;y+=3)for(int x=1;x<127&&jobs.size()<1000;x+=3){size_t i=76+28*(4*128*128+y*128+x);put(b,i,1);put(b,i+4,5);jobs.emplace_back(x,y);}
uint32_t h=2166136261u;for(size_t i=0;i<b.size()-4;++i)h=(h^b[i])*16777619u;put(b,b.size()-4,h);w=df_load(b.data(),n);if(!w)return 4;for(auto j:jobs){if(df_connected(w,0,0,4,j.first-1,j.second,4)!=1||df_designate_mine(w,j.first,j.second,4))return 5;}
std::vector<double> times;uint64_t pops=0;int firstDone=-1;for(int t=1;t<=10000;++t){auto a=std::chrono::steady_clock::now();if(df_step(w,1))return 6;times.push_back(std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-a).count());DFWorkStats s{};if(df_get_work_stats(w,&s)||s.expansions>20000)return 7;pops+=s.expansions;int left=df_copy_jobs(w,nullptr,0);if(left<0)return 8;if(!left&&firstDone<0)firstDone=t;if(t%100==0){std::vector<DFJob> list(left);if(df_copy_jobs(w,list.data(),left)!=left)return 9;std::set<int> workers;for(auto j:list)if(j.worker&&!workers.insert(j.worker).second)return 10;}}
double activeSum=0,activeMax=0;int activeN=firstDone>0?firstDone:int(times.size());for(int i=0;i<activeN;++i){activeSum+=times[i];activeMax=std::max(activeMax,times[i]);}std::sort(times.begin(),times.end());double sum=0;for(double x:times)sum+=x;std::cout<<"1000 dwarves, 1000 reachable mining jobs, 10000 ticks, mean="<<sum/times.size()<<" ms, p95="<<times[9499]<<" ms, max="<<times.back()<<" ms, expansions="<<pops<<", jobs remaining="<<df_copy_jobs(w,nullptr,0)<<", all jobs completed at tick="<<firstDone<<", active mean="<<activeSum/activeN<<" ms, active max="<<activeMax<<" ms\n";df_destroy(w);return 0;}
