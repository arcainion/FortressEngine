#define FE_MANAGED_ACCESS_NO_MAIN
#include "structural_managed_access.cpp"
#undef FE_MANAGED_ACCESS_NO_MAIN
static int reactive_stress(bool arrival){
 DFConfig c{96,96,8,arrival?74:73,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();int z=n->dwarves[0].z;
 for(int i=0;i<72;++i){n->dwarves[i].x=7+10*(i%9);n->dwarves[i].y=7+10*(i/9);}n->dwarves[72].x=9;n->dwarves[72].y=7;if(arrival){n->dwarves[73].x=92;n->dwarves[73].y=92;}
 auto initial=snap(n);CHECK(!df_journal_begin(n)&&df_enable_reactive_access(n)==-2&&managed_enable(n)&&!df_enable_cooled_access(n)&&!df_enable_adaptive_access(n)&&!df_enable_reactive_access(n)&&!df_enable_reactive_access(n));
 for(int i=0;i<72;++i){auto d=n->dwarves[i];for(auto xy:std::array<std::pair<int,int>,4>{{{1,0},{-1,0},{0,1},{0,-1}}}){CHECK(!df_place_wall(n,d.x+xy.first,d.y+xy.second,z));if(!i||xy.first==1)CHECK(!df_place_wall(n,d.x+xy.first,d.y+xy.second,z+1));}CHECK(!df_supply_structural_item(n,4,d.x,d.y,z+1));}
 for(auto xy:std::array<std::pair<int,int>,3>{{{10,7},{9,6},{9,8}}})CHECK(!df_place_wall(n,xy.first,xy.second,z));
 if(arrival)for(auto xy:std::array<std::pair<int,int>,4>{{{93,92},{91,92},{92,93},{92,91}}})CHECK(!df_place_wall(n,xy.first,xy.second,z));
 for(int t=0;t<40&&n->accessCooldown.empty();++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&n->accessSearchOps<=4096&&n->accessFrontiers.size()<=64);
 CHECK(n->accessFrontiers.size()==64&&!n->accessCooldown.empty());auto cp=snap(n);CHECK(word(cp,4)==89&&word(cp,16)==88);
 for(auto badWord:std::array<std::pair<size_t,uint32_t>,2>{{{8,word(cp,8)-1},{16,87}}}){auto bad=cp;overwrite(bad,badWord.first,badWord.second);World invalid(df_load(bad.data(),bad.size()),df_destroy);CHECK(!invalid);}
 DFCommand malformed{n->s.tick,115,1,0,0};CHECK(!df_replay(cp.data(),cp.size(),&malformed,1,n->s.tick));
 if(!arrival){
  auto id=n->accessCooldown.begin()->first;auto d=n->dwarves[id-1];auto old=n->accessCooldown;
  // Internal water movement in a distant chunk is not a local wake event.
  {World far(df_load(cp.data(),cp.size()),df_destroy);CHECK(far);CHECK(!df_add_water(far.get(),93,93,z+2)&&far->accessCooldown==old);
   CHECK(!df_step(far.get(),1)&&!df_audit_logistics(far.get())&&far->tiles[far->index(93,93,z+1)].water==1&&far->accessCooldown.count(id)&&far->accessInternalWakeups==0);
   std::cout<<"distant internal flow: target cooldown preserved, wakeups=0"<<std::endl;
  }
  // Add water above the public wake footprint, then let actual flow reach it.
  CHECK(z+2<c.levels&&!df_add_water(n,d.x,d.y,z+2)&&n->accessCooldown==old);
  auto active=snap(n);World r(df_load(active.data(),active.size()),df_destroy);CHECK(r&&snap(r.get())==active);
  World legacy(df_load(active.data()+12,active.size()-16),df_destroy);CHECK(legacy&&!legacy->reactiveAccess&&legacy->adaptiveAccess);
  CHECK(!df_step(n,1)&&!df_step(r.get(),1)&&!df_step(legacy.get(),1)&&snap(n)==snap(r.get())&&!df_audit_logistics(n));
  CHECK(n->tiles[n->index(d.x,d.y,z+1)].water==1&&n->fluidVolume==1&&n->accessInternalWakeups>0&&!n->accessCooldown.count(id)&&legacy->accessCooldown.count(id));
  std::cout<<"hydraulic wake tick="<<n->s.tick<<" victim="<<id<<" internal wakeups="<<n->accessInternalWakeups<<" legacy cooldown preserved"<<std::endl;
  CHECK(checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,"reactive_internal_flow"));return 0;
 }
 // Controlled checkpoint places an idle worker at the perimeter. An actual
 // stockpile order and supply are issued; only normal ticks move the worker.
 const uint32_t id=30;CHECK(n->accessCooldown.count(id));const auto v=n->dwarves[id-1];
 const int dx=-5,dy=5,ax=v.x+dx+1,ay=v.y+dy;
 int a=n->index(v.x+dx,v.y+dy,z),inward=n->index(ax,ay,z);CHECK(n->general_open_safe(a)&&n->general_open_safe(inward)&&n->connected(a,inward));
 World trial(df_load(cp.data(),cp.size()),df_destroy);CHECK(trial);auto q=trial.get();auto& d=q->dwarves[73];q->release(73);q->drop_haul(73);q->release_build(73);d.x=v.x+dx;d.y=v.y+dy;d.z=z;
 CHECK(!df_audit_logistics(q));auto start=snap(q);World r(df_load(start.data(),start.size()),df_destroy);CHECK(r&&snap(r.get())==start);
 World legacy(df_load(start.data()+12,start.size()-16),df_destroy);CHECK(legacy&&!legacy->reactiveAccess);
 CHECK(!df_journal_begin(q));
 for(auto world:{q,r.get(),legacy.get()})CHECK(!df_designate_structural_stockpile(world,v.x+dx,v.y+dy,z)&&!df_supply_structural_item(world,4,ax,ay,z));
 bool found=false;
 for(int t=0;t<8&&q->accessCooldown.count(id);++t){auto prior=q->accessWorkerWakeups;auto before=q->reactive_worker_origins();CHECK(!df_step(q,1)&&!df_step(r.get(),1)&&!df_step(legacy.get(),1)&&snap(q)==snap(r.get())&&!df_audit_logistics(q));
  if(q->accessWorkerWakeups>prior&&!q->accessCooldown.count(id)&&legacy->accessCooldown.count(id)){
   auto after=q->reactive_worker_origins();CHECK(before[73]!=after[73]&&before[73]>=0&&after[73]>=0);auto p=q->pos(after[73]),prev=q->pos(before[73]);CHECK(std::abs(p[0]-v.x)+std::abs(p[1]-v.y)<=9&&p[2]==z&&std::abs(prev[0]-v.x)+std::abs(prev[1]-v.y)>9&&q->accessInternalWakeups==0);
   std::cout<<"worker arrival wake tick="<<q->s.tick<<" victim="<<id<<" origin="<<prev[0]<<","<<prev[1]<<" arrived="<<p[0]<<","<<p[1]<<" wakeups="<<q->accessWorkerWakeups<<" hauling="<<q->hauling[73]<<std::endl;found=true;break;
  }
 }
 CHECK(found&&checkpoint(q)&&replay(q,start)&&write_extended_fixture(q,start,"reactive_worker_arrival"));return 0;
}
int main(int argc,char**){return reactive_stress(argc>1);}
