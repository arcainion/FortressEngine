#pragma once
#include <cstdint>
#include <vector>
#include <stdexcept>
#include <algorithm>
namespace fortress {
// Isolated dry geological grid. z=0 is the immovable foundation.
struct Rock { int32_t material=0, hardness=0, ore=0; };
inline bool operator==(const Rock& a,const Rock& b){return a.material==b.material&&a.hardness==b.hardness&&a.ore==b.ore;}
class StructuralGrid {
 int w_,h_,z_; std::vector<Rock> cells_;
 static size_t checked(int w,int h,int z){if(w<1||w>256||h<1||h>256||z<1||z>64)throw std::invalid_argument("dimensions");return size_t(w)*h*z;}
 size_t idx(int x,int y,int z)const {if(x<0||x>=w_||y<0||y>=h_||z<0||z>=z_)throw std::out_of_range("cell");return (size_t(z)*h_+y)*w_+x;}
public:
 StructuralGrid(int w,int h,int z):w_(w),h_(h),z_(z),cells_(checked(w,h,z)){}
 const std::vector<Rock>& cells()const{return cells_;}
 void set(int x,int y,int z,Rock r){if(r.material<0||r.material>2||r.hardness<0||r.ore<0||(!r.material&&(r.hardness||r.ore)))throw std::invalid_argument("rock");cells_[idx(x,y,z)]=r;}
 const Rock& get(int x,int y,int z)const{return cells_[idx(x,y,z)];}
 std::vector<uint8_t> supported() const {
  const size_t plane=size_t(w_)*h_, n=cells_.size(); std::vector<uint8_t> seen(n); std::vector<size_t> q; q.reserve(n);
  auto visit=[&](size_t i){if(!seen[i]&&cells_[i].material){seen[i]=1;q.push_back(i);}};
  for(size_t i=0;i<plane;++i)visit(i);
  for(size_t k=0;k<q.size();++k){size_t i=q[k],x=i%w_,y=(i/w_)%h_; if(x)visit(i-1);if(x+1<size_t(w_))visit(i+1);if(y)visit(i-w_);if(y+1<size_t(h_))visit(i+w_);if(i>=plane)visit(i-plane);if(i+plane<n)visit(i+plane);}
  return seen;
 }
 // Snapshot support classification, bottom-up deterministic one-level motion.
 // Budget limits moves, not the full support scan. No rigid-body mechanics.
 size_t step(size_t budget){if(!budget)return 0;auto s=supported();size_t plane=size_t(w_)*h_,moved=0;
  for(size_t i=plane;i<cells_.size()&&moved<budget;++i)if(cells_[i].material&&!s[i]&&!cells_[i-plane].material){cells_[i-plane]=cells_[i];cells_[i]=Rock{};++moved;}return moved;}
};
}
