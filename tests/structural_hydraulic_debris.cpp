#define FE_DEBRIS_DISASTER_NO_MAIN
#include "structural_debris_disaster.cpp"
#undef FE_DEBRIS_DISASTER_NO_MAIN
static int hydraulic_rescue(int depth){
 DFConfig c{12,12,8,4,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();auto initial=snap(n);
 CHECK(df_enable_hydraulic_debris_burial(n)==-2&& !df_journal_begin(n)&&setup(n)&&!df_enable_unrestricted_hydrology(n)&&!df_enable_flooded_debris_impact(n)&&!df_enable_hydraulic_debris_burial(n));
 CHECK(!df_enable_hydraulic_debris_burial(n)&&df_enable_thermal(n)==-2);
 int z=n->dwarves[0].z;CHECK(!df_designate_structural_stockpile(n,9,9,z)&&!df_supply_structural_item(n,7,2,2,z));
 int worker=-1,at=-1;for(int t=0;t<150&&worker<0;++t){CHECK(!df_step(n,1)&&!df_audit_logistics(n));if(n->items[0].state!=2)continue;int i=n->items[0].worker-1;auto d=n->dwarves[i];int a=n->index(d.x,d.y,d.z);if(n->solid(a-144)&&n->pass(a+144)&&n->gravity_landing(a+144)==a&&!n->tiles[a].stairs){worker=i;at=a;}}
 CHECK(worker>=0);auto p=n->pos(at);CHECK(!df_supply_structural_item(n,4,p[0],p[1],p[2]+1));auto kit=n->items[1].uid,cargo=n->items[0].uid;
 for(int k=0;k<depth;++k)CHECK(!df_add_water(n,p[0],p[1],p[2]));CHECK(conserved(n));auto added=n->waterAdded,removed=n->waterRemoved;
 CHECK(!df_step(n,1)&&!df_audit_logistics(n));CHECK(n->burial->buried(worker+1)&&n->solid(at)&&!n->tiles[at].water&&n->hauling[worker]<0&&n->items[0].uid==cargo&&n->items[1].uid==kit&&n->items[1].tile==at&&conserved(n)&&n->waterAdded==added&&n->waterRemoved==removed);
 auto cp=snap(n);CHECK(cp.size()>16&&cp[4]==75&&checkpoint(n));World r(df_load(cp.data(),cp.size()),df_destroy);CHECK(r&&snap(r.get())==cp);
 auto bad=cp;bad[8]^=1;auto sum=checksum(bad.data(),bad.size()-4);for(int k=0;k<4;++k)bad[bad.size()-4+k]=uint8_t(sum>>(8*k));CHECK(!df_load(bad.data(),bad.size()));
 bool assigned=false;for(int t=0;t<200&&n->burial->buried(worker+1);++t){for(auto e:n->rescueJobs.jobs())assigned|=e.second.victim==uint32_t(worker+1);CHECK(!df_step(n,1)&&!df_step(r.get(),1)&&snap(n)==snap(r.get())&&conserved(n)&&!df_audit_logistics(n));}
 CHECK(assigned&&!n->burial->buried(worker+1)&&n->dwarves[worker].health&&n->rescueRecovered&&n->items[0].uid==cargo&&n->items[1].uid==kit&&n->items.size()==2&&conserved(n)&&checkpoint(n)&&replay(n,initial));
 // The original kit and cargo remain physical resources and can be hauled after excavation.
 CHECK(!df_designate_structural_stockpile(n,8,9,z)&&!df_designate_structural_stockpile(r.get(),8,9,z));
 for(int t=0;t<300&&(n->items[0].state!=3||n->items[1].state!=3);++t)CHECK(!df_step(n,1)&&!df_step(r.get(),1)&&snap(n)==snap(r.get())&&conserved(n)&&!df_audit_logistics(n));
 CHECK(n->items[0].state==3&&n->items[1].state==3&&n->items[0].uid==cargo&&n->items[1].uid==kit&&checkpoint(n)&&replay(n,initial));
 std::cout<<"hydraulic burial depth="<<depth<<" recovered="<<n->rescueRecovered<<" water="<<n->fluidVolume<<" tick="<<n->s.tick<<" original cargo and kit, checkpoint/replay PASS\n";return 0;
}
static int blocked_displacement(){
 DFConfig c{8,8,8,1,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();auto initial=snap(n);CHECK(!df_journal_begin(n)&&setup(n)&&!df_enable_unrestricted_hydrology(n)&&!df_enable_flooded_debris_impact(n)&&!df_enable_hydraulic_debris_burial(n));
 auto d=n->dwarves[0];int a=n->index(d.x,d.y,d.z);CHECK(n->solid(a-64)&&n->gravity_landing(a+64)==a);
 // Solid horizontal neighbors and a full upper cell leave no local capacity.
 for(int k:{0,1,2,3}){int b=n->neighbors(a)[k];if(b<0||n->solid(b))continue;auto p=n->pos(b);CHECK(!df_place_wall(n,p[0],p[1],p[2]));}
 CHECK(!df_add_water(n,d.x,d.y,d.z)&&!df_supply_structural_item(n,4,d.x,d.y,d.z+1));
 for(int k=0;k<7;++k)CHECK(!df_add_water(n,d.x,d.y,d.z+1));
 CHECK(!df_step(n,1));
 CHECK(!n->burial->buried(1)&&!n->solid(a)&&n->fluidVolume==8&&n->impact.hits==1&&n->impact.health_lost==1000&&conserved(n)&&!df_audit_logistics(n)&&checkpoint(n)&&replay(n,initial));
 std::cout<<"saturated displacement volume: injury-only fallback, water conserved, replay PASS\n";return 0;
}
#ifndef FE_HYDRAULIC_DEBRIS_NO_MAIN
int main(){if(hydraulic_rescue(3)||hydraulic_rescue(7))return 1;return blocked_displacement();}
#endif
