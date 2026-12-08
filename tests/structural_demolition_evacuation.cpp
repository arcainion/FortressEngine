#include <string>
#define FE_SCHEDULED_DEMOLITION_NO_MAIN
#include "structural_scheduled_demolition.cpp"
#undef FE_SCHEDULED_DEMOLITION_NO_MAIN
static bool enable_evac(DFWorld* n){return !df_enable_resilient_demolition(n)&&!df_enable_demolition_evacuation(n);}
static int evacuation(){
 DFConfig c{16,16,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();CHECK(init(n));int x=7,y=7,z=n->dwarves[0].z,a=n->index(x,y,z+1);
 CHECK(!df_place_wall(n,x-1,y,z)&&!df_place_wall(n,x+1,y,z)&&stairs(n,x-2,y,z)&&stairs(n,x-2,y,z+1));CHECK(!df_designate_structural_infrastructure(n,x,y,z+1,1,3)&&!df_supply_structural_item(n,4,1,1,z));for(int t=0;t<400&&!infra_live(n,a,3);++t)CHECK(run_ticks(n,1));CHECK(infra_live(n,a,3));
 // Actual physical structure; stage an idle occupant before public queue/activation.
 for(size_t i=0;i<2;++i){n->release(i);n->drop_haul(i);n->release_build(i);n->release_nutrition(i);auto& d=n->dwarves[i];d.x=x-(i?1:0);d.y=y;d.z=z+1;d.food=d.drink=d.sleep=d.social=d.stamina=10000;}
 auto cp=snap(n);w.reset(df_load(cp.data(),cp.size()));CHECK(w);n=w.get();CHECK(!df_journal_begin(n)&&df_enable_demolition_evacuation(n)==-2&&!df_enable_resilient_demolition(n)&&!df_enable_demolition_evacuation(n)&&!df_enable_demolition_evacuation(n)&&!df_queue_structural_demolition(n,x,y,z+1));CHECK(snap(n)[4]==103&&checkpoint(n));
 auto before=n->s.tick;CHECK(run_ticks(n,1)&&infra_live(n,a,3));int moved=n->index(n->dwarves[0].x,n->dwarves[0].y,n->dwarves[0].z);CHECK(moved!=a&&n->demolition_face(moved)&&n->dwarves[0].health>0);
 for(int t=0;t<100&&infra_live(n,a,3);++t)CHECK(run_ticks(n,1));CHECK(!infra_live(n,a,3)&&provenance(n,a,0,0,0)&&n->items.size()==1&&n->items[0].state!=4&&checkpoint(n)&&replay(n,cp)&&write_extended_fixture(n,cp,"evacuation_bridge"));
 DFCommand malformed{before,134,1,0,0};CHECK(!df_replay(cp.data(),cp.size(),&malformed,1,before));std::cout<<"idle occupant evacuated at tick "<<before+1<<", physical bridge demolished at "<<n->s.tick<<"\n";return 0;
}
static int replacement(){
 DFConfig c{16,16,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();CHECK(init(n)&&enable_evac(n));int x=7,y=7,z=n->dwarves[0].z,a=n->index(x,y,z);
 CHECK(!df_designate_structural_wall(n,x,y,z,2)&&!df_supply_structural_item(n,4,1,1,z));for(int t=0;t<300&&!live(n,a);++t)CHECK(run_ticks(n,1));CHECK(live(n,a)&&!df_queue_structural_demolition(n,x,y,z)&&wait_progress(n,a,2));DFDemolitionJob j{};CHECK(job(n,a,j));auto original=j.worker;auto i=original-1,other=1-i;
 // Stage only physiological boundary and replacement availability. Actual
 // sleep interruption, release, replacement, work and commit are tick-driven.
 n->dwarves[i].sleep=3001;n->dwarves[i].stamina=10000;n->release(other);n->drop_haul(other);n->release_build(other);n->release_nutrition(other);auto& d=n->dwarves[other];d.x=x+1;d.y=y;d.z=z;d.food=d.drink=d.sleep=d.social=d.stamina=10000;
 auto cp=snap(n);w.reset(df_load(cp.data(),cp.size()));CHECK(w);n=w.get();CHECK(!df_journal_begin(n));bool released=false,replaced=false;for(int t=0;t<50&&live(n,a);++t){CHECK(run_ticks(n,1));if(job(n,a,j)){if(!j.worker)released=true;if(j.worker==other+1){replaced=true;CHECK(j.progress<=4);}}}
 CHECK(released&&replaced&&!live(n,a)&&checkpoint(n)&&replay(n,cp)&&write_extended_fixture(n,cp,"evacuation_worker_replacement"));std::cout<<"sleep interruption worker "<<original<<" replaced by "<<other+1<<", completed tick "<<n->s.tick<<"\n";return 0;
}
static int indexed_history(){
 DFConfig c{16,16,8,1,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();CHECK(init(n)&&enable_evac(n));int x=7,y=7,z=n->dwarves[0].z,a=n->index(x,y,z),b=n->index(x,y+2,z);
 auto initial=snap(n);CHECK(!df_journal_begin(n));DFStructuralHistoryEvent e[4]{};uint32_t next=99,omitted=99;CHECK(!df_page_structural_site_history(n,x,y,z,0,e,1,&next,&omitted)&&next==0);
 // Large sparse history fixture with valid designation/abandonment pairs.
 for(int i=0;i<16383;++i){n->history_event(1,b,7,0);n->history_event(5,b,7,0);}CHECK(n->structuralEvents.size()==32766);CHECK(!df_designate_structural_wall(n,x,y,z,2)&&!df_abandon_structural_construction(n,x,y,z));auto cp=snap(n);w.reset(df_load(cp.data(),cp.size()));CHECK(w);n=w.get();CHECK(!df_journal_begin(n)&&n->historyIndexed==0);
 CHECK(df_page_structural_site_history(n,x,y,z,0,e,1,&next,&omitted)==1&&next==32767&&e[0].kind==1&&!omitted&&n->historyIndexed==32768&&n->historySiteIndex.at(a).size()==2);CHECK(df_page_structural_site_history(n,x,y,z,next,e,1,&next,&omitted)==1&&next==32768&&e[0].kind==5);CHECK(df_page_structural_site_history(n,x,y,z,next,e,1,&next,&omitted)==0&&next==32768&&snap(n)==cp);
 CHECK(!df_designate_structural_wall(n,x,y,z,2)&&!df_abandon_structural_construction(n,x,y,z));CHECK(df_copy_structural_site_history(n,x,y,z,e,4,&omitted)==4&&e[2].kind==1&&e[3].kind==5&&n->historyIndexed==32770&&n->historySiteIndex.at(a).size()==4);CHECK(df_page_structural_site_history(n,x,y,z,32768,e,4,&next,&omitted)==2&&next==32770&&e[0].kind==1&&e[1].kind==5);
 CHECK(checkpoint(n)&&replay(n,cp)&&write_extended_fixture(n,cp,"indexed_sparse_history"));std::cout<<"32770 retained events; four matching site positions, incremental append, exact cursor and reload\n";return 0;
}
static int natural_queue(){
 DFConfig c{32,32,8,9,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();CHECK(general(n));auto initial=snap(n);CHECK(!df_journal_begin(n)&&!df_enable_structural_history(n)&&!df_enable_scheduled_demolition(n)&&enable_evac(n));int z=n->dwarves[0].z;std::vector<int> sites;
 for(int i=0;i<9;++i){int x=8+8*(i%3),y=8+8*(i/3),a=n->index(x,y,z);sites.push_back(a);CHECK(!df_designate_structural_wall(n,x,y,z,2)&&!df_supply_structural_item(n,4,1,1,z));for(int t=0;t<500&&!live(n,a);++t)CHECK(run_ticks(n,1));CHECK(live(n,a));}
 for(int a:sites){auto p=n->pos(a);CHECK(!df_queue_structural_demolition(n,p[0],p[1],p[2]));}CHECK(n->demolitionJobs.size()==9);size_t peak=0;int start=n->s.tick;for(int t=0;t<300&&!n->demolitionJobs.empty();++t){CHECK(run_ticks(n,1));size_t active=0;std::set<uint32_t> owners;for(auto e:n->demolitionJobs)if(e.second.worker){++active;CHECK(owners.insert(e.second.worker).second);}peak=std::max(peak,active);}
 CHECK(n->demolitionJobs.empty()&&peak>1&&n->items.size()==9&&checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,"evacuation_natural_queue"));for(auto a:sites)CHECK(!live(n,a));std::cout<<"nine natural jobs from tick "<<start<<", peak active "<<peak<<", completed "<<n->s.tick<<"\n";return 0;
}
static int loaded_crossing(){
 DFConfig c{16,16,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();CHECK(general(n));auto initial=snap(n);CHECK(!df_journal_begin(n)&&!df_enable_structural_history(n)&&!df_enable_scheduled_demolition(n)&&enable_evac(n));int x=7,y=7,z=n->dwarves[0].z,a=n->index(x,y,z+1),dest=n->index(x+1,y,z+1);
 CHECK(!df_place_wall(n,x-1,y,z)&&!df_place_wall(n,x+1,y,z)&&stairs(n,x-2,y,z)&&stairs(n,x-2,y,z+1));CHECK(!df_designate_structural_infrastructure(n,x,y,z+1,1,3)&&!df_supply_structural_item(n,4,1,1,z));for(int t=0;t<400&&!infra_live(n,a,3);++t)CHECK(run_ticks(n,1));CHECK(infra_live(n,a,3));CHECK(!df_designate_structural_stockpile(n,x+1,y,z+1)&&!df_supply_structural_item(n,1,x-1,y,z+1));
 int crossed=-1;uint32_t worker=0;for(int t=0;t<100;++t){CHECK(run_ticks(n,1));if(n->items[1].state==2&&n->items[1].tile==a){crossed=n->s.tick;worker=n->items[1].worker;break;}}CHECK(crossed>0&&worker&&infra_live(n,a,3));CHECK(!df_queue_structural_demolition(n,x,y,z+1)&&checkpoint(n));
 // The next tick must advance the active haul, not move its worker by the evacuation rule.
 CHECK(run_ticks(n,1)&&infra_live(n,a,3)&&n->items[1].state==2&&n->items[1].tile==dest&&n->items[1].worker==worker);CHECK(run_ticks(n,1)&&n->items[1].state==3&&n->items[1].tile==dest&&infra_live(n,a,3));int delivery=n->s.tick;
 for(int t=0;t<100&&infra_live(n,a,3);++t)CHECK(run_ticks(n,1));CHECK(!infra_live(n,a,3)&&n->items[1].state==3&&n->items[1].tile==dest&&n->items[1].uid==2&&checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,"evacuation_loaded_crossing"));std::cout<<"natural loaded crossing tick "<<crossed<<", cargo delivered "<<delivery<<", queued bridge demolished "<<n->s.tick<<"\n";return 0;
}
int main(int argc,char** argv){std::string m=argc>1?argv[1]:"evac";return m=="haul"?loaded_crossing():m=="replace"?replacement():m=="index"?indexed_history():m=="queue"?natural_queue():evacuation();}
