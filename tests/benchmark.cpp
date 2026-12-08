#include "fortress.h"
#include <chrono>
#include <iostream>
int main(){for(int n:{32,64,128}){DFConfig c{n,n,32,8,42};auto w=df_create(&c);if(!w)return 1;for(int y=0;y<4;y++)if(df_designate_mine(w,n-1,y,16))return 2;auto start=std::chrono::steady_clock::now();if(df_step(w,20))return 3;double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();std::cout<<n<<"x"<<n<<"x32, 8 dwarves, 20 ticks: "<<ms<<" ms\n";df_destroy(w);}}
