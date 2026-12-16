#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <memory>
#include <new>
#include <algorithm>
#include <exception>
#if defined(_MSC_VER)
#define NOINLINE __declspec(noinline)
#else
#define NOINLINE __attribute__((noinline))
#endif
static volatile long remaining=-1;
static volatile int sink=0;
static const char* phase="setup";
void* operator new(std::size_t n){if(remaining==0)throw std::bad_alloc();if(remaining>0)--remaining;if(auto p=std::malloc(n?n:1))return p;throw std::bad_alloc();}
void operator delete(void* p)noexcept{std::free(p);}
void operator delete(void* p,std::size_t)noexcept{std::free(p);}
void* operator new[](std::size_t n){return ::operator new(n);}
void operator delete[](void* p)noexcept{::operator delete(p);}
void operator delete[](void* p,std::size_t n)noexcept{::operator delete(p,n);}
struct Frontier{
 std::unique_ptr<int[]> links;
 explicit Frontier(std::size_t n):links(new int[n]){std::fill_n(links.get(),n,-2);}
};
struct World{
 std::size_t n;
 NOINLINE bool ground(int x)const{Frontier f(n);f.links[0]=x;sink=f.links[0];return sink==x;}
 NOINLINE bool infrastructure(int x,int recipe)const{auto grounded=[&](int b){return b>=0&&ground(b);};auto anchor=[&](int b,int r){return r==13?grounded(b-1)&&grounded(b+1):grounded(b);};return anchor(x,recipe);}
};
static NOINLINE int preflight(const World& w,int x,int recipe,bool global){if(x<0)return -1;if(recipe>=11){if(global){if(!w.infrastructure(x,recipe))return -2;}else return -2;}return 0;}
static NOINLINE int protected_preflight(const World& w,int x,int recipe)noexcept{try{return preflight(w,x,recipe,true);}catch(...){return -3;}}
int main(int argc,char** argv){
 std::set_terminate([](){std::fprintf(stderr,"CONTROL_TERMINATE phase=%s remaining=%ld\n",phase,long(remaining));std::abort();});
 if(argc!=2)return 2;
 phase=argv[1];World w{4096};if(preflight(w,4,11,true)!=0)return 3;
 bool caught=false;int result=99;remaining=0;
 try{if(!std::strcmp(phase,"direct"))result=w.infrastructure(4,11)?0:-2;else if(!std::strcmp(phase,"preflight"))result=preflight(w,4,11,true);else if(!std::strcmp(phase,"status"))result=protected_preflight(w,4,11);else return 2;}catch(const std::bad_alloc&){caught=true;}
 remaining=-1;
 if((!std::strcmp(phase,"status")?(!caught&&result==-3):caught)&&preflight(w,4,11,true)==0){std::printf("PASS exception_control %s\n",phase);return 0;}return 1;
}
