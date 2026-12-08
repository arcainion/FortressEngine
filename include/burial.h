#pragma once
#include <cstdint>
#include <vector>
#include <stdexcept>
#include <map>
#include <algorithm>
namespace fortress {
// Standalone burial ledger. Authoritative terrain and worker health are supplied
// by the caller; a record is not an independent worker or resource inventory.
class BurialLedger {
 std::map<uint32_t,uint32_t> entries_;
 uint32_t population_,tiles_;
public:
 BurialLedger(uint32_t population,uint32_t tiles):population_(population),tiles_(tiles){if(population>1000||!tiles||tiles>4194304)throw std::invalid_argument("dimensions");}
 bool buried(uint32_t id)const{return entries_.count(id)!=0;}
 size_t size()const{return entries_.size();}
 bool bury(uint32_t id,uint32_t tile,bool solid){if(!id||id>population_||tile>=tiles_||!solid)return false;return entries_.emplace(id,tile).second;}
 // Excavation must already have committed and opened the cell.
 std::vector<uint32_t> recover(uint32_t tile,bool solid){std::vector<uint32_t> ids;if(tile>=tiles_||solid)return ids;for(auto& e:entries_)if(e.second==tile)ids.push_back(e.first);for(auto id:ids)entries_.erase(id);return ids;}
 // Fixed deterministic loss per tick; caller applies it to authoritative health.
 static uint32_t damage(uint32_t health){if(health>10000)throw std::invalid_argument("health");return std::min(health,50u);}
 std::vector<uint32_t> encode()const{std::vector<uint32_t> out{1,population_,tiles_,uint32_t(entries_.size())};for(auto& e:entries_){out.push_back(e.first);out.push_back(e.second);}return out;}
 // Validate the complete population, not just the recorded buried subset.
 // Positions must be authoritative; active(id) denotes ordinary work/navigation.
 template<class Solid,class Position,class Active> void validate_world(Solid solid,Position position,Active active)const{
  for(uint32_t id=1;id<=population_;++id){
   auto tile=position(id);
   if(tile>=tiles_)throw std::invalid_argument("worker position");
   auto it=entries_.find(id);
   bool recorded=it!=entries_.end();
   if(recorded!=bool(solid(tile))||(recorded&&(it->second!=tile||active(id))))throw std::invalid_argument("burial occupancy");
  }
 }
 template<class Solid,class Position,class Active> static BurialLedger decode_world(const std::vector<uint32_t>& in,uint32_t population,uint32_t tiles,Solid solid,Position position,Active active){
  auto result=decode(in,population,tiles,solid,position);
  result.validate_world(solid,position,active);
  return result;
 }
 // Validate both terrain and authoritative worker positions before accepting a ledger.
 template<class Solid,class Position> static BurialLedger decode(const std::vector<uint32_t>& in,uint32_t population,uint32_t tiles,Solid solid,Position position){
  if(in.size()<4||in[0]!=1||in[1]!=population||in[2]!=tiles||in[3]>population||in.size()!=4+2*size_t(in[3]))throw std::invalid_argument("burial header");
  BurialLedger result(population,tiles);uint32_t prev=0;
  for(size_t i=4;i<in.size();i+=2){auto id=in[i],tile=in[i+1];if(id<=prev||id>population||tile>=tiles||position(id)!=tile||!result.bury(id,tile,solid(tile)))throw std::invalid_argument("burial record");prev=id;}
  return result;
 }
};
}
