#pragma once
#include <array>
#include <cstdint>
#include <cstddef>
#include <vector>
namespace fortress {
namespace load {
constexpr int max_levels=64;
// Integer gameplay weight units, deliberately not SI or certified capacities.
enum Kind : uint8_t { Empty, Stone, Soil, Wall, Column, Surface };
enum Rating : uint8_t { NotStructural, Stable, HighlyLoaded, Overloaded };
struct Cell {
    Kind kind=Empty;
    Rating rating=NotStructural;
    bool verticalFoundation=false;
    uint64_t self=0,worker=0,resource=0,horizontal=0,transferred=0,total=0,capacity=0;
};
struct ColumnSnapshot {
    int levels=0;
    std::array<Cell,max_levels> cells{};
    uint64_t input=0,foundation=0,unresolved=0;
};
constexpr uint64_t self_weight(Kind k) noexcept {
    return k==Soil?7:k==Empty?0:14;
}
constexpr uint64_t capacity(Kind k) noexcept {
    return k==Soil?30:k==Stone?100:k==Wall?90:k==Column?160:k==Surface?60:0;
}
constexpr uint64_t worker_weight=8;
constexpr uint64_t resource_weight(int type,unsigned basaltUnits=0) noexcept {
    // Physical type IDs 1 stone, 2 ore, 3 block, 4 kit, 5 coal,
    // 6 bar, 7 tool, 8 seed, 9 crop, 10 food, 11 meal.
    constexpr uint64_t masses[]={0,14,21,14,14,7,21,21,1,2,2,2};
    return type==1&&basaltUnits>0?2ull*basaltUnits:type>=1&&type<=11?masses[type]:0;
}
constexpr Rating classify(uint64_t cap,uint64_t total) noexcept {
    // Equivalent to capacity/load > 1.5, with exact integer boundaries.
    // Avoid multiplication overflow even for arbitrary diagnostic inputs.
    if(!cap)return NotStructural;
    if(total>cap)return Overloaded;
    if(total==0||cap-total>total/2)return Stable;
    return HighlyLoaded;
}
// Resolve vertical-only transfer. Surfaces and open payloads transfer only to
// an immediately underlying solid structural cell. No lateral support credit,
// no void skipping, no simulation state mutation. Each input terminates once.
inline void resolve(ColumnSnapshot& s) noexcept {
    s.input=s.foundation=s.unresolved=0;
    for(int z=0;z<s.levels;++z){
        auto& c=s.cells[z];
        c.self=self_weight(c.kind);c.capacity=capacity(c.kind);c.transferred=c.total=0;
        bool below=z>0&&s.cells[z-1].kind!=Empty&&s.cells[z-1].kind!=Surface;
        c.verticalFoundation=z==0||(below&&s.cells[z-1].verticalFoundation);
        s.input+=c.self+c.worker+c.resource+c.horizontal;
    }
    for(int z=s.levels-1;z>=0;--z){
        auto& c=s.cells[z];c.total=c.self+c.worker+c.resource+c.horizontal+c.transferred;
        c.rating=classify(c.capacity,c.total);
        if(z==0)s.foundation+=c.total;
        else if(s.cells[z-1].kind!=Empty&&s.cells[z-1].kind!=Surface)
            s.cells[z-1].transferred+=c.total;
        else s.unresolved+=c.total;
    }
}
// Four interior deck cells, two banks. Each node may have a grounded pier.
constexpr int max_span_nodes=6;
struct SpanNode {
    int tile=-1;
    bool deck=false,anchor=false;
    uint64_t load=0,reaction=0,leftShare=0,rightShare=0;
    int left=-1,right=-1;
    uint64_t footingTotal=0,footingCapacity=0;
    Rating footingRating=NotStructural,deckRating=NotStructural;
};
struct SpanSnapshot {
    int count=0;
    std::array<SpanNode,max_span_nodes> nodes{};
    uint64_t deckInput=0,reactions=0,deckUnresolved=0;
    uint64_t input=0,foundation=0,unresolved=0;
};
// floor(weight * numerator / denominator) without overflow (numerator <= denominator).
constexpr uint64_t fraction(uint64_t weight,unsigned numerator,unsigned denominator) noexcept {
    return (weight/denominator)*numerator+((weight%denominator)*numerator)/denominator;
}
// Nearest connected anchors, distance-weighted integer reaction; gaps break paths.
inline void distribute(SpanSnapshot& s) noexcept {
    s.deckInput=s.reactions=s.deckUnresolved=0;
    for(int i=0;i<s.count;++i){auto& n=s.nodes[i];n.reaction=n.leftShare=n.rightShare=0;n.left=n.right=-1;}
    for(int i=1;i<s.count-1;++i){
        auto& n=s.nodes[i];if(!n.deck)continue;
        s.deckInput+=n.load;
        if(n.anchor){n.left=i;n.leftShare=n.load;}
        else{
            for(int j=i-1;j>=0;--j){if(s.nodes[j].anchor){n.left=j;break;}if(!s.nodes[j].deck)break;}
            for(int j=i+1;j<s.count;++j){if(s.nodes[j].anchor){n.right=j;break;}if(!s.nodes[j].deck)break;}
            if(n.left>=0&&n.right>=0){
                n.rightShare=fraction(n.load,unsigned(i-n.left),unsigned(n.right-n.left));
                n.leftShare=n.load-n.rightShare; // rounding remainder to lower tile index
            }else if(n.left>=0)n.leftShare=n.load;
            else if(n.right>=0)n.rightShare=n.load;
            else s.deckUnresolved+=n.load;
        }
        if(n.left>=0)s.nodes[n.left].reaction+=n.leftShare;
        if(n.right>=0)s.nodes[n.right].reaction+=n.rightShare;
    }
    for(int i=0;i<s.count;++i)s.reactions+=s.nodes[i].reaction;
}
// World-wide inspection: one record per physical tile. Incoming load is a
// transfer, never an additional source in the global conservation equation.
struct WorldNode {
    uint64_t self=0,worker=0,resource=0,incoming=0;
    int rank=-1;
    Kind kind=Empty;
    uint8_t recipe=0;
    bool planned=false,blocked=false;
    uint64_t source() const noexcept {return self+worker+resource;}
    uint64_t total() const noexcept {return source()+incoming;}
    Rating rating() const noexcept {return classify(capacity(kind),total());}
    bool solid_node() const noexcept {return kind!=Empty&&kind!=Surface;}
    bool support_node() const noexcept {return solid_node()&&!blocked;}
};
struct OverloadCandidate {
    int tile=-1;
    uint64_t excess=0;
};
struct WorldLoadLedger {
    uint64_t input=0,foundation=0,unresolved=0;
    uint64_t geologicalLateral=0,surfaceLateral=0,bridgeInput=0,bridgeReactions=0,bridgeUnresolved=0;
    uint32_t groundedSolids=0,groundedSurfaces=0,overloaded=0;
    OverloadCandidate selected; // derived after complete load propagation, never serialized
};
struct WorldSnapshot : WorldLoadLedger {
    std::vector<WorldNode> cells;
    std::vector<SpanSnapshot> spans;
};
// Read-only policy prerequisite, not a failure command. Exclude natural
// terrain, already unsupported/blocked nodes and nonstructural payloads.
// Greatest absolute excess first; equal excess retains the lowest tile ID.
// A later opt-in failure transaction must revalidate against current authority.
inline OverloadCandidate select_constructed_overload(const WorldSnapshot& s) noexcept {
    OverloadCandidate best;
    for(std::size_t i=0;i<s.cells.size();++i){
        const auto& n=s.cells[i];
        if(n.blocked||n.rank<0||(n.kind!=Wall&&n.kind!=Column&&n.kind!=Surface))continue;
        const uint64_t cap=capacity(n.kind),total=n.total();
        if(total>cap&&total-cap>best.excess)best={int(i),total-cap};
    }
    return best;
}
// Ascending tile indices own the indivisible remainder, no floating point.
inline void split_equal(uint64_t weight,int count,uint64_t* shares) noexcept {
    if(count<=0)return;
    for(int i=0;i<count;++i)shares[i]=weight/uint64_t(count)+(uint64_t(i)<weight%uint64_t(count));
}
}
}
