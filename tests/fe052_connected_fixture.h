#pragma once
// Shared deterministic client command construction for native and independent
// durable producer processes. All guards are validated by the archive itself.
#include "../src/coordinator/archived_production_session.h"
namespace fe052_fixture {
using namespace fortress::coordinator;
using Archive=ArchivedProductionSession;
using Actions=std::vector<Archive::ConnectedAction>;
inline NativeWorld native(const Archive& a,WorldId w){
    auto cp=a.exchange().adapter().native_checkpoint(w);
    return NativeWorld(cp?df_load(cp->data(),cp->size()):nullptr);
}
inline std::optional<Archive::HarvestTick> harvest(const Archive& a){
    WorldId w{179,7,1};auto n=native(a,w);if(!n)return std::nullopt;
    DFNativeProductionEvent events[128]{};int count=0;
    if(df_step_hub_mutation_trace(n.get(),events,128,&count))return std::nullopt;
    DFStats stats{};if(df_get_stats(n.get(),&stats))return std::nullopt;
    Archive::HarvestTick tick{w,stats.tick,{}};
    for(int j=0;j<count;++j){const auto& e=events[j];if(e.kind==11)tick.harvests.push_back({e.uid,e.site,e.before_state,e.after_state});}
    if(tick.harvests.size()!=2)return std::nullopt;
    const auto& x=tick.harvests[0];const auto& y=tick.harvests[1];
    if(x.uid!=1||y.uid!=1||x.before_units!=0||x.after_units!=y.before_units||y.after_units!=7||
       std::set<int>{x.site,y.site}!=std::set<int>{1143,1145})return std::nullopt;
    return tick;
}
inline std::optional<Actions> actions(const Archive& a){
    WorldId bridge{179,1,1},food{179,3,1},access{179,4,1},stone{179,5,1},smelt{179,6,1},corridor{179,8,1};
    auto h=harvest(a);if(!h||a.hub_epoch(bridge,{1,2,4})!=1u)return std::nullopt;
    Actions result{*h,Archive::BridgeHubTick{bridge,{1,2,4},1,false,4}};
    for(auto w:{stone,smelt}){
        auto n=native(a,w);DFStats stats{};if(!n||df_get_stats(n.get(),&stats))return std::nullopt;
        if(w.value==5)result.emplace_back(Archive::RecipeTick{w,stats.tick+1,{{3,{3}}}});
        else result.emplace_back(Archive::RecipeTick{w,stats.tick+1,{{4,{4,5},0}}});
    }
    for(auto w:{food,access,corridor}){
        const int kind=w.value==3?13:15;
        auto obs=kind==13?a.nutrition_observation(w,1):a.access_observation(w,1);
        if(!obs||obs->event.after_state!=(kind==13?9:1)||obs->event.after_worker<=0)return std::nullopt;
        auto n=native(a,w);DFConfig cfg{};if(!n||df_get_config(n.get(),&cfg)||cfg.dwarves>64)return std::nullopt;
        DFDwarf dwarves[64]{};int count=df_copy_dwarves(n.get(),dwarves,64);if(count<0)return std::nullopt;
        auto it=std::find_if(dwarves,dwarves+count,[&](const auto& d){return d.id==obs->event.after_worker;});if(it==dwarves+count)return std::nullopt;
        result.emplace_back(Archive::ReservationRelease{{w,UnifiedProductionSession::Environment::magma,{it->x,it->y,it->z}},kind,1,it->id,obs->epoch});
    }
    result.emplace_back(Archive::Settlement{{179,1},TransferStage::arrived});
    result.emplace_back(Archive::Settlement{{179,2},TransferStage::cancelled});
    return result;
}
}

// FE-056: the exact FE-055 nine-command producer, shared by the native
// qualification and durable independent processes.
namespace fe055_fixture {
using namespace fe052_fixture;
inline std::optional<Actions> actions(const Archive& a){
    WorldId bridge{179,1,1},food{179,3,1},access{179,4,1},contender{179,5,1},smelt{179,6,1},rescue{179,8,1};
    auto h=harvest(a);auto balance=a.reconcile();if(!h||!balance||a.hub_epoch(bridge,{1,2,4})!=1u||balance->transit_basalt_units!=5)return std::nullopt;
    auto n=native(a,smelt);DFStats stats{};if(!n||df_get_stats(n.get(),&stats))return std::nullopt;
    Actions result{*h,Archive::BridgeHubTick{bridge,{1,2,4},1,false,4},
        Archive::MultiInputTick{contender,3,{3,4,5,6},{{4,{1114,0,13,0,0,-1,-1}},{5,{1114,0,13,0,0,-1,-1}},{4,{1114,13,1,0,2,-1,1114}}},{}},
        Archive::RecipeTick{smelt,stats.tick+1,{{4,{7,8}}}}};
    for(auto w:{food,access,rescue}){
        const int kind=w.value==3?13:w.value==4?15:14;
        auto obs=kind==13?a.nutrition_observation(w,1):kind==15?a.access_observation(w,1):a.rescue_observation(w,1);
        if(!obs||obs->event.after_state!=(kind==13?9:1)||obs->event.after_worker<=0)return std::nullopt;
        auto x=native(a,w);DFDwarf ds[3]{};int count=x?df_copy_dwarves(x.get(),ds,3):-1;
        if(count<=0||count>3)return std::nullopt;
        auto d=std::find_if(ds,ds+count,[&](auto d){return d.id==obs->event.after_worker;});if(d==ds+count)return std::nullopt;
        result.emplace_back(Archive::ReservationRelease{{w,UnifiedProductionSession::Environment::magma,{d->x,d->y,d->z}},kind,1,d->id,obs->epoch});
    }
    result.emplace_back(Archive::Settlement{{179,1},TransferStage::arrived});
    result.emplace_back(Archive::Settlement{{179,2},TransferStage::cancelled});
    return result;
}
}
