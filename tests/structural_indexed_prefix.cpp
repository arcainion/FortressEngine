#include <string>
#define FE_VERTICAL_ACCESS_NO_MAIN
#include "structural_vertical_access.cpp"
#undef FE_VERTICAL_ACCESS_NO_MAIN
static bool complete_enable(DFWorld* n){return vertical_enable(n)&&!df_enable_stacked_access(n)&&!df_enable_mixed_level_access(n)&&!df_enable_extended_approach(n)&&!df_enable_complete_prefix_access(n);}
static bool stairs(DFWorld* n,int x,int y,int z){return (!n->solid(n->index(x,y,z))||!df_fluid_excavate(n,x,y,z))&&!df_set_stairs(n,x,y,z);}
static bool disaster(DFWorld* n,int x,int y,int z){for(auto xy:std::array<std::pair<int,int>,4>{{{1,0},{-1,0},{0,1},{0,-1}}})if(df_place_wall(n,x+xy.first,y+xy.second,z))return false;return !df_supply_structural_item(n,4,x,y,z+1);}
#include <chrono>
static bool indexed_enable(DFWorld* n){return complete_enable(n)&&!df_enable_indexed_prefix_access(n);}
static int indexed_queue(){
 DFConfig c{64,64,8,1000,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();int z=n->dwarves[0].z;CHECK(indexed_enable(n));
 constexpr int count=12;int xs[count],ys[count];
 for(int i=0;i<count;++i){int x=xs[i]=8+14*(i%4),y=ys[i]=10+18*(i/4),dir=i%2?1:-1,mid=z+dir,sz=z+2*dir;
  for(auto p:std::array<std::pair<int,int>,4>{{{x+3,sz},{x+3,mid},{x+2,mid},{x+2,z}}}){if(n->solid(n->index(p.first,y,p.second)))CHECK(!df_fluid_excavate(n,p.first,y,p.second));CHECK(!df_set_stairs(n,p.first,y,p.second));}
  auto& v=n->dwarves[2*i];auto& r=n->dwarves[2*i+1];v.x=x;v.y=y;v.z=z;r.x=x+3;r.y=y;r.z=sz;
 }
 for(size_t j=2*count;j<n->dwarves.size();++j){auto& d=n->dwarves[j];d.x=60;d.y=60;d.z=z;}
 auto initial=snap(n);w.reset(df_load(initial.data(),initial.size()));CHECK(w&&snap(w.get())==initial);n=w.get();CHECK(!df_journal_begin(n));
 for(int i=0;i<count;++i){for(auto xy:std::array<std::pair<int,int>,4>{{{1,0},{-1,0},{0,1},{0,-1}}})CHECK(!df_place_wall(n,xs[i]+xy.first,ys[i]+xy.second,z));CHECK(!df_supply_structural_item(n,4,xs[i],ys[i],z+1));}
 CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&n->accessSearchOps<=4096);
 auto cp=snap(n);World restored(df_load(cp.data(),cp.size()),df_destroy);CHECK(restored&&snap(restored.get())==cp);
 unsigned skips=n->accessIneligibleSkips;size_t peak=n->generalDigs.size();unsigned probes=n->accessSearchOps;std::set<uint32_t> admitted;for(auto& d:n->generalDigs)admitted.insert(d.victim);CHECK(admitted.size()<count);
 std::vector<double> tickMs;
 for(int t=0;t<100&&n->rescueRecovered<count;++t){auto begin=std::chrono::steady_clock::now();auto rc=df_step(n,1);tickMs.push_back(std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-begin).count());CHECK(!rc&&!df_step(restored.get(),1)&&snap(n)==snap(restored.get())&&!df_audit_logistics(n)&&n->accessSearchOps<=4096);for(auto& d:n->generalDigs)admitted.insert(d.victim);skips+=n->accessIneligibleSkips;peak=std::max(peak,n->generalDigs.size());probes=std::max(probes,n->accessSearchOps);}
 std::cout<<"ineligible skips="<<skips<<" workers="<<n->dwarves.size()<<" recovered="<<n->rescueRecovered<<" tick="<<n->s.tick<<" peak routes="<<peak<<" peak counted probes="<<probes<<" vertical moves="<<n->accessVerticalAdmissions<<std::endl;
 std::sort(tickMs.begin(),tickMs.end());double sum=0;for(double ms:tickMs)sum+=ms;std::cout<<"measured primary df_step samples="<<tickMs.size()<<" mean_ms="<<sum/tickMs.size()<<" median_ms="<<tickMs[tickMs.size()/2]<<" max_ms="<<tickMs.back()<<std::endl;
 CHECK(admitted.size()==count&&peak==8&&n->rescueRecovered==count&&n->accessVerticalAdmissions==2*count&&n->items.size()==count&&std::all_of(n->dwarves.begin(),n->dwarves.end(),[](const auto& d){return d.health>0;}));
 for(int i=0;i<count;++i)CHECK(n->items[i].uid==unsigned(i+1)&&!n->burial->buried(2*i+1));
 CHECK(checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,"indexed_prefix_queue_1000"));return 0;
}

static int incapacitation(bool fatal){
 DFConfig c{32,32,8,3,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();int x=14,y=14,z=n->dwarves[0].z,mid=z+1,sz=z+2;
 CHECK(indexed_enable(n));
 for(int dir:{1,-1}){CHECK(stairs(n,x+dir*6,y,sz));for(int i=2;i<=6;++i)CHECK(stairs(n,x+dir*i,y,mid));CHECK(stairs(n,x+dir*2,y,z));}
 // A dry open intermediate landing (not a stair) can receive actual debris.
 CHECK(!df_remove_stairs(n,x+5,y,mid));if(!n->solid(n->index(x+5,y,z)))CHECK(!df_place_wall(n,x+5,y,z));
 CHECK(n->general_open_safe(n->index(x+5,y,mid))&&!n->tiles[n->index(x+5,y,mid)].stairs);
 for(int j=0;j<3;++j){auto& d=n->dwarves[j];d.x=x+(j==1?6:j==2?-6:0);d.y=y;d.z=j?sz:z;}if(fatal)n->dwarves[1].health=900;
 auto initial=snap(n);w.reset(df_load(initial.data(),initial.size()));CHECK(w&&snap(w.get())==initial);n=w.get();CHECK(!df_journal_begin(n)&&disaster(n,x,y,z));
 CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&n->generalDigs.size()==1&&n->generalDigs[0].worker==2&&n->dwarves[1].z==mid);
 CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&n->generalDigs.size()==1&&n->generalDigs[0].worker==2&&n->dwarves[1].x==x+5&&n->dwarves[1].z==mid);
 auto cp=snap(n);World r(df_load(cp.data(),cp.size()),df_destroy);CHECK(r&&snap(r.get())==cp);
 for(auto q:{n,r.get()})CHECK(!df_supply_structural_item(q,4,x+5,y,sz));
 CHECK(!df_step(n,1)&&!df_step(r.get(),1)&&snap(n)==snap(r.get())&&!df_audit_logistics(n));
 std::cout<<"impact tick="<<n->s.tick<<" rescuer health="<<n->dwarves[1].health<<" buried="<<n->burial->buried(2)<<" routes="<<n->generalDigs.size()<<std::endl;
 CHECK((fatal?n->dwarves[1].health==0:n->burial->buried(2)&&n->dwarves[1].health>0));
 CHECK(std::none_of(n->generalDigs.begin(),n->generalDigs.end(),[](auto& g){return g.worker==2;}));
 bool replaced=false,rescuerRecoveredBy3=false,resumedBy2=false;for(int t=0;t<65&&n->burial->buried(1);++t){for(auto& g:n->generalDigs){std::cout<<"tick="<<n->s.tick<<" route worker="<<g.worker<<" victim="<<g.victim<<std::endl;if(g.worker==3&&g.victim==1)replaced=true;if(g.worker==2&&g.victim==1&&!n->burial->buried(2))resumedBy2=true;}for(auto& e:n->rescueJobs.jobs()){std::cout<<"tick="<<n->s.tick<<" rescue job worker="<<e.second.worker<<" victim="<<e.second.victim<<std::endl;if(e.second.worker==3&&e.second.victim==1)replaced=true;if(e.second.worker==3&&e.second.victim==2)rescuerRecoveredBy3=true;}CHECK(!df_step(n,1)&&!df_step(r.get(),1)&&snap(n)==snap(r.get())&&!df_audit_logistics(n)&&n->accessSearchOps<=4096);}
 std::cout<<"replaced="<<replaced<<" recovered="<<n->rescueRecovered<<" tick="<<n->s.tick<<std::endl;
 CHECK((fatal?replaced:rescuerRecoveredBy3&&resumedBy2&&!n->burial->buried(2)&&n->dwarves[1].health&&n->rescueRecovered==2)&&!n->burial->buried(1)&&n->dwarves[0].health&&n->dwarves[2].health&&n->items.size()==2&&n->items[0].uid==1&&n->items[1].uid==2&&checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,fatal?"indexed_prefix_fatal":"indexed_prefix_burial"));return 0;
}
static int indexed_activation(){DFConfig c{32,32,8,2,42};World w(df_create(&c),df_destroy);CHECK(w&&df_enable_indexed_prefix_access(w.get())==-2&&complete_enable(w.get()));auto initial=snap(w.get());CHECK(initial[4]==95&&!df_journal_begin(w.get())&&!df_enable_indexed_prefix_access(w.get())&&!df_enable_indexed_prefix_access(w.get()));auto cp=snap(w.get());CHECK(cp[4]==96&&checkpoint(w.get())&&replay(w.get(),initial)&&write_extended_fixture(w.get(),initial,"indexed_prefix_activation"));DFCommand malformed{0,122,1,0,0};CHECK(!df_replay(initial.data(),initial.size(),&malformed,1,0));auto bad=cp;overwrite(bad,8,UINT32_MAX);CHECK(!df_load(bad.data(),bad.size()));return 0;}
// Exercise the new derived alternate index with an actual settled frontier;
// rebuilding from the persisted pop count must yield identical ordinals.
static int index_rebuild(){
 DFConfig c{32,32,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();int x=14,y=14,z=n->dwarves[0].z;CHECK(indexed_enable(n));
 n->dwarves[0].x=x;n->dwarves[0].y=y;n->dwarves[1].x=1;n->dwarves[1].y=1;
 CHECK(!df_place_wall(n,2,1,z)&&!df_place_wall(n,1,2,z)&&!df_place_wall(n,0,1,z)&&!df_place_wall(n,1,0,z));
 // Add walls away from the target to generate distinct wall-count states.
 CHECK(!df_place_wall(n,x+2,y+1,z)&&!df_place_wall(n,x+3,y,z));
 auto initial=snap(n);w.reset(df_load(initial.data(),initial.size()));CHECK(w);n=w.get();CHECK(!df_journal_begin(n)&&disaster(n,x,y,z));
 for(int t=0;t<14;++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&n->accessSearchOps<=4096);
 CHECK(n->accessFrontiers.count(1));auto& f=n->accessFrontiers.at(1);n->index_access_origins(f);CHECK(!f.alternateOrigins.empty());auto cp=snap(n);World r(df_load(cp.data(),cp.size()),df_destroy);CHECK(r&&snap(r.get())==cp&&r->accessFrontiers.count(1));auto& rf=r->accessFrontiers.at(1);r->index_access_origins(rf);CHECK(rf.alternateOrigins==f.alternateOrigins&&rf.candidateOrigins==f.candidateOrigins);
 size_t count=0;for(auto& e:f.alternateOrigins){for(auto ord:e.second){CHECK(f.nodes[ord].tile==e.first&&!n->solid(e.first));++count;}}std::cout<<"alternate tiles="<<f.alternateOrigins.size()<<" alternate states="<<count<<std::endl;
 CHECK(count>0&&checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,"indexed_prefix_rebuild"));return 0;
}
static int cached_admission(){
 DFConfig c{32,32,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();int x=14,y=14,z=n->dwarves[0].z;CHECK(indexed_enable(n));
 n->dwarves[0].x=x;n->dwarves[0].y=y;n->dwarves[1].x=1;n->dwarves[1].y=1;
 CHECK(!df_place_wall(n,2,1,z)&&!df_place_wall(n,1,2,z)&&!df_place_wall(n,0,1,z)&&!df_place_wall(n,1,0,z));
 CHECK(!df_place_wall(n,x+2,y+1,z)&&!df_place_wall(n,x+3,y,z));
 auto start=snap(n);w.reset(df_load(start.data(),start.size()));CHECK(w);n=w.get();CHECK(!df_journal_begin(n)&&disaster(n,x,y,z));
 for(int t=0;t<14;++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&n->accessSearchOps<=4096);
 CHECK(n->accessFrontiers.count(1)&&replay(n,start));auto& f=n->accessFrontiers.at(1);n->index_access_origins(f);auto base=snap(n);
 // Find a retained alternative whose canonical barrier can be made unsafe
 // by a public overhead edit without changing the victim-plane solid mask.
 World selected(nullptr,df_destroy);int blocker=-1,origin=-1;
 for(auto h:f.candidateOrigins){const auto& node=f.nodes[h];auto ai=f.alternateOrigins.find(node.tile);if(ai==f.alternateOrigins.end())continue;
  auto path=[&](const DFWorld::AccessNode& a){std::vector<int> r;for(int k=a.parent;k>0;k=f.nodes[k].parent)r.push_back(f.nodes[k].tile);return r;};auto canonical=path(node);
  for(auto ah:ai->second){auto alt=path(f.nodes[ah]);if(alt.size()+1>DFWorld::generalSteps)continue;
   for(int b:canonical){if(!n->solid(b)||std::find(alt.begin(),alt.end(),b)!=alt.end())continue;auto p=n->pos(b),o=n->pos(node.tile);World q(df_load(base.data(),base.size()),df_destroy);CHECK(q);auto v=q.get();
    if(df_place_wall(v,p[0],p[1],p[2]+1)||!stairs(v,o[0],o[1],z)||!stairs(v,o[0],o[1],z+1))continue;
    v->release(1);v->drop_haul(1);v->release_build(1);v->release_nutrition(1);auto& d=v->dwarves[1];d.x=o[0];d.y=o[1];d.z=z+1;
    auto ca=canonical,aa=alt;ca.insert(ca.begin(),node.tile);aa.insert(aa.begin(),node.tile);DFWorld::GeneralDig cr{1,2,0,ca},ar{1,2,0,aa};
    if(v->general_live(cr)||!v->general_live(ar)||v->access_mask(f.target)!=f.mask)continue;
    blocker=b;origin=node.tile;selected=std::move(q);break;
   }if(selected)break;
  }if(selected)break;
 }
 CHECK(selected);auto staged=snap(selected.get());w.reset(df_load(staged.data(),staged.size()));CHECK(w&&snap(w.get())==staged);n=w.get();CHECK(!df_journal_begin(n));
 World r(df_load(staged.data(),staged.size()),df_destroy);CHECK(r);auto old=staged;overwrite(old,4,95);World legacy(df_load(old.data(),old.size()),df_destroy);CHECK(legacy&&!legacy->indexedPrefixAccess&&!df_step(legacy.get(),1));std::cout<<"legacy fresh probes="<<legacy->accessAlternativeProbes<<" legacy active="<<legacy->generalDigs.size()<<std::endl;
 CHECK(!df_step(n,1)&&!df_step(r.get(),1)&&snap(n)==snap(r.get())&&!df_audit_logistics(n)&&n->accessSearchOps<=4096);
 std::cout<<"cached admission origin="<<origin<<" blocked="<<blocker<<" checks="<<n->accessCachedAlternativeChecks<<" cached admissions="<<n->accessCachedAlternativeAdmissions<<" fresh probes="<<n->accessAlternativeProbes<<std::endl;
 CHECK(n->accessCachedAlternativeAdmissions==1&&n->generalDigs.size()==1&&n->generalDigs[0].worker==2&&n->dwarves[1].z==z&&n->solid(blocker));
 for(int t=0;t<80&&n->burial->buried(1);++t)CHECK(!df_step(n,1)&&!df_step(r.get(),1)&&snap(n)==snap(r.get())&&!df_audit_logistics(n)&&n->accessSearchOps<=4096);
 CHECK(!n->burial->buried(1)&&n->dwarves[0].health&&n->items.size()==1&&n->items[0].uid==1&&checkpoint(n)&&replay(n,staged)&&write_extended_fixture(n,staged,"indexed_prefix_cached_admission"));std::cout<<"cached alternative recovery tick="<<n->s.tick<<std::endl;return 0;
}
static int worker_contention(){
 DFConfig c{32,32,8,3,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();int x=12,y=14,z=n->dwarves[0].z;CHECK(indexed_enable(n));
 for(int j=0;j<3;++j){n->dwarves[j].x=x+(j==0?0:j==1?6:3);n->dwarves[j].y=y;n->dwarves[j].z=z;}
 auto initial=snap(n);w.reset(df_load(initial.data(),initial.size()));CHECK(w);n=w.get();CHECK(!df_journal_begin(n)&&disaster(n,x,y,z)&&disaster(n,x+6,y,z));
 CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&n->accessSearchOps<=4096&&n->generalDigs.size()==1);
 std::cout<<"first tick skips="<<n->accessIneligibleSkips<<" probes="<<n->accessSearchOps<<std::endl;CHECK(n->accessIneligibleSkips>0);
 auto cp=snap(n);World r(df_load(cp.data(),cp.size()),df_destroy);CHECK(r&&snap(r.get())==cp);
 for(int t=0;t<80&&n->rescueRecovered<2;++t)CHECK(!df_step(n,1)&&!df_step(r.get(),1)&&snap(n)==snap(r.get())&&!df_audit_logistics(n)&&n->accessSearchOps<=4096);
 CHECK(n->rescueRecovered==2&&n->items.size()==2&&n->items[0].uid==1&&n->items[1].uid==2&&checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,"indexed_prefix_worker_contention"));std::cout<<"shared worker contention recovered both tick="<<n->s.tick<<std::endl;return 0;
}
int main(int argc,char** argv){std::string mode=argc>1?argv[1]:"queue";return mode=="queue"?indexed_queue():mode=="burial"?incapacitation(false):mode=="fatal"?incapacitation(true):mode=="activation"?indexed_activation():mode=="cached"?cached_admission():mode=="contention"?worker_contention():index_rebuild();}
