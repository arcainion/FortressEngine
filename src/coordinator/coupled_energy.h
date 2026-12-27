#pragma once
#include "fortress.h"
#include <cstdint>
#include <limits>
#include <optional>

namespace fortress::coordinator {
// Read-only observation of the native lattice and item ledgers. Transfers
// between them occur on opposite sides of those ledgers; the combined
// balance cancels such internal energy exchange. No custody mutation.
struct CoupledEnergy {
    std::uint64_t lattice{},items{},total{},initial_lattice{};
    std::uint64_t lattice_added{},lattice_removed{},item_added{},item_removed{};
};
inline bool energy_balance(std::uint64_t initial,std::uint64_t added,std::uint64_t removed,std::uint64_t observed) noexcept {
    // Cancel first to avoid overflowing initial + added.
    if(added>=removed){
        auto delta=added-removed;
        return initial<=UINT64_MAX-delta&&observed==initial+delta;
    }
    auto delta=removed-added;return initial>=delta&&observed==initial-delta;
}
inline std::optional<CoupledEnergy> observe_coupled_energy(const DFWorld* w) {
    DFConfig config{};DFThermalStats t{};CoupledEnergy e{};
    if(!w||df_get_config(w,&config)||config.width<=0||config.height<=0||config.levels<=0||
       df_get_thermal_stats(w,&t)||!t.enabled||df_get_item_energy_stats(w,&e.items,&e.item_added,&e.item_removed))return std::nullopt;
    auto cells=std::uint64_t(config.width)*std::uint64_t(config.height);
    if(cells>UINT64_MAX/std::uint64_t(config.levels))return std::nullopt;
    cells*=std::uint64_t(config.levels);if(cells>UINT64_MAX/2344)return std::nullopt;
    e.initial_lattice=cells*2344;e.lattice=t.energy;e.lattice_added=t.energy_added;e.lattice_removed=t.energy_removed;
    if(!energy_balance(e.initial_lattice,e.lattice_added,e.lattice_removed,e.lattice)||
       !energy_balance(0,e.item_added,e.item_removed,e.items)||e.lattice>UINT64_MAX-e.items)return std::nullopt;
    e.total=e.lattice+e.items;return e;
}
}
