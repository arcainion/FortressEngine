#pragma once
#include <array>
#include <cstdint>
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
    uint64_t self=0,worker=0,resource=0,transferred=0,total=0,capacity=0;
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
        s.input+=c.self+c.worker+c.resource;
    }
    for(int z=s.levels-1;z>=0;--z){
        auto& c=s.cells[z];c.total=c.self+c.worker+c.resource+c.transferred;
        c.rating=classify(c.capacity,c.total);
        if(z==0)s.foundation+=c.total;
        else if(s.cells[z-1].kind!=Empty&&s.cells[z-1].kind!=Surface)
            s.cells[z-1].transferred+=c.total;
        else s.unresolved+=c.total;
    }
}
}
}
