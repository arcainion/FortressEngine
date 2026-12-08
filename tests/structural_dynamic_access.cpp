#include <string>
#define FE_COST_ACCESS_NO_MAIN
#include "structural_cost_aware_access.cpp"
#undef FE_COST_ACCESS_NO_MAIN
static bool dynamic_enable(DFWorld* n){return enable_access(n,true)&&!df_enable_persistent_access(n)&&!df_enable_dynamic_access(n)&&!df_enable_dynamic_access(n);}
// Controlled arrival from a valid checkpoint: the worker enters a location
// that has already been popped by the geometry frontier. The solid mask stays
// identical even when an overhead obstruction blocks the canonical approach.
static int revisit(bool alternative){
 DFConfig c{32,32,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();int x=14,y=14,z=n->dwarves[0].z;
 n->dwarves[0].x=x;n->dwarves[0].y=y;n->dwarves[1].x=2;n->dwarves[1].y=2;
 CHECK(df_enable_dynamic_access(n)==-2&&dynamic_enable(n));
 for(auto xy:std::array<std::pair<int,int>,4>{{{1,0},{-1,0},{0,1},{0,-1}}})CHECK(!df_place_wall(n,x+xy.first,y+xy.second,z));
 CHECK(!df_supply_structural_item(n,4,x,y,z+1)&&!df_step(n,1)&&n->burial->buried(1)&&n->generalDigs.empty()&&n->accessFrontiers.count(1)&&!df_audit_logistics(n));
 auto& f=n->accessFrontiers.at(1);int origin=n->index(x+1,y+1,z),barrier=-1;
 for(auto head:f.settled){auto node=f.nodes[head];if(node.tile==origin&&node.depth==2&&node.walls==1){barrier=f.nodes[node.parent].tile;break;}}
 CHECK(barrier>=0);auto p=n->pos(barrier);auto mask=f.mask;
 if(alternative){CHECK(!df_place_wall(n,p[0],p[1],p[2]+1));CHECK(!n->access_barrier_safe(barrier));}
 CHECK(n->access_mask(f.target)==mask);
 n->release(1);n->dwarves[1].x=x+1;n->dwarves[1].y=y+1;n->dwarves[1].z=z;
 auto initial=snap(n);CHECK(initial[4]==82);w.reset(df_load(initial.data(),initial.size()));CHECK(w);n=w.get();CHECK(!df_audit_logistics(n)&&snap(n)==initial&&n->accessFrontiers.at(1).settled.size()==n->accessFrontiers.at(1).popped&&!df_journal_begin(n));
 World control(df_load(initial.data()+12,initial.size()-16),df_destroy);CHECK(control&&!control->dynamicAccess);
 CHECK(!df_step(n,1)&&!df_step(control.get(),1)&&!df_audit_logistics(n));
 std::cout<<"alternative="<<alternative<<" tick="<<n->s.tick<<" recheck visits="<<n->accessRecheckVisits<<" attempts="<<n->accessRecheckAttempts<<" admissions="<<n->accessRecheckAdmissions<<" alternative probes="<<n->accessAlternativeProbes<<" alternative admissions="<<n->accessAlternativeAdmissions<<" legacy active="<<control->generalDigs.size()<<std::endl;
 CHECK(control->generalDigs.empty()&&n->generalDigs.size()==1&&n->generalDigs[0].worker==2&&n->accessRecheckAdmissions==1&&n->accessFrontiers.empty()&&n->accessSearchOps<=4096);
 if(alternative){CHECK(n->accessAlternativeAdmissions==1&&n->accessAlternativeProbes<=256&&std::find(n->generalDigs[0].path.begin(),n->generalDigs[0].path.end(),barrier)==n->generalDigs[0].path.end()&&n->solid(barrier));}else CHECK(!n->accessAlternativeAdmissions);
 auto cp=snap(n);World r(df_load(cp.data(),cp.size()),df_destroy);CHECK(r&&snap(r.get())==cp);auto bad=cp;bad[16]=80;fix_checksum(bad);CHECK(!df_load(bad.data(),bad.size()));bad=cp;bad[8]^=1;fix_checksum(bad);CHECK(!df_load(bad.data(),bad.size()));DFCommand malformed{n->s.tick,108,1,0,0};CHECK(!df_replay(cp.data(),cp.size(),&malformed,1,n->s.tick));
 for(int t=0;t<80&&n->burial->buried(1);++t)CHECK(!df_step(n,1)&&!df_step(r.get(),1)&&snap(n)==snap(r.get())&&!df_audit_logistics(n)&&n->accessSearchOps<=4096);
 CHECK(!n->burial->buried(1)&&n->dwarves[0].health&&n->dwarves[1].health&&n->items[0].uid==1&&checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,alternative?"dynamic_access_alternative":"dynamic_access_revisit"));std::cout<<"recovered tick="<<n->s.tick<<std::endl;return 0;
}
static int large(){
 DFConfig c{64,64,8,512,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();int z=n->dwarves[0].z;
 const int xs[]={18,46},ys[]={18,46};for(int i=0;i<2;++i){auto& v=n->dwarves[2*i];auto& d=n->dwarves[2*i+1];v.x=xs[i];v.y=ys[i];d.x=xs[i]+4;d.y=ys[i]+2;}
 auto initial=snap(n);CHECK(!df_journal_begin(n)&&dynamic_enable(n));
 for(int i=0;i<2;++i){for(int x=-2;x<=2;++x)for(int y=-2;y<=2;++y)if(x||y)CHECK(!df_place_wall(n,xs[i]+x,ys[i]+y,z));CHECK(!df_supply_structural_item(n,4,xs[i],ys[i],z+1));}
 CHECK(!df_step(n,1)&&n->burial->buried(1)&&n->burial->buried(3)&&!df_audit_logistics(n));auto cp=snap(n);World r(df_load(cp.data(),cp.size()),df_destroy);CHECK(r&&snap(r.get())==cp);
 unsigned peak=0,resumed=0;for(int t=0;t<120&&n->rescueRecovered<2;++t){CHECK(!df_step(n,1)&&!df_step(r.get(),1)&&!df_audit_logistics(n)&&n->accessSearchOps<=4096);peak=std::max(peak,unsigned(n->generalDigs.size()));resumed+=n->accessFrontierResumes;if(t%10==0)CHECK(snap(n)==snap(r.get()));}
 std::cout<<"large recovered="<<n->rescueRecovered<<" peak="<<peak<<" resumed="<<resumed<<" tick="<<n->s.tick<<std::endl;CHECK(n->rescueRecovered==2&&snap(n)==snap(r.get())&&resumed>0);
 for(int i=0;i<2;++i)CHECK(!df_designate_structural_stockpile(n,xs[i]+5,ys[i]+3,z));
 for(int t=0;t<250&&(n->items[0].state!=3||n->items[1].state!=3);++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));
 CHECK(n->items.size()==2&&n->items[0].uid==1&&n->items[1].uid==2&&n->items[0].state==3&&n->items[1].state==3&&std::all_of(n->dwarves.begin(),n->dwarves.end(),[](const auto& d){return d.health>0;})&&checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,"dynamic_access_512"));
 std::cout<<"512 original kits stored tick="<<n->s.tick<<std::endl;return 0;
}
static int structure_interruption(){
 DFConfig c{32,32,8,8,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();CHECK(dynamic_enable(n));int x=14,y=14,z=n->dwarves[0].z,stair=n->index(x+3,y,z),landing=n->index(x+3,y,z-1);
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
 CHECK(replacement&&n->rescueRecovered==2&&n->generalDigs.empty()&&n->accessFrontiers.empty()&&std::all_of(n->dwarves.begin(),n->dwarves.end(),[](auto& d){return d.health>0;})&&n->items.size()==2&&n->items[0].uid==kit&&n->items[1].uid==2&&checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,"dynamic_access_actual_collapse"));return 0;
}

static int saturation(bool durable=false){
 DFConfig c{96,96,8,37,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();int z=n->dwarves[0].z;
 for(int i=0;i<36;++i){n->dwarves[i].x=7+16*(i%6);n->dwarves[i].y=7+16*(i/6);}n->dwarves[36].x=89;n->dwarves[36].y=87;
 auto initial=snap(n);CHECK(!df_journal_begin(n)&&dynamic_enable(n)&&(!durable||(!df_enable_fair_access(n)&&!df_enable_durable_access(n))));
 for(int i=0;i<36;++i){auto d=n->dwarves[i];for(auto xy:std::array<std::pair<int,int>,4>{{{1,0},{-1,0},{0,1},{0,-1}}})CHECK(!df_place_wall(n,d.x+xy.first,d.y+xy.second,z));CHECK(!df_supply_structural_item(n,4,d.x,d.y,z+1));}
 CHECK(!df_step(n,1)&&!df_audit_logistics(n));std::cout<<"saturation tick1 probes="<<n->accessSearchOps<<" cursor="<<n->accessAdmissionCursor<<" frontiers="<<n->accessFrontiers.size()<<std::endl;CHECK(n->accessSearchOps==4096&&n->accessFrontiers.size()==32&&n->generalDigs.empty());
 size_t nodes=0,bitBytes=0,nodeCapacityBytes=0,indexCount=0,heapCount=0,indexCapacity=0;for(const auto& e:n->accessFrontiers){auto& f=e.second;CHECK(f.nodes.size()==f.seen.size()&&f.seen.bits.size()==DFWorld::AccessVisited::words);nodes+=f.nodes.size();bitBytes+=f.seen.bits.capacity()*sizeof(uint32_t);nodeCapacityBytes+=f.nodes.capacity()*sizeof(DFWorld::AccessNode);indexCount+=f.settled.size()+f.candidateOrigins.size();heapCount+=f.pending.size();indexCapacity+=(f.settled.capacity()+f.candidateOrigins.capacity())*sizeof(DFWorld::AccessOrdinal);}
 CHECK(bitBytes==32*192);std::cout<<"saturation frontier storage nodes="<<nodes<<" logical compact node bytes="<<nodes*sizeof(DFWorld::AccessNode)<<" node capacity bytes="<<nodeCapacityBytes<<" visited bitmap capacity bytes="<<bitBytes<<std::endl;std::cout<<"settled/origin records="<<indexCount<<" heap records="<<heapCount<<" previous logical index+heap bytes="<<indexCount*8+heapCount*16<<" compact logical index+heap bytes="<<indexCount*sizeof(DFWorld::AccessOrdinal)+heapCount*sizeof(DFWorld::AccessEntry)<<" index vector capacity bytes="<<indexCapacity<<std::endl;

 auto cp=snap(n);World r(df_load(cp.data(),cp.size()),df_destroy);CHECK(r&&snap(r.get())==cp);
 CHECK(!df_step(n,1)&&!df_step(r.get(),1)&&snap(n)==snap(r.get())&&!df_audit_logistics(n));std::cout<<"saturation tick2 probes="<<n->accessSearchOps<<" resumed="<<n->accessFrontierResumes<<" active="<<n->generalDigs.size()<<std::endl;
 CHECK(n->accessSearchOps<=4096&&n->accessFrontierResumes>0&&std::any_of(n->generalDigs.begin(),n->generalDigs.end(),[](const auto& d){return d.victim==36;}));
 for(int t=0;t<30&&n->burial->buried(36);++t)CHECK(!df_step(n,1)&&!df_step(r.get(),1)&&snap(n)==snap(r.get())&&!df_audit_logistics(n));
 CHECK(!n->burial->buried(36)&&n->dwarves[35].health&&checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,durable?"durable_access_saturation":"dynamic_access_saturation"));std::cout<<"saturation victim36 recovered tick="<<n->s.tick<<std::endl;return 0;
}

static int integrated(){
 DFConfig c{64,64,8,512,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();int z=n->dwarves[0].z;const int xs[]={18,46},ys[]={18,46};for(int i=0;i<2;++i){auto& v=n->dwarves[2*i];auto& d=n->dwarves[2*i+1];v.x=xs[i];v.y=ys[i];d.x=xs[i]+4;d.y=ys[i]+2;}
 auto initial=snap(n);CHECK(!df_journal_begin(n)&&dynamic_enable(n));
 for(int i=0;i<2;++i){for(int x=-2;x<=2;++x)for(int y=-2;y<=2;++y)if(x||y)CHECK(!df_place_wall(n,xs[i]+x,ys[i]+y,z));CHECK(!df_supply_structural_item(n,4,xs[i],ys[i],z+1));}
 std::vector<int> targets,workshops;for(int j=0;j<4;++j){int y=25+3*j;targets.push_back(n->index(28,y,z));workshops.push_back(n->index(36,y,z));CHECK(!df_designate_structural_wall(n,28,y,z,1)&&!df_supply_structural_item(n,4,25,35,z));CHECK(!df_designate_structural_workshop(n,6,36,y,z)&&!df_queue_structural_recipe(n,36,y,z,1));for(int type:{3,3,6})CHECK(!df_supply_structural_item(n,type,40,35,z));}
 CHECK(!df_step(n,1)&&n->burial->buried(1)&&n->burial->buried(3)&&!df_audit_logistics(n));auto cp=snap(n);World r(df_load(cp.data(),cp.size()),df_destroy);CHECK(r&&snap(r.get())==cp);
 auto pending=[&](){for(int a:targets)if(!n->builtKits.count(a))return true;for(int a:workshops)if(n->structuralWorkshops.at(a).orders)return true;return n->rescueRecovered<2;};
 bool industrialOverlap=false,constructionOverlap=false;unsigned peak=0;for(int t=0;t<800&&pending();++t){CHECK(!df_step(n,1)&&!df_step(r.get(),1)&&!df_audit_logistics(n)&&n->accessSearchOps<=4096);if(t%10==0)CHECK(snap(n)==snap(r.get()));peak=std::max(peak,unsigned(n->generalDigs.size()));if(!n->generalDigs.empty()){industrialOverlap|=!n->smeltHeld.empty();for(auto id:n->hauling){if(id<0)continue;auto it=n->structuralWorkshops.find(n->items[id].destination);if(it!=n->structuralWorkshops.end()&&DFWorld::is_construction(it->second.recipe))constructionOverlap=true;}}}
 std::cout<<"integrated tick="<<n->s.tick<<" pending="<<pending()<<" rescued="<<n->rescueRecovered<<" industrial overlap="<<industrialOverlap<<" construction overlap="<<constructionOverlap<<" peak="<<peak<<std::endl;
 CHECK(!pending()&&industrialOverlap&&constructionOverlap&&peak==2&&snap(n)==snap(r.get())&&std::all_of(n->dwarves.begin(),n->dwarves.end(),[](auto& d){return d.health>0;}));
 for(int a:targets)CHECK(n->builtKits.count(a)&&!n->builtKits.at(a).destroyed);unsigned consumed=0;for(auto& item:n->items)if(item.type==3||item.type==6){CHECK(item.state==4);++consumed;}CHECK(consumed==12);
 for(int i=0;i<2;++i)CHECK(n->items[i].uid==uint32_t(i+1));CHECK(n->items.size()==22&&checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,"dynamic_access_integrated"));return 0;
}

#ifndef FE_DYNAMIC_ACCESS_NO_MAIN
int main(int argc,char** argv){std::string mode=argc>1?argv[1]:"revisit";if(mode=="integrated")return integrated();if(mode=="saturation")return saturation();if(mode=="durable_saturation")return saturation(true);if(mode=="large")return large();if(mode=="structure")return structure_interruption();return revisit(mode=="alternative");}

#endif
