#include <string>
#define FE_COST_ACCESS_NO_MAIN
#include "structural_cost_aware_access.cpp"
#undef FE_COST_ACCESS_NO_MAIN
static void write32(std::vector<uint8_t>& b,size_t o,uint32_t v){for(unsigned i=0;i<4;++i)b[o+i]=uint8_t(v>>(8*i));}
static int persistent_fixture(){
 DFConfig c{64,64,8,17,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();int z=n->dwarves[0].z;
 for(int i=0;i<16;++i){n->dwarves[i].x=7+16*(i%4);n->dwarves[i].y=7+16*(i/4);}n->dwarves[16].x=57;n->dwarves[16].y=55;
 auto initial=snap(n);CHECK(df_enable_persistent_access(n)==-2&&!df_journal_begin(n)&&enable_access(n,true)&&!df_enable_persistent_access(n)&&!df_enable_persistent_access(n));
 for(int i=0;i<16;++i){auto d=n->dwarves[i];for(auto xy:std::array<std::pair<int,int>,4>{{{1,0},{-1,0},{0,1},{0,-1}}})CHECK(!df_place_wall(n,d.x+xy.first,d.y+xy.second,z));CHECK(!df_supply_structural_item(n,4,d.x,d.y,z+1));}
 CHECK(!df_step(n,1)&&!df_audit_logistics(n));std::cout<<"tick1 pending="<<n->accessFrontiers.size()<<" pops="<<n->accessFrontierPops<<" probes="<<n->accessSearchOps<<" active="<<n->generalDigs.size()<<std::endl;
 CHECK(n->accessFrontiers.size()>=2&&n->accessFrontierPops>0&&n->accessSearchOps<=4096);auto cp=snap(n);CHECK(cp[4]==81);World restored(df_load(cp.data(),cp.size()),df_destroy);CHECK(restored&&snap(restored.get())==cp);
 for(auto& e:n->accessFrontiers){auto& f=restored->accessFrontiers.at(e.first);CHECK(e.second.popped==f.popped&&e.second.nodes.size()==f.nodes.size()&&e.second.pending.size()==f.pending.size());auto q=e.second.pending,p=f.pending;while(!q.empty()){CHECK(q.top()==p.top());q.pop();p.pop();}for(size_t j=0;j<f.nodes.size();++j){auto a=f.nodes[j],b=e.second.nodes[j];CHECK(a.tile==b.tile&&a.parent==b.parent&&a.depth==b.depth&&a.walls==b.walls);}}
 {World cancelled(df_load(cp.data(),cp.size()),df_destroy);CHECK(cancelled&&cancelled->accessFrontiers.count(1)&&!df_fluid_excavate(cancelled.get(),7,7,z)&&!cancelled->accessFrontiers.count(1)&&!df_audit_logistics(cancelled.get())&&checkpoint(cancelled.get()));}
 auto reject=[&](size_t off,uint32_t value){auto bad=cp;write32(bad,off,value);fix_checksum(bad);World invalid(df_load(bad.data(),bad.size()),df_destroy);return !invalid;};
 CHECK(reject(12,1001)&&reject(16,0)&&reject(76,1)&&reject(20,UINT32_MAX)&&reject(20,uint32_t(n->index(8,7,z)))&&reject(24,0)&&reject(24,725)&&reject(28+11*4,0x80000000));DFCommand malformed{0,107,1,0,0};CHECK(!df_replay(initial.data(),initial.size(),&malformed,1,0));
 // A local wall change, not an unrelated mutation, must reset the affected search.
 CHECK(n->accessFrontiers.count(1)&&n->accessFrontiers.count(2));auto before1=n->accessFrontiers.at(1).popped,before2=n->accessFrontiers.at(2).popped;
 CHECK(!df_place_wall(n,7,9,z)&&!df_place_wall(restored.get(),7,9,z));
 CHECK(!df_step(n,1)&&!df_step(restored.get(),1)&&snap(n)==snap(restored.get())&&!df_audit_logistics(n));
 std::cout<<"tick2 resumed="<<n->accessFrontierResumes<<" reset="<<n->accessFrontierRestarts<<" p1="<<n->accessFrontiers.at(1).popped<<" p2="<<n->accessFrontiers.at(2).popped<<std::endl;
 CHECK(n->accessFrontierRestarts>=1&&n->accessFrontierResumes>=1&&n->accessFrontiers.at(1).popped<=before1&&n->accessFrontiers.at(2).popped>before2);
 for(int t=0;t<40&&n->burial->buried(16);++t){CHECK(!df_step(n,1)&&!df_step(restored.get(),1)&&snap(n)==snap(restored.get())&&!df_audit_logistics(n)&&n->accessSearchOps<=4096);}
 CHECK(!n->burial->buried(16)&&n->dwarves[15].health&&checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,"persistent_access_budget"));std::cout<<"victim16 rescued tick="<<n->s.tick<<std::endl;return 0;
}
static int large(){
 DFConfig c{64,64,8,512,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();int z=n->dwarves[0].z;
 const int xs[]={18,46},ys[]={18,46};for(int i=0;i<2;++i){auto& v=n->dwarves[2*i];auto& d=n->dwarves[2*i+1];v.x=xs[i];v.y=ys[i];d.x=xs[i]+4;d.y=ys[i]+2;}
 auto initial=snap(n);CHECK(!df_journal_begin(n)&&enable_access(n,true)&&!df_enable_persistent_access(n));
 for(int i=0;i<2;++i){for(int x=-2;x<=2;++x)for(int y=-2;y<=2;++y)if(x||y)CHECK(!df_place_wall(n,xs[i]+x,ys[i]+y,z));CHECK(!df_supply_structural_item(n,4,xs[i],ys[i],z+1));}
 CHECK(!df_step(n,1)&&n->burial->buried(1)&&n->burial->buried(3)&&!df_audit_logistics(n));auto cp=snap(n);World r(df_load(cp.data(),cp.size()),df_destroy);CHECK(r&&snap(r.get())==cp);
 unsigned peak=0,resumed=0;for(int t=0;t<120&&n->rescueRecovered<2;++t){CHECK(!df_step(n,1)&&!df_step(r.get(),1)&&!df_audit_logistics(n)&&n->accessSearchOps<=4096);peak=std::max(peak,unsigned(n->generalDigs.size()));resumed+=n->accessFrontierResumes;if(t%10==0)CHECK(snap(n)==snap(r.get()));}
 std::cout<<"large recovered="<<n->rescueRecovered<<" peak="<<peak<<" resumed="<<resumed<<" tick="<<n->s.tick<<std::endl;CHECK(n->rescueRecovered==2&&snap(n)==snap(r.get())&&resumed>0);
 for(int i=0;i<2;++i)CHECK(!df_designate_structural_stockpile(n,xs[i]+5,ys[i]+3,z));
 for(int t=0;t<250&&(n->items[0].state!=3||n->items[1].state!=3);++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));
 CHECK(n->items.size()==2&&n->items[0].uid==1&&n->items[1].uid==2&&n->items[0].state==3&&n->items[1].state==3&&std::all_of(n->dwarves.begin(),n->dwarves.end(),[](const auto& d){return d.health>0;})&&checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,"persistent_access_512"));
 std::cout<<"512 original kits stored tick="<<n->s.tick<<std::endl;return 0;
}
static int interruption(int variant){
 DFConfig c{32,32,8,4,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();int x=14,y=14,z=n->dwarves[0].z;
 const int dx[][4]={{0,4,5,4},{0,4,-4,5},{0,3,-3,0},{0,4,-4,0},{0,3,0,-3}},dy[][4]={{0,2,2,3},{0,2,0,2},{0,0,0,4},{0,2,2,-4},{0,0,3,0}};for(int i=0;i<4;++i){n->dwarves[i].x=x+dx[variant][i];n->dwarves[i].y=y+dy[variant][i];}
 auto initial=snap(n);CHECK(!df_journal_begin(n)&&enable_access(n,true)&&!df_enable_persistent_access(n));
 for(int a=-2;a<=2;++a)for(int b=-2;b<=2;++b)if(a||b)CHECK(!df_place_wall(n,x+a,y+b,z));CHECK(!df_supply_structural_item(n,4,x,y,z+1));
 for(int t=0;t<30&&(n->generalDigs.empty()||n->generalDigs[0].progress<4);++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));
 CHECK(n->generalDigs.size()==1&&n->generalDigs[0].progress==4&&n->generalDigs[0].victim==1);auto active=n->generalDigs[0];std::cout<<"active worker="<<active.worker<<" tick="<<n->s.tick<<std::endl;auto d=n->dwarves[active.worker-1];
 CHECK(!df_supply_structural_item(n,4,d.x,d.y,d.z+1)&&!df_step(n,1)&&n->burial->buried(active.worker)&&n->burial->buried(1)&&!df_audit_logistics(n));
 auto cp=snap(n);World r(df_load(cp.data(),cp.size()),df_destroy);CHECK(r&&snap(r.get())==cp);
 bool replacement=false;auto observe=[&](){for(auto& e:n->generalDigs)replacement|=e.victim==1&&e.worker!=active.worker;for(auto& e:n->rescueJobs.jobs())replacement|=e.second.victim==1&&e.second.worker!=active.worker;};observe();
 for(int t=0;t<100&&n->rescueRecovered<2;++t){CHECK(!df_step(n,1)&&!df_step(r.get(),1)&&!df_audit_logistics(n)&&snap(n)==snap(r.get()));observe();}
 std::cout<<"interruption replacement="<<replacement<<" recovered="<<n->rescueRecovered<<" tick="<<n->s.tick<<std::endl;
 CHECK(replacement&&n->rescueRecovered==2&&n->generalDigs.empty()&&n->accessFrontiers.empty()&&std::all_of(n->dwarves.begin(),n->dwarves.end(),[](auto& d){return d.health>0;})&&n->items.size()==2&&n->items[0].uid==1&&n->items[1].uid==2&&checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,"persistent_access_replacement"));return 0;
}
// Setup a completed physical staircase, then checkpoint controlled worker
// positions. All disaster operations following that initial checkpoint are public.
static int structure_interruption(){
 DFConfig c{32,32,8,8,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();CHECK(enable_access(n,true)&&!df_enable_persistent_access(n));int x=14,y=14,z=n->dwarves[0].z,stair=n->index(x+3,y,z),landing=n->index(x+3,y,z-1);
 CHECK(!df_designate_structural_stair(n,x+3,y,z,0,1)&&!df_supply_structural_item(n,4,1,1,z));for(int t=0;t<500&&!n->builtKits.count(stair);++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));CHECK(n->builtKits.count(stair)&&!n->builtKits.at(stair).destroyed);auto kit=n->items[0].uid;
 CHECK(!df_fluid_excavate(n,x+3,y+1,z-1)&&!df_set_stairs(n,x+3,y+1,z-1)&&!df_set_stairs(n,x+3,y+1,z));
 const int dx[]={0,3,-5,-5,5,5,6,6},dy[]={0,0,0,1,2,3,0,1};for(int i=0;i<8;++i){n->dwarves[i].x=x+dx[i];n->dwarves[i].y=y+dy[i];n->dwarves[i].z=z;n->release(i);}
 auto initial=snap(n);w.reset(df_load(initial.data(),initial.size()));CHECK(w);n=w.get();CHECK(!df_audit_logistics(n)&&!df_journal_begin(n));
 for(int a=-2;a<=2;++a)for(int b=-2;b<=2;++b)if(a||b)CHECK(!df_place_wall(n,x+a,y+b,z));CHECK(!df_supply_structural_item(n,4,x,y,z+1));
 for(int t=0;t<20&&(n->generalDigs.empty()||n->generalDigs[0].progress<4);++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));
 CHECK(n->generalDigs.size()==1&&n->generalDigs[0].progress==4&&n->generalDigs[0].victim==1);auto active=n->generalDigs[0];auto d=n->dwarves[active.worker-1];std::cout<<"actual stair="<<stair<<" worker="<<active.worker<<" tile="<<n->index(d.x,d.y,d.z)<<" tick="<<n->s.tick<<std::endl;CHECK(n->index(d.x,d.y,d.z)==stair);
 CHECK(!df_fluid_excavate(n,x+3,y,z-1)&&n->builtKits.at(stair).destroyed);for(int k=0;k<3;++k)CHECK(!df_add_water(n,x+3,y,z-1));
 CHECK(!df_step(n,1)&&n->burial->buried(active.worker)&&n->burial->buried(1)&&n->items[0].uid==kit&&n->items[0].tile==landing&&conserved(n)&&!df_audit_logistics(n));
 auto cp=snap(n);World r(df_load(cp.data(),cp.size()),df_destroy);CHECK(r&&snap(r.get())==cp);
 bool replacement=false;auto observe=[&](){for(auto& e:n->generalDigs)replacement|=e.victim==1&&e.worker!=active.worker;for(auto& e:n->rescueJobs.jobs())replacement|=e.second.victim==1&&e.second.worker!=active.worker;};observe();
 for(int t=0;t<100&&n->rescueRecovered<2;++t){CHECK(!df_step(n,1)&&!df_step(r.get(),1)&&!df_audit_logistics(n)&&snap(n)==snap(r.get())&&conserved(n));observe();}
 std::cout<<"structural replacement="<<replacement<<" recovered="<<n->rescueRecovered<<" tick="<<n->s.tick<<std::endl;
 CHECK(replacement&&n->rescueRecovered==2&&n->generalDigs.empty()&&n->accessFrontiers.empty()&&std::all_of(n->dwarves.begin(),n->dwarves.end(),[](auto& d){return d.health>0;})&&n->items.size()==2&&n->items[0].uid==kit&&n->items[1].uid==2&&checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,"persistent_access_actual_collapse"));return 0;
}
static int saturation(){
 DFConfig c{96,96,8,37,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();int z=n->dwarves[0].z;
 for(int i=0;i<36;++i){n->dwarves[i].x=7+16*(i%6);n->dwarves[i].y=7+16*(i/6);}n->dwarves[36].x=89;n->dwarves[36].y=87;
 auto initial=snap(n);CHECK(!df_journal_begin(n)&&enable_access(n,true)&&!df_enable_persistent_access(n));
 for(int i=0;i<36;++i){auto d=n->dwarves[i];for(auto xy:std::array<std::pair<int,int>,4>{{{1,0},{-1,0},{0,1},{0,-1}}})CHECK(!df_place_wall(n,d.x+xy.first,d.y+xy.second,z));CHECK(!df_supply_structural_item(n,4,d.x,d.y,z+1));}
 CHECK(!df_step(n,1)&&!df_audit_logistics(n));std::cout<<"saturation tick1 probes="<<n->accessSearchOps<<" cursor="<<n->accessAdmissionCursor<<" frontiers="<<n->accessFrontiers.size()<<std::endl;CHECK(n->accessSearchOps==4096&&n->accessFrontiers.size()==32&&n->generalDigs.empty());
 auto cp=snap(n);World r(df_load(cp.data(),cp.size()),df_destroy);CHECK(r&&snap(r.get())==cp);
 CHECK(!df_step(n,1)&&!df_step(r.get(),1)&&snap(n)==snap(r.get())&&!df_audit_logistics(n));std::cout<<"saturation tick2 probes="<<n->accessSearchOps<<" resumed="<<n->accessFrontierResumes<<" active="<<n->generalDigs.size()<<std::endl;
 CHECK(n->accessSearchOps<=4096&&n->accessFrontierResumes>0&&std::any_of(n->generalDigs.begin(),n->generalDigs.end(),[](const auto& d){return d.victim==36;}));
 for(int t=0;t<30&&n->burial->buried(36);++t)CHECK(!df_step(n,1)&&!df_step(r.get(),1)&&snap(n)==snap(r.get())&&!df_audit_logistics(n));
 CHECK(!n->burial->buried(36)&&n->dwarves[35].health&&checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,"persistent_access_saturation"));std::cout<<"saturation victim36 recovered tick="<<n->s.tick<<std::endl;return 0;
}
int main(int argc,char** argv){if(argc<=1)return persistent_fixture();std::string mode=argv[1];if(mode=="interrupt")return interruption(argc>2?std::stoi(argv[2]):1);if(mode=="structure")return structure_interruption();if(mode=="saturation")return saturation();return large();}
