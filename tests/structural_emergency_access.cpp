#define FE_EXTENDED_HYDRAULIC_NO_MAIN
#include "structural_extended_hydraulic.cpp"
#undef FE_EXTENDED_HYDRAULIC_NO_MAIN
// Controlled initial positions (checkpointed before the recorded commands).
// All containment, impact, excavation and subsequent recovery use public API.
static int access_scenario(bool enabled,bool obstruct,int pop=2){
 DFConfig c{pop>2?64:12,pop>2?64:12,8,pop,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();
 int z=n->dwarves[0].z,x=pop>2?20:5,y=pop>2?20:5,at=n->index(x,y,z),barrier=n->index(x+1,y,z);n->dwarves[0].x=x;n->dwarves[0].y=y;n->dwarves[1].x=x+2;n->dwarves[1].y=y;
 auto initial=snap(n);World baseline(df_load(initial.data(),initial.size()),df_destroy);CHECK(baseline&&snap(baseline.get())==initial);CHECK(df_enable_emergency_access(n)==-2&&!df_journal_begin(n)&&setup(n)&&!df_enable_built_kit_provenance(n)&&!df_enable_staircase_support(n)&&!df_enable_unrestricted_hydrology(n)&&!df_enable_flooded_debris_impact(n)&&!df_enable_hydraulic_debris_burial(n)&&!df_enable_extended_hydraulic_displacement(n));
 if(enabled)CHECK(!df_enable_emergency_access(n)&&!df_enable_emergency_access(n));
 for(int k=0;k<4;++k){auto p=n->pos(n->neighbors(at)[k]);CHECK(!df_place_wall(n,p[0],p[1],p[2]));}
 CHECK(n->access_barrier_safe(barrier));
 if(obstruct){CHECK(!df_place_wall(n,x+1,y,z+1));CHECK(!n->access_barrier_safe(barrier));}
 CHECK(!df_supply_structural_item(n,4,x,y,z+1)&&!df_step(n,1)&&n->burial->buried(1)&&n->items[0].uid==1&&!df_audit_logistics(n));
 std::cout<<"after impact: enabled="<<enabled<<" obstruct="<<obstruct<<" progress="<<n->accessDig.progress<<" victim="<<n->accessDig.victim<<" worker="<<n->accessDig.worker<<" tick="<<n->s.tick<<"\n";
 if(!enabled||obstruct){for(int t=0;t<5;++t)CHECK(!df_step(n,1)&&!n->accessDig.victim&&n->solid(barrier)&&n->burial->buried(1));CHECK(checkpoint(n)&&replay(n,initial));return 0;}
 CHECK(n->accessDig.victim==1&&n->accessDig.worker==2&&n->accessDig.tile==uint32_t(barrier)&&n->accessDig.progress==1);
 int32_t path[2]={-7,-7};
 CHECK(df_copy_access_path(n,1,1,nullptr,0)==1&&df_copy_access_path(n,1,1,path,0)==-1&&path[0]==-7);
 CHECK(df_copy_access_path(n,1,1,path,2)==1&&path[0]==barrier&&path[1]==-7&&df_copy_access_path(n,2,1,nullptr,0)==0);
 CHECK(!df_step(n,3)&&n->accessDig.progress==4);auto cp=snap(n);CHECK(cp[4]==77);World r(df_load(cp.data(),cp.size()),df_destroy);CHECK(r&&snap(r.get())==cp&&df_copy_access_path(r.get(),1,1,path,2)==1&&path[0]==barrier);
 auto bad=cp;bad[24]=10;fix_checksum(bad);CHECK(!df_load(bad.data(),bad.size()));bad=cp;bad[16]=1;fix_checksum(bad);CHECK(!df_load(bad.data(),bad.size()));bad=cp;bad[32]=75;fix_checksum(bad);CHECK(!df_load(bad.data(),bad.size()));bad=cp;for(int k=0;k<4;++k)bad[20+k]=uint8_t(uint32_t(n->index(1,1,z))>>(8*k));fix_checksum(bad);CHECK(!df_load(bad.data(),bad.size()));DFCommand cmd{0,103,1,0,0};CHECK(!df_replay(initial.data(),initial.size(),&cmd,1,0));
 // An overhead obstruction placed mid-excavation cancels the reservation, without opening the wall.
 if(pop==2){CHECK(!df_place_wall(n,x+1,y,z+1)&&!df_place_wall(r.get(),x+1,y,z+1));CHECK(!df_step(n,1)&&!df_step(r.get(),1)&&snap(n)==snap(r.get())&&!n->accessDig.victim&&n->solid(barrier)&&df_copy_access_path(n,1,1,nullptr,0)==0);
 CHECK(!df_fluid_excavate(n,x+1,y,z+1)&&!df_fluid_excavate(r.get(),x+1,y,z+1));}
 for(int t=0;t<100&&n->burial->buried(1);++t)CHECK(!df_step(n,1)&&!df_step(r.get(),1)&&snap(n)==snap(r.get())&&!df_audit_logistics(n));
 CHECK(!n->burial->buried(1)&&n->dwarves[0].health&&n->dwarves[1].health&&!n->solid(barrier)&&n->rescueRecovered==1);
 CHECK(!df_designate_structural_stockpile(n,9,9,z)&&!df_designate_structural_stockpile(r.get(),9,9,z));
 for(int t=0;t<200&&n->items[0].state!=3;++t)CHECK(!df_step(n,1)&&!df_step(r.get(),1)&&snap(n)==snap(r.get())&&!df_audit_logistics(n));
 CHECK(n->items.size()==1&&n->items[0].uid==1&&n->items[0].state==3&&checkpoint(n)&&replay(n,initial)&&std::all_of(n->dwarves.begin(),n->dwarves.end(),[](const auto& d){return d.health>0;})&&write_extended_fixture(n,initial,pop>2?"emergency_access_512":"emergency_access_recovery"));
 std::cout<<"autonomous access recovery, interruption and exact checkpoint continuation tick="<<n->s.tick<<" pop="<<pop<<" PASS\n";return 0;
}
int main(int argc,char**){if(argc>1)return access_scenario(true,false);return access_scenario(false,false)||access_scenario(true,true)||access_scenario(true,false)||access_scenario(true,false,512);}
