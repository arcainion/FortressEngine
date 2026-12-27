#include <cstdlib>
#include <new>
#include <limits>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif
namespace fault {
 constexpr size_t off=std::numeric_limits<size_t>::max();
 size_t countdown=off,calls=0;
 bool fired=false;
#ifdef _WIN32
 void* frames[48]{};unsigned frame_count=0;
#endif
 void* allocate(size_t n){
  ++calls;if(countdown!=off){if(!countdown){countdown=off;fired=true;
#ifdef _WIN32
 frame_count=CaptureStackBackTrace(0,48,frames,nullptr);
#endif
 throw std::bad_alloc();}--countdown;}
  if(auto p=std::malloc(n?n:1))return p;throw std::bad_alloc();
 }
}
void* operator new(size_t n){return fault::allocate(n);}
void* operator new[](size_t n){return fault::allocate(n);}
void operator delete(void* p)noexcept{std::free(p);}
void operator delete[](void* p)noexcept{std::free(p);}
void operator delete(void* p,size_t)noexcept{std::free(p);}
void operator delete[](void* p,size_t)noexcept{std::free(p);}
void* operator new(size_t n,const std::nothrow_t&)noexcept{try{return fault::allocate(n);}catch(...){return nullptr;}}
void* operator new[](size_t n,const std::nothrow_t&)noexcept{try{return fault::allocate(n);}catch(...){return nullptr;}}
void operator delete(void* p,const std::nothrow_t&)noexcept{std::free(p);}
void operator delete[](void* p,const std::nothrow_t&)noexcept{std::free(p);}
