#include <string>
#define FE_VERTICAL_ACCESS_NO_MAIN
#include "structural_vertical_access.cpp"
#undef FE_VERTICAL_ACCESS_NO_MAIN
static bool complete_enable(DFWorld* n){return vertical_enable(n)&&!df_enable_stacked_access(n)&&!df_enable_mixed_level_access(n)&&!df_enable_extended_approach(n)&&!df_enable_complete_prefix_access(n);}
static bool stairs(DFWorld* n,int x,int y,int z){return (!n->solid(n->index(x,y,z))||!df_fluid_excavate(n,x,y,z))&&!df_set_stairs(n,x,y,z);}
static bool disaster(DFWorld* n,int x,int y,int z){for(auto xy:std::array<std::pair<int,int>,4>{{{1,0},{-1,0},{0,1},{0,-1}}})if(df_place_wall(n,x+xy.first,y+xy.second,z))return false;return !df_supply_structural_item(n,4,x,y,z+1);}
static int replacement(){
 DFConfig c{32,32,8,3,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();int x=14,y=14,z=n->dwarves[0].z,mid=z+1,sz=z+2;
 CHECK(df_enable_complete_prefix_access(n)==-2&&complete_enable(n));
 for(int dir:{1,-1}){CHECK(stairs(n,x+dir*6,y,sz));for(int i=2;i<=6;++i)CHECK(stairs(n,x+dir*i,y,mid));CHECK(stairs(n,x+dir*2,y,z));}
 for(int j=0;j<3;++j){auto& d=n->dwarves[j];d.x=x+(j==1?6:j==2?-6:0);d.y=y;d.z=j?sz:z;}
 auto initial=snap(n);CHECK(initial[4]==95);w.reset(df_load(initial.data(),initial.size()));CHECK(w&&snap(w.get())==initial);n=w.get();CHECK(!df_journal_begin(n)&&disaster(n,x,y,z));
 CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&n->burial->buried(1)&&n->generalDigs.size()==1&&n->generalDigs[0].worker==2&&n->dwarves[1].z==mid);
 auto cp=snap(n);World r(df_load(cp.data(),cp.size()),df_destroy);CHECK(r&&snap(r.get())==cp);
 {auto bad=cp;overwrite(bad,32,UINT32_MAX);World invalid(df_load(bad.data(),bad.size()),df_destroy);CHECK(!invalid);}
 // Controlled helper qualification on copies of the known safe active route;
 // no movement is committed and the authoritative replay scenario is unchanged.
 {auto old=cp;overwrite(old,4,94);World newer(df_load(cp.data(),cp.size()),df_destroy),older(df_load(old.data(),old.size()),df_destroy);CHECK(newer&&older);
  auto active=newer->generalDigs.front();std::vector<int> prefix;for(int a:active.path){prefix.push_back(a);if(newer->pos(a)[2]==z)break;}CHECK(!prefix.empty()&&newer->pos(prefix.back())[2]==z);
  for(auto q:{newer.get(),older.get()}){q->generalDigs.clear();q->rescueWorked.clear();}
  CHECK(newer->general_live(active));bool boundary=false,any=false;
  for(unsigned limit=1;limit<=256&&!boundary;++limit){unsigned a=limit,b=limit;DFWorld::GeneralDig nr{},lr{};newer->accessSearchOps=older->accessSearchOps=0;bool now=newer->access_alternative(1,2,a,nr,&prefix),before=older->access_alternative(1,2,b,lr,&prefix);any|=now;if(now&&!before&&!a){boundary=true;std::cout<<"queued endpoint accepted at exact allowance="<<limit<<std::endl;CHECK(newer->general_live(nr));}}
  std::cout<<"alternative helper any="<<any<<" boundary="<<boundary<<std::endl;CHECK(boundary);
 }

 DFCommand malformed{0,121,1,0,0};CHECK(!df_replay(initial.data(),initial.size(),&malformed,1,0));
 for(auto q:{n,r.get()})CHECK(!df_remove_stairs(q,x+2,y,mid)&&q->generalDigs.empty());
 bool replaced=false;for(int t=0;t<65&&n->burial->buried(1);++t){CHECK(!df_step(n,1)&&!df_step(r.get(),1)&&snap(n)==snap(r.get())&&!df_audit_logistics(n)&&n->accessSearchOps<=4096);for(auto& g:n->generalDigs)if(g.worker==3&&g.victim==1){if(!replaced)std::cout<<"replacement admitted tick="<<n->s.tick<<std::endl;replaced=true;}}
 CHECK(replaced&&!n->burial->buried(1)&&n->rescueRecovered==1&&n->items.size()==1&&n->items[0].uid==1&&std::all_of(n->dwarves.begin(),n->dwarves.end(),[](auto& d){return d.health>0;})&&checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,"complete_prefix_replacement"));
 std::cout<<"replacement rescue recovered tick="<<n->s.tick<<" vertical movements="<<n->accessVerticalAdmissions<<std::endl;return 0;
}
static int physical_offset(){
 DFConfig c{32,32,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();int x=14,y=14,z=n->dwarves[0].z,mid=z+1,sz=z+2;
 CHECK(complete_enable(n));auto start=snap(n);CHECK(!df_journal_begin(n));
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
 CHECK(checkpoint(n)&&replay(n,start)&&write_extended_fixture(n,start,"complete_prefix_physical_construction"));
 for(size_t j=0;j<2;++j){n->release(j);n->drop_haul(j);n->release_build(j);n->release_nutrition(j);auto& d=n->dwarves[j];d.x=x+(j?6:0);d.y=y;d.z=j?sz:z;}
 auto initial=snap(n);w.reset(df_load(initial.data(),initial.size()));CHECK(w&&snap(w.get())==initial);n=w.get();CHECK(!df_journal_begin(n)&&disaster(n,x,y,z));
 CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&n->burial->buried(1)&&n->generalDigs.size()==1&&n->dwarves[1].z==mid);
 auto cp=snap(n);World r(df_load(cp.data(),cp.size()),df_destroy);CHECK(r&&snap(r.get())==cp);
 for(int t=0;t<65&&n->burial->buried(1);++t)CHECK(!df_step(n,1)&&!df_step(r.get(),1)&&snap(n)==snap(r.get())&&!df_audit_logistics(n)&&n->accessSearchOps<=4096);
 CHECK(n->rescueRecovered==1&&n->accessVerticalAdmissions==2&&n->items.size()==5&&n->items.back().uid==5&&n->dwarves[0].health&&n->dwarves[1].health);
 for(auto p:sites)CHECK(!n->builtKits.at(n->index(p[0],y,p[1])).destroyed);
 CHECK(checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,"complete_prefix_physical_rescue"));std::cout<<"physical offset rescue tick="<<n->s.tick<<" four kits preserved"<<std::endl;return 0;
}
static int dense_prefix(){
 DFConfig c{32,32,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();int x=14,y=14,z=n->dwarves[0].z,sz=z+3;
 CHECK(complete_enable(n));
 // Fully connected off-level planes, but no usable victim-level stair exit.
 for(int l=z+1;l<=sz;++l)for(int dx=-4;dx<=4;++dx)for(int dy=-4;dy<=4;++dy)if(std::abs(dx)+std::abs(dy)<=4&&(dx||dy||l!=z+1))CHECK(stairs(n,x+dx,y+dy,l));
 n->dwarves[0].x=x;n->dwarves[0].y=y;n->dwarves[0].z=z;n->dwarves[1].x=x;n->dwarves[1].y=y;n->dwarves[1].z=sz;
 auto initial=snap(n);w.reset(df_load(initial.data(),initial.size()));CHECK(w);n=w.get();auto old=initial;overwrite(old,4,94);World legacy(df_load(old.data(),old.size()),df_destroy);CHECK(legacy&&!legacy->completePrefixAccess&&legacy->extendedApproach);
 CHECK(!df_journal_begin(n));for(auto q:{n,legacy.get()})CHECK(disaster(q,x,y,z));
 CHECK(!df_step(n,1)&&!df_step(legacy.get(),1)&&!df_audit_logistics(n)&&n->burial->buried(1)&&legacy->burial->buried(1)&&n->generalDigs.empty()&&legacy->generalDigs.empty());
 std::cout<<"dense prefix counted operations new="<<n->accessSearchOps<<" legacy="<<legacy->accessSearchOps<<std::endl;
 CHECK(n->accessSearchOps==legacy->accessSearchOps&&n->accessSearchOps<=4096);
 CHECK(n->access_prefix_probe_bound(n->index(x,y,sz),n->index(x,y,z))==450);
 auto cp=snap(n);World r(df_load(cp.data(),cp.size()),df_destroy);CHECK(r&&snap(r.get())==cp);
 for(auto q:{n,r.get(),legacy.get()})CHECK(stairs(q,x+2,y,z)&&!df_remove_stairs(q,x+1,y,z+1)&&q->access_barrier_safe(q->index(x+1,y,z)));
 for(int t=0;t<65&&n->burial->buried(1);++t)CHECK(!df_step(n,1)&&!df_step(r.get(),1)&&snap(n)==snap(r.get())&&!df_audit_logistics(n)&&n->accessSearchOps<=4096);
 CHECK(n->rescueRecovered==1&&n->dwarves[0].health&&n->dwarves[1].health&&checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,"complete_prefix_dense"));std::cout<<"dense prefix recovered tick="<<n->s.tick<<std::endl;return 0;
}
static int adaptive_prefix_budget(){
 DFConfig c{48,48,8,65,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();const int x=24,y=24,z=n->dwarves[0].z,mid=z-1,sz=z-2;
 CHECK(vertical_enable(n)&&!df_enable_stacked_access(n)&&!df_enable_mixed_level_access(n)&&!df_enable_extended_approach(n)&&!df_enable_complete_prefix_access(n));
 auto stair=[&](int a,int b,int l){if(n->solid(n->index(a,b,l))&&df_fluid_excavate(n,a,b,l))return false;return !df_set_stairs(n,a,b,l);};
 for(int i=-6;i<=-2;++i)for(int j=-2;j<=2;++j)CHECK(stair(x+i,y+j,mid));
 for(auto p:std::array<std::pair<int,int>,4>{{{x+3,sz},{x+3,mid},{x+2,mid},{x+2,z}}})CHECK(stair(p.first,y,p.second));
 n->dwarves[0].x=x;n->dwarves[0].y=y;n->dwarves[0].z=z;
 for(size_t j=1;j+1<n->dwarves.size();++j){auto& d=n->dwarves[j];d.x=x-4;d.y=y;d.z=mid;}
 auto& rescuer=n->dwarves.back();rescuer.x=x+3;rescuer.y=y;rescuer.z=sz;
 auto initial=snap(n);auto old=initial;overwrite(old,4,94);World legacy(df_load(old.data(),old.size()),df_destroy);CHECK(legacy);w.reset(df_load(initial.data(),initial.size()));CHECK(w&&snap(w.get())==initial);n=w.get();CHECK(!df_journal_begin(n));
 for(auto q:{n,legacy.get()})CHECK(disaster(q,x,y,z));
 CHECK(!df_step(n,1)&&!df_step(legacy.get(),1)&&!df_audit_logistics(n)&&n->generalDigs.empty()&&n->accessFrontiers.count(1)&&legacy->accessFrontiers.count(1));
 auto cursor=n->accessFrontiers.at(1).durableWorker;auto peak=n->accessSearchOps;
 std::cout<<"budget first tick probes="<<peak<<" cursor="<<cursor<<std::endl;
 std::cout<<"legacy cursor="<<legacy->accessFrontiers.at(1).durableWorker<<" legacy probes="<<legacy->accessSearchOps<<std::endl;CHECK(cursor>legacy->accessFrontiers.at(1).durableWorker&&cursor<65&&peak<=4096);
 auto cp=snap(n);World r(df_load(cp.data(),cp.size()),df_destroy);CHECK(r&&snap(r.get())==cp&&r->accessFrontiers.at(1).durableWorker==cursor);
 bool admitted=false;for(int t=0;t<80&&n->burial->buried(1);++t){CHECK(!df_step(n,1)&&!df_step(r.get(),1)&&snap(n)==snap(r.get())&&!df_audit_logistics(n)&&n->accessSearchOps<=4096);peak=std::max(peak,n->accessSearchOps);for(auto& d:n->generalDigs)admitted|=d.victim==1&&d.worker==65;}
 std::cout<<"budget peak="<<peak<<" recovered tick="<<n->s.tick<<" assigned worker65="<<admitted<<std::endl;
 CHECK(admitted&&n->rescueRecovered==1&&!n->burial->buried(1)&&n->dwarves[0].health&&n->items.size()==1&&n->items[0].uid==1&&checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,"complete_prefix_adaptive_budget"));return 0;
}
static int activation(){DFConfig c{32,32,8,2,42};World w(df_create(&c),df_destroy);CHECK(w&&vertical_enable(w.get())&&!df_enable_stacked_access(w.get())&&!df_enable_mixed_level_access(w.get())&&!df_enable_extended_approach(w.get()));auto initial=snap(w.get());CHECK(initial[4]==94&&!df_journal_begin(w.get())&&!df_enable_complete_prefix_access(w.get())&&!df_enable_complete_prefix_access(w.get()));auto cp=snap(w.get());CHECK(cp[4]==95&&checkpoint(w.get())&&replay(w.get(),initial)&&write_extended_fixture(w.get(),initial,"complete_prefix_activation"));return 0;}
int main(int argc,char** argv){std::string mode=argc>1?argv[1]:"replacement";return mode=="physical"?physical_offset():mode=="activation"?activation():mode=="dense"?dense_prefix():mode=="budget"?adaptive_prefix_budget():replacement();}
