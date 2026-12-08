// Qualification-only: isolate commit on naturally admitted dual-project trajectory.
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
int main(int argc,char** argv){CHECK(argc==2);auto w=restore(read(argv[1]));CHECK(w&&w->concurrentTopologyRecovery&&!df_audit_logistics(w.get()));bool done[2]={false,false};
 for(int n=0;n<250;++n){for(int slot=0;slot<2;++slot){if(done[slot])continue;auto cp=snap(w.get());auto pre=restore(cp);CHECK(pre);if(!ready(*pre,slot))continue;
 auto q=slot?pre->secondaryTerrainDig:pre->terrainAccessDig, peer=slot?pre->terrainAccessDig:pre->secondaryTerrainDig;
 CHECK(q.worker!=peer.worker&&q.kit1!=peer.kit1&&pre->terrain_footprints_disjoint(q,peer)&&pre->solid(q.wall));
 // Canonical restored controls and rejected transactions use identical inputs.
 auto control=restore(cp);CHECK(control&&ready(*control,slot));begin();auto t=Clock::now();bool ok=commit(*control,slot);end(slot?"secondary_commit":"primary_commit",control->tiles.size(),control->dwarves.size(),0,t);auto count=calls;CHECK(ok&&count>0&&!control->solid(q.wall)&&!df_audit_logistics(control.get()));CHECK(same_project(peer,slot?control->terrainAccessDig:control->secondaryTerrainDig));auto expected=snap(control.get());CHECK(expected!=cp);auto round=restore(expected);CHECK(round&&snap(round.get())==expected);
 for(auto fault:std::set<uint64_t>{0,count/2,count-1}){auto probe=restore(cp);CHECK(probe&&ready(*probe,slot));bool threw=false;fail_after=long(fault);try{commit(*probe,slot);}catch(const std::bad_alloc&){threw=true;}fail_after=-1;CHECK(threw&&probe->solid(q.wall)&&snap(probe.get())==cp&&!df_audit_logistics(probe.get()));CHECK(ready(*probe,slot)&&commit(*probe,slot)&&snap(probe.get())==expected&&!df_audit_logistics(probe.get()));std::cout<<"slot="<<slot<<" allocation="<<fault<<" canonical rollback and complete retry equality PASS\n";}
 std::cout<<"qualified slot="<<slot<<" tick="<<w->s.tick<<" wall="<<q.wall<<" peer="<<peer.wall<<" worker="<<q.worker<<" kit="<<q.kit1<<" bytes="<<cp.size()<<std::endl;done[slot]=true;}
 if(done[0]&&done[1])break;CHECK(!df_step(w.get(),1)&&!df_audit_logistics(w.get()));}
 CHECK(done[0]&&done[1]);std::cout<<"PASS both naturally admitted slots, three sampled faults each, byte-identical complete successful retry"<<std::endl;return 0;}
