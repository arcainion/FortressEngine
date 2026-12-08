#include "fortress.h"
#include <chrono>
#include <iostream>
#include <algorithm>
#include <vector>
int main(){DFConfig c{128,128,32,0,42};auto w=df_create(&c);if(!w)return 1;std::vector<double> times;for(int i=0;i<100;++i){auto start=std::chrono::steady_clock::now();if(df_place_wall(w,32+i%10,32+i/10,16)||df_connected(w,0,0,16,100,100,16)!=1)return 2;times.push_back(std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count());}double sum=0;for(auto v:times)sum+=v;std::sort(times.begin(),times.end());std::cout<<"mean_ms="<<sum/100<<" p95_ms="<<times[94]<<" max_ms="<<times.back()<<'\n';df_destroy(w);}
