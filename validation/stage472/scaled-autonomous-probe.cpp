// Qualification-only geometry embedding. No production resize or admission bypass.
#define main previous_commit_profile_main
#include "../../tests/large_world_terrain_commit_profile.cpp"
#undef main
using Project=DFWorld::TerrainAccessDig;
static bool ready(DFWorld& w,bool second){
 if(second)w.swap_terrain_slots();auto q=w.terrainAccessDig;
 bool ok=q.wall>=0&&w.secondaryTerrainDig.wall>=0&&q.progress==9&&at(&w,q.worker)==q.face;
 if(ok){w.budget=20000;int left=4096;std::vector<int> path;ok=w.terrain_access_live(q,q.face,left,path)&&w.global_stair_capacity_valid();if(ok){bool vertical=w.stage_down(q,0)||w.downward_project(q)||(w.stagedTerrainRecovery&&q.route[0]>=0?bool(q.upward&1u):q.far==w.neighbors(q.wall)[5]);ok=w.terrain_peer_carve_safe(q,vertical,left);}}
 if(second)w.swap_terrain_slots();return ok;
}
static bool commit(DFWorld& w,bool second){if(second)w.swap_terrain_slots();struct Guard{DFWorld& w;bool s;~Guard(){if(s)w.swap_terrain_slots();}} guard{w,second};auto q=w.terrainAccessDig;return w.commit_terrain_carve(q.worker-1,q);}
static bool same_project(const Project& a,const Project& b){return a.wall==b.wall&&a.face==b.face&&a.far==b.far&&a.kit1==b.kit1&&a.kit2==b.kit2&&a.worker==b.worker&&a.progress==b.progress&&a.route==b.route&&a.upward==b.upward&&a.faces==b.faces;}

static bool bridge_modes(DFWorld* w){
#define ENABLE(x) if(int rc=df_enable_##x(w)){std::cerr<<#x<<" rc="<<rc<<std::endl;return false;}
 ENABLE(structural_nutrition_reservations);ENABLE(automatic_bridge_spans);ENABLE(automatic_salvage_access);ENABLE(managed_salvage_projects);ENABLE(resilient_salvage_projects);ENABLE(transactional_support_salvage);ENABLE(cascading_bridge_recovery);ENABLE(clearance_aware_recovery);ENABLE(access_reassignment);ENABLE(clearance_lifecycle);ENABLE(project_clearance);ENABLE(exhaustion_recovery);ENABLE(fair_clearance_recovery);ENABLE(survivable_bridge_recovery);ENABLE(component_bridge_recovery);ENABLE(cross_claim_recovery);ENABLE(bottom_up_recovery);ENABLE(gravity_material_delivery);ENABLE(saturated_stair_recovery);ENABLE(dependency_deck_recovery);ENABLE(hardened_deck_recovery);ENABLE(terrain_access_recovery);ENABLE(natural_stair_recovery);ENABLE(corridor_terrain_recovery);ENABLE(turning_terrain_recovery);ENABLE(exclusive_terrain_recovery);ENABLE(staged_terrain_recovery);ENABLE(dynamic_terrain_recovery);ENABLE(transit_terrain_recovery);ENABLE(frontier_terrain_recovery);ENABLE(generalized_frontier_recovery);ENABLE(geological_degradation);ENABLE(downward_terrain_recovery);ENABLE(capacity_aware_terrain_recovery);ENABLE(multistage_downward_recovery);ENABLE(saturated_horizontal_recovery);ENABLE(mixed_direction_recovery);ENABLE(pinned_goal_recovery);ENABLE(deep_descent_recovery);ENABLE(fair_goal_recovery);ENABLE(global_stair_reservations);ENABLE(concurrent_terrain_recovery);ENABLE(concurrent_topology_recovery);
#undef ENABLE
 return true;
}
int main(int argc,char** argv){CHECK(argc==4);int side=atoi(argv[2]),slot=atoi(argv[3]);CHECK((side==32||side==64||side==128||side==256)&&(slot==0||slot==1));auto src=restore(read(argv[1]));CHECK(src);for(int n=0;!ready(*src,slot)&&n<100;++n)CHECK(!df_step(src.get(),1));CHECK(ready(*src,slot));auto a=src.get();auto original=slot?a->secondaryTerrainDig:a->terrainAccessDig;std::cout<<"source tick="<<a->s.tick<<" dimensions="<<a->c.width<<","<<a->c.height<<","<<a->c.levels<<" slot="<<slot<<" wall="<<original.wall<<std::endl;
 DFConfig c{side,side,side==32?12:side/4,side==256?1000:side==128?100:side==64?25:10,42};World w(df_create(&c),df_destroy);CHECK(w&&thermal_modes(w.get())&&bridge_modes(w.get()));auto b=w.get();int ox=2,oy=2,oz=c.levels/2-a->c.levels/2;
 auto map=[&](int k){if(k<0)return k;auto p=a->pos(k);return b->index(p[0]+ox,p[1]+oy,p[2]+oz);};
 auto keyset=[&](auto& dst,const auto& srcset){dst.clear();for(auto k:srcset)dst.insert(map(k));};auto keymap=[&](auto& dst,const auto& srcmap){dst.clear();for(auto e:srcmap)dst.emplace(map(e.first),e.second);};auto keyval=[&](auto& dst,const auto& srcmap){dst.clear();for(auto e:srcmap)dst.emplace(map(e.first),map(e.second));};
 // Surround the embedded region with solid rock; retain the source's exact local
 // tile geometry. This is a prepared benchmark, not a production world resize.
 for(int z=0;z<a->c.levels;++z)for(int y=-1;y<=a->c.height;++y)for(int x=-1;x<=a->c.width;++x){int k=b->index(x+ox,y+oy,z+oz);if(x<0||y<0||x==a->c.width||y==a->c.height){auto& t=b->tiles[k];t={};t.material=1;t.hardness=8;t.temperature=20;}else{int old=a->index(x,y,z);b->tiles[k]=std::as_const(a->tiles)[old];CHECK(!b->tiles[k].water);}
 b->tiles.changed(k);}
 for(int i=0;i<2;++i){CHECK(a->tasks[i].target<0&&a->building[i]<0&&a->hauling[i]<0&&a->nutrition[i]<0);b->dwarves[i]=a->dwarves[i];b->dwarves[i].x+=ox;b->dwarves[i].y+=oy;b->dwarves[i].z+=oz;}
 for(size_t i=2;i<b->dwarves.size();++i){auto& d=b->dwarves[i];d.x=side-3;d.y=side-3;d.z=c.levels/2;}
 b->s=a->s;b->rng=a->rng;b->extendedCrafting=a->extendedCrafting;b->multiCrafting=a->multiCrafting;b->quantityCrafting=a->quantityCrafting;b->items=a->items;b->nextUid=a->nextUid;b->retired=a->retired;uint64_t itemheat=0;for(auto& i:b->items){i.tile=map(i.tile);i.destination=map(i.destination);CHECK(i.worker==0);itemheat+=i.enthalpy;}b->itemEnergyAdded=itemheat;b->itemEnergyRemoved=0;
 keyset(b->structuralStockpiles,a->structuralStockpiles);keyset(b->freeStockpiles,a->freeStockpiles);keymap(b->structuralWorkshops,a->structuralWorkshops);keyval(b->constructionTargets,a->constructionTargets);keyval(b->bridgePlans,a->bridgePlans);keymap(b->bridgeIntent,a->bridgeIntent);keymap(b->surfaceKits,a->surfaceKits);keymap(b->columnKits,a->columnKits);keymap(b->builtKits,a->builtKits);keyset(b->destroyedSurfaces,a->destroyedSurfaces);keyset(b->destroyedColumns,a->destroyedColumns);keyset(b->suppressedReconstruction,a->suppressedReconstruction);keymap(b->pendingInfrastructureRepair,a->pendingInfrastructureRepair);keyset(b->autonomousClearance,a->autonomousClearance);keyval(b->clearanceOwners,a->clearanceOwners);keyset(b->naturalStairs,a->naturalStairs);keymap(b->geologicalDamage,a->geologicalDamage);b->stairClaims=a->stairClaims;
 b->structuralEvents=a->structuralEvents;b->historyOmitted=a->historyOmitted;b->structuralHistoryCauses=a->structuralHistoryCauses;for(auto& e:b->structuralEvents){e.x+=ox;e.y+=oy;e.z+=oz;}
 b->rebuild_accessible_items();b->invalidate_surfaces();b->structural_restart();b->structural_index();b->ensure_connectivity();
 CHECK(!df_audit_logistics(b));std::cout<<"embedded geometry audit PASS cells="<<b->tiles.size()<<" workers="<<b->dwarves.size()<<" stairs="<<b->naturalStairs.size()<<std::endl;
 // Re-admit projects with production search; only prepared initial worker
 // positions and the scheduling tick are controlled. No route record is copied.
 for(int i=0;i<2;++i){int worker=(i==0?a->terrainAccessDig.worker:a->secondaryTerrainDig.worker);CHECK(worker==1||worker==2);b->s.tick+=uint32_t((10-(b->s.tick+worker-1)%10)%10);b->budget=20000;bool assigned=b->terrain_access_step(worker-1,at(b,worker));std::cout<<"admission worker="<<worker<<" returned="<<assigned<<" A="<<b->terrainAccessDig.wall<<" B="<<b->secondaryTerrainDig.wall<<std::endl;CHECK(assigned);}
 CHECK(b->terrainAccessDig.wall>=0&&b->secondaryTerrainDig.wall>=0&&!df_audit_logistics(b));
 // Advance only the selected worker's production scheduler up to commit-ready.
 int selected=(b->terrainAccessDig.worker==original.worker?0:1);CHECK(selected==slot);for(int n=0;!ready(*b,selected)&&n<20;++n){b->budget=20000;CHECK(b->terrain_access_step(original.worker-1,at(b,original.worker)));}CHECK(ready(*b,selected));
 auto q=selected?b->secondaryTerrainDig:b->terrainAccessDig,peer=selected?b->terrainAccessDig:b->secondaryTerrainDig;CHECK(q.kit1==original.kit1&&q.kit1!=peer.kit1&&q.worker!=peer.worker&&b->terrain_footprints_disjoint(q,peer)&&b->solid(q.wall));std::cout<<"ready slot="<<selected<<" wall="<<q.wall<<" kit="<<q.kit1<<" peer="<<peer.wall<<std::endl;
 auto cp=snap(b);CHECK(!cp.empty());w.reset();auto probe=restore(cp);CHECK(probe&&snap(probe.get())==cp&&ready(*probe,selected));std::cout<<"canonical input PASS bytes="<<cp.size()<<std::endl;
 // From this canonical admitted state, use only complete public simulation ticks.
 auto n=probe.get();
 // Preserve physical kit identities across the full-tick trajectory; indexes
 // are only used to identify the initially admitted original materials.
 CHECK((q.kit1==4&&peer.kit1==5)||(q.kit1==5&&peer.kit1==4));
 CHECK(n->items.size()>5&&n->items[4].type==4&&n->items[5].type==4);
 const int uid4=n->items[4].uid,uid5=n->items[5].uid;
 CHECK(uid4>0&&uid5>0&&uid4!=uid5);
 auto kit_state=[](const DFWorld& world,int uid){
  int result=-1;for(const auto& item:world.items)if(item.uid==uid){
   if(result!=-1||item.type!=4)return -1;result=item.state;
  }return result;
 };
 CHECK(kit_state(*n,uid4)>=0&&kit_state(*n,uid5)>=0);
 std::cout<<"original kit uids="<<uid4<<","<<uid5<<std::endl;
CHECK(!df_journal_begin(n));bool complete=false;unsigned dual=0;std::set<int> observed,carved;for(int t=0;t<400;++t){for(auto p:{n->terrainAccessDig,n->secondaryTerrainDig})if(p.wall>=0)observed.insert(p.wall);CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&n->global_stair_capacity_valid()&&n->terrain_access_record_valid());if(n->terrainAccessDig.wall>=0&&n->secondaryTerrainDig.wall>=0)++dual;for(int k:observed)if(!n->solid(k))carved.insert(k);const int state4=kit_state(*n,uid4),state5=kit_state(*n,uid5);CHECK(state4>=0&&state5>=0);if(t%25==0||(state4==4&&state5==4))std::cout<<"full tick="<<n->s.tick<<" kit4="<<state4<<" kit5="<<state5<<" A="<<n->terrainAccessDig.wall<<" B="<<n->secondaryTerrainDig.wall<<" carved="<<carved.size()<<std::endl;if(state4==4&&state5==4){complete=true;break;}}
 auto expected=snap(n);CHECK(!expected.empty());auto restored=restore(expected);CHECK(restored&&snap(restored.get())==expected);restored.reset();std::vector<DFCommand> cmds(df_journal_count(n));CHECK(df_journal_copy(n,cmds.data(),cmds.size())==int(cmds.size()));World replayed(df_replay(cp.data(),cp.size(),cmds.data(),cmds.size(),n->s.tick),df_destroy);CHECK(replayed&&!df_audit_logistics(replayed.get())&&replayed->global_stair_capacity_valid()&&replayed->terrain_access_record_valid()&&snap(replayed.get())==expected);std::cout<<"scaled full ticks canonical and replay PASS end="<<n->s.tick<<" dual_ticks="<<dual<<" carved="<<carved.size()<<" kit4="<<kit_state(*n,uid4)<<" kit5="<<kit_state(*n,uid5)<<std::endl;CHECK(complete&&dual>0&&!carved.empty());std::cout<<"PASS scaled autonomous reconstruction after canonical prepared admission"<<std::endl;return 0;
}
