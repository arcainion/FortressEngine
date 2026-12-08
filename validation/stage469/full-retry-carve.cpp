// Qualification only. Exercise the identical production commit function as the
// historical resource probe, with one late allocation failure and only two
// canonical saves. Extended to compare the complete successful retry checkpoint. No active bridge projects or whole-tick atomicity claimed.
#define main previous_commit_profile_main
#include "../../tests/large_world_terrain_commit_profile.cpp"
#undef main
int main(int argc,char** argv){
 CHECK(argc==2);int side=std::atoi(argv[1]);CHECK(side==64||side==128||side==256);DFConfig c{side,side,side/4,side==256?1000:side==128?100:25,42};
 World w(df_create(&c),df_destroy);CHECK(w&&thermal_modes(w.get()));int z=c.levels/2-1,x=c.width-4,y=c.height-4;
 int wall=w->index(x,y,z),face=w->index(x-1,y,z),far=w->index(x+1,y,z);
 for(int a:{face,far}){CHECK(w->solid(a));auto p=w->pos(a);CHECK(!df_fluid_excavate(w.get(),p[0],p[1],p[2]));}
 CHECK(w->terrain_access_barrier(wall)&&w->walkable(face)&&w->walkable(far));auto& d=w->dwarves[0];auto fp=w->pos(face);d.x=fp[0];d.y=fp[1];d.z=fp[2];
 DFWorld::TerrainAccessDig q;q.wall=wall;q.face=face;q.far=far;q.worker=1;q.progress=9;CHECK(w->terrain_footprint_clear(q)&&w->global_stair_capacity_valid()&&!df_audit_logistics(w.get()));
 auto clone=[&](){World p(new DFWorld(*w),df_destroy);p->tiles.changedChunks.reserve(w->tiles.changedChunks.capacity());p->tiles.accessChangedChunks.reserve(w->tiles.accessChangedChunks.capacity());p->tiles.wakeTiles.reserve(w->tiles.wakeTiles.capacity());p->structuralFrontier.reserve(w->structuralFrontier.capacity());p->structuralEvents.reserve(w->structuralEvents.capacity());p->corridorDigs.reserve(w->corridorDigs.capacity());p->generalDigs.reserve(w->generalDigs.capacity());return p;};
 std::cout<<"prepared cells="<<w->tiles.size()<<" workers="<<c.dwarves<<std::endl;
 auto control=clone();begin();auto start=Clock::now();bool ok=control->commit_terrain_carve(0,q);end("control",w->tiles.size(),c.dwarves,0,start);auto count=calls;CHECK(ok&&count>0&&!control->solid(wall)&&!df_audit_logistics(control.get()));
 auto expected=snap(control.get()); CHECK(!expected.empty()); std::cout<<"control_save bytes="<<expected.size()<<std::endl; auto before=snap(w.get());CHECK(!before.empty());std::cout<<"before_save bytes="<<before.size()<<std::endl;
 bool threw=false;fail_after=long(count-1);try{w->commit_terrain_carve(0,q);}catch(const std::bad_alloc&){threw=true;}fail_after=-1;CHECK(threw&&w->solid(wall)&&!df_audit_logistics(w.get())&&w->global_stair_capacity_valid());std::cout<<"late_failure="<<count-1<<" local_rollback=PASS"<<std::endl;
 auto after=snap(w.get());CHECK(after==before);std::cout<<"canonical_rollback=PASS bytes="<<after.size()<<std::endl;before.clear();after.clear();
 CHECK(w->commit_terrain_carve(0,q)&&!w->solid(wall)&&w->walkable(wall)&&!df_audit_logistics(w.get())&&w->global_stair_capacity_valid());CHECK(w->dwarves[0].mining==control->dwarves[0].mining&&w->tiles[wall].material==control->tiles[wall].material);auto retry=snap(w.get()); CHECK(retry==expected); std::cout<<"PASS scoped late-failure rollback and complete successful retry byte equality bytes="<<retry.size()<<std::endl;return 0;
}
