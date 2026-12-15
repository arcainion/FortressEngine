#pragma once
#include <cstddef>
#include <cstdint>
#include <map>
#include <stdexcept>
#include <vector>

namespace fortress {
// Intent-only registry. The physical integration must validate project
// eligibility, geometry, reservations and successful release before changing
// a lease. No worker, kit, tile or world mutation occurs here.
class SharedStagingRequests {
public:
 enum class State : uint32_t { queued=0, leased=1, completed=2, cancelled=3 };
 struct Request {
  uint32_t id,project,target,stage,recipe,priority;
  State state;
 };
 static constexpr uint32_t record_limit=4096, project_limit=256;
 explicit SharedStagingRequests(uint32_t tiles):tiles_(tiles){
  if(!tiles)throw std::invalid_argument("staging tile count");
 }
 uint32_t next_id()const noexcept{return next_;}
 const auto& records()const noexcept{return records_;}
 const Request* find(uint32_t id)const noexcept{
  auto i=records_.find(id);return i==records_.end()?nullptr:&i->second;
 }
 static bool live(State s)noexcept{return s==State::queued||s==State::leased;}
 uint32_t target_owner(uint32_t target)const noexcept{
  for(const auto& e:records_)if(live(e.second.state)&&e.second.target==target)return e.first;
  return 0;
 }
 uint32_t lease(uint32_t stage)const noexcept{
  for(const auto& e:records_)if(e.second.state==State::leased&&e.second.stage==stage)return e.first;
  return 0;
 }
 // Highest priority, then oldest ID. Existing leases are non-preemptive.
 uint32_t next_ready(uint32_t stage)const noexcept{
  if(stage>=tiles_||lease(stage))return 0;
  const Request* best=nullptr;
  for(const auto& e:records_){
   const auto& q=e.second;
   if(q.state==State::queued&&q.stage==stage&&(!best||q.priority>best->priority))best=&q;
  }
  return best?best->id:0;
 }
 // Shared stage-stage overlap is legal; target-target and either cross-role
 // overlap are forbidden while a request is live. Historical records do not
 // reserve tiles. Zero denotes semantic rejection, never a consumed ID.
 uint32_t enqueue(uint32_t project,uint32_t target,uint32_t stage,uint32_t recipe,uint32_t priority){
  if(records_.size()>=record_limit||!fields_valid(project,target,stage,recipe,priority)||conflict(target,stage))return 0;
  const uint32_t id=next_;
  if(!records_.emplace(id,Request{id,project,target,stage,recipe,priority,State::queued}).second)return 0;
  ++next_;return id;
 }
 bool acquire(uint32_t id)noexcept{
  auto i=records_.find(id);
  if(i==records_.end()||i->second.state!=State::queued||next_ready(i->second.stage)!=id)return false;
  i->second.state=State::leased;return true;
 }
 // World callers may exclude dependency-blocked requests from arbitration.
 // The predicate is an observation only; default standalone policy remains.
 template<class Eligible> uint32_t next_eligible(uint32_t stage,Eligible eligible)const noexcept{
  if(stage>=tiles_||lease(stage))return 0;
  const Request* best=nullptr;
  for(const auto& e:records_){const auto& q=e.second;
   if(q.state==State::queued&&q.stage==stage&&eligible(q)&&(!best||q.priority>best->priority))best=&q;
  }
  return best?best->id:0;
 }
 template<class Eligible> bool acquire_eligible(uint32_t id,Eligible eligible)noexcept{
  auto i=records_.find(id);
  if(i==records_.end()||i->second.state!=State::queued||next_eligible(i->second.stage,eligible)!=id)return false;
  i->second.state=State::leased;return true;
 }
 // Queued cancellation cannot release an active physical lease.
 bool cancel(uint32_t id)noexcept{
  auto i=records_.find(id);if(i==records_.end()||i->second.state!=State::queued)return false;
  i->second.state=State::cancelled;return true;
 }
 // Caller must have physically completed/abandoned and released the site.
 // No automatic handover: successor must pass a separate acquire operation.
 bool release(uint32_t id,State terminal)noexcept{
  if(terminal!=State::completed&&terminal!=State::cancelled)return false;
  auto i=records_.find(id);if(i==records_.end()||i->second.state!=State::leased)return false;
  i->second.state=terminal;return true;
 }
 std::size_t encoded_words()const noexcept{return 4+7*records_.size();}
 // Canonical version 1 word payload; no world envelope integration yet.
 std::vector<uint32_t> encode()const{
  std::vector<uint32_t> out;
  out.reserve(encoded_words());
  out.insert(out.end(),{1,tiles_,next_,uint32_t(records_.size())});
  for(const auto& e:records_){
   const auto& q=e.second;
   out.insert(out.end(),{q.id,q.project,q.target,q.stage,q.recipe,q.priority,uint32_t(q.state)});
  }
  return out;
 }
 static SharedStagingRequests decode(const std::vector<uint32_t>& words,uint32_t expected_tiles){
  if(!expected_tiles||words.size()<4||words[0]!=1||words[1]!=expected_tiles||
     words[3]>record_limit||words[2]!=words[3]+1||words.size()!=4+std::size_t(words[3])*7)
   throw std::invalid_argument("staging header");
  SharedStagingRequests out(expected_tiles);
  for(uint32_t id=1;id<=words[3];++id){
   const std::size_t i=4+std::size_t(id-1)*7;
   Request q{words[i],words[i+1],words[i+2],words[i+3],words[i+4],words[i+5],State(words[i+6])};
   if(q.id!=id||words[i+6]>3||!out.fields_valid(q.project,q.target,q.stage,q.recipe,q.priority)||
      (live(q.state)&&out.conflict(q.target,q.stage))||(q.state==State::leased&&out.lease(q.stage)))
    throw std::invalid_argument("staging record");
   out.records_.emplace(id,q);
  }
  out.next_=words[2];return out;
 }
private:
 bool fields_valid(uint32_t project,uint32_t target,uint32_t stage,uint32_t recipe,uint32_t priority)const noexcept{
  return project&&project<=project_limit&&target<tiles_&&stage<tiles_&&target!=stage&&recipe>=7&&recipe<=14&&priority<=255;
 }
 bool conflict(uint32_t target,uint32_t stage)const noexcept{
  for(const auto& e:records_){
   const auto& q=e.second;
   if(live(q.state)&&(q.target==target||q.target==stage||q.stage==target))return true;
  }
  return false;
 }
 uint32_t tiles_,next_=1;
 std::map<uint32_t,Request> records_;
};
}
