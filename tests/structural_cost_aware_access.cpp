#include <string>
#define FE_EXTENDED_HYDRAULIC_NO_MAIN
#include "structural_extended_hydraulic.cpp"
#undef FE_EXTENDED_HYDRAULIC_NO_MAIN
static bool enable_access(DFWorld* n,bool weighted){return setup(n)&&!df_enable_built_kit_provenance(n)&&!df_enable_staircase_support(n)&&!df_enable_unrestricted_hydrology(n)&&!df_enable_flooded_debris_impact(n)&&!df_enable_hydraulic_debris_burial(n)&&!df_enable_extended_hydraulic_displacement(n)&&!df_enable_emergency_access(n)&&!df_enable_corridor_access(n)&&!df_enable_general_access(n)&&(!weighted||(!df_enable_cost_aware_access(n)&&!df_enable_cost_aware_access(n)));}
static unsigned route_cost(DFWorld* n,const DFWorld::GeneralDig& r){unsigned cost=r.path.size();for(auto a:r.path)if(n->solid(a))cost+=9;return cost;}
static int cost_choice(bool weighted){
 DFConfig c{32,32,8,3,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();int x=14,y=14,z=n->dwarves[0].z;
 n->dwarves[0].x=x;n->dwarves[0].y=y;n->dwarves[1].x=x+3;n->dwarves[1].y=y;n->dwarves[2].x=x-5;n->dwarves[2].y=y;
 auto initial=snap(n);CHECK(df_enable_cost_aware_access(n)==-2&&!df_journal_begin(n)&&enable_access(n,weighted));
 for(int dx=-2;dx<=2;++dx)for(int dy=-2;dy<=2;++dy)if((dx||dy)&&!(dx==-2&&dy==0))CHECK(!df_place_wall(n,x+dx,y+dy,z));
 CHECK(!df_supply_structural_item(n,4,x,y,z+1)&&!df_step(n,1)&&n->generalDigs.size()==1&&n->burial->buried(1)&&!df_audit_logistics(n));
 auto r=n->generalDigs.front();unsigned walls=0;for(int a:r.path)walls+=n->solid(a);std::cout<<"weighted="<<weighted<<" worker="<<r.worker<<" walls="<<walls<<" remaining cost="<<route_cost(n,r)<<" progress="<<r.progress<<" probes="<<n->accessSearchOps<<std::endl;
 CHECK(r.worker==(weighted?3u:2u)&&walls==(weighted?1u:2u));
 auto cp=snap(n);CHECK(cp[4]==(weighted?80:79));World restored(df_load(cp.data(),cp.size()),df_destroy);CHECK(restored&&snap(restored.get())==cp);
 if(weighted){CHECK(n->accessAdmissionCursor==1);auto bad=cp;bad[12]=4;fix_checksum(bad);World invalid(df_load(bad.data(),bad.size()),df_destroy);CHECK(!invalid);bad=cp;bad[16+4]=78;fix_checksum(bad);World invalidNested(df_load(bad.data(),bad.size()),df_destroy);CHECK(!invalidNested);DFCommand malformed{0,106,1,0,0};CHECK(!df_replay(initial.data(),initial.size(),&malformed,1,0));}
 for(int t=0;t<100&&!n->rescueRecovered;++t){CHECK(!df_step(n,1)&&!df_step(restored.get(),1)&&snap(n)==snap(restored.get())&&!df_audit_logistics(n));}
 CHECK(n->rescueRecovered==1&&n->generalDigs.empty()&&n->items.size()==1&&n->items[0].uid==1&&checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,weighted?"cost_aware_choice":"cost_choice_legacy"));std::cout<<"rescue tick="<<n->s.tick<<std::endl;return 0;
}
static int fairness(){
 DFConfig c{64,64,8,17,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();int z=n->dwarves[0].z;
 for(int i=0;i<16;++i){n->dwarves[i].x=7+16*(i%4);n->dwarves[i].y=7+16*(i/4);}n->dwarves[16].x=57;n->dwarves[16].y=55;
 auto initial=snap(n);CHECK(!df_journal_begin(n)&&enable_access(n,true));
 for(int i=0;i<16;++i){auto d=n->dwarves[i];for(auto xy:std::array<std::pair<int,int>,4>{{{1,0},{-1,0},{0,1},{0,-1}}})CHECK(!df_place_wall(n,d.x+xy.first,d.y+xy.second,z));CHECK(!df_supply_structural_item(n,4,d.x,d.y,z+1));}
 CHECK(!df_step(n,1)&&!df_audit_logistics(n));std::cout<<"first probes="<<n->accessSearchOps<<" cursor="<<n->accessAdmissionCursor<<" active="<<n->generalDigs.size()<<std::endl;
 std::cout<<"safety evaluations="<<n->accessSafetyChecks<<" reused="<<n->accessSafetyHits<<std::endl;CHECK(n->accessSafetyHits>0&&n->accessSafetyChecks>0);
 CHECK(n->accessSearchOps==4096&&n->accessAdmissionCursor>0&&n->accessAdmissionCursor<16&&n->generalDigs.empty());auto cp=snap(n);World restored(df_load(cp.data(),cp.size()),df_destroy);CHECK(restored&&snap(restored.get())==cp&&restored->accessAdmissionCursor==n->accessAdmissionCursor);
 bool admitted=false;for(int t=0;t<8&&!admitted;++t){CHECK(!df_step(n,1)&&!df_step(restored.get(),1)&&snap(n)==snap(restored.get())&&!df_audit_logistics(n)&&n->accessSearchOps<=4096);for(auto& e:n->generalDigs)admitted|=e.victim==16;std::cout<<"tick="<<n->s.tick<<" cursor="<<n->accessAdmissionCursor<<" probes="<<n->accessSearchOps<<" active="<<n->generalDigs.size()<<std::endl;}
 CHECK(admitted);for(int t=0;t<30&&n->burial->buried(16);++t)CHECK(!df_step(n,1)&&!df_step(restored.get(),1)&&snap(n)==snap(restored.get())&&!df_audit_logistics(n));
 CHECK(!n->burial->buried(16)&&n->dwarves[15].health&&checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,"cost_aware_budget"));std::cout<<"deferred victim rescued tick="<<n->s.tick<<std::endl;return 0;
}
#ifndef FE_COST_ACCESS_NO_MAIN
int main(int argc,char** argv){if(argc>1&&std::string(argv[1])=="budget")return fairness();return cost_choice(argc==1);}
#endif
