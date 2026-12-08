#include <string>
#define FE_MANAGED_ACCESS_NO_MAIN
#include "structural_managed_access.cpp"
#undef FE_MANAGED_ACCESS_NO_MAIN
static bool vertical_enable(DFWorld* n){return managed_enable(n)&&!df_enable_cooled_access(n)&&!df_enable_adaptive_access(n)&&!df_enable_reactive_access(n)&&!df_enable_precise_access(n)&&!df_enable_vertical_access(n)&&!df_enable_vertical_access(n);}
static int vertical_fixture(bool descending){
 DFConfig c{32,32,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();const int x=14,y=14,z=n->dwarves[0].z,sz=z+(descending?1:-1),sx=x+2;
 CHECK(sz>=0&&sz<c.levels&&df_enable_vertical_access(n)==-2&&vertical_enable(n));
 if(n->solid(n->index(sx,y,sz)))CHECK(!df_fluid_excavate(n,sx,y,sz));
 CHECK(!df_set_stairs(n,sx,y,z)&&!df_set_stairs(n,sx,y,sz));
 n->dwarves[0].x=x;n->dwarves[0].y=y;n->dwarves[0].z=z;
 n->dwarves[1].x=sx;n->dwarves[1].y=y;n->dwarves[1].z=sz;
 CHECK(n->access_vertical_edge(n->index(sx,y,sz),n->index(sx,y,z))&&!df_audit_logistics(n));
 auto initial=snap(n);CHECK(initial[4]==91);
 {std::vector<uint8_t> inner(initial.begin()+12,initial.end()-4);World activated(df_load(inner.data(),inner.size()),df_destroy);CHECK(activated&&!df_journal_begin(activated.get())&&!df_enable_vertical_access(activated.get())&&snap(activated.get())==initial&&replay(activated.get(),inner));if(!descending)CHECK(write_extended_fixture(activated.get(),inner,"vertical_activation"));}w.reset(df_load(initial.data(),initial.size()));CHECK(w&&snap(w.get())==initial);n=w.get();
 {World blocked(df_load(initial.data(),initial.size()),df_destroy);CHECK(blocked);CHECK(!df_remove_stairs(blocked.get(),sx,y,z)&&!blocked->access_vertical_edge(blocked->index(sx,y,sz),blocked->index(sx,y,z)));}
 {World blocked(df_load(initial.data(),initial.size()),df_destroy);CHECK(blocked);CHECK(!df_add_water(blocked.get(),sx,y,z)&&!blocked->access_vertical_edge(blocked->index(sx,y,sz),blocked->index(sx,y,z)));}
 {auto bad=initial;overwrite(bad,16,89);World invalid(df_load(bad.data(),bad.size()),df_destroy);CHECK(!invalid);}
 DFCommand malformed{0,117,1,0,0};CHECK(!df_replay(initial.data(),initial.size(),&malformed,1,0));
 World legacy(df_load(initial.data()+12,initial.size()-16),df_destroy);CHECK(legacy&&!legacy->verticalAccess&&legacy->preciseAccess);
 CHECK(!df_journal_begin(n));
 for(auto q:{n,legacy.get()}){for(auto xy:std::array<std::pair<int,int>,4>{{{1,0},{-1,0},{0,1},{0,-1}}})CHECK(!df_place_wall(q,x+xy.first,y+xy.second,z));CHECK(!df_supply_structural_item(q,4,x,y,z+1));}
 CHECK(!df_step(n,1)&&!df_step(legacy.get(),1)&&!df_audit_logistics(n));
 std::cout<<"direction="<<(descending?"down":"up")<<" z="<<z<<" origin="<<sz<<" new admissions="<<n->accessVerticalAdmissions<<" routes="<<n->generalDigs.size()<<" legacy routes="<<legacy->generalDigs.size()<<" worker z="<<n->dwarves[1].z<<std::endl;
 CHECK(n->burial->buried(1)&&n->accessVerticalAdmissions==1&&n->generalDigs.size()==1&&n->generalDigs[0].worker==2&&n->dwarves[1].z==z&&legacy->generalDigs.empty());
 auto cp=snap(n);World restored(df_load(cp.data(),cp.size()),df_destroy);CHECK(restored&&snap(restored.get())==cp);
 for(int t=0;t<50&&n->burial->buried(1);++t)CHECK(!df_step(n,1)&&!df_step(restored.get(),1)&&snap(n)==snap(restored.get())&&!df_audit_logistics(n)&&n->accessSearchOps<=4096);
 CHECK(!n->burial->buried(1)&&n->rescueRecovered==1&&n->items.size()==1&&n->items[0].uid==1&&n->dwarves[0].health&&n->dwarves[1].health&&checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,descending?"vertical_descent":"vertical_ascent"));
 std::cout<<"victim recovered tick="<<n->s.tick<<" original masonry UID="<<n->items[0].uid<<" PASS"<<std::endl;return 0;
}
static int physical_stairs(){
 DFConfig c{32,32,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();const int x=14,y=14,z=n->dwarves[0].z,sx=x+2,lower=n->index(sx,y,z),upper=n->index(sx,y,z+1);
 CHECK(vertical_enable(n)&&!df_place_wall(n,sx+1,y,z)&&!df_set_stairs(n,sx+2,y,z)&&!df_set_stairs(n,sx+2,y,z+1));
 for(int a:{lower,upper}){auto p=n->pos(a);CHECK(!df_designate_structural_stair(n,p[0],p[1],p[2],0,a==lower?1:2)&&!df_supply_structural_item(n,4,1,1,z));for(int t=0;t<500&&!n->builtKits.count(a);++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));CHECK(n->builtKits.count(a)&&!n->builtKits.at(a).destroyed);}
 CHECK(n->tiles[lower].stairs==2&&n->tiles[upper].stairs==3&&n->access_vertical_edge(upper,lower));
 for(size_t j=0;j<2;++j){n->release(j);n->drop_haul(j);n->release_build(j);n->release_nutrition(j);}
 n->dwarves[0].x=x;n->dwarves[0].y=y;n->dwarves[0].z=z;n->dwarves[1].x=sx;n->dwarves[1].y=y;n->dwarves[1].z=z+1;
 auto initial=snap(n);w.reset(df_load(initial.data(),initial.size()));CHECK(w);n=w.get();CHECK(!df_audit_logistics(n)&&!df_journal_begin(n));
 {World blocked(df_load(initial.data(),initial.size()),df_destroy);CHECK(blocked&&!df_fluid_excavate(blocked.get(),sx,y,z-1)&&blocked->builtKits.at(lower).destroyed&&blocked->builtKits.at(upper).destroyed&&!blocked->access_vertical_edge(upper,lower));}
 for(auto xy:std::array<std::pair<int,int>,4>{{{1,0},{-1,0},{0,1},{0,-1}}})CHECK(!df_place_wall(n,x+xy.first,y+xy.second,z));CHECK(!df_supply_structural_item(n,4,x,y,z+1));
 CHECK(!df_step(n,1)&&!df_audit_logistics(n));std::cout<<"physical stair admission tick="<<n->s.tick<<" vertical="<<n->accessVerticalAdmissions<<" routes="<<n->generalDigs.size()<<std::endl;
 CHECK(n->burial->buried(1)&&n->accessVerticalAdmissions==1&&n->generalDigs.size()==1&&n->generalDigs[0].worker==2&&n->dwarves[1].z==z);
 auto cp=snap(n);World r(df_load(cp.data(),cp.size()),df_destroy);CHECK(r&&snap(r.get())==cp);
 for(int t=0;t<50&&n->burial->buried(1);++t)CHECK(!df_step(n,1)&&!df_step(r.get(),1)&&snap(n)==snap(r.get())&&!df_audit_logistics(n));
 CHECK(!n->burial->buried(1)&&n->rescueRecovered==1&&n->items.size()==3&&n->items[2].uid==3&&!n->builtKits.at(lower).destroyed&&!n->builtKits.at(upper).destroyed&&n->dwarves[0].health&&n->dwarves[1].health);
 std::cout<<"physical stairs recovered tick="<<n->s.tick<<"; original stair kits 1,2 preserved; debris UID 3"<<std::endl;
 CHECK(checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,"vertical_physical_stairs"));return 0;
}
static int mixed_levels(){
 DFConfig c{64,64,8,512,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();int z=n->dwarves[0].z;CHECK(vertical_enable(n));
 const int xs[]={14,44},ys[]={14,44};
 for(int i=0;i<2;++i){int x=xs[i],y=ys[i],sz=z+(i?1:-1);if(n->solid(n->index(x+2,y,sz)))CHECK(!df_fluid_excavate(n,x+2,y,sz));CHECK(!df_set_stairs(n,x+2,y,z)&&!df_set_stairs(n,x+2,y,sz));auto& v=n->dwarves[2*i];auto& r=n->dwarves[2*i+1];v.x=x;v.y=y;v.z=z;r.x=x+2;r.y=y;r.z=sz;}
 for(size_t j=4;j<n->dwarves.size();++j){auto& d=n->dwarves[j];d.x=60;d.y=4;d.z=z;}
 auto initial=snap(n);w.reset(df_load(initial.data(),initial.size()));CHECK(w);n=w.get();CHECK(!df_audit_logistics(n)&&!df_journal_begin(n));
 for(int i=0;i<2;++i){for(auto xy:std::array<std::pair<int,int>,4>{{{1,0},{-1,0},{0,1},{0,-1}}})CHECK(!df_place_wall(n,xs[i]+xy.first,ys[i]+xy.second,z));CHECK(!df_supply_structural_item(n,4,xs[i],ys[i],z+1));}
 CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&n->accessVerticalAdmissions==2&&n->generalDigs.size()==2&&n->burial->buried(1)&&n->burial->buried(3));
 auto cp=snap(n);World r(df_load(cp.data(),cp.size()),df_destroy);CHECK(r&&snap(r.get())==cp);
 for(int t=0;t<60&&n->rescueRecovered<2;++t){CHECK(!df_step(n,1)&&!df_step(r.get(),1)&&!df_audit_logistics(n)&&n->accessSearchOps<=4096);if(t%5==0)CHECK(snap(n)==snap(r.get()));}
 CHECK(n->rescueRecovered==2&&snap(n)==snap(r.get()));std::cout<<"512 workers: two vertical admissions, two victims recovered tick="<<n->s.tick<<std::endl;
 for(int i=0;i<2;++i)CHECK(!df_designate_structural_stockpile(n,xs[i]+3,ys[i]+1,z));
 for(int t=0;t<250&&(n->items[0].state!=3||n->items[1].state!=3);++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));
 CHECK(n->items.size()==2&&n->items[0].uid==1&&n->items[1].uid==2&&n->items[0].state==3&&n->items[1].state==3&&std::all_of(n->dwarves.begin(),n->dwarves.end(),[](const auto& d){return d.health>0;})&&checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,"vertical_mixed_512"));
 std::cout<<"512 workers alive, both original kits stored tick="<<n->s.tick<<std::endl;return 0;
}
static int vertical_wake(){
 DFConfig c{96,96,8,74,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();int z=n->dwarves[0].z;CHECK(vertical_enable(n));
 for(int i=0;i<72;++i){n->dwarves[i].x=7+10*(i%9);n->dwarves[i].y=7+10*(i/9);}n->dwarves[72].x=9;n->dwarves[72].y=7;n->dwarves[73].x=92;n->dwarves[73].y=92;
 const uint32_t id=30;const auto v=n->dwarves[id-1];int x=v.x-5,y=v.y+4,ax=x+1,az=z+1;
 CHECK(!df_set_stairs(n,x,y,az)&&!df_set_stairs(n,ax,y,az)&&!df_set_stairs(n,ax,y,z));
 for(int i=0;i<72;++i){auto d=n->dwarves[i];for(auto xy:std::array<std::pair<int,int>,4>{{{1,0},{-1,0},{0,1},{0,-1}}}){CHECK(!df_place_wall(n,d.x+xy.first,d.y+xy.second,z));if(!i||xy.first==1)CHECK(!df_place_wall(n,d.x+xy.first,d.y+xy.second,z+1));}CHECK(!df_supply_structural_item(n,4,d.x,d.y,z+1));}
 for(auto xy:std::array<std::pair<int,int>,3>{{{10,7},{9,6},{9,8}}})CHECK(!df_place_wall(n,xy.first,xy.second,z));
 for(auto xy:std::array<std::pair<int,int>,4>{{{93,92},{91,92},{92,93},{92,91}}})CHECK(!df_place_wall(n,xy.first,xy.second,z));
 for(int t=0;t<40&&n->accessCooldown.empty();++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));
 CHECK(n->accessCooldown.count(id));auto& d=n->dwarves[73];n->release(73);n->drop_haul(73);n->release_build(73);n->release_nutrition(73);d.x=x;d.y=y;d.z=az;
 auto initial=snap(n);w.reset(df_load(initial.data(),initial.size()));CHECK(w);n=w.get();World legacy(df_load(initial.data()+12,initial.size()-16),df_destroy);CHECK(legacy&&legacy->accessCooldown.count(id));
 CHECK(!df_audit_logistics(n)&&!df_journal_begin(n));for(auto q:{n,legacy.get()})CHECK(!df_designate_structural_stockpile(q,ax,y+1,z)&&!df_supply_structural_item(q,4,ax+1,y,z));bool found=false;
 for(int t=0;t<8&&n->accessCooldown.count(id);++t){auto before=n->reactive_worker_origins();auto prior=n->accessWorkerWakeups;CHECK(!df_step(n,1)&&!df_step(legacy.get(),1)&&!df_audit_logistics(n));auto after=n->reactive_worker_origins();
  std::cout<<"vertical wake tick="<<n->s.tick<<" worker74="<<n->dwarves[73].x<<","<<n->dwarves[73].y<<","<<n->dwarves[73].z<<" cooled="<<n->accessCooldown.count(id)<<" legacy="<<legacy->accessCooldown.count(id)<<" wake="<<n->accessWorkerWakeups-prior<<std::endl;
  if(before[73]==n->index(x,y,az)&&after[73]==n->index(ax,y,az)&&!n->accessCooldown.count(id)&&legacy->accessCooldown.count(id)&&n->accessWorkerWakeups>prior){found=true;break;}
 }
 CHECK(found&&checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,"vertical_worker_arrival"));return 0;
}
#ifndef FE_VERTICAL_ACCESS_NO_MAIN
int main(int argc,char** argv){std::string mode=argc>1?argv[1]:"ascent";return mode=="physical"?physical_stairs():mode=="mixed"?mixed_levels():mode=="wake"?vertical_wake():vertical_fixture(mode=="descent");}
#endif
