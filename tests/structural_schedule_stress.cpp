#include "fortress.h"
#include <algorithm>
#include <chrono>
#include <iostream>
#include <memory>
#include <vector>
int main(){DFConfig c{256,256,64,0,42};std::unique_ptr<DFWorld,decltype(&df_destroy)> w(df_create(&c),df_destroy);if(!w||df_enable_structural(w.get())||df_enable_incremental_structural(w.get()))return 1;std::vector<double> ms;DFStructuralSchedule s{};uint32_t maxops=0;for(int i=0;i<5000;++i){auto t=std::chrono::steady_clock::now();if(df_step(w.get(),1))return 2;ms.push_back(std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t).count());if(df_get_structural_schedule(w.get(),&s)||s.operations>4096)return 3;maxops=std::max(maxops,s.operations);if(!s.stage)break;}DFStructuralStats st{};if(df_get_structural_stats(w.get(),&st)||s.stage||st.unsupported||st.displacements)return 4;std::sort(ms.begin(),ms.end());std::cout<<"tiles=4194304 ticks="<<ms.size()<<" max_operations="<<maxops<<" supported="<<st.supported<<" unsupported="<<st.unsupported<<" displacements="<<st.displacements<<" p95_ms="<<ms[(ms.size()*95+99)/100-1]<<" max_ms="<<ms.back()<<std::endl;return ms[(ms.size()*95+99)/100-1]<25&&ms.back()<100?0:5;}
