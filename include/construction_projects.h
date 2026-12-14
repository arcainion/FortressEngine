#pragma once
#include <algorithm>
#include <cstdint>
#include <map>
#include <set>
#include <stdexcept>
#include <utility>
#include <vector>

namespace fortress {
// Project intent only. Physical kits, workers, worksite progress and completion
// evidence remain with the engine. Integration must validate physical changes.
class ConstructionProjects {
public:
 enum class State : uint32_t { draft=0, active=1, completed=2, cancelled=3 };
 struct Project {
  uint32_t id, priority;
  State state;
  std::vector<uint32_t> targets, dependencies, recipes; // empty means all recipe7
  uint32_t recipe_at(size_t i)const noexcept{return recipes.empty()?7u:recipes[i];}
 };
 static constexpr uint32_t record_limit=256, member_limit=256, dependency_limit=64, total_member_limit=4096;
 explicit ConstructionProjects(uint32_t tiles):tiles_(tiles){if(!tiles)throw std::invalid_argument("project tile count");}
 uint32_t next_id()const noexcept{return next_;}
 const auto& records()const noexcept{return records_;}
 const Project* find(uint32_t id)const noexcept{auto i=records_.find(id);return i==records_.end()?nullptr:&i->second;}
 static bool owns(State s)noexcept{return s==State::draft||s==State::active;}
 uint32_t owner(uint32_t tile)const noexcept{
  for(const auto& e:records_)if(owns(e.second.state)&&std::binary_search(e.second.targets.begin(),e.second.targets.end(),tile))return e.first;
  return 0;
 }
 bool ready(uint32_t id)const noexcept{
  auto p=find(id);if(!p||p->state!=State::draft)return false;
  for(auto d:p->dependencies){auto q=find(d);if(!q||q->state!=State::completed)return false;}
  return true;
 }
 uint32_t next_ready()const noexcept{
  const Project* best=nullptr;
  for(const auto& e:records_)if(ready(e.first)&&(!best||e.second.priority>best->priority))best=&e.second;
  return best?best->id:0; // ordered IDs break priority ties
 }
 // Zero denotes semantic rejection; allocation exceptions leave the registry unchanged.
 uint32_t create(uint32_t priority,std::vector<uint32_t> targets,std::vector<uint32_t> deps={},std::vector<uint32_t> recipes={}){
  if(priority>255||records_.size()>=record_limit||targets.empty()||targets.size()>member_limit||deps.size()>dependency_limit)return 0;
  // Typed callers provide canonical target order to preserve recipe association.
  if(recipes.empty())std::sort(targets.begin(),targets.end());
  else {
   if(recipes.size()!=targets.size()||!ordered(targets)||std::any_of(recipes.begin(),recipes.end(),[](uint32_t r){return r<7||r>14;}))return 0;
   if(std::all_of(recipes.begin(),recipes.end(),[](uint32_t r){return r==7;}))recipes.clear();
  }
  std::sort(deps.begin(),deps.end());
  if(!ordered(targets)||!ordered(deps)||targets.back()>=tiles_)return 0;
  size_t total=targets.size();for(const auto& e:records_)total+=e.second.targets.size();if(total>total_member_limit)return 0;
  for(auto t:targets)if(owner(t))return 0;
  for(auto d:deps){auto q=find(d);if(!q||q->state==State::cancelled)return 0;}
  const auto id=next_;
  if(!records_.emplace(id,Project{id,priority,State::draft,std::move(targets),std::move(deps),std::move(recipes)}).second)return 0;
  ++next_;return id;
 }
 bool activate(uint32_t id)noexcept{if(!ready(id))return false;records_.find(id)->second.state=State::active;return true;}
 // Caller must first establish actual physical completion/cancellation.
 bool complete(uint32_t id)noexcept{auto i=records_.find(id);if(i==records_.end()||i->second.state!=State::active)return false;i->second.state=State::completed;return true;}
 bool cancel(uint32_t id)noexcept{auto i=records_.find(id);if(i==records_.end()||!owns(i->second.state))return false;i->second.state=State::cancelled;return true;}
 bool typed()const noexcept{for(const auto& e:records_)if(!e.second.recipes.empty())return true;return false;}
 size_t encoded_words()const noexcept{size_t n=4;const bool t=typed();for(const auto& e:records_)n+=5+e.second.targets.size()*(t?2:1)+e.second.dependencies.size();return n;}
 // Canonical versioned word payload.
 std::vector<uint32_t> encode()const{
  const bool t=typed();std::vector<uint32_t> out{t?2u:1u,tiles_,next_,uint32_t(records_.size())};
  for(const auto& e:records_){const auto& p=e.second;
   out.insert(out.end(),{p.id,p.priority,uint32_t(p.state),uint32_t(p.targets.size()),uint32_t(p.dependencies.size())});
   out.insert(out.end(),p.targets.begin(),p.targets.end());out.insert(out.end(),p.dependencies.begin(),p.dependencies.end());
   if(t)for(size_t i=0;i<p.targets.size();++i)out.push_back(p.recipe_at(i));
  }return out;
 }
 static ConstructionProjects decode(const std::vector<uint32_t>& words,uint32_t expected_tiles){
  if(words.size()<4||(words[0]!=1&&words[0]!=2)||words[1]!=expected_tiles||!expected_tiles||words[3]>record_limit||words[2]!=words[3]+1)throw std::invalid_argument("project header");
  ConstructionProjects out(expected_tiles);const bool typed=words[0]==2;size_t at=4,total=0;std::set<uint32_t> claimed;
  for(uint32_t id=1;id<=words[3];++id){
   if(words.size()-at<5)throw std::invalid_argument("project record");
   uint32_t key=words[at++],priority=words[at++],state=words[at++],nt=words[at++],nd=words[at++];
   if(key!=id||priority>255||state>3||!nt||nt>member_limit||nd>dependency_limit||uint64_t(nt)*(typed?2:1)+nd>words.size()-at||total+nt>total_member_limit)throw std::invalid_argument("project bounds");
   total+=nt;Project p{id,priority,State(state),{},{},{}};
   p.targets.assign(words.begin()+at,words.begin()+at+nt);at+=nt;
   p.dependencies.assign(words.begin()+at,words.begin()+at+nd);at+=nd;
   if(typed){p.recipes.assign(words.begin()+at,words.begin()+at+nt);at+=nt;
    if(std::any_of(p.recipes.begin(),p.recipes.end(),[](uint32_t r){return r<7||r>14;}))throw std::invalid_argument("project recipe");
    if(std::all_of(p.recipes.begin(),p.recipes.end(),[](uint32_t r){return r==7;}))p.recipes.clear();}
   if(!ordered(p.targets)||!ordered(p.dependencies)||p.targets.back()>=expected_tiles)throw std::invalid_argument("project ordering");
   for(auto d:p.dependencies){auto q=out.find(d);if(!q||d>=id||((p.state==State::active||p.state==State::completed)&&q->state!=State::completed))throw std::invalid_argument("project dependency");}
   if(owns(p.state))for(auto t:p.targets)if(!claimed.insert(t).second)throw std::invalid_argument("project owner");
   out.records_.emplace(id,std::move(p));
  }
  if(at!=words.size()||(typed&&!out.typed()))throw std::invalid_argument("project trailing data");
  out.next_=words[2];return out;
 }
private:
 static bool ordered(const std::vector<uint32_t>& v)noexcept{return std::adjacent_find(v.begin(),v.end(),[](uint32_t a,uint32_t b){return a>=b;})==v.end();}
 uint32_t tiles_,next_=1;
 std::map<uint32_t,Project> records_;
};
}
