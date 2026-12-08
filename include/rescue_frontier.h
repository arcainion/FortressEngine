#pragma once
#include <cstdint>
#include <vector>
#include <map>
#include <algorithm>
#include <stdexcept>
namespace fortress {
// Deterministic resumable BFS. Caller must reset on topology or goal changes.
class RescueFrontier {
public:
 enum class Status { pending, found, unreachable };
private:
 int start_; std::vector<int> nodes_; std::map<int,int> parent_;
 size_t head_=0; int goal_=-1;
 mutable std::vector<int> routeCache_;
public:
 explicit RescueFrontier(int start):start_(start),nodes_{start},parent_{{start,start}} {if(start<0)throw std::invalid_argument("start");}
 template<class Neighbors,class Safe,class Goal>
 Status advance(uint32_t& used,uint32_t limit,Neighbors neighbors,Safe safe,Goal goal){
  if(goal_>=0)return Status::found;
  while(head_<nodes_.size()&&used<limit){int a=nodes_[head_++];++used;
   if(goal(a)){goal_=a;return Status::found;}
   for(int b:neighbors(a))if(b>=0&&safe(b)&&parent_.emplace(b,a).second)nodes_.push_back(b);
  }
  return head_==nodes_.size()?Status::unreachable:Status::pending;
 }
 int start()const{return start_;}
 bool discovered(int node)const{return parent_.count(node)!=0;}
 std::vector<int> route()const{if(goal_<0)return {};std::vector<int> p;for(int a=goal_;a!=start_;a=parent_.at(a))p.push_back(a);std::reverse(p.begin(),p.end());return p;}
 const std::vector<int>& cached_route()const{if(goal_>=0&&goal_!=start_&&routeCache_.empty())routeCache_=route();return routeCache_;}
 // Canonical discovery order, parent indices and processed frontier cursor.
 std::vector<int> encode()const{std::vector<int> v{1,start_,int(head_),goal_,int(nodes_.size())};for(int n:nodes_){v.push_back(n);v.push_back(parent_.at(n));}return v;}
 // Replay the exact number of processed nodes against authoritative topology.
 template<class Neighbors,class Safe,class Goal>
 static RescueFrontier decode(const std::vector<int>& v,int capacity,Neighbors neighbors,Safe safe,Goal goal){
  if(v.size()<7||v[0]!=1||v[1]<0||v[1]>=capacity||v[2]<0||v[4]<=0||v[4]>capacity||v[2]>v[4]||v.size()!=5+2ull*size_t(v[4]))throw std::invalid_argument("frontier");
  RescueFrontier r(v[1]);uint32_t used=0;r.advance(used,uint32_t(v[2]),neighbors,safe,goal);
  if(r.encode()!=v)throw std::invalid_argument("inconsistent frontier");return r;
 }
};
}
