#include <string>
#define FE_VERTICAL_ACCESS_NO_MAIN
#include "structural_vertical_access.cpp"
#undef FE_VERTICAL_ACCESS_NO_MAIN
static bool stairs(DFWorld* n,int x,int y,int z){return (!n->solid(n->index(x,y,z))||!df_fluid_excavate(n,x,y,z))&&!df_set_stairs(n,x,y,z);}
static bool disaster(DFWorld* n,int x,int y,int z){for(auto xy:std::array<std::pair<int,int>,4>{{{1,0},{-1,0},{0,1},{0,-1}}})if(df_place_wall(n,x+xy.first,y+xy.second,z))return false;return !df_supply_structural_item(n,4,x,y,z+1);}
static bool enable_repair(DFWorld* n){return vertical_enable(n)&&!df_enable_stacked_access(n)&&!df_enable_mixed_level_access(n)&&!df_enable_extended_approach(n)&&!df_enable_complete_prefix_access(n)&&!df_enable_indexed_prefix_access(n)&&!df_enable_stair_reconstruction(n);}
static int repair(bool collapse){
 DFConfig c{16,16,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();CHECK(enable_repair(n));int z=n->dwarves[0].z,x=7,y=7,a=n->index(x,y,z),land=n->neighbors(a)[4];
 auto initial=snap(n);CHECK(initial[4]==97&&!df_journal_begin(n));
 CHECK(!df_designate_structural_stair(n,x,y,z,1,1)&&!df_supply_structural_item(n,4,1,1,z));
 for(int t=0;t<300&&!n->builtKits.count(a);++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));
 CHECK(n->builtKits.count(a)&&!n->builtKits.at(a).destroyed&&n->tiles[a].stairs==2&&n->items.size()==1&&n->items[0].state==4);
 int stage=n->index(x-1,y,z);CHECK(n->constructionTargets.at(stage)==a);auto built=n->s.tick;std::cout<<"first construction tick="<<built<<std::endl;
 if(collapse){CHECK(!df_fluid_excavate(n,x-1,y-1,z-1)&&!df_set_stairs(n,x-1,y-1,z-1)&&!df_set_stairs(n,x-1,y-1,z));CHECK(!df_fluid_excavate(n,x,y-1,z-1)&&!df_set_stairs(n,x,y-1,z-1));}
 CHECK(!df_designate_structural_stockpile(n,x-2,y,z));
 auto pre=snap(n);auto legacy=pre;overwrite(legacy,4,96);World old(df_load(legacy.data(),legacy.size()),df_destroy);CHECK(old);
 for(auto q:{n,old.get()}){if(collapse)CHECK(!df_fluid_excavate(q,x,y,z-1));else CHECK(!df_remove_stairs(q,x,y,z));CHECK(q->builtKits.at(a).destroyed&&!q->tiles[a].stairs);}
 CHECK(!df_step(n,1)&&!df_step(old.get(),1)&&!df_audit_logistics(n)&&n->structuralWorkshops.at(stage).orders==1&&old->structuralWorkshops.at(stage).orders==0);
 if(collapse){CHECK(n->items[0].tile==land);for(int t=0;t<150&&n->items[0].state!=3;++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&n->builtKits.at(a).destroyed&&n->structuralWorkshops.at(stage).orders==1);std::cout<<"salvage state="<<n->items[0].state<<" tile="<<n->items[0].tile<<" tick="<<n->s.tick<<std::endl;CHECK(n->items[0].state==3&&n->items[0].tile!=land);}
 auto pending=snap(n);World r(df_load(pending.data(),pending.size()),df_destroy);CHECK(r&&snap(r.get())==pending);
 if(collapse)for(auto q:{n,r.get()})CHECK(!df_place_wall(q,x,y,z-1));
 // A second kit is available at the staging site; prefer the original kit after clearance.
 if(collapse)for(auto q:{n,r.get()})CHECK(!df_supply_structural_item(q,4,x-1,y,z));
 for(int t=0;t<300&&n->builtKits.at(a).destroyed;++t)CHECK(!df_step(n,1)&&!df_step(r.get(),1)&&snap(n)==snap(r.get())&&!df_audit_logistics(n));
 std::cout<<"reconstruction tick="<<n->s.tick<<" destroyed="<<n->builtKits.at(a).destroyed<<" kit="<<n->builtKits.at(a).item<<" count="<<n->items.size()<<std::endl;
 CHECK(!n->builtKits.at(a).destroyed&&n->builtKits.at(a).item==0&&n->items[0].uid==1&&n->items[0].state==4&&n->tiles[a].stairs==2&&n->structuralWorkshops.at(stage).orders==0&&n->items.size()==(collapse?2u:1u));
 if(collapse)CHECK(n->items[1].state!=4);
 else { // Repeat destruction/reconstruction without another supply command.
  CHECK(!df_remove_stairs(n,x,y,z)&&n->builtKits.at(a).destroyed);
  for(int t=0;t<300&&n->builtKits.at(a).destroyed;++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));
  CHECK(!n->builtKits.at(a).destroyed&&n->builtKits.at(a).item==0&&n->items.size()==1&&n->items[0].uid==1&&n->items[0].state==4&&n->structuralWorkshops.at(stage).orders==0);
  std::cout<<"second reconstruction tick="<<n->s.tick<<" original UID retained"<<std::endl;
 }
 CHECK(checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,collapse?"stair_reconstruction_collapse":"stair_reconstruction_removal"));return 0;
}
static int activation(){DFConfig c{16,16,8,2,42};World w(df_create(&c),df_destroy);CHECK(w&&df_enable_stair_reconstruction(w.get())==-2&&vertical_enable(w.get())&&!df_enable_stacked_access(w.get())&&!df_enable_mixed_level_access(w.get())&&!df_enable_extended_approach(w.get())&&!df_enable_complete_prefix_access(w.get())&&!df_enable_indexed_prefix_access(w.get()));auto start=snap(w.get());CHECK(start[4]==96&&!df_journal_begin(w.get())&&!df_enable_stair_reconstruction(w.get())&&!df_enable_stair_reconstruction(w.get()));auto cp=snap(w.get());CHECK(cp[4]==97&&checkpoint(w.get())&&replay(w.get(),start)&&write_extended_fixture(w.get(),start,"stair_reconstruction_activation"));auto bad=cp;overwrite(bad,8,UINT32_MAX);CHECK(!df_load(bad.data(),bad.size()));DFCommand malformed{0,123,1,0,0};CHECK(!df_replay(start.data(),start.size(),&malformed,1,0));return 0;}
static int emergency_repair(bool dependent){
 DFConfig c{32,32,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();int x=14,y=14,z=n->dwarves[0].z,mid=z+1,sz=z+2;
 CHECK(enable_repair(n));auto start=snap(n);CHECK(!df_journal_begin(n));
 // Grounded staging floors and a separate primitive access shaft.
 // The four final endpoints themselves are never primitive stairs.
 for(int i=x+2;i<=x+6;++i)CHECK(!df_place_wall(n,i,y+1,z));
 for(int i=x+3;i<=x+6;++i)CHECK(!df_place_wall(n,i,y,z));
 CHECK(!df_place_wall(n,x+6,y-1,z)&&!df_place_wall(n,x+6,y-1,mid));
 for(int l=z;l<=sz;++l)CHECK(stairs(n,x+6,y-2,l));
 for(int i=x+2;i<=x+6;++i)CHECK(stairs(n,i,y+2,mid));
 CHECK(stairs(n,x+6,y+2,z));
 // Build lower endpoints before upper ones: physical stairs carry the load.
 std::array<std::array<int,4>,4> sites{{{{x+2,z,1,0}},{{x+2,mid,2,4}},{{x+6,mid,1,4}},{{x+6,sz,2,3}}}};
 for(auto p:sites){int a=n->index(p[0],y,p[1]);int rc=df_designate_structural_stair(n,p[0],y,p[1],p[3],p[2]);std::cout<<"designation "<<p[0]<<","<<p[1]<<" rc="<<rc<<" supported="<<n->staircase_supported(a)<<std::endl;CHECK(!rc&&!df_supply_structural_item(n,4,1,1,z));for(int t=0;t<500&&!n->builtKits.count(a);++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));std::cout<<"construction site "<<p[0]<<","<<p[1]<<" tick="<<n->s.tick<<" built="<<n->builtKits.count(a)<<std::endl;CHECK(n->builtKits.count(a)&&!n->builtKits.at(a).destroyed);}
 CHECK(n->access_vertical_edge(n->index(x+6,y,sz),n->index(x+6,y,mid))&&n->access_vertical_edge(n->index(x+2,y,mid),n->index(x+2,y,z)));
 if(dependent){CHECK(!df_remove_stairs(n,x+6,y-2,z)&&!df_remove_stairs(n,x+6,y+2,z));CHECK(!df_supply_structural_item(n,4,x+2,y+1,mid));}
 CHECK(checkpoint(n)&&replay(n,start)&&write_extended_fixture(n,start,dependent?"stair_reconstruction_dependent_construction":"stair_reconstruction_offset_construction"));
 for(size_t j=0;j<2;++j){n->release(j);n->drop_haul(j);n->release_build(j);n->release_nutrition(j);auto& d=n->dwarves[j];d.x=x+(j?6:0);d.y=y;d.z=j?sz:z;}
 auto initial=snap(n);w.reset(df_load(initial.data(),initial.size()));CHECK(w&&snap(w.get())==initial);n=w.get();CHECK(!df_journal_begin(n)&&disaster(n,x,y,z));
 CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&n->burial->buried(1)&&n->generalDigs.size()==1&&n->dwarves[1].z==mid);
 int destroyed=n->index(x+2,y,mid);auto kit=n->builtKits.at(destroyed).item;
 CHECK(!df_remove_stairs(n,x+2,y,mid)&&n->builtKits.at(destroyed).destroyed&&n->generalDigs.empty());
 auto cp=snap(n);World r(df_load(cp.data(),cp.size()),df_destroy);CHECK(r&&snap(r.get())==cp);
 int rebuilt=-1,recovered=-1;bool usedRebuiltEdge=false;for(int t=0;t<110&&(n->builtKits.at(destroyed).destroyed||n->burial->buried(1));++t){CHECK(!df_step(n,1)&&!df_step(r.get(),1)&&snap(n)==snap(r.get())&&!df_audit_logistics(n)&&n->accessSearchOps<=4096);if(dependent&&n->builtKits.at(destroyed).destroyed)CHECK(n->generalDigs.empty()&&n->burial->buried(1));if(rebuilt<0&&!n->builtKits.at(destroyed).destroyed)rebuilt=n->s.tick;if(rebuilt>0&&n->dwarves[1].x==x+2&&n->dwarves[1].y==y&&n->dwarves[1].z==z&&!n->generalDigs.empty())usedRebuiltEdge=true;if(recovered<0&&!n->burial->buried(1))recovered=n->s.tick;if(t%5==0)std::cout<<"tick="<<n->s.tick<<" health="<<n->dwarves[0].health<<" kit state="<<n->items[kit].state<<" tile="<<n->items[kit].tile<<" worker="<<n->dwarves[1].x<<","<<n->dwarves[1].y<<","<<n->dwarves[1].z<<" routes="<<n->generalDigs.size()<<std::endl;}
 std::cout<<"rebuilt="<<rebuilt<<" recovered="<<recovered<<" original kit="<<kit<<" final kit="<<n->builtKits.at(destroyed).item<<std::endl;
 CHECK(rebuilt>0&&recovered>0&&n->rescueRecovered==1&&n->dwarves[0].health&&n->dwarves[1].health);
 if(dependent){CHECK(usedRebuiltEdge&&rebuilt<recovered&&n->builtKits.at(destroyed).item==4&&n->items[kit].state!=4&&n->items[kit].uid==kit+1&&n->items.size()==6);}else CHECK(n->builtKits.at(destroyed).item==kit&&n->items.size()==5);
 CHECK(checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,dependent?"stair_reconstruction_dependent_emergency":"stair_reconstruction_offset_emergency"));return 0;
}
int main(int argc,char** argv){std::string mode=argc>1?argv[1]:"collapse";return mode=="dependent"?emergency_repair(true):mode=="emergency"?emergency_repair(false):mode=="activation"?activation():repair(mode=="collapse");}
