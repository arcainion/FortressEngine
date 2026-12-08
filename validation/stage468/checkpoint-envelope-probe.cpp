// Scoped component microbenchmark using actual bytes from the frozen public API.
// No claim of inclusive engine profiling: each identified envelope is hashed and
// copied separately, outside df_save. The checksum matches src/engine.cpp.
#define main previous_phase_probe_main
#include "../stage467/checkpoint-phase-probe.cpp"
#undef main
#include <cstring>
#include <iomanip>
static uint32_t word(const uint8_t* p){return uint32_t(p[0])|(uint32_t(p[1])<<8)|(uint32_t(p[2])<<16)|(uint32_t(p[3])<<24);}
static uint32_t fnv(const uint8_t* p,size_t n){uint32_t h=2166136261u;for(size_t i=0;i<n;++i)h=(h^p[i])*16777619u;return h;}
static double ms(Clock::time_point a){return std::chrono::duration<double,std::milli>(Clock::now()-a).count();}
int main(int argc,char** argv){
 CHECK(argc==2);int side=std::atoi(argv[1]);CHECK(side==64||side==128||side==256);DFConfig c{side,side,side/4,side==256?1000:side==128?100:25,42};
 World w(df_create(&c),df_destroy);CHECK(w&&thermal_modes(w.get()));uint32_t n=0;CHECK(!df_save_size(w.get(),&n)&&n>=16);std::vector<uint8_t> b(n),copy(n);auto t=Clock::now();CHECK(!df_save(w.get(),b.data(),n));double save=ms(t);w.reset();
 std::cout<<std::fixed<<std::setprecision(3)<<"cells="<<size_t(c.width)*c.height*c.levels<<" bytes="<<n<<" save_ms="<<save<<"\nversion,offset,bytes,checksum_ms,copy_ms\n";
 size_t lo=0,hi=b.size(),layers=0;uint64_t traffic=0;double hashTime=0,copyTime=0;
 while(hi-lo>=16){CHECK(word(b.data()+lo)==0x46534644);t=Clock::now();auto hash=fnv(b.data()+lo,hi-lo-4);double hms=ms(t);CHECK(hash==word(b.data()+hi-4));t=Clock::now();std::memcpy(copy.data()+lo,b.data()+lo,hi-lo);double cms=ms(t);CHECK(!std::memcmp(copy.data()+lo,b.data()+lo,hi-lo));++layers;traffic+=hi-lo;hashTime+=hms;copyTime+=cms;auto version=word(b.data()+lo+4);std::cout<<version<<','<<lo<<','<<hi-lo<<','<<hms<<','<<cms<<std::endl;
  // Recognize only suffix-nested envelopes with a lower version and a valid checksum.
  // A format using trailing fields may end this walk; never infer missing layers.
  size_t child=hi;for(size_t i=lo+8;i+16<=hi-4;i+=4){if(word(b.data()+i)!=0x46534644)continue;auto v=word(b.data()+i+4);if(v==0||v>=version)continue;if(fnv(b.data()+i,hi-i-8)==word(b.data()+hi-8)){child=i;break;}}
  if(child==hi)break;lo=child;hi-=4;
 }
 CHECK(layers>1);std::cout<<"verified_suffix_layers="<<layers<<" layer_bytes="<<traffic<<" checksum_ms="<<hashTime<<" copy_ms="<<copyTime<<" save_ms="<<save<<"\nPASS scoped envelope component probe\n";return 0;
}
