#pragma once
#include <algorithm>
#include <cstdint>
#include <map>
#include <set>
#include <vector>
#include <stdexcept>
namespace fortress {
struct RescueReservation { uint32_t victim, worker, tile, progress; };
// Ordered by excavation tile; worker and victim identities are unique.
class RescueReservations {
 std::map<uint32_t,RescueReservation> jobs_;
public:
 bool reserve(RescueReservation r) {
  if(!r.victim || !r.worker || r.victim==r.worker || jobs_.count(r.tile)) return false;
  for(const auto& p:jobs_) if(p.second.worker==r.worker || p.second.victim==r.victim || p.second.worker==r.victim || p.second.victim==r.worker) return false;
  return jobs_.emplace(r.tile,r).second;
 }
 bool cancel(uint32_t tile){return jobs_.erase(tile)!=0;}
 size_t size() const {return jobs_.size();}
 const auto& jobs() const{return jobs_;}
 bool advance(uint32_t tile,uint32_t required){auto i=jobs_.find(tile); if(i==jobs_.end()||!required) return false; if(i->second.progress<required) ++i->second.progress; return i->second.progress==required;}
 std::vector<uint32_t> encode() const {std::vector<uint32_t> v{1,uint32_t(size())};for(auto& p:jobs_){auto r=p.second;v.insert(v.end(),{r.victim,r.worker,r.tile,r.progress});}return v;}
 template<class Valid> static RescueReservations decode(const std::vector<uint32_t>& v,Valid valid){if(v.size()<2||v[0]!=1||uint64_t(v[1])*4+2!=v.size())throw std::invalid_argument("rescue length");RescueReservations q;for(size_t i=2;i<v.size();i+=4){RescueReservation r{v[i],v[i+1],v[i+2],v[i+3]};if((i>2&&v[i+2]<=v[i-2])||!valid(r)||!q.reserve(r))throw std::invalid_argument("rescue reservation");}return q;}
};
}
