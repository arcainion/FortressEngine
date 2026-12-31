#include <string>
#include "../src/coordinator/coupled_energy.h"
#define FE_STRUCTURAL_MAGMA_NO_MAIN
#include "structural_magma_coupling.cpp"
#undef FE_STRUCTURAL_MAGMA_NO_MAIN
static bool item_modes(DFWorld* w){return melt_modes(w)&&!df_enable_structural_strength(w)&&!df_enable_item_enthalpy(w);}
static bool item_audit(DFWorld* w){auto observed=fortress::coordinator::observe_coupled_energy(w);if(!observed||observed->total!=w->thermalEnergy+w->item_energy())return false;uint64_t e=0,a=0,r=0; if(!magma_audit(w)||df_get_item_energy_stats(w,&e,&a,&r)||a<r||a-r!=e||e!=w->item_energy())return false;auto sites=w->item_heat_sites();for(size_t i=0;i<sites.size();++i){const auto& v=w->items[i];uint32_t q=0;if(v.enthalpy>DFWorld::maxItemEnthalpy)return false;if(sites[i]<0){if(v.enthalpy)return false;}else if(df_get_item_enthalpy(w,w->public_id(int(i)),&q)||q!=v.enthalpy)return false;}return true;}
static bool itick(DFWorld* w){return !df_step(w,1)&&item_audit(w);}
static uint64_t total_heat(DFWorld* w){return w->thermalEnergy+w->item_energy();}
static bool cool(DFWorld* w,int a){auto p=w->pos(a);for(int k=0;k<100&&w->unsafe_heat(a)&&w->heat[a]>=w->latent(a)+800;++k)if(df_remove_heat(w,p[0],p[1],p[2]))return false;return !w->unsafe_heat(a);}
static int item_activation(){DFConfig c{16,16,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();CHECK(df_enable_item_enthalpy(nullptr)==-1&&df_enable_item_enthalpy(n)==-2&&melt_modes(n)&&df_enable_item_enthalpy(n)==-2&&!df_enable_structural_strength(n));CHECK(!df_supply_structural_item(n,2,10,10,4)&&!df_supply_structural_item(n,5,11,10,4));auto initial=snap(n);CHECK(initial[4]==116&&!df_journal_begin(n)&&!df_enable_item_enthalpy(n)&&item_audit(n));auto cp=snap(n);CHECK(cp[4]==117&&checkpoint(n)&&n->itemEnergyAdded==586&&n->item_energy()==586);int j=df_journal_count(n);CHECK(!df_enable_item_enthalpy(n)&&df_journal_count(n)==j&&snap(n)==cp);uint32_t e=0;CHECK(!df_get_item_enthalpy(n,1,&e)&&e==293&&df_get_item_enthalpy(n,999,&e)==-2);for(auto mutation:std::array<std::pair<int,uint32_t>,4>{{{200,0},{208,UINT32_MAX},{216,UINT32_MAX},{220,DFWorld::maxItemEnthalpy+1}}}){auto bad=cp;overwrite(bad,mutation.first,mutation.second);CHECK(!df_load(bad.data(),bad.size()));}DFCommand invalid{0,148,1,0,0};CHECK(!df_replay(initial.data(),initial.size(),&invalid,1,0));uint64_t total=total_heat(n);for(int k=0;k<8;++k)CHECK(!df_add_heat(n,10,10,4));CHECK(itick(n)&&total_heat(n)==total+6400&&n->items[0].enthalpy>330);uint32_t hot=n->items[0].enthalpy;int a=n->items[0].tile;CHECK(cool(n,a)&&!n->unsafe_heat(a)&&n->unsafe_item(0));cp=snap(n);World r(df_load(cp.data(),cp.size()),df_destroy);CHECK(r&&snap(r.get())==cp);total=total_heat(n);for(int t=0;t<30;++t)CHECK(itick(n)&&itick(r.get())&&snap(n)==snap(r.get())&&total_heat(n)==total);CHECK(n->items[0].enthalpy<hot&&checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,"item_heat_activation"));std::cout<<"initial energy=586 heated item="<<hot<<" cooled="<<n->items[0].enthalpy<<" four malformed saves rejected\n";return 0;}
static int item_industry(){DFConfig c{16,16,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();CHECK(item_modes(n));auto initial=snap(n);CHECK(!df_journal_begin(n));int z=4,dest=n->index(5,5,z);CHECK(!df_designate_structural_workshop(n,4,5,5,z)&&!df_queue_structural_recipe(n,5,5,z,1)&&!df_supply_structural_item(n,2,10,5,z)&&!df_supply_structural_item(n,5,11,5,z));int held=-1;for(int t=0;t<150&&held<0;++t){CHECK(itick(n));if(n->smeltHeld.size()==1)held=n->smeltHeld.begin()->second;}CHECK(held>=0&&n->items[held].state==13&&n->items.size()==2);int at=n->items[held].tile;auto p=n->pos(at);uint64_t energy=total_heat(n);for(int k=0;k<8;++k)CHECK(!df_add_heat(n,p[0],p[1],p[2]));CHECK(n->smeltHeld.empty()&&n->structuralWorkshops.at(dest).orders==1&&n->items[0].uid==1&&n->items[1].uid==2);CHECK(itick(n)&&total_heat(n)==energy+6400&&n->unsafe_item(held));uint32_t hot=n->items[held].enthalpy;CHECK(cool(n,at)&&n->unsafe_item(held)&&!n->unsafe_heat(at));int interrupted=n->s.tick;auto cp=snap(n);World r(df_load(cp.data(),cp.size()),df_destroy);CHECK(r);energy=total_heat(n);for(int t=0;t<250&&n->items.size()==2;++t){CHECK(itick(n)&&itick(r.get())&&snap(n)==snap(r.get())&&total_heat(n)==energy);if(n->unsafe_item(held))CHECK(n->smeltHeld.empty());}CHECK(n->items.size()==3&&n->items[0].state==4&&n->items[1].state==4&&!n->items[0].enthalpy&&!n->items[1].enthalpy&&n->items[2].type==6&&n->items[2].uid==3&&!n->structuralWorkshops.at(dest).orders&&checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,"item_hot_smelting"));std::cout<<"held item UID="<<held+1<<" enthalpy="<<hot<<" interrupted tick="<<interrupted<<" original inputs consumed, iron UID=3 tick="<<n->s.tick<<" product enthalpy="<<n->items[2].enthalpy<<"\n";return 0;}
static int item_disaster(){DFConfig c{16,16,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();CHECK(item_modes(n));auto initial=snap(n);CHECK(!df_journal_begin(n));int x=7,y=7,z=4,a=n->index(x,y,z+1),bank=n->index(x+1,y,z),dest=n->index(x-3,y,z),src=n->index(x+1,y,z+1);
 CHECK(!df_place_wall(n,x-1,y,z)&&stairs(n,x-2,y,z)&&stairs(n,x-2,y,z+1)&&!df_designate_structural_wall(n,x+1,y,z,2)&&!df_supply_structural_item(n,4,1,1,z));for(int t=0;t<300&&!live(n,bank);++t)CHECK(itick(n));CHECK(live(n,bank));CHECK(!df_designate_structural_infrastructure(n,x,y,z+1,1,3)&&!df_supply_structural_item(n,4,1,1,z));for(int t=0;t<400&&!infra_live(n,a,3);++t)CHECK(itick(n));CHECK(infra_live(n,a,3));CHECK(!df_designate_structural_workshop(n,4,x-3,y,z)&&!df_queue_structural_recipe(n,x-3,y,z,1)&&!df_supply_structural_item(n,2,x+1,y,z+1)&&!df_supply_structural_item(n,5,x+1,y,z+1));int active=-1;for(int t=0;t<200&&active<0;++t){CHECK(itick(n));for(int i=2;i<=3;++i)if(n->items[i].state==2&&n->items[i].tile==a&&n->smeltHeld.size()==1)active=i;}CHECK(active>=2&&n->smeltHeld.size()==1);int worker=n->items[active].worker,held=n->smeltHeld.begin()->second;CHECK(held!=active&&n->items[held].state==13&&n->items[held].tile==src);int at=n->s.tick;uint32_t activeHeat=n->items[active].enthalpy,heldHeat=n->items[held].enthalpy;uint64_t energy=total_heat(n);CHECK(!df_fluid_excavate(n,x+1,y,z)&&!live(n,bank)&&!infra_live(n,a,3)&&total_heat(n)==energy);CHECK(n->items[active].enthalpy==activeHeat&&n->items[held].enthalpy==heldHeat);int landed=n->gravity_landing(a),heldLanding=n->gravity_landing(src);CHECK(landed!=a&&heldLanding!=src);CHECK(!df_designate_structural_stockpile(n,x+1,y+1,z)&&!df_designate_structural_stockpile(n,x,y+1,z));CHECK(itick(n)&&total_heat(n)==energy&&n->dwarves[worker-1].z<z+1&&n->items[active].tile==landed&&n->items[held].tile==heldLanding&&n->items[active].uid==active+1&&n->items[held].uid==held+1&&n->smeltHeld.empty());
 // Actual magma exposure of a recovered input after gravity: a public phase addition
 // introduces heat, then an externally commanded drain/cooling allows recovery.
 auto pos=n->pos(heldLanding);for(int k=0;k<20;++k)CHECK(!df_add_heat(n,pos[0],pos[1],pos[2]));CHECK(!df_add_magma(n,pos[0],pos[1],pos[2]));CHECK(itick(n)&&n->magma[heldLanding]==1&&!n->rock[heldLanding]);uint32_t heated=n->items[held].enthalpy;CHECK(heated>heldHeat&&n->items[held].uid==held+1);for(int tile:{landed,heldLanding}){auto q=n->pos(tile);while(n->magma[tile])CHECK(!df_drain_magma(n,q[0],q[1],q[2]));CHECK(cool(n,tile));}auto cp=snap(n);World r(df_load(cp.data(),cp.size()),df_destroy);CHECK(r);energy=total_heat(n);int bankTick=-1,bridgeTick=-1,done=-1;for(int t=0;t<650;++t){if(bankTick<0&&live(n,bank))bankTick=n->s.tick;if(bridgeTick<0&&infra_live(n,a,3))bridgeTick=n->s.tick;if(done<0&&n->items.size()==5)done=n->s.tick;if(bankTick>0&&bridgeTick>0&&done>0)break;CHECK(itick(n)&&itick(r.get())&&snap(n)==snap(r.get())&&total_heat(n)==energy);}for(auto& v:n->items)std::cout<<"uid="<<v.uid<<" state="<<v.state<<" type="<<v.type<<" tile="<<v.tile<<" heat="<<v.enthalpy<<"\n";std::cout<<"bank rock="<<int(n->rock[bank])<<" bank magma="<<int(n->magma[bank])<<" bank water="<<n->tiles[bank].water<<"\n";std::cout<<"fall="<<at+1<<" magma-exposed input heat="<<heated<<" bank="<<bankTick<<" bridge="<<bridgeTick<<" smelt="<<done<<" items="<<n->items.size()<<std::endl;CHECK(bankTick>at&&bridgeTick>bankTick&&done>at&&n->items.size()==5&&n->items[2].uid==3&&n->items[3].uid==4&&n->items[2].state==4&&n->items[3].state==4&&n->items[4].type==6&&n->items[4].uid==5&&checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,"item_magma_industrial_disaster"));return 0;}
static int item_basalt(){DFConfig c{16,16,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();CHECK(item_modes(n));int x=10,y=10,z=4,a=n->index(x,y,z);CHECK(basin(n,x,y,z));auto initial=snap(n);CHECK(!df_journal_begin(n));for(int k=0;k<7;++k)CHECK(!df_add_magma(n,x,y,z));for(int t=0;t<200&&!n->solid(a);++t)CHECK(itick(n));CHECK(n->solid(a)&&n->rock[a]==7&&n->items.empty());uint64_t energy=total_heat(n);uint32_t t=n->temperature(a);CHECK(!df_fluid_excavate(n,x,y,z)&&!n->solid(a)&&!n->rock[a]&&!n->rockVolume&&n->items.size()==1&&n->items[0].type==1&&n->items[0].uid==1&&n->items[0].enthalpy==t&&total_heat(n)==energy&&item_audit(n)&&checkpoint(n));CHECK(replay(n,initial)&&write_extended_fixture(n,initial,"item_basalt_harvest"));std::cout<<"basalt harvested tick="<<n->s.tick<<" rock units=7 raw stone UID=1 enthalpy="<<t<<" total energy conserved\n";return 0;}
#define FE009_TEST_FAULT_INJECTION
#include "../src/coordinator/archived_production_session.h"
#include "fe052_connected_fixture.h"
static int item_transport(){
 using namespace fortress::coordinator;
 DFConfig c{16,16,8,2,42};World src(df_create(&c),df_destroy),dst(df_create(&c),df_destroy);
 CHECK(src&&dst&&item_modes(src.get())&&item_modes(dst.get()));
 auto a=src.get(),b=dst.get();
 int uid=-99;uint32_t q=999;
 CHECK(df_import_enthalpy_material(a,2,10,10,4,777,&uid)==-2&&uid==-99);
 CHECK(!df_designate_structural_workshop(a,4,5,5,4)&&!df_designate_structural_workshop(b,4,5,5,4));
 CHECK(!df_import_enthalpy_material(a,2,10,10,4,777,&uid)&&uid==1&&item_audit(a));
 auto original=snap(a);
 CHECK(df_extract_profile_material(a,1,2)==-2&&snap(a)==original);
 CHECK(df_import_enthalpy_material(a,2,10,10,4,coupled_enthalpy_max+1,&uid)==-1&&uid==1&&snap(a)==original);
 CHECK(!df_journal_begin(a)&&df_extract_enthalpy_material(a,1,2,&q)==-2&&q==999);
 // Use the original non-recording checkpoint as authority.
 src.reset(df_load(original.data(),uint32_t(original.size())));a=src.get();CHECK(a);
 CHECK(!df_designate_structural_stockpile(b,4,4,4));
 auto initial_b=snap(b);auto total=total_heat(a)+total_heat(b);
 PhysicalExchange ex(105,42);auto x=ex.import_new(original),y=ex.import_new(initial_b);
 CHECK(x&&y&&ex.enroll(*x,1)==1);
 auto p=ProductionExchange::migrate(ex.snapshot());CHECK(p);
 auto ps=ProductionSession::migrate(p->snapshot());CHECK(ps);
 auto us=UnifiedProductionSession::migrate(ps->snapshot());CHECK(us);
 auto g=ArchivedProductionSession::genesis(us->snapshot());CHECK(g);
 auto u=ArchivedProductionSession::open(g->checkpoint,g->head);CHECK(u);
 auto energy=[&](WorldId w){auto cp=u->exchange().adapter().native_checkpoint(w);if(!cp)return UINT64_MAX;World n(df_load(cp->data(),uint32_t(cp->size())),df_destroy);return n&&item_audit(n.get())?total_heat(n.get()):UINT64_MAX;};
 CHECK(u->depart({{105,1},1,*x,*y,{4,4,4}}));
 auto r=u->exchange().receipt(1);CHECK(r&&r->coupled&&r->enthalpy==777&&energy(*x)+energy(*y)+r->enthalpy==total);
 auto transit=u->tail();auto image=u->exchange().snapshot();CHECK(image[4]==3);
 auto restored=PhysicalExchange::restore(image);CHECK(restored&&restored->snapshot()==image);
 CHECK(u->reconcile()&&u->reconcile()->transit_enthalpy==777);
 // CRC-repaired malformed mode and out-of-range energy must fail decoding.
 for(int mutation=0;mutation<2;++mutation){
  auto bad=image;size_t pos=bad.size()-9;
  if(!mutation)bad[pos]=2;else{++pos;detail::put(bad,pos,coupled_enthalpy_max+1,4);}
  pos=bad.size()-4;detail::put(bad,pos,persistence_detail::crc32(bad,pos),4);
  CHECK(!PhysicalExchange::restore(bad));
 }
 CHECK(!u->settle({105,1},TransferStage::arrived)&&u->tail()==transit);
 CHECK(u->settle({105,1},TransferStage::cancelled)&&energy(*x)+energy(*y)==total);
 CHECK(u->exchange().item(1)->uid==2&&u->reconcile()->transit_enthalpy==0);
 CHECK(u->depart({{105,2},1,*x,*y,{10,10,4}})&&u->settle({105,2},TransferStage::arrived));
 CHECK(energy(*x)+energy(*y)==total&&u->exchange().item(1)->uid==1&&u->reconcile()->transit_enthalpy==0);
 auto copy=u->exchange().adapter().native_checkpoint(*y);CHECK(copy);
 World arrived(df_load(copy->data(),uint32_t(copy->size())),df_destroy);CHECK(arrived&&item_audit(arrived.get()));
 CHECK(!df_get_item_enthalpy(arrived.get(),1,&q)&&q==777);
 auto before=snap(arrived.get());q=999;
 CHECK(df_extract_enthalpy_material(arrived.get(),2,2,&q)==-2&&q==999&&snap(arrived.get())==before);
 auto seal=u->seal();CHECK(seal&&ArchivedProductionSession::verify_link(g->checkpoint,g->head,*seal));
 auto reload=ArchivedProductionSession::open(seal->checkpoint,seal->head);
 CHECK(reload&&reload->exchange().snapshot()==u->exchange().snapshot());
 std::cout<<"FE-015 v117 enthalpy=777 exact escrow, reserved destination rejection, stale UID, cancellation, arrival and archive replay PASS\n";return 0;
}
static int item_authority(){
 using namespace fortress::coordinator;
 using Archive=ArchivedProductionSession;
 DFConfig c{16,16,8,2,42};World src(df_create(&c),df_destroy),dst(df_create(&c),df_destroy);
 CHECK(src&&dst&&item_modes(src.get())&&item_modes(dst.get()));
 auto a=src.get(),b=dst.get();
 CHECK(!df_designate_structural_workshop(a,4,5,5,4)&&!df_designate_structural_workshop(b,4,5,5,4));
 int uid=-1;CHECK(!df_import_enthalpy_material(a,2,10,10,4,777,&uid)&&uid==1);
 PhysicalExchange ex(106,42);auto x=ex.import_new(snap(a)),y=ex.import_new(snap(b));CHECK(x&&y&&ex.enroll(*x,1)==1);
 auto p=ProductionExchange::migrate(ex.snapshot());CHECK(p);auto ps=ProductionSession::migrate(p->snapshot());CHECK(ps);
 auto us=UnifiedProductionSession::migrate(ps->snapshot());CHECK(us);auto g=Archive::genesis(us->snapshot());CHECK(g);
 auto u=Archive::open(g->checkpoint,g->head);CHECK(u);
 auto energy=[&](WorldId id){auto cp=u->exchange().adapter().native_checkpoint(id);if(!cp)return UINT64_MAX;World n(df_load(cp->data(),uint32_t(cp->size())),df_destroy);return n&&item_audit(n.get())?total_heat(n.get()):UINT64_MAX;};
 auto total=energy(*x)+energy(*y);TilePosition site{10,10,4};using Env=UnifiedProductionSession::Environment;
 CHECK(u->depart({{106,1},1,*x,*y,site}));
 // Water carries sensible heat: injection adds 293, drain removes
 // the native tile temperature. At ambient the round trip is neutral.
 CHECK(u->change_environment(*y,Env::water,site)&&energy(*x)+energy(*y)+u->reconcile()->transit_enthalpy==total+293);
 CHECK(u->change_environment(*y,Env::drain,site)&&energy(*x)+energy(*y)+u->reconcile()->transit_enthalpy==total);
 auto empty=u->tail();CHECK(!u->change_environment(*y,Env::drain,site)&&u->tail()==empty);
 auto rollback=u->tail();UnifiedProductionSession::fail_publication(true);
 CHECK(!u->change_environment(*y,Env::magma,site)&&u->tail()==rollback);
 UnifiedProductionSession::fail_publication(false);
 CHECK(u->change_environment(*y,Env::magma,site));
 CHECK(energy(*x)+energy(*y)+u->reconcile()->transit_enthalpy==total+1800);
 auto tail=u->tail();CHECK(!u->settle({106,1},TransferStage::arrived)&&u->tail()==tail);
 CHECK(u->change_environment(*y,Env::drain_magma,site)&&u->settle({106,1},TransferStage::cancelled));
 CHECK(u->reconcile()->transit_enthalpy==0);
 auto sealed=u->seal();CHECK(sealed&&Archive::verify_link(g->checkpoint,g->head,*sealed));
 // Independent structural smelting fixture and direct native differential.
 World w(df_create(&c),df_destroy);CHECK(w&&item_modes(w.get()));auto n=w.get();
 CHECK(!df_designate_structural_workshop(n,4,5,5,4)&&!df_queue_structural_recipe(n,5,5,4,1)&&
       !df_supply_structural_item(n,2,10,5,4)&&!df_supply_structural_item(n,5,11,5,4));
 PhysicalExchange exp(107,42);auto world=exp.import_new(snap(n));CHECK(world&&exp.enroll(*world,1)==1);
 auto pp=ProductionExchange::migrate(exp.snapshot());CHECK(pp);auto ss=ProductionSession::migrate(pp->snapshot());CHECK(ss);
 auto uu=UnifiedProductionSession::migrate(ss->snapshot());CHECK(uu);auto gg=Archive::genesis(uu->snapshot());CHECK(gg);auto ar=Archive::open(gg->checkpoint,gg->head);CHECK(ar);
 bool released=false,complete=false;int production_tick=0;auto initial_energy=total_heat(n);
 for(int k=0;k<300&&!complete;++k){
   auto pre=snap(n);CHECK(itick(n)&&ar->step(*world)&&ar->exchange().adapter().native_checkpoint(*world)==std::optional<std::vector<uint8_t>>(snap(n)));
   if(!released&&!n->smeltHeld.empty()){
     int held=n->smeltHeld.begin()->second;auto loc=n->pos(n->items[held].tile);TilePosition at{loc[0],loc[1],loc[2]};
     CHECK(!df_add_heat(n,at.x,at.y,at.z)&&ar->change_environment(*world,Env::heat,at));
     CHECK(n->smeltHeld.empty()&&ar->exchange().adapter().native_checkpoint(*world)==std::optional<std::vector<uint8_t>>(snap(n)));
     CHECK(!ar->records().back().trace.empty()&&ar->records().back().trace[0].kind==8);
     CHECK(!df_remove_heat(n,at.x,at.y,at.z)&&ar->change_environment(*world,Env::cool,at));released=true;
   }
   const auto& events=ar->records().back().production;
   if(!events.empty()){
     World probe(df_load(pre.data(),uint32_t(pre.size())),df_destroy);CHECK(probe);int written=99;
     CHECK(df_step_coupled_production_trace(probe.get(),nullptr,0,&written)==-2&&written==99&&snap(probe.get())==pre);
     DFNativeProductionEvent native[3]{};CHECK(!df_step_coupled_production_trace(probe.get(),native,3,&written)&&written==3&&snap(probe.get())==snap(n));
     CHECK(native[0].kind==6&&native[1].kind==7&&native[2].kind==7&&native[0].after_destination==(native[1].after_destination+native[2].after_destination)/2);
     const auto& e=events.front();CHECK(events.size()==1&&e.fresh&&e.recipe==3&&e.first==1&&e.second==2&&e.output==3&&e.output_uid==3);complete=true;production_tick=e.tick;}
 }
 CHECK(released&&complete&&total_heat(n)==initial_energy&&ar->reconcile()->retired==2&&ar->reconcile()->live_by_material[6]==1);
 auto seal=ar->seal();CHECK(seal&&Archive::verify_link(gg->checkpoint,gg->head,*seal));
 auto reload=Archive::open(seal->checkpoint,seal->head);CHECK(reload&&reload->exchange().snapshot()==ar->exchange().snapshot());
 auto forged=*seal;forged.proof[forged.proof.size()-5]^=1;size_t crc=forged.proof.size()-4;
 detail::put(forged.proof,crc,persistence_detail::crc32(forged.proof,crc),4);
 CHECK(!Archive::verify_link(gg->checkpoint,gg->head,forged));
 std::cout<<"FE-016 coupled magma escrow, heat release, smelting fresh UID, energy conservation and sealed replay PASS tick="<<production_tick<<"\n";return 0;
}
static int item_epochs(){
 using namespace fortress::coordinator;
 using Archive=ArchivedProductionSession;
 DFConfig c{16,16,8,2,42};
 for(int recipe:{3,4,5}){
   const int first=recipe==3?1:recipe==4?2:6,output=recipe==3?3:recipe==4?6:7;
   World w(df_create(&c),df_destroy);CHECK(w&&item_modes(w.get()));auto n=w.get();
   CHECK(!df_designate_structural_workshop(n,recipe,5,5,4)&&!df_queue_structural_recipe(n,5,5,4,1));
   int uid=0;CHECK(!df_import_enthalpy_material(n,first,10,5,4,293,&uid)&&uid==1);
   if(recipe!=3)CHECK(!df_import_enthalpy_material(n,5,11,5,4,311,&uid)&&uid==2);
   PhysicalExchange ex(108+recipe,42);auto world=ex.import_new(snap(n));CHECK(world&&ex.enroll(*world,1)==1);
   if(recipe!=3)CHECK(ex.enroll(*world,2)==2);
   auto p=ProductionExchange::migrate(ex.snapshot());CHECK(p);auto ps=ProductionSession::migrate(p->snapshot());CHECK(ps);
   auto us=UnifiedProductionSession::migrate(ps->snapshot());CHECK(us);auto g=Archive::genesis(us->snapshot());CHECK(g);
   auto ar=Archive::open(g->checkpoint,g->head);CHECK(ar);
   auto energy=total_heat(n);bool cancelled=false,complete=false,refreshed=false,hazard=false;
   std::optional<UnifiedProductionSession::Token> stale;
   auto base=*g;
   auto prefix=std::string("fe017-r")+std::to_string(recipe);
   auto write=[&](const std::string& suffix,const std::vector<uint8_t>& bytes){
     std::ofstream f(prefix+suffix,std::ios::binary);f.write(reinterpret_cast<const char*>(bytes.data()),bytes.size());return bool(f);
   };
   CHECK(write("-genesis.fpa",g->checkpoint)&&write("-genesis.fep",g->proof));
   for(int k=0;k<300&&!complete;++k){
     CHECK(itick(n)&&ar->step_structural(*world)&&ar->exchange().adapter().native_checkpoint(*world)==std::optional<std::vector<uint8_t>>(snap(n)));
     auto token=ar->claim(1);if(!token&&recipe!=3)token=ar->claim(2);
     if(token&&!cancelled){
       CHECK(token->recipe==0&&token->site==token->destination);
       auto sealed=ar->seal();CHECK(sealed&&Archive::verify_link(base.checkpoint,base.head,*sealed));
       auto reload=Archive::open(sealed->checkpoint,sealed->head);CHECK(reload&&reload->claim(token->item)==token);
       CHECK(write("-next.fpa",sealed->checkpoint)&&write("-next.fpt",sealed->proof));
       ar=std::move(reload);base=*sealed;
       auto tail=ar->tail();CHECK(!ar->step(*world)&&ar->tail()==tail);
       auto bad=*token;++bad.epoch;CHECK(!ar->cancel_claim(bad)&&ar->tail()==tail);
       auto pre=snap(n);CHECK(df_cancel_coupled_reservation(n,token->uid,token->worker,token->destination+1)==-2&&snap(n)==pre);
       UnifiedProductionSession::fail_publication(true);CHECK(!ar->cancel_claim(*token)&&ar->tail()==tail);UnifiedProductionSession::fail_publication(false);
       CHECK(!df_cancel_coupled_reservation(n,token->uid,token->worker,token->destination)&&ar->cancel_claim(*token));
       CHECK(ar->exchange().adapter().native_checkpoint(*world)==std::optional<std::vector<uint8_t>>(snap(n))&&n->smeltHeld.empty());
       CHECK(!ar->claim(token->item));stale=token;cancelled=true;
     }else if(token&&stale&&token->item==stale->item){
       CHECK(token->epoch>stale->epoch);auto tail=ar->tail();CHECK(!ar->cancel_claim(*stale)&&ar->tail()==tail);refreshed=true;
       if(!hazard){
         using Env=UnifiedProductionSession::Environment;
         auto at=n->pos(token->destination);TilePosition loc{at[0],at[1],at[2]};
         CHECK(!df_add_heat(n,loc.x,loc.y,loc.z)&&ar->change_environment(*world,Env::heat,loc)&&!ar->claim(token->item));
         auto hot=ar->tail();CHECK(!ar->cancel_claim(*token)&&ar->tail()==hot);
         CHECK(!df_remove_heat(n,loc.x,loc.y,loc.z)&&ar->change_environment(*world,Env::cool,loc));
         CHECK(ar->exchange().adapter().native_checkpoint(*world)==std::optional<std::vector<uint8_t>>(snap(n)));hazard=true;
       }
     }
     const auto& events=ar->records().back().production;
     if(!events.empty()){
       const auto& e=events.front();CHECK(events.size()==1&&e.fresh&&e.first_material==first&&e.output_material==output&&e.second_material==(recipe==3?0:5)&&e.output_uid==(recipe==3?2:3));
       const auto& trace=ar->records().back().trace;CHECK(trace[0].kind==6&&trace[1].kind==7&&trace[0].after_destination==(trace[1].after_destination+(recipe==3?0:trace[2].after_destination))/(recipe==3?1:2));
       complete=true;
     }
   }
   CHECK(cancelled&&refreshed&&hazard&&complete&&total_heat(n)==energy&&ar->reconcile()->live_by_material[output]==1&&ar->reconcile()->retired==(recipe==3?1:2));
   auto seal=ar->seal();CHECK(seal&&Archive::verify_link(base.checkpoint,base.head,*seal));auto reload=Archive::open(seal->checkpoint,seal->head);
   CHECK(reload&&reload->exchange().snapshot()==ar->exchange().snapshot()&&!reload->claim(stale->item));
   CHECK(write("-final.fpa",seal->checkpoint)&&write("-final.fpt",seal->proof));
   std::cout<<"FE-017 structural recipe="<<recipe<<" cancellation, stale epoch, fresh output and energy replay PASS\n";
 }
 return 0;
}
#ifdef FE019_BASALT_FAULT_SWEEP
namespace fault {extern size_t calls,countdown;extern bool fired;}
static bool sweep_variable_completion(const std::vector<uint8_t>& before){
 auto fresh=[&](){return World(df_load(before.data(),uint32_t(before.size())),df_destroy);};
 auto canonical=fresh();if(!canonical)return false;
 std::array<DFNativeProductionEvent,16> expected{},rows{};int expected_n=-99;
 auto start=fault::calls;
 if(df_step_coupled_production_trace(canonical.get(),expected.data(),int(expected.size()),&expected_n)||expected_n!=4)return false;
 auto count=fault::calls-start;auto after=snap(canonical.get());size_t rejected=0,recovered=0;
 for(size_t j=0;j<count;++j){
  auto candidate=fresh();if(!candidate)return false;
  std::memset(rows.data(),0xa5,sizeof(rows));auto sentinel=rows;int n=-99;
  fault::fired=false;fault::countdown=j;int rc=df_step_coupled_production_trace(candidate.get(),rows.data(),int(rows.size()),&n);fault::countdown=SIZE_MAX;
  if(!fault::fired)return false;
  if(rc){
   ++rejected;if(n!=-99||std::memcmp(rows.data(),sentinel.data(),sizeof(rows))||snap(candidate.get())!=before||
    df_step_coupled_production_trace(candidate.get(),rows.data(),int(rows.size()),&n))return false;
  }else ++recovered;
  if(n!=expected_n||std::memcmp(rows.data(),expected.data(),size_t(n)*sizeof(rows[0]))||snap(candidate.get())!=after){
   std::cerr<<"FE-020 variable injection divergent success index="<<j<<" rc="<<rc<<" written="<<n<<"\n";return false;
  }
 }
 std::cout<<"FE-020 native variable completion allocations="<<count<<" rejected="<<rejected<<" recovered="<<recovered<<" PASS"<<std::endl;
 return rejected>0;
}
#endif
static int item_variable(bool continuous=false){
 using namespace fortress::coordinator;using Archive=ArchivedProductionSession;
 DFConfig c{16,16,8,2,42};World w(df_create(&c),df_destroy);CHECK(w&&item_modes(w.get()));auto n=w.get();
 CHECK(!df_designate_structural_workshop(n,6,5,5,4)&&!df_queue_structural_recipe(n,5,5,4,1));
 int uid=0;CHECK(!df_import_enthalpy_material(n,3,10,5,4,293,&uid)&&uid==1);
 CHECK(!df_import_enthalpy_material(n,3,11,5,4,311,&uid)&&uid==2);
 CHECK(!df_import_enthalpy_material(n,6,12,5,4,303,&uid)&&uid==3);
 if(continuous)CHECK(!df_enable_basalt_recovery(n)&&!df_enable_basalt_logistics(n)&&!df_enable_basalt_provenance(n));
 PhysicalExchange ex(120,42);auto world=ex.import_new(snap(n));CHECK(world&&ex.enroll(*world,1)==1);
 auto p=ProductionExchange::migrate(ex.snapshot());CHECK(p);auto ps=ProductionSession::migrate(p->snapshot());CHECK(ps);
 auto us=UnifiedProductionSession::migrate(ps->snapshot());CHECK(us);auto g=Archive::genesis(us->snapshot());CHECK(g);
 auto ar=Archive::open(g->checkpoint,g->head);CHECK(ar);
 auto initial=total_heat(n);bool done=false,held=false,handoff=false;int rejected=0;
 for(int k=0;k<400&&!done;++k){
   auto pre=snap(n);auto tail=ar->tail();CHECK(itick(n));
   if(n->items.size()==4){
#ifdef FE019_BASALT_FAULT_SWEEP
     if(!continuous)CHECK(sweep_variable_completion(pre));
#endif
     CHECK(!ar->step_structural(*world)&&ar->tail()==tail);
     UnifiedProductionSession::fail_publication(true);CHECK(!(continuous?ar->step_continuous(*world):ar->step_variable(*world))&&ar->tail()==tail);UnifiedProductionSession::fail_publication(false);
     ++rejected;
   }
   CHECK((continuous?ar->step_continuous(*world):ar->step_variable(*world))&&ar->exchange().adapter().native_checkpoint(*world)==std::optional<std::vector<uint8_t>>(snap(n)));
   const auto& r=ar->records().back();CHECK(r.production.empty());
   for(const auto& row:r.trace)if(row.kind==12){held|=row.after_state==13;handoff|=row.before_state==13&&row.after_state==1;}
   if(!r.variable.empty()){
     CHECK(r.variable.size()==1);const auto& e=r.variable[0];
     CHECK(e.recipe==6&&e.inputs.size()==3&&e.material==4&&e.uid==4&&e.output==4);
     std::set<int> uids;std::set<uint64_t> ids;uint32_t sum=0;std::multiset<int> materials;
     for(const auto& in:e.inputs){uids.insert(in.uid);ids.insert(in.item);materials.insert(in.material);sum+=in.enthalpy;CHECK(ar->exchange().item(in.item)->retired);}
     CHECK(uids==std::set<int>({1,2,3})&&ids==std::set<uint64_t>({1,2,3})&&materials==std::multiset<int>({3,3,6})&&e.enthalpy==sum/3);
     done=true;
   }
 }
 CHECK(done&&rejected==1&&total_heat(n)==initial&&ar->reconcile()->retired==3&&ar->reconcile()->live_by_material[4]==1&&(!continuous||(held&&handoff)));
 auto sealed=ar->seal();CHECK(sealed&&Archive::verify_link(g->checkpoint,g->head,*sealed));auto reload=Archive::open(sealed->checkpoint,sealed->head);CHECK(reload&&reload->exchange().snapshot()==ar->exchange().snapshot());
 auto forged=*sealed;forged.proof[forged.proof.size()-5]^=1;size_t crc=forged.proof.size()-4;detail::put(forged.proof,crc,persistence_detail::crc32(forged.proof,crc),4);CHECK(!Archive::verify_link(g->checkpoint,g->head,forged));
 auto write=[&](const char* path,const std::vector<uint8_t>& bytes){std::string name=path;if(continuous)name.replace(0,5,"fe023");std::ofstream f(name,std::ios::binary);f.write(reinterpret_cast<const char*>(bytes.data()),bytes.size());return bool(f);};
 CHECK(write("fe018-kit-genesis.fpa",g->checkpoint)&&write("fe018-kit-genesis.fep",g->proof)&&write("fe018-kit-next.fpa",sealed->checkpoint)&&write("fe018-kit-next.fpt",sealed->proof));
 std::cout<<"FE-018 variable kit: three exact input UIDs, counterpart adoption, energy conservation, rollback and archive replay PASS\n";return 0;
}
static int item_basalt_custody(){
 using namespace fortress::coordinator;using Archive=ArchivedProductionSession;
 DFConfig cfg{16,16,8,2,42};World src(df_create(&cfg),df_destroy),dst(df_create(&cfg),df_destroy);
 CHECK(src&&dst&&item_modes(src.get())&&item_modes(dst.get()));
 auto a=src.get(),b=dst.get();CHECK(!df_enable_basalt_recovery(a)&&!df_enable_basalt_recovery(b));
 CHECK(!df_designate_structural_workshop(a,4,5,5,4)&&!df_designate_structural_workshop(b,4,5,5,4));
 // Harvest an actual three-unit geological fragment, not a fabricated stone.
 int x=10,y=10,z=4,cell=a->index(x,y,z);CHECK(basin(a,x,y,z));
 stage(a,0,2,2,z);stage(a,1,3,2,z);
 for(int k=0;k<3;++k)CHECK(!df_add_magma(a,x,y,z));
 for(int k=0;k<100&&a->rock[cell]!=3;++k)CHECK(itick(a));
 CHECK(a->rock[cell]==3&&!df_fluid_excavate(a,x-1,y,z));
 CHECK(cool(a,cell)&&cool(a,a->index(x-1,y,z)));
 CHECK(!df_harvest_partial_basalt(a,x,y,z)&&a->items.size()==1&&a->items[0].basaltUnits==3);
 auto loc=a->pos(a->items[0].tile);TilePosition recovery{loc[0],loc[1],loc[2]},delivery{10,10,4};
 uint32_t q=0,units=0;CHECK(!df_get_item_enthalpy(a,1,&q)&&!df_get_basalt_units(a,1,&units)&&units==3);
 CHECK(!a->unsafe_item(0));auto total=total_heat(a)+total_heat(b);
 auto prior=snap(a);uint32_t sentinel=99;CHECK(df_extract_enthalpy_material(a,1,1,&sentinel)==-2&&sentinel==99&&snap(a)==prior);

#ifdef FE019_BASALT_FAULT_SWEEP
 for(bool importing:{false,true}){
  const auto before=importing?snap(b):prior;
  auto fresh=[&](){return World(df_load(before.data(),uint32_t(before.size())),df_destroy);};
  auto invoke=[&](DFWorld* w,uint32_t& mass,uint32_t& heat,int32_t& uid){
   return importing?df_import_basalt_material(w,10,10,4,3,q,&uid):df_extract_basalt_material(w,1,&mass,&heat);
  };
  auto canonical=fresh();CHECK(canonical);uint32_t mass=999,heat=999;int32_t uid=-99;
  auto start=fault::calls;CHECK(!invoke(canonical.get(),mass,heat,uid));auto count=fault::calls-start;
  auto after=snap(canonical.get());size_t rejected=0;
  for(size_t j=0;j<count;++j){
   auto candidate=fresh();CHECK(candidate);uint32_t m=999,h=999;int32_t u=-99;
   fault::fired=false;fault::countdown=j;int rc=invoke(candidate.get(),m,h,u);fault::countdown=SIZE_MAX;
   CHECK(fault::fired);
   if(rc){++rejected;CHECK(m==999&&h==999&&u==-99&&snap(candidate.get())==before);CHECK(!invoke(candidate.get(),m,h,u));}
   CHECK(m==mass&&h==heat&&u==uid&&snap(candidate.get())==after);
  }
  CHECK(rejected>0);std::cout<<"FE-019 native "<<(importing?"import":"extract")<<" allocations="<<count<<" rejected="<<rejected<<" PASS"<<std::endl;
 }
#endif
 PhysicalExchange ex(130,42);auto wa=ex.import_new(snap(a)),wb=ex.import_new(snap(b));CHECK(wa&&wb&&ex.enroll(*wa,1)==1);
 auto p=ProductionExchange::migrate(ex.snapshot());CHECK(p);auto ps=ProductionSession::migrate(p->snapshot());CHECK(ps);
 auto us=UnifiedProductionSession::migrate(ps->snapshot());CHECK(us);auto g=Archive::genesis(us->snapshot());CHECK(g);
 auto ar=Archive::open(g->checkpoint,g->head);CHECK(ar);
 auto tail=ar->tail();UnifiedProductionSession::fail_publication(true);CHECK(!ar->depart({{130,1},1,*wa,*wb,delivery})&&ar->tail()==tail);UnifiedProductionSession::fail_publication(false);
 CHECK(ar->depart({{130,1},1,*wa,*wb,delivery})&&ar->reconcile()->transit_basalt_units==3&&ar->reconcile()->transit_enthalpy==q);
 auto sealed=ar->seal();CHECK(sealed&&Archive::verify_link(g->checkpoint,g->head,*sealed));auto reopened=Archive::open(sealed->checkpoint,sealed->head);CHECK(reopened&&reopened->reconcile()->transit_basalt_units==3);ar=std::move(reopened);
 CHECK(ar->settle({130,1},TransferStage::cancelled)&&ar->reconcile()->transit_basalt_units==0&&ar->exchange().item(1)->uid==2);
 CHECK(ar->depart({{130,2},1,*wa,*wb,delivery})&&ar->reconcile()->transit_basalt_units==3);
 CHECK(ar->settle({130,2},TransferStage::arrived)&&ar->reconcile()->transit_basalt_units==0);
 auto cp=ar->exchange().adapter().native_checkpoint(*wa),dp=ar->exchange().adapter().native_checkpoint(*wb);CHECK(cp&&dp&&(*cp)[4]==177&&(*dp)[4]==177);
 World sa(df_load(cp->data(),uint32_t(cp->size())),df_destroy),db(df_load(dp->data(),uint32_t(dp->size())),df_destroy);
 CHECK(sa&&db&&item_audit(sa.get())&&item_audit(db.get())&&total_heat(sa.get())+total_heat(db.get())==total);
 uint64_t im=0,exp=0,harvest=0,active=0;
 CHECK(!df_get_basalt_custody_stats(sa.get(),&im,&exp)&&im==3&&exp==6&&!df_get_basalt_recovery_stats(sa.get(),&harvest,&active)&&harvest==3&&active==0);
 CHECK(!df_get_basalt_custody_stats(db.get(),&im,&exp)&&im==3&&exp==0&&!df_get_basalt_recovery_stats(db.get(),&harvest,&active)&&harvest==0&&active==3);
 CHECK(!df_get_basalt_units(db.get(),1,&units)&&units==3&&!df_get_item_enthalpy(db.get(),1,&units)&&units==q);
 auto final=ar->seal();CHECK(final&&Archive::verify_link(sealed->checkpoint,sealed->head,*final));
 auto bad=ar->exchange().snapshot();CHECK(bad[4]==4);bad[bad.size()-5]=4;size_t crc=bad.size()-4;detail::put(bad,crc,persistence_detail::crc32(bad,crc),4);CHECK(!PhysicalExchange::restore(bad));
 CHECK(!ar->step_variable(*wb));auto raw=snap(db.get());CHECK(!df_enable_basalt_logistics(db.get())&&snap(db.get())[4]==178&&checkpoint(db.get()));
 CHECK(!df_enable_basalt_provenance(db.get())&&snap(db.get())[4]==179&&checkpoint(db.get()));
 CHECK(!df_enable_fair_thermal_egress(db.get())&&snap(db.get())[4]==180&&checkpoint(db.get()));
 CHECK(!df_enable_shared_thermal_egress(db.get())&&snap(db.get())[4]==181&&checkpoint(db.get()));
 CHECK(!df_enable_resumable_thermal_egress(db.get())&&snap(db.get())[4]==182&&checkpoint(db.get()));
 PhysicalExchange independent(131,42);CHECK(!independent.import_new(raw));
 auto write=[](const char* path,const std::vector<uint8_t>& bytes){std::ofstream f(path,std::ios::binary);f.write(reinterpret_cast<const char*>(bytes.data()),bytes.size());return bool(f);};
 CHECK(write("fe019-basalt-genesis.fpa",g->checkpoint)&&write("fe019-basalt-genesis.fep",g->proof)&&
       write("fe019-basalt-next.fpa",sealed->checkpoint)&&write("fe019-basalt-next.fpt",sealed->proof)&&
       write("fe019-basalt-final.fpa",final->checkpoint)&&write("fe019-basalt-final.fpt",final->proof));

 std::cout<<"FE-019 tagged basalt: native harvest, cancel/re-depart/arrival, v177 persistence, exact mass and energy, forged escrow rejection PASS\n";return 0;
}
static int item_basalt_production(int chronological=0,size_t cert_shard=0,size_t cert_shards=1){
 CHECK(cert_shards&&cert_shard<cert_shards&&cert_shards<=64);
 using namespace fortress::coordinator;using Archive=ArchivedProductionSession;using Env=UnifiedProductionSession::Environment;
 DFConfig cfg{16,16,8,2,42};World src(df_create(&cfg),df_destroy),dst(df_create(&cfg),df_destroy);
 CHECK(src&&dst&&item_modes(src.get())&&item_modes(dst.get()));
 auto harvest=[](DFWorld* n,int x,int y,int count){
  int z=4,a=n->index(x,y,z);if(df_enable_basalt_recovery(n)||!basin(n,x,y,z))return false;
  stage(n,0,2,2,z);stage(n,1,3,2,z);
  for(int k=0;k<count;++k)if(df_add_magma(n,x,y,z))return false;
  for(int k=0;k<100&&n->rock[a]!=count;++k)if(!itick(n))return false;
  return n->rock[a]==count&&!df_fluid_excavate(n,x-1,y,z)&&cool(n,a)&&cool(n,n->index(x-1,y,z))&&!df_harvest_partial_basalt(n,x,y,z)&&n->items.size()==1&&n->items[0].basaltUnits==count;
 };
 auto a=src.get(),b=dst.get();CHECK(harvest(a,10,10,3)&&harvest(b,5,10,4));
 CHECK(!df_designate_structural_workshop(a,4,5,5,4)&&!df_designate_structural_workshop(b,3,4,5,4)&&!df_queue_structural_recipe(b,4,5,4,1));
 CHECK(!df_designate_structural_stockpile(b,7,5,4));
 for(auto n:{a,b})CHECK(!df_enable_basalt_logistics(n)&&!df_enable_basalt_provenance(n)&&snap(n)[4]==120);
 PhysicalExchange ex(140,42);auto wa=ex.import_new(snap(a)),wb=ex.import_new(snap(b));CHECK(wa&&wb&&ex.enroll(*wa,1)==1&&ex.enroll(*wb,1)==2);
 auto p=ProductionExchange::migrate(ex.snapshot());CHECK(p);auto ps=ProductionSession::migrate(p->snapshot());CHECK(ps);auto us=UnifiedProductionSession::migrate(ps->snapshot());CHECK(us);
 auto g=Archive::genesis(us->snapshot());CHECK(g);auto ar=Archive::open(g->checkpoint,g->head);CHECK(ar);
 const auto energy=total_heat(a)+total_heat(b);
 uint32_t q=0;CHECK(!df_get_item_enthalpy(a,1,&q));CHECK(ar->depart({{140,1},1,*wa,*wb,{9,5,4}})&&ar->settle({140,1},TransferStage::arrived));
 std::optional<Archive::Seal> certified;std::optional<Archive> late;
 if(chronological==3){
  auto arrived=ar->seal();CHECK(arrived&&Archive::verify_link(g->checkpoint,g->head,*arrived));
  ar=Archive::open(arrived->checkpoint,arrived->head);late=Archive::open(arrived->checkpoint,arrived->head);CHECK(ar&&late);
  auto prior=ar->tail();auto native=ar->exchange().adapter().native_checkpoint(*wb);
#ifdef FE019_BASALT_FAULT_SWEEP
  auto start=fault::calls;
#endif
  CHECK(ar->certify_geological_frontier(*wb));
#ifdef FE019_BASALT_FAULT_SWEEP
  auto allocations=fault::calls-start;auto expected=ar->tail();size_t rejected=0,recovered=0;
  std::cout<<"FE-025 certificate allocation sweep points="<<allocations<<" shard="<<cert_shard<<"/"<<cert_shards<<std::endl;
  for(size_t j=cert_shard;j<allocations;j+=cert_shards){
   auto c=Archive::open(arrived->checkpoint,arrived->head);CHECK(c);
   fault::fired=false;fault::countdown=j;bool rc=c->certify_geological_frontier(*wb);fault::countdown=SIZE_MAX;CHECK(fault::fired);
   if(!rc){++rejected;CHECK(c->tail()==prior&&c->certify_geological_frontier(*wb));}else ++recovered;
   CHECK(c->tail()==expected);
  }
  CHECK(rejected>0);std::cout<<"FE-025 certificate allocation points="<<allocations<<" exercised="<<rejected+recovered<<" rejected="<<rejected<<" recovered="<<recovered<<" PASS"<<std::endl;
#endif
  CHECK(ar->exchange().adapter().native_checkpoint(*wb)==native&&ar->exchange().snapshot()[4]==5);
  certified=ar->seal();CHECK(certified&&Archive::verify_link(arrived->checkpoint,arrived->head,*certified));
  ar=Archive::open(certified->checkpoint,certified->head);CHECK(ar);
  auto write=[](const char* path,const std::vector<uint8_t>& bytes){std::ofstream f(path,std::ios::binary);f.write(reinterpret_cast<const char*>(bytes.data()),bytes.size());return bool(f);};
  CHECK(write("fe025-basalt-genesis.fpa",g->checkpoint)&&write("fe025-basalt-genesis.fep",g->proof)&&write("fe025-basalt-next.fpa",arrived->checkpoint)&&write("fe025-basalt-next.fpt",arrived->proof)&&write("fe025-basalt-final.fpa",certified->checkpoint)&&write("fe025-basalt-final.fpt",certified->proof));
 }
 auto cp=ar->exchange().adapter().native_checkpoint(*wb);CHECK(cp&&(*cp)[4]==179);
 dst.reset(df_load(cp->data(),cp->size()));b=dst.get();CHECK(b&&b->items.size()==2&&b->items[1].basaltUnits==3);
 bool merged=false,produced=false,heated=false,mass_proof=false;int tick=0;
 for(;tick<250&&!produced;++tick){
  auto tail=ar->tail();CHECK(itick(b));
  CHECK((chronological>=2?ar->step_continuous(*wb):chronological?ar->step_chronological(*wb):ar->step_variable(*wb))&&ar->exchange().adapter().native_checkpoint(*wb)==std::optional<std::vector<uint8_t>>(snap(b)));
  const auto& r=ar->records().back();
  for(const auto& e:r.trace)if(e.kind==9){CHECK(!merged);merged=true;CHECK(e.before_destination==e.before_state&&e.before_state+e.after_state==7);}
  for(const auto& e:r.trace)if(e.kind==10){CHECK(e.before_destination==7&&e.before_state==7);mass_proof=true;}
  if(!r.variable.empty()){CHECK(merged&&r.variable.size()==1&&r.variable[0].recipe==3&&r.variable[0].inputs.size()==1&&r.variable[0].material==3);produced=true;}
  if(late){
   CHECK(late->step_continuous(*wb));
   if(merged){
    CHECK(late->exchange().snapshot()[4]!=5&&late->certify_geological_frontier(*wb)&&late->exchange().snapshot()==ar->exchange().snapshot());
    late.reset();std::cout<<"FE-025 early versus post-merge certification exact ledger equivalence PASS"<<std::endl;
   }
  }
  auto token=ar->claim(1);if(!token)token=ar->claim(2);
  if(merged&&!heated&&!produced&&token){
   auto pos=b->pos(token->destination);auto loc=TilePosition{pos[0],pos[1],pos[2]};
   CHECK(!df_add_heat(b,loc.x,loc.y,loc.z)&&ar->change_environment(*wb,Env::heat,loc)&&!ar->claim(token->item));
   auto hot=ar->tail();CHECK(!ar->cancel_claim(*token)&&ar->tail()==hot);
   CHECK(!df_remove_heat(b,loc.x,loc.y,loc.z)&&ar->change_environment(*wb,Env::cool,loc));
   CHECK(ar->exchange().adapter().native_checkpoint(*wb)==std::optional<std::vector<uint8_t>>(snap(b)));heated=true;
  }
 }
 CHECK(!late&&merged&&produced&&heated&&mass_proof&&ar->reconcile()->retired==2&&ar->reconcile()->live_by_material[3]==1&&ar->reconcile()->transit_basalt_units==0);
 uint64_t im=0,exp=0,h=0,active=0;CHECK(!df_get_basalt_custody_stats(b,&im,&exp)&&im==3&&!exp&&!df_get_basalt_recovery_stats(b,&h,&active)&&h==4&&!active&&b->basaltTransferTotal==1&&b->audit_basalt());
 auto sp=ar->exchange().adapter().native_checkpoint(*wa);CHECK(sp);World source(df_load(sp->data(),sp->size()),df_destroy);CHECK(source&&total_heat(source.get())+total_heat(b)==energy);
 auto final=ar->seal();CHECK(final&&(certified?Archive::verify_link(certified->checkpoint,certified->head,*final):Archive::verify_link(g->checkpoint,g->head,*final)));auto reload=Archive::open(final->checkpoint,final->head);CHECK(reload&&reload->exchange().snapshot()==ar->exchange().snapshot());
 auto write=[&](const char* path,const std::vector<uint8_t>& bytes){std::string name=path;if(chronological)name.replace(0,5,chronological==2?"fe023":"fe022");std::ofstream f(name,std::ios::binary);f.write(reinterpret_cast<const char*>(bytes.data()),bytes.size());return bool(f);};
 if(chronological==3){std::ofstream f("fe025-basalt-export.fpa",std::ios::binary),p("fe025-basalt-export.fpt",std::ios::binary);f.write(reinterpret_cast<const char*>(final->checkpoint.data()),final->checkpoint.size());p.write(reinterpret_cast<const char*>(final->proof.data()),final->proof.size());CHECK(f&&p);}
 else CHECK(write("fe020-basalt-genesis.fpa",g->checkpoint)&&write("fe020-basalt-genesis.fep",g->proof)&&write("fe020-basalt-next.fpa",final->checkpoint)&&write("fe020-basalt-next.fpt",final->proof));
 std::cout<<"FE-020 provenance: imported 3 + harvested 4, native merge, heat interruption, production, exact energy, authenticated replay PASS ticks="<<tick<<"\n";return 0;
}
static int item_geological(bool split=false,size_t shard=0,size_t shards=1,int chronological=0){
 CHECK(shards>0&&shard<shards&&shards<=64);
 using namespace fortress::coordinator;using Archive=ArchivedProductionSession;
 DFConfig cfg{16,16,8,1,42};World src(df_create(&cfg),df_destroy),dst(df_create(&cfg),df_destroy);
 CHECK(src&&dst&&item_modes(src.get())&&item_modes(dst.get()));
 auto prepare=[](DFWorld* n,int x,int y,int units){
  const int z=4,a=n->index(x,y,z);
  if(df_enable_basalt_recovery(n)||!basin(n,x,y,z))return false;
  stage(n,0,2,2,z);
  for(int k=0;k<units;++k)if(df_add_magma(n,x,y,z))return false;
  for(int t=0;t<150&&n->rock[a]!=units;++t)if(!itick(n))return false;
  return n->rock[a]==units&&!df_fluid_excavate(n,x-1,y,z)&&cool(n,a)&&cool(n,n->index(x-1,y,z));
 };
 auto a=src.get(),b=dst.get();
 CHECK(prepare(a,10,10,3)&&!df_harvest_partial_basalt(a,10,10,4)&&!df_designate_structural_workshop(a,4,5,5,4));
 CHECK(prepare(b,7,7,split?6:4)&&!df_fluid_excavate(b,8,7,4)&&cool(b,b->index(8,7,4)));
 for(auto n:{a,b})CHECK(!df_enable_basalt_logistics(n)&&!df_enable_basalt_provenance(n));
 stage(b,0,6,7,4);b->structural_index();
 CHECK(!df_designate_structural_wall(b,7,7,4,2)&&!df_designate_structural_workshop(b,4,5,5,4));
 PhysicalExchange ex(142,42);auto wa=ex.import_new(snap(a)),wb=ex.import_new(snap(b));CHECK(wa&&wb&&ex.enroll(*wa,1)==1);
 auto p=ProductionExchange::migrate(ex.snapshot());CHECK(p);auto ps=ProductionSession::migrate(p->snapshot());CHECK(ps);auto us=UnifiedProductionSession::migrate(ps->snapshot());CHECK(us);
 auto g=Archive::genesis(us->snapshot());CHECK(g);auto ar=Archive::open(g->checkpoint,g->head);CHECK(ar);
 CHECK(ar->depart({{142,1},1,*wa,*wb,{6,7,4}}));CHECK(ar->settle({142,1},TransferStage::arrived));
 auto sealed=ar->seal();CHECK(sealed&&Archive::verify_link(g->checkpoint,g->head,*sealed));
 ar=Archive::open(sealed->checkpoint,sealed->head);CHECK(ar);
 auto cp=ar->exchange().adapter().native_checkpoint(*wb);CHECK(cp);
 dst.reset(df_load(cp->data(),cp->size()));b=dst.get();CHECK(b);
 const auto energy=total_heat(b);auto before=ar->tail();
#ifdef FE019_BASALT_FAULT_SWEEP
 auto start=fault::calls;
#endif
 CHECK(itick(b)&&b->basaltHarvested==(split?6u:4u)&&b->items.size()==(split?2u:1u)&&b->items[0].basaltUnits==7);
 if(split)CHECK(b->items[1].basaltUnits==2);
#ifdef FE019_BASALT_FAULT_SWEEP
 start=fault::calls;
#endif
 CHECK((chronological==2?ar->step_continuous(*wb):chronological?ar->step_chronological(*wb):ar->step_variable(*wb)));
#ifdef FE019_BASALT_FAULT_SWEEP
 auto count=fault::calls-start;
 if(!split)std::cout<<"FE-021 geological transaction allocation points="<<count<<" shard="<<shard+1<<"/"<<shards<<std::endl;
#endif
 CHECK(ar->exchange().adapter().native_checkpoint(*wb)==std::optional<std::vector<uint8_t>>(snap(b)));
 CHECK(total_heat(b)==energy&&ar->exchange().snapshot()[4]==5);
 const auto& r=ar->records().back();int harvest_count=0;
 for(const auto& ev:r.trace)if(ev.kind==11){++harvest_count;
  if(ev.uid==1)CHECK(ev.before_state==3&&ev.after_state==7&&ev.before_destination==4);
  else CHECK(split&&ev.uid==2&&ev.before_state==0&&ev.after_state==2&&ev.before_destination==2);
 }
 CHECK(harvest_count==(split?2:1)&&ar->exchange().item_count()==(split?2u:1u));
 if(split)CHECK(ar->exchange().item(2)->uid==2&&ar->exchange().item(2)->owner.value==wb->value);
 auto terminal=ar->seal();CHECK(terminal&&Archive::verify_link(sealed->checkpoint,sealed->head,*terminal));
 auto reload=Archive::open(terminal->checkpoint,terminal->head);CHECK(reload&&reload->exchange().snapshot()==ar->exchange().snapshot());
 // Checkpoint tampering with valid CRC is not an authority: a false live
 // tag or frontier cannot survive physical audit, nor authenticated replay.
 auto bytes=ar->exchange().snapshot();auto bad=bytes;bad[bad.size()-5]^=1;
 auto fix=[](std::vector<uint8_t>& v){auto p=v.size()-4;detail::put(v,p,persistence_detail::crc32(v,v.size()-4),4);};
 fix(bad);CHECK(!PhysicalExchange::restore(bad));
 bad=bytes;bad[bad.size()-25]^=1;fix(bad);CHECK(!PhysicalExchange::restore(bad));
 CHECK(reload->depart({{142,2},1,*wb,*wa,{9,10,4}})&&reload->settle({142,2},TransferStage::arrived));
 CHECK(reload->exchange().receipt(2)->basalt_units==7&&reload->reconcile()->transit_basalt_units==0);
 auto returned=reload->seal();CHECK(returned&&Archive::verify_link(terminal->checkpoint,terminal->head,*returned));
#ifdef FE019_BASALT_FAULT_SWEEP
 auto after=ar->tail();size_t rejected=0,recovered=0;
 const auto first=count*shard/shards,last=count*(shard+1)/shards;
 for(size_t j=first;j<last&&!split;++j){
  auto c=Archive::open(sealed->checkpoint,sealed->head);CHECK(c);
  fault::fired=false;fault::countdown=j;bool rc=(chronological==2?c->step_continuous(*wb):chronological?c->step_chronological(*wb):c->step_variable(*wb));fault::countdown=SIZE_MAX;
  CHECK(fault::fired);
  if(!rc){++rejected;CHECK(c->tail()==before&&(chronological==2?c->step_continuous(*wb):chronological?c->step_chronological(*wb):c->step_variable(*wb)));}else ++recovered;
  CHECK(c->tail()==after);
  if((j-first+1)%100==0)std::cout<<"FE-021 geological fault sweep "<<j+1<<"/"<<last<<std::endl;
 }
 if(!split){CHECK(rejected+recovered==last-first);if(shards==1)CHECK(rejected>0);std::cout<<"FE-021 geological allocations="<<last-first<<" rejected="<<rejected<<" recovered="<<recovered<<" PASS"<<std::endl;}
#endif
 auto write=[&](const char* path,const std::vector<uint8_t>& data){std::string name=path;if(chronological)name.replace(0,5,chronological==2?"fe023":"fe022");std::ofstream f(name,std::ios::binary);f.write(reinterpret_cast<const char*>(data.data()),data.size());return bool(f);};
 if(!split&&shard==0)CHECK(write("fe021-geology-genesis.fpa",g->checkpoint)&&write("fe021-geology-genesis.fep",g->proof)&&write("fe021-geology-next.fpa",sealed->checkpoint)&&write("fe021-geology-next.fpt",sealed->proof)&&write("fe021-geology-final.fpa",terminal->checkpoint)&&write("fe021-geology-final.fpt",terminal->proof));
 else if(split)CHECK(write("fe021-split-genesis.fpa",g->checkpoint)&&write("fe021-split-genesis.fep",g->proof)&&write("fe021-split-next.fpa",sealed->checkpoint)&&write("fe021-split-next.fpt",sealed->proof)&&write("fe021-split-final.fpa",terminal->checkpoint)&&write("fe021-split-final.fpt",terminal->proof));
 std::cout<<"FE-021 geological harvest: imported 3 + native harvested "<<(split?6:4)<<", FEI1 v5 frontier, exact energy, re-export and replay PASS"<<std::endl;
 return 0;
}
static int item_history_rollover(int chronological=0){
 using namespace fortress::coordinator;using Archive=ArchivedProductionSession;
 DFConfig cfg{16,16,8,1,42};World src(df_create(&cfg),df_destroy),dst(df_create(&cfg),df_destroy);
 CHECK(src&&dst&&item_modes(src.get())&&item_modes(dst.get()));
 auto a=src.get(),b=dst.get();
 for(auto n:{a,b})CHECK(!df_enable_basalt_recovery(n)&&!df_enable_basalt_logistics(n)&&!df_enable_basalt_provenance(n));
 // Canonical physical staging (as in structural_thermal_scale rollover).
 // All 4096 prior rows are produced by the real merge implementation.
 int site=b->index(7,5,4);stage(b,0,7,5,4);b->structural_index();CHECK(!df_designate_structural_stockpile(b,7,5,4));
 auto prepare=[&](){
  int receiver=b->create_loose(1,site,120,3),donor=b->create_loose(1,site,160,4);
  b->magmaAdded+=7;b->magmaRemoved+=7;b->basaltHarvested+=7;
  auto& v=b->items[donor];v.state=2;v.worker=1;v.destination=site;b->looseItems.erase(donor);b->free_destination_erase(site);b->hauling[0]=donor;b->log_begin(0,donor);
  return std::pair<int,int>{receiver,donor};
 };
 for(unsigned i=0;i<4096;++i){auto ids=prepare();b->finish_basalt_haul(0,ids.second,site);CHECK(b->basaltTransferTotal==i+1);}
 auto ids=prepare();CHECK(b->audit_basalt()&&checkpoint(b));
 int x=10,y=10,z=4,rock=a->index(x,y,z);CHECK(basin(a,x,y,z));stage(a,0,2,2,z);
 for(int k=0;k<3;++k)CHECK(!df_add_magma(a,x,y,z));
 for(int t=0;t<150&&a->rock[rock]!=3;++t)CHECK(itick(a));
 CHECK(a->rock[rock]==3&&!df_fluid_excavate(a,x-1,y,z)&&cool(a,rock)&&cool(a,a->index(x-1,y,z))&&!df_harvest_partial_basalt(a,x,y,z)&&!df_designate_structural_workshop(a,4,5,5,4));
 PhysicalExchange ex(143,42);auto wa=ex.import_new(snap(a)),wb=ex.import_new(snap(b));CHECK(wa&&wb&&ex.enroll(*wa,1)==1);
 auto p=ProductionExchange::migrate(ex.snapshot());CHECK(p);auto ps=ProductionSession::migrate(p->snapshot());CHECK(ps);auto us=UnifiedProductionSession::migrate(ps->snapshot());CHECK(us);
 auto g=Archive::genesis(us->snapshot());CHECK(g);auto ar=Archive::open(g->checkpoint,g->head);CHECK(ar);
 CHECK(ar->depart({{143,1},1,*wa,*wb,{9,5,4}}));CHECK(ar->settle({143,1},TransferStage::arrived));
 if(chronological==3){
  auto native=ar->exchange().adapter().native_checkpoint(*wb);auto prior=ar->tail();
  CHECK(!ar->certify_geological_frontier(WorldId{999,999})&&ar->tail()==prior);
  CHECK(ar->certify_geological_frontier(*wb)&&ar->exchange().snapshot()[4]==5&&ar->exchange().adapter().native_checkpoint(*wb)==native);
  auto certified=ar->tail();CHECK(!ar->certify_geological_frontier(*wb)&&ar->tail()==certified);
 }
 auto sealed=ar->seal();CHECK(sealed&&Archive::verify_link(g->checkpoint,g->head,*sealed));
 ar=Archive::open(sealed->checkpoint,sealed->head);CHECK(ar);
 auto cp=ar->exchange().adapter().native_checkpoint(*wb);CHECK(cp);dst.reset(df_load(cp->data(),cp->size()));b=dst.get();CHECK(b);
 CHECK(itick(b)&&b->basaltTransferTotal==4097&&b->items[ids.first].basaltUnits==7);
 CHECK((chronological>=2?ar->step_continuous(*wb):chronological?ar->step_chronological(*wb):ar->step_variable(*wb))&&ar->exchange().snapshot()[4]==5&&ar->exchange().adapter().native_checkpoint(*wb)==std::optional<std::vector<uint8_t>>(snap(b)));
 int merges=0;for(const auto& ev:ar->records().back().trace)if(ev.kind==9)++merges;CHECK(merges==1);
 auto rolled=ar->seal();CHECK(rolled&&Archive::verify_link(sealed->checkpoint,sealed->head,*rolled));
 ar=Archive::open(rolled->checkpoint,rolled->head);CHECK(ar);
 CHECK(ar->depart({{143,2},1,*wb,*wa,{9,10,4}})&&ar->settle({143,2},TransferStage::arrived));
 CHECK(ar->reconcile()->transit_basalt_units==0&&ar->exchange().item(1)->owner.value==wa->value);
 auto final=ar->seal();CHECK(final&&Archive::verify_link(rolled->checkpoint,rolled->head,*final));
 auto write=[&](const char* path,const std::vector<uint8_t>& data){std::string name=path;if(chronological)name.replace(0,5,chronological==3?"fe024":chronological==2?"fe023":"fe022");std::ofstream f(name,std::ios::binary);f.write(reinterpret_cast<const char*>(data.data()),data.size());return bool(f);};
 CHECK(write("fe021-rollover-genesis.fpa",g->checkpoint)&&write("fe021-rollover-genesis.fep",g->proof)&&write("fe021-rollover-next.fpa",sealed->checkpoint)&&write("fe021-rollover-next.fpt",sealed->proof)&&write("fe021-rollover-final.fpa",rolled->checkpoint)&&write("fe021-rollover-final.fpt",rolled->proof));
 if(chronological==3)CHECK(write("fe021-rollover-export.fpa",final->checkpoint)&&write("fe021-rollover-export.fpt",final->proof));
 std::cout<<"FE-021 actual native rollover 4096 -> 4097, certified custody survives archive restoration and re-export PASS"<<std::endl;return 0;
}
static int item_chronological_combined(){
 using namespace fortress::coordinator;using Archive=ArchivedProductionSession;
 DFConfig cfg{16,16,8,2,42};World w(df_create(&cfg),df_destroy);CHECK(w&&item_modes(w.get()));auto n=w.get();
 CHECK(!df_enable_basalt_recovery(n)&&!df_enable_basalt_logistics(n)&&!df_enable_basalt_provenance(n)&&basin(n,7,7,4));
 stage(n,0,2,2,4);stage(n,1,3,2,4);
 int rock=n->index(7,7,4);for(int k=0;k<4;++k)CHECK(!df_add_magma(n,7,7,4));
 for(int k=0;k<150&&n->rock[rock]!=4;++k)CHECK(itick(n));
 CHECK(n->rock[rock]==4&&!df_fluid_excavate(n,6,7,4)&&!df_fluid_excavate(n,8,7,4)&&cool(n,rock)&&cool(n,n->index(6,7,4))&&cool(n,n->index(8,7,4)));
 stage(n,0,6,7,4);stage(n,1,7,5,4);n->structural_index();
 CHECK(!df_designate_structural_wall(n,7,7,4,2)&&!df_designate_structural_stockpile(n,7,5,4)&&!df_designate_structural_workshop(n,4,5,5,4));
 int site=n->index(7,5,4),receiver=n->create_loose(1,site,120,3),donor=n->create_loose(1,site,160,4);
 n->magmaAdded+=7;n->magmaRemoved+=7;n->basaltHarvested+=7;
 auto& d=n->items[donor];d.state=2;d.worker=2;d.destination=site;n->looseItems.erase(donor);n->free_destination_erase(site);n->hauling[1]=donor;n->log_begin(1,donor);
 CHECK(checkpoint(n)&&n->audit_basalt());auto before=snap(n);
 // A real observed two-worker tick, not fabricated event rows.
 World probe(df_load(before.data(),before.size()),df_destroy);CHECK(probe);
 DFNativeProductionEvent expected[16]{};int count=-1;
 int trace_rc=df_step_coupled_production_trace(probe.get(),expected,16,&count);
 std::cout<<"FE-022 combined native trace rc="<<trace_rc<<" count="<<count;
 for(int j=0;j<count&&j<16;++j)std::cout<<" kind="<<expected[j].kind<<" uid="<<expected[j].uid;
 std::cout<<std::endl;
 CHECK(!trace_rc&&count==2&&((expected[0].kind==11&&expected[1].kind==9)||(expected[0].kind==9&&expected[1].kind==11)));
 const auto &harvest=expected[expected[0].kind==11?0:1],&merge=expected[expected[0].kind==9?0:1];
 CHECK(harvest.uid==3&&harvest.before_state==0&&harvest.after_state==4&&merge.uid==n->public_id(donor)&&merge.secondary_uid==n->public_id(receiver));
 auto after=snap(probe.get());World short_buffer(df_load(before.data(),before.size()),df_destroy);int written=123;
 CHECK(short_buffer&&df_step_coupled_production_trace(short_buffer.get(),expected,1,&written)==-2&&written==123&&snap(short_buffer.get())==before);
#ifdef FE019_BASALT_FAULT_SWEEP
 auto control=World(df_load(before.data(),before.size()),df_destroy);CHECK(control);DFNativeProductionEvent rows[16]{};int size=-1;
 auto alloc_start=fault::calls;CHECK(!df_step_coupled_production_trace(control.get(),rows,16,&size));auto allocations=fault::calls-alloc_start;
 CHECK(size==count&&snap(control.get())==after&&std::memcmp(rows,expected,count*sizeof(rows[0]))==0);
 size_t rejected=0,recovered=0;
 for(size_t j=0;j<allocations;++j){
  World candidate(df_load(before.data(),before.size()),df_destroy);CHECK(candidate);
  std::memset(rows,0xa5,sizeof(rows));DFNativeProductionEvent sentinel[16];std::memcpy(sentinel,rows,sizeof(rows));size=-1;
  fault::fired=false;fault::countdown=j;int rc=df_step_coupled_production_trace(candidate.get(),rows,16,&size);fault::countdown=SIZE_MAX;CHECK(fault::fired);
  if(rc){++rejected;CHECK(size==-1&&!std::memcmp(rows,sentinel,sizeof(rows))&&snap(candidate.get())==before&&!df_step_coupled_production_trace(candidate.get(),rows,16,&size));}else ++recovered;
  if(size!=count||std::memcmp(rows,expected,count*sizeof(rows[0]))||snap(candidate.get())!=after){std::cerr<<"FE-022 divergent allocation "<<j<<" rc="<<rc<<std::endl;return 1;}
 }
 CHECK(rejected>0);std::cout<<"FE-022 combined native allocation points="<<allocations<<" rejected="<<rejected<<" recovered="<<recovered<<" PASS"<<std::endl;
#endif
 PhysicalExchange ex(144,42);auto id=ex.import_new(before);CHECK(id&&ex.enroll(*id,n->public_id(receiver))==1&&ex.enroll(*id,n->public_id(donor))==2);
 auto p=ProductionExchange::migrate(ex.snapshot());CHECK(p);auto ps=ProductionSession::migrate(p->snapshot());CHECK(ps);auto us=UnifiedProductionSession::migrate(ps->snapshot());CHECK(us);
 auto g=Archive::genesis(us->snapshot());CHECK(g);auto ar=Archive::open(g->checkpoint,g->head);CHECK(ar&&ar->step_chronological(*id));
 CHECK(ar->exchange().adapter().native_checkpoint(*id)==std::optional<std::vector<uint8_t>>(after)&&ar->exchange().item(2)->retired&&ar->exchange().item(3)->uid==3);
 const auto& trace=ar->records().back().trace;CHECK(trace.size()>=2&&trace[0].kind==expected[0].kind&&trace[1].kind==expected[1].kind&&trace[0].sequence==0&&trace[1].sequence==1);
 auto sealed=ar->seal();CHECK(sealed&&Archive::verify_link(g->checkpoint,g->head,*sealed));
 // Reorder the two actual rows, repair their sequence values, CRC, proof
 // digest and head. Native replay, not only framing, must reject the forgery.
 auto forged=*sealed;size_t offset=20+32+52+4+8;
 CHECK(forged.proof.size()>offset+120);
 std::swap_ranges(forged.proof.begin()+offset,forged.proof.begin()+offset+60,forged.proof.begin()+offset+60);
 auto pos=offset+4;detail::put(forged.proof,pos,0,4);pos=offset+64;detail::put(forged.proof,pos,1,4);
 pos=forged.proof.size()-4;detail::put(forged.proof,pos,persistence_detail::crc32(forged.proof,pos),4);
 auto hash=archive_sha256(forged.proof);std::copy(hash.begin(),hash.end(),forged.checkpoint.begin()+64);
 pos=forged.checkpoint.size()-4;detail::put(forged.checkpoint,pos,persistence_detail::crc32(forged.checkpoint,pos),4);
 forged.head=archive_sha256(forged.checkpoint);CHECK(!Archive::verify_link(g->checkpoint,g->head,forged));
 auto write=[](const char* path,const std::vector<uint8_t>& data){std::ofstream f(path,std::ios::binary);f.write(reinterpret_cast<const char*>(data.data()),data.size());return bool(f);};
 CHECK(write("fe022-combined-genesis.fpa",g->checkpoint)&&write("fe022-combined-genesis.fep",g->proof)&&write("fe022-combined-next.fpa",sealed->checkpoint)&&write("fe022-combined-next.fpt",sealed->proof));
 std::cout<<"FE-022 same tick native harvest and merge, chronological sequence, canonical retire/mint, exact replay PASS"<<std::endl;return 0;
}
// FE-023: same physical UID can pass through two custody phases in one
// scheduler tick. Verify exact order, epoch advancement, durable attempts,
// restart and replay without using synthetic trace rows.
#include "../src/coordinator/durable_archive.h"
static int item_continuous_claim(){
 using namespace fortress::coordinator;using Archive=ArchivedProductionSession;using Store=DurableArchive;namespace fs=std::filesystem;
 DFConfig cfg{16,16,8,1,42};World w(df_create(&cfg),df_destroy);CHECK(w&&item_modes(w.get()));auto n=w.get();
 CHECK(!df_enable_basalt_recovery(n)&&!df_enable_basalt_logistics(n)&&!df_enable_basalt_provenance(n));
 // Advance real idle ticks, then position the worker on the input.
 while((n->s.tick+1+n->dwarves[0].id)%5)CHECK(itick(n));
 stage(n,0,5,5,4);n->structural_index();
 CHECK(!df_designate_structural_workshop(n,3,7,5,4)&&!df_queue_structural_recipe(n,7,5,4,1)&&!df_supply_structural_item(n,1,5,5,4));
 CHECK(checkpoint(n));auto before=snap(n);World probe(df_load(before.data(),before.size()),df_destroy);CHECK(probe);
 DFNativeProductionEvent expected[16]{};int count=-1;
 CHECK(!df_step_continuous_production_trace(probe.get(),expected,16,&count));
 std::cout<<"FE-023 claim native count="<<count;for(int j=0;j<count;++j)std::cout<<" "<<expected[j].kind<<":"<<expected[j].before_state<<"->"<<expected[j].after_state;std::cout<<std::endl;
 CHECK(count==2&&expected[0].kind==12&&expected[1].kind==12&&expected[0].uid==1&&expected[1].uid==1&&expected[0].before_state==0&&expected[0].after_state==1&&expected[1].before_state==1&&expected[1].after_state==2);
 auto after=snap(probe.get());int written=123;DFNativeProductionEvent sentinel[1]{},result[1]{};std::memset(sentinel,0xa5,sizeof(sentinel));std::memcpy(result,sentinel,sizeof(result));
 World short_buffer(df_load(before.data(),before.size()),df_destroy);CHECK(short_buffer&&df_step_continuous_production_trace(short_buffer.get(),result,1,&written)==-2&&written==123&&!std::memcmp(result,sentinel,sizeof(result))&&snap(short_buffer.get())==before);
 // Older entrypoint produces the legacy empty receipt for this same tick.
 World legacy(df_load(before.data(),before.size()),df_destroy);CHECK(legacy&&!df_step_coupled_production_trace(legacy.get(),nullptr,0,&written)&&written==0&&snap(legacy.get())==after);
 PhysicalExchange ex(145,42);auto id=ex.import_new(before);CHECK(id&&ex.enroll(*id,1)==1);
 auto p=ProductionExchange::migrate(ex.snapshot());CHECK(p);auto ps=ProductionSession::migrate(p->snapshot());CHECK(ps);auto us=UnifiedProductionSession::migrate(ps->snapshot());CHECK(us);
 auto g=Archive::genesis(us->snapshot());CHECK(g);auto ar=Archive::open(g->checkpoint,g->head);CHECK(ar);
 auto initial=ar->tail();
#ifdef FE019_BASALT_FAULT_SWEEP
 auto start=fault::calls;
#endif
 CHECK(ar->step_continuous(*id));
#ifdef FE019_BASALT_FAULT_SWEEP
 auto allocations=fault::calls-start;size_t rejected=0,recovered=0;auto final=ar->tail();
 for(size_t j=0;j<allocations;++j){
  auto c=Archive::open(g->checkpoint,g->head);CHECK(c);fault::fired=false;fault::countdown=j;bool rc=c->step_continuous(*id);fault::countdown=SIZE_MAX;CHECK(fault::fired);
  if(!rc){++rejected;CHECK(c->tail()==initial&&c->step_continuous(*id));}else ++recovered;
  CHECK(c->tail()==final);
 }
 CHECK(rejected>0);std::cout<<"FE-023 continuous claim allocation points="<<allocations<<" rejected="<<rejected<<" recovered="<<recovered<<" PASS"<<std::endl;
#endif
 CHECK(ar->exchange().adapter().native_checkpoint(*id)==std::optional<std::vector<uint8_t>>(after));
 const auto& trace=ar->records().back().trace;CHECK(trace.size()==2&&trace[0].kind==12&&trace[1].kind==12);
 auto token=ar->claim(1);CHECK(token&&token->epoch==2&&token->state==2);
 auto sealed=ar->seal();CHECK(sealed&&Archive::verify_link(g->checkpoint,g->head,*sealed));
 auto cold=Archive::open(sealed->checkpoint,sealed->head);CHECK(cold&&cold->claim(1)==token&&cold->cancel_claim(*token)&&!cold->claim(1));
 auto cancelled_tail=cold->tail();CHECK(!cold->cancel_claim(*token)&&cold->tail()==cancelled_tail);
 auto cancelled=cold->seal();CHECK(cancelled&&Archive::verify_link(sealed->checkpoint,sealed->head,*cancelled));
 auto forged=*sealed;size_t offset=20+32+52+4+8;CHECK(forged.proof.size()>offset+120);
 // Remove the pickup's correct predecessor tuple, reseal CRC and digests.
 auto pos=offset+60+32;detail::put(forged.proof,pos,0,4);
 pos=forged.proof.size()-4;detail::put(forged.proof,pos,persistence_detail::crc32(forged.proof,pos),4);
 auto hash=archive_sha256(forged.proof);std::copy(hash.begin(),hash.end(),forged.checkpoint.begin()+64);
 pos=forged.checkpoint.size()-4;detail::put(forged.checkpoint,pos,persistence_detail::crc32(forged.checkpoint,pos),4);
 forged.head=archive_sha256(forged.checkpoint);CHECK(!Archive::verify_link(g->checkpoint,g->head,forged));
 auto write=[](const char* path,const std::vector<uint8_t>& data){std::ofstream f(path,std::ios::binary);f.write(reinterpret_cast<const char*>(data.data()),data.size());return bool(f);};
 CHECK(write("fe023-claim-genesis.fpa",g->checkpoint)&&write("fe023-claim-genesis.fep",g->proof)&&write("fe023-claim-next.fpa",sealed->checkpoint)&&write("fe023-claim-next.fpt",sealed->proof)&&write("fe023-claim-final.fpa",cancelled->checkpoint)&&write("fe023-claim-final.fpt",cancelled->proof));
 // Use new per-test directories; never remove a caller-supplied directory.
 auto root=fs::path("fe023-attempt-fixture");CHECK(!fs::exists(root));CHECK(fs::create_directory(root));
 for(auto dir:{"data","authority","attempt13","attempt14"})CHECK(fs::create_directory(root/dir));
 Store init(root/"data",root/"authority");CHECK(init.initialize(*g)==Store::Result::committed);
 auto h=init.head();CHECK(h);
 auto before_hook=[](Store::Stage s){if(s==Store::Stage::before_head)throw std::runtime_error("pre-CAS interruption");};
 auto after_hook=[](Store::Stage s){if(s==Store::Stage::after_head)throw std::runtime_error("post-CAS interruption");};
 Store::FileAttempt first(root/"attempt13"),second(root/"attempt14");
 {Store failed(root/"data",root/"authority",before_hook);CHECK(failed.append_chronological(*h,*id,nullptr,&first)==Store::Result::indeterminate);}
 {Store reopened(root/"data",root/"authority");auto attempt=first.load();CHECK(attempt&&reopened.resolve(*attempt)==Store::Resolution::unchanged&&reopened.head()==h);
  CHECK(reopened.append_chronological(*h,*id,nullptr,&first)==Store::Result::committed&&reopened.resolve(*attempt)==Store::Resolution::confirmed);
  CHECK(reopened.append_chronological(*h,*id)==Store::Result::conflict);}
 auto next=init.head();CHECK(next&&next->revision==h->revision+1);
 {Store failed(root/"data",root/"authority",after_hook);CHECK(failed.append_continuous(*next,*id,nullptr,&second)==Store::Result::indeterminate);}
 {Store reopened(root/"data",root/"authority");auto attempt=second.load();CHECK(attempt&&reopened.resolve(*attempt)==Store::Resolution::confirmed);
  auto newest=reopened.head();CHECK(newest&&newest->revision==next->revision+1&&reopened.recover(*newest)&&reopened.append_continuous(*next,*id)==Store::Result::conflict);}
 fs::remove_all(root);
 std::cout<<"FE-023 exact acquisition/pickup, epoch=2, stale cancel rejection, archive and durable op13/op14 retry PASS"<<std::endl;return 0;
}

// FE-025: a hot worker relinquishes a cool input, which a second worker
// acquires and picks up during the same real scheduler tick.
static int item_hazard_reacquire(){
 using namespace fortress::coordinator;using Archive=ArchivedProductionSession;
 DFConfig cfg{16,16,8,2,42};World w(df_create(&cfg),df_destroy);CHECK(w&&item_modes(w.get()));auto n=w.get();
 CHECK(!df_enable_basalt_recovery(n)&&!df_enable_basalt_logistics(n)&&!df_enable_basalt_provenance(n));
 while((n->s.tick+1+n->dwarves[1].id)%5)CHECK(itick(n));
 stage(n,0,2,2,4);stage(n,1,5,5,4);n->structural_index();
 CHECK(!df_designate_structural_workshop(n,3,7,5,4)&&!df_queue_structural_recipe(n,7,5,4,1)&&!df_supply_structural_item(n,1,5,5,4));
 // Apply the hazard before physically staging the pre-tick worker claim.
 // Only initial scheduler state is staged: all emitted rows are native.
 for(int k=0;k<8;++k)CHECK(!df_add_heat(n,2,2,4));
 CHECK(n->unsafe_heat(n->index(2,2,4))&&!n->unsafe_heat(n->index(5,5,4)));
 auto& v=n->items[0];int dest=n->index(7,5,4);
 v.state=1;v.worker=1;v.destination=dest;n->looseItems.erase(0);n->material_erase(1,0);n->free_destination_erase(dest);n->hauling[0]=0;n->log_begin(0,0);
 CHECK(checkpoint(n));auto before=snap(n);
 World control(df_load(before.data(),before.size()),df_destroy);CHECK(control);
 DFNativeProductionEvent rows[16]{};int count=-1;CHECK(!df_step_continuous_production_trace(control.get(),rows,16,&count));
 std::cout<<"FE-025 hazard rows="<<count;for(int j=0;j<count;++j)std::cout<<" "<<rows[j].kind<<":"<<rows[j].uid<<":"<<rows[j].before_state<<"->"<<rows[j].after_state<<":"<<rows[j].before_worker<<"->"<<rows[j].after_worker;std::cout<<std::endl;
 CHECK(count==3&&rows[0].kind==12&&rows[0].before_state==1&&rows[0].after_state==0&&rows[0].before_worker==1&&rows[1].kind==12&&rows[1].before_state==0&&rows[1].after_state==1&&rows[1].after_worker==2&&rows[2].kind==12&&rows[2].before_state==1&&rows[2].after_state==2&&rows[2].after_worker==2);
 CHECK(rows[0].uid==1&&rows[1].uid==1&&rows[2].uid==1);
 PhysicalExchange ex(148,42);auto id=ex.import_new(before);CHECK(id&&ex.enroll(*id,1)==1);
 auto p=ProductionExchange::migrate(ex.snapshot());CHECK(p);auto ps=ProductionSession::migrate(p->snapshot());CHECK(ps);auto us=UnifiedProductionSession::migrate(ps->snapshot());CHECK(us);
 auto g=Archive::genesis(us->snapshot());CHECK(g);auto ar=Archive::open(g->checkpoint,g->head);CHECK(ar&&ar->step_continuous(*id));
 auto token=ar->claim(1);CHECK(token&&token->epoch==3&&token->state==2&&token->worker==2&&ar->exchange().adapter().native_checkpoint(*id)==std::optional<std::vector<uint8_t>>(snap(control.get())));
 auto seal=ar->seal();CHECK(seal&&Archive::verify_link(g->checkpoint,g->head,*seal));ar=Archive::open(seal->checkpoint,seal->head);CHECK(ar&&ar->claim(1)==token);
 auto stale=*token;stale.worker=1;stale.epoch=1;auto tail=ar->tail();CHECK(!ar->cancel_claim(stale)&&ar->tail()==tail&&ar->cancel_claim(*token)&&!ar->claim(1));
 auto final=ar->seal();CHECK(final&&Archive::verify_link(seal->checkpoint,seal->head,*final));
 auto write=[](const char* path,const std::vector<uint8_t>& data){std::ofstream f(path,std::ios::binary);f.write(reinterpret_cast<const char*>(data.data()),data.size());return bool(f);};
 CHECK(write("fe025-hazard-genesis.fpa",g->checkpoint)&&write("fe025-hazard-genesis.fep",g->proof)&&write("fe025-hazard-next.fpa",seal->checkpoint)&&write("fe025-hazard-next.fpt",seal->proof)&&write("fe025-hazard-final.fpa",final->checkpoint)&&write("fe025-hazard-final.fpt",final->proof));
 std::cout<<"FE-025 same tick thermal release, different worker acquisition/pickup, exact epoch=3, stale guard and replay PASS"<<std::endl;return 0;
}

// FE-027 nutrition acquisition and consumption across a seal.
static int item_nutrition_authority(size_t shard=0,size_t shards=1){
 using namespace fortress::coordinator;using Archive=ArchivedProductionSession;
 DFConfig cfg{16,16,8,1,42};World w(df_create(&cfg),df_destroy);CHECK(w&&item_modes(w.get()));auto n=w.get();
 CHECK(!df_enable_basalt_recovery(n)&&!df_enable_basalt_logistics(n)&&!df_enable_basalt_provenance(n));
 CHECK(!df_enable_structural_nutrition(n)&&!df_enable_structural_nutrition_reservations(n));
 stage(n,0,5,5,4);n->dwarves[0].food=2000;n->structural_index();
 CHECK(!df_designate_structural_workshop(n,4,9,5,4)&&!df_supply_structural_item(n,10,7,5,4));
 CHECK(checkpoint(n));auto before=snap(n);
 World probe(df_load(before.data(),before.size()),df_destroy);CHECK(probe);
 DFNativeProductionEvent rows[16]{};int count=123;
 CHECK(df_step_nutrition_production_trace(probe.get(),nullptr,0,&count)==-2&&count==123&&snap(probe.get())==before);
 CHECK(!df_step_nutrition_production_trace(probe.get(),rows,16,&count));
 CHECK(count==1&&rows[0].kind==13&&rows[0].before_state==0&&rows[0].after_state==9&&rows[0].recipe==1);
 auto claimed=snap(probe.get());CHECK(probe->nutrition[0]==0);
 PhysicalExchange ex(150,42);auto id=ex.import_new(before);CHECK(id);
 auto p=ProductionExchange::migrate(ex.snapshot());CHECK(p);auto ps=ProductionSession::migrate(p->snapshot());CHECK(ps);auto us=UnifiedProductionSession::migrate(ps->snapshot());CHECK(us);
 auto g=Archive::genesis(us->snapshot());CHECK(g);auto ar=Archive::open(g->checkpoint,g->head);CHECK(ar);
#ifdef FE019_BASALT_FAULT_SWEEP
 auto initial=ar->tail();auto start=fault::calls;
#endif
 CHECK(ar->step_nutrition(*id));
#ifdef FE019_BASALT_FAULT_SWEEP
 auto allocations=fault::calls-start;auto committed=ar->tail();size_t rejected=0,recovered=0;
 CHECK(shards&&shard<shards);
 for(size_t j=shard;j<allocations;j+=shards){auto c=Archive::open(g->checkpoint,g->head);CHECK(c);fault::fired=false;fault::countdown=j;bool ok=c->step_nutrition(*id);fault::countdown=SIZE_MAX;CHECK(fault::fired);
  if(!ok){++rejected;CHECK(c->tail()==initial&&c->step_nutrition(*id));}else ++recovered;CHECK(c->tail()==committed);}
 CHECK(rejected+recovered>0);std::cout<<"FE-027 nutrition acquisition allocation points="<<allocations<<" rejected="<<rejected<<" recovered="<<recovered<<" PASS"<<std::endl;
#endif
 CHECK(ar->exchange().adapter().native_checkpoint(*id)==std::optional<std::vector<uint8_t>>(claimed));
 auto first=ar->seal();CHECK(first&&Archive::verify_link(g->checkpoint,g->head,*first));ar=Archive::open(first->checkpoint,first->head);CHECK(ar);
 auto claim=ar->nutrition_observation(*id,1);CHECK(claim&&claim->epoch==1&&claim->event.after_state==9);
 bool consumed=false;
 for(int t=0;t<10&&!consumed;++t){CHECK(!df_step_nutrition_production_trace(probe.get(),rows,16,&count)&&ar->step_nutrition(*id));
  CHECK(ar->exchange().adapter().native_checkpoint(*id)==std::optional<std::vector<uint8_t>>(snap(probe.get())));
  for(int k=0;k<count;++k)if(rows[k].kind==13&&rows[k].after_state==4){CHECK(rows[k].before_state==9&&rows[k].uid==1&&rows[k].recipe==1&&rows[k].secondary_uid>0);consumed=true;}
 }
 auto spent=ar->nutrition_observation(*id,1);CHECK(spent&&spent->epoch==2&&spent->event.after_state==4);
 CHECK(consumed&&probe->items[0].state==4&&!probe->items[0].enthalpy&&probe->dwarves[0].food>=9900&&item_audit(probe.get()));
 auto final=ar->seal();CHECK(final&&Archive::verify_link(first->checkpoint,first->head,*final)&&Archive::open(final->checkpoint,final->head));
 auto write=[](const char* path,const std::vector<uint8_t>& data){std::ofstream f(path,std::ios::binary);f.write(reinterpret_cast<const char*>(data.data()),data.size());return bool(f);};
 CHECK(write("fe027-nutrition-genesis.fpa",g->checkpoint)&&write("fe027-nutrition-genesis.fep",g->proof)&&write("fe027-nutrition-next.fpa",first->checkpoint)&&write("fe027-nutrition-next.fpt",first->proof)&&write("fe027-nutrition-final.fpa",final->checkpoint)&&write("fe027-nutrition-final.fpt",final->proof));
 // A second actual scheduler fixture: hazard releases worker one's
 // staged claim, worker two acquires and immediately consumes it.
 DFConfig hazardCfg{16,16,8,2,42};World hazard(df_create(&hazardCfg),df_destroy);CHECK(hazard&&item_modes(hazard.get()));auto hn=hazard.get();
 CHECK(!df_enable_basalt_recovery(hn)&&!df_enable_basalt_logistics(hn)&&!df_enable_basalt_provenance(hn)&&!df_enable_structural_nutrition(hn)&&!df_enable_structural_nutrition_reservations(hn));
 stage(hn,0,2,2,4);stage(hn,1,5,5,4);hn->dwarves[1].food=2000;hn->structural_index();
 CHECK(!df_designate_structural_workshop(hn,4,9,5,4)&&!df_supply_structural_item(hn,10,5,5,4));
 for(int k=0;k<8;++k)CHECK(!df_add_heat(hn,2,2,4));
 hn->items[0].state=9;hn->items[0].worker=1;hn->nutrition[0]=0;hn->looseItems.erase(0);hn->material_erase(10,0);
 CHECK(checkpoint(hn));auto hazardous=snap(hn);
 CHECK(!df_step_nutrition_production_trace(hn,rows,16,&count));
 CHECK(count==3&&rows[0].kind==13&&rows[0].before_state==9&&rows[0].after_state==0&&rows[0].recipe==1&&rows[1].kind==13&&rows[1].after_state==9&&rows[1].recipe==2&&rows[2].kind==13&&rows[2].after_state==4&&rows[2].recipe==2);
 PhysicalExchange hx(151,42);auto hid=hx.import_new(hazardous);CHECK(hid);
 auto hp=ProductionExchange::migrate(hx.snapshot());CHECK(hp);auto hs=ProductionSession::migrate(hp->snapshot());CHECK(hs);auto hu=UnifiedProductionSession::migrate(hs->snapshot());CHECK(hu);
 auto hg=Archive::genesis(hu->snapshot());CHECK(hg);auto ha=Archive::open(hg->checkpoint,hg->head);CHECK(ha&&ha->step_nutrition(*hid));
 CHECK(ha->exchange().adapter().native_checkpoint(*hid)==std::optional<std::vector<uint8_t>>(snap(hn)));
 auto hf=ha->seal();CHECK(hf&&Archive::verify_link(hg->checkpoint,hg->head,*hf));ha=Archive::open(hf->checkpoint,hf->head);CHECK(ha);auto retired=ha->nutrition_observation(*hid,1);CHECK(retired&&retired->epoch==3&&retired->event.recipe==2&&retired->event.after_state==4);
 CHECK(write("fe027-nutrition-hazard-genesis.fpa",hg->checkpoint)&&write("fe027-nutrition-hazard-genesis.fep",hg->proof)&&write("fe027-nutrition-hazard-next.fpa",hf->checkpoint)&&write("fe027-nutrition-hazard-next.fpt",hf->proof));
 std::cout<<"FE-027 native nutritional acquisition, archive restoration, consumption, hazard reacquisition and enthalpy reconciliation PASS"<<std::endl;return 0;
}

// FE-028: one victim actor and food item share numeric ID 1, but
// their authoritative epochs are independent. Initial disaster state
// is staged; all reservation mutations and recovery are scheduler work.
static int item_rescue_authority(size_t shard=0,size_t shards=1){
 using namespace fortress::coordinator;using Archive=ArchivedProductionSession;
 DFConfig cfg{16,16,8,3,42};World w(df_create(&cfg),df_destroy);CHECK(w&&item_modes(w.get()));auto n=w.get();
 CHECK(!df_enable_basalt_recovery(n)&&!df_enable_basalt_logistics(n)&&!df_enable_basalt_provenance(n)&&!df_enable_structural_nutrition(n)&&!df_enable_structural_nutrition_reservations(n));
 CHECK(n->concurrentRescue&&n->persistentRescue);
 CHECK(!df_place_wall(n,7,7,4)&&!df_designate_structural_workshop(n,4,9,5,4));
 stage(n,0,7,7,4);stage(n,1,6,7,4);stage(n,2,10,7,4);const int target=n->index(7,7,4);
 CHECK(n->burial->bury(1,uint32_t(target),true)&&n->solid(target));n->structural_index();
 CHECK(!df_supply_structural_item(n,10,6,7,4));n->items[0].state=9;n->items[0].worker=2;n->nutrition[1]=0;
 n->looseItems.erase(0);n->material_erase(10,0);CHECK(checkpoint(n));auto before=snap(n);
 World probe(df_load(before.data(),before.size()),df_destroy);CHECK(probe);
 DFNativeProductionEvent rows[32]{};int count=123;
 CHECK(df_step_rescue_production_trace(probe.get(),nullptr,0,&count)==-2&&count==123&&snap(probe.get())==before);
 CHECK(!df_step_rescue_production_trace(probe.get(),rows,32,&count));
 std::cout<<"FE-028 first rows="<<count;for(int k=0;k<count;++k)std::cout<<" "<<rows[k].kind<<":"<<rows[k].uid<<":"<<rows[k].before_state<<"->"<<rows[k].after_state<<":"<<rows[k].after_worker;std::cout<<std::endl;
 CHECK(count==2&&rows[0].kind==13&&rows[0].before_state==9&&rows[0].after_state==0&&rows[1].kind==14&&rows[1].uid==1&&rows[1].before_state==0&&rows[1].after_state==1&&rows[1].after_worker==2);
 DFNativeRescueReservation rq{};CHECK(df_copy_rescue_reservations(probe.get(),&rq,1)==1&&rq.victim==1&&rq.worker==2&&rq.tile==uint32_t(target)&&rq.progress==1);
 PhysicalExchange ex(152,42);auto id=ex.import_new(before);CHECK(id);auto p=ProductionExchange::migrate(ex.snapshot());CHECK(p);auto ps=ProductionSession::migrate(p->snapshot());CHECK(ps);auto us=UnifiedProductionSession::migrate(ps->snapshot());CHECK(us);
 auto g=Archive::genesis(us->snapshot());CHECK(g);auto ar=Archive::open(g->checkpoint,g->head);CHECK(ar);
#ifdef FE019_BASALT_FAULT_SWEEP
 auto initial=ar->tail();auto start=fault::calls;
#endif
 CHECK(ar->step_rescue(*id));
#ifdef FE019_BASALT_FAULT_SWEEP
 auto allocations=fault::calls-start;auto committed=ar->tail();size_t rejected=0,recoveredFaults=0;
 CHECK(shards&&shard<shards);
 for(size_t j=shard;j<allocations;j+=shards){auto c=Archive::open(g->checkpoint,g->head);CHECK(c);fault::fired=false;fault::countdown=j;bool ok=c->step_rescue(*id);fault::countdown=SIZE_MAX;CHECK(fault::fired);
  if(!ok){++rejected;CHECK(c->tail()==initial&&c->step_rescue(*id));}else ++recoveredFaults;CHECK(c->tail()==committed);}
 CHECK(rejected+recoveredFaults>0);std::cout<<"FE-028 rescue acquisition allocation points="<<allocations<<" rejected="<<rejected<<" recovered="<<recoveredFaults<<" PASS"<<std::endl;
#endif
 CHECK(ar->exchange().adapter().native_checkpoint(*id)==std::optional<std::vector<uint8_t>>(snap(probe.get())));
 auto seal=ar->seal();CHECK(seal&&Archive::verify_link(g->checkpoint,g->head,*seal));ar=Archive::open(seal->checkpoint,seal->head);CHECK(ar);
 auto rescue=ar->rescue_observation(*id,1),food=ar->nutrition_observation(*id,1);
 CHECK(rescue&&food&&rescue->epoch==1&&food->epoch==1&&rescue->event.kind==14&&food->event.kind==13);
 unsigned advances=0;bool recovered=false;
 for(int t=0;t<25&&!recovered;++t){
  CHECK(!df_step_rescue_production_trace(probe.get(),rows,32,&count)&&ar->step_rescue(*id));
  CHECK(ar->exchange().adapter().native_checkpoint(*id)==std::optional<std::vector<uint8_t>>(snap(probe.get())));
  for(int k=0;k<count;++k)if(rows[k].kind==14){if(rows[k].after_state==1)++advances;else{CHECK(rows[k].secondary_uid==1&&rows[k].before_worker==2);recovered=true;}}
 }
 CHECK(recovered&&advances>0&&!probe->burial->buried(1)&&probe->dwarves[0].health>0&&df_copy_rescue_reservations(probe.get(),nullptr,0)==0);
 auto end=ar->seal();CHECK(end&&Archive::verify_link(seal->checkpoint,seal->head,*end));ar=Archive::open(end->checkpoint,end->head);CHECK(ar);
 rescue=ar->rescue_observation(*id,1);food=ar->nutrition_observation(*id,1);CHECK(rescue&&food&&rescue->epoch==advances+2&&rescue->event.secondary_uid==1&&food->epoch==1);
 auto write=[](const char* path,const std::vector<uint8_t>& data){std::ofstream f(path,std::ios::binary);f.write(reinterpret_cast<const char*>(data.data()),data.size());return bool(f);};
 CHECK(write("fe028-rescue-genesis.fpa",g->checkpoint)&&write("fe028-rescue-genesis.fep",g->proof)&&write("fe028-rescue-next.fpa",seal->checkpoint)&&write("fe028-rescue-next.fpt",seal->proof)&&write("fe028-rescue-final.fpa",end->checkpoint)&&write("fe028-rescue-final.fpt",end->proof));
 std::cout<<"FE-028 rescue acquisition, progress, completion, nutrition UID namespace, archive restoration PASS epoch="<<rescue->epoch<<std::endl;
 // Real scheduler replacement from a staged prior rescue job. Heat is
 // introduced before staging the reservation, so the tick owns release.
 World hazard(df_load(before.data(),before.size()),df_destroy);CHECK(hazard);auto hn=hazard.get();
 hn->release_nutrition(1);stage(hn,2,8,7,4);hn->structural_index();
 for(int k=0;k<8;++k)CHECK(!df_add_heat(hn,6,7,4));
 CHECK(hn->unsafe_heat(hn->index(6,7,4))&&!hn->unsafe_heat(hn->index(8,7,4)));
 CHECK(hn->rescueJobs.reserve({1,2,uint32_t(target),1})&&checkpoint(hn));auto hazardous=snap(hn);
 CHECK(!df_step_rescue_production_trace(hn,rows,32,&count));
 std::vector<DFNativeProductionEvent> replacements;for(int k=0;k<count;++k)if(rows[k].kind==14)replacements.push_back(rows[k]);
 CHECK(replacements.size()==2&&replacements[0].before_state==1&&replacements[0].after_state==0&&replacements[0].before_worker==2&&!replacements[0].secondary_uid&&replacements[1].before_state==0&&replacements[1].after_state==1&&replacements[1].after_worker==3);
 PhysicalExchange hx(153,42);auto hid=hx.import_new(hazardous);CHECK(hid);auto hp=ProductionExchange::migrate(hx.snapshot());CHECK(hp);auto hs=ProductionSession::migrate(hp->snapshot());CHECK(hs);auto hu=UnifiedProductionSession::migrate(hs->snapshot());CHECK(hu);
 auto hg=Archive::genesis(hu->snapshot());CHECK(hg);auto ha=Archive::open(hg->checkpoint,hg->head);CHECK(ha&&ha->step_rescue(*hid));
 CHECK(ha->exchange().adapter().native_checkpoint(*hid)==std::optional<std::vector<uint8_t>>(snap(hn)));
 auto hf=ha->seal();CHECK(hf&&Archive::verify_link(hg->checkpoint,hg->head,*hf));ha=Archive::open(hf->checkpoint,hf->head);CHECK(ha);
 auto replaced=ha->rescue_observation(*hid,1);CHECK(replaced&&replaced->epoch==2&&replaced->event.after_worker==3);
 CHECK(write("fe028-rescue-hazard-genesis.fpa",hg->checkpoint)&&write("fe028-rescue-hazard-genesis.fep",hg->proof)&&write("fe028-rescue-hazard-next.fpa",hf->checkpoint)&&write("fe028-rescue-hazard-next.fpt",hf->proof));
 std::cout<<"FE-028 same-tick hazardous rescuer release and replacement PASS"<<std::endl;return 0;
}

// FE-029: physical rescue and nutrition release on zero-tick environmental edits.
static int item_environment_rescue(size_t shard=0,size_t shards=64){
 using namespace fortress::coordinator;using Archive=ArchivedProductionSession;using Env=UnifiedProductionSession::Environment;
 DFConfig cfg{16,16,8,3,42};World w(df_create(&cfg),df_destroy);CHECK(w&&item_modes(w.get()));auto n=w.get();
 CHECK(!df_enable_basalt_recovery(n)&&!df_enable_basalt_logistics(n)&&!df_enable_basalt_provenance(n)&&!df_enable_structural_nutrition(n)&&!df_enable_structural_nutrition_reservations(n));
 CHECK(!df_place_wall(n,7,7,4)&&!df_designate_structural_workshop(n,4,9,5,4));
 stage(n,0,7,7,4);stage(n,1,6,7,4);stage(n,2,10,7,4);int target=n->index(7,7,4);
 CHECK(n->burial->bury(1,uint32_t(target),true));n->structural_index();CHECK(checkpoint(n));
 PhysicalExchange ex(154,42);auto id=ex.import_new(snap(n));CHECK(id);auto p=ProductionExchange::migrate(ex.snapshot());CHECK(p);auto ps=ProductionSession::migrate(p->snapshot());CHECK(ps);auto us=UnifiedProductionSession::migrate(ps->snapshot());CHECK(us);
 auto g=Archive::genesis(us->snapshot());CHECK(g);auto ar=Archive::open(g->checkpoint,g->head);CHECK(ar&&ar->step_rescue(*id));
 auto live=ar->rescue_observation(*id,1);CHECK(live&&live->epoch==1&&live->event.after_worker==2);auto first=ar->seal();CHECK(first&&Archive::verify_link(g->checkpoint,g->head,*first));ar=Archive::open(first->checkpoint,first->head);CHECK(ar);
 auto cp=ar->exchange().adapter().native_checkpoint(*id);CHECK(cp);World native(df_load(cp->data(),cp->size()),df_destroy);CHECK(native);const auto tick=native->s.tick;
 #ifdef FE019_BASALT_FAULT_SWEEP
 auto start=fault::calls;
#endif
 int edits=0;while(df_copy_rescue_reservations(native.get(),nullptr,0)&&edits<12){CHECK(!df_add_heat(native.get(),6,7,4)&&ar->change_environment(*id,Env::heat,{6,7,4}));++edits;CHECK(ar->exchange().adapter().native_checkpoint(*id)==std::optional<std::vector<uint8_t>>(snap(native.get())));}
 #ifdef FE019_BASALT_FAULT_SWEEP
 // Recreate the exact certified predecessor for each injected allocation.
 auto measure=Archive::open(first->checkpoint,first->head);CHECK(measure);start=fault::calls;CHECK(measure->change_environment_certified(*id,Env::heat,{6,7,4}));auto allocations=fault::calls-start;auto committed=measure->tail();size_t rejected=0,recoveredFaults=0;CHECK(shards&&shard<shards);
 for(size_t j=shard;j<allocations;j+=shards){auto c=Archive::open(first->checkpoint,first->head);CHECK(c);auto before=c->tail();fault::fired=false;fault::countdown=j;bool ok=c->change_environment_certified(*id,Env::heat,{6,7,4});fault::countdown=SIZE_MAX;CHECK(fault::fired);if(!ok){++rejected;CHECK(c->tail()==before&&c->change_environment_certified(*id,Env::heat,{6,7,4}));}else ++recoveredFaults;CHECK(c->tail()==committed);}
 CHECK(rejected+recoveredFaults>0);std::cout<<"FE-029 environmental allocation points="<<allocations<<" rejected="<<rejected<<" recovered="<<recoveredFaults<<" PASS"<<std::endl;
#endif
 CHECK(edits>0&&edits<12&&native->s.tick==tick&&!df_copy_rescue_reservations(native.get(),nullptr,0));live=ar->rescue_observation(*id,1);CHECK(live&&live->epoch==2&&live->event.before_worker==2&&live->event.after_state==0);
 auto invalid=ar->tail();CHECK(!ar->change_environment_certified(*id,Env::heat,{-1,0,0})&&ar->tail()==invalid);
 auto end=ar->seal();CHECK(end&&Archive::verify_link(first->checkpoint,first->head,*end));ar=Archive::open(end->checkpoint,end->head);CHECK(ar&&ar->rescue_observation(*id,1)->epoch==2);
 auto write=[](const char* path,const std::vector<uint8_t>& data){std::ofstream f(path,std::ios::binary);f.write(reinterpret_cast<const char*>(data.data()),data.size());return bool(f);};
 CHECK(write("fe029-environment-genesis.fpa",g->checkpoint)&&write("fe029-environment-genesis.fep",g->proof)&&write("fe029-environment-next.fpa",first->checkpoint)&&write("fe029-environment-next.fpt",first->proof)&&write("fe029-environment-final.fpa",end->checkpoint)&&write("fe029-environment-final.fpt",end->proof));
 CHECK(ar->step_rescue(*id));std::cout<<"FE-029 environmental release cross-seal and subsequent rescue tick PASS edits="<<edits<<std::endl;
 // General access reservation staged through the native validated geometry;
 // an environmental command invalidates the worker's route without advancing time.
 auto original=snap(n);World access(df_load(original.data(),original.size()),df_destroy);CHECK(access);auto a=access.get();
 CHECK(a->generalAccess&&a->immediateAccess);stage(a,1,5,7,4);stage(a,2,10,7,4);a->structural_index();
 CHECK(!df_place_wall(a,6,7,4));int barrier=a->index(6,7,4);DFWorld::GeneralDig job{1,2,0,{barrier}};
 CHECK(a->general_route_safe(job));a->generalDigs.push_back(job);CHECK(checkpoint(a));
 CHECK(!df_supply_structural_item(a,10,10,7,4));auto& food=a->items.back();food.state=9;food.worker=3;a->nutrition[2]=int(a->items.size()-1);a->looseItems.erase(a->nutrition[2]);a->material_erase(10,a->nutrition[2]);CHECK(checkpoint(a));
 DFNativeRescueReservation row{};CHECK(df_copy_access_reservations(a,3,&row,1)==1&&row.victim==1&&row.worker==2&&row.tile==uint32_t(barrier));
 PhysicalExchange ax(155,42);auto aid=ax.import_new(snap(a));CHECK(aid);auto ap=ProductionExchange::migrate(ax.snapshot());CHECK(ap);auto as=ProductionSession::migrate(ap->snapshot());CHECK(as);auto au=UnifiedProductionSession::migrate(as->snapshot());CHECK(au);auto ag=Archive::genesis(au->snapshot());CHECK(ag);auto aa=Archive::open(ag->checkpoint,ag->head);CHECK(aa);
 for(int k=0;k<8;++k){CHECK(!df_add_heat(a,5,7,4)&&aa->change_environment_certified(*aid,Env::heat,{5,7,4}));CHECK(!df_add_heat(a,10,7,4)&&aa->change_environment_certified(*aid,Env::heat,{10,7,4}));}
 CHECK(!df_copy_access_reservations(a,3,nullptr,0)&&a->nutrition[2]<0&&aa->exchange().adapter().native_checkpoint(*aid)==std::optional<std::vector<uint8_t>>(snap(a)));
 auto no=aa->nutrition_observation(*aid,1);CHECK(no&&no->event.before_state==9&&no->event.after_state==0);
 auto af=aa->seal();CHECK(af&&Archive::verify_link(ag->checkpoint,ag->head,*af));aa=Archive::open(af->checkpoint,af->head);CHECK(aa&&aa->nutrition_observation(*aid,1));
 CHECK(write("fe029-access-genesis.fpa",ag->checkpoint)&&write("fe029-access-genesis.fep",ag->proof)&&write("fe029-access-next.fpa",af->checkpoint)&&write("fe029-access-next.fpt",af->proof));
 std::cout<<"FE-029 general access and nutrition environmental invalidation PASS"<<std::endl;return 0;
}

// Direct rescue under connected authority: a traced environmental release
// must match the live worker and epoch, not merely a safe endpoint.
static int item_connected_rescue(){
 using namespace fortress::coordinator;using Archive=ArchivedProductionSession;using Env=UnifiedProductionSession::Environment;
 DFConfig cfg{16,16,8,3,42};World w(df_create(&cfg),df_destroy);CHECK(w&&item_modes(w.get()));auto n=w.get();
 CHECK(!df_enable_basalt_recovery(n)&&!df_enable_basalt_logistics(n)&&!df_enable_basalt_provenance(n)&&!df_enable_structural_nutrition(n)&&!df_enable_structural_nutrition_reservations(n));
 CHECK(!df_place_wall(n,7,7,4)&&!df_designate_structural_workshop(n,4,9,5,4));
 stage(n,0,7,7,4);stage(n,1,6,7,4);stage(n,2,10,7,4);int center=n->index(7,7,4);
 CHECK(n->burial->bury(1,uint32_t(center),true));n->structural_index();CHECK(checkpoint(n));
 PhysicalExchange ex(183,42);auto id=ex.import_new(snap(n));CHECK(id);auto p=ProductionExchange::migrate(ex.snapshot());CHECK(p);auto ps=ProductionSession::migrate(p->snapshot());CHECK(ps);auto us=UnifiedProductionSession::migrate(ps->snapshot());CHECK(us);
 auto g=Archive::genesis(us->snapshot());CHECK(g);auto ar=Archive::open(g->checkpoint,g->head);CHECK(ar);
 CHECK(ar->certify_geological_frontier(*id)&&ar->promote_hub_topology(*id)&&ar->promote_ordered_topology(*id)&&ar->promote_connected_authority(*id)&&ar->promote_hub_lifetimes(*id));
 auto live=ar->rescue_observation(*id,1);
 CHECK(live&&live->event.after_state==1&&live->event.after_worker>0);
 auto base=ar->seal();CHECK(base&&Archive::verify_link(g->checkpoint,g->head,*base));ar=Archive::open(base->checkpoint,base->head);CHECK(ar);
 auto cp=ar->exchange().adapter().native_checkpoint(*id);CHECK(cp);World ref(df_load(cp->data(),cp->size()),df_destroy);CHECK(ref);
 int worker=live->event.after_worker;auto d=ref->dwarves.at(worker-1);TilePosition at{d.x,d.y,d.z};
 DFNativeProductionEvent rows[128]{};int count=0;bool released=false;
 for(int k=0;k<12&&!released;++k){
  CHECK(!df_environment_causal_trace(ref.get(),1,at.x,at.y,at.z,rows,128,&count));
  for(int j=0;j<count;++j)if(rows[j].kind==14&&rows[j].uid==1&&!rows[j].after_state)released=true;
  if(released){
   Archive::ReservationRelease guard{{*id,Env::heat,at},14,1,worker,live->epoch};
   auto old=ar->tail();auto bad=guard;++bad.epoch;CHECK(!ar->apply_connected_intervention({bad})&&ar->tail()==old);
   bad=guard;++bad.worker;CHECK(!ar->apply_connected_intervention({bad})&&ar->tail()==old);
   CHECK(ar->apply_connected_intervention({guard}));
  }else CHECK(ar->change_causal_environment(*id,Env::heat,at));
  CHECK(ar->exchange().adapter().native_checkpoint(*id)==std::optional<std::vector<uint8_t>>(snap(ref.get())));
 }
 CHECK(released&&ar->rescue_observation(*id,1)->epoch==live->epoch+1&&ar->rescue_observation(*id,1)->event.after_state==0);
 auto end=ar->seal();CHECK(end&&Archive::verify_link(base->checkpoint,base->head,*end));
 auto write=[](const char* f,const std::vector<uint8_t>& b){std::ofstream o(f,std::ios::binary);o.write(reinterpret_cast<const char*>(b.data()),b.size());return bool(o);};
 CHECK(write("fe054-rescue-genesis.fpa",g->checkpoint)&&write("fe054-rescue-genesis.fep",g->proof)&&write("fe054-rescue-base.fpa",base->checkpoint)&&write("fe054-rescue-base.fpt",base->proof)&&write("fe054-rescue-final.fpa",end->checkpoint)&&write("fe054-rescue-final.fpt",end->proof));
 std::cout<<"FE-054 connected direct rescue release PASS"<<std::endl;return 0;
}

// FE-030: exercise the native access scheduler from admission through
// excavation, direct rescue and cross-seal reservation restoration.
static int item_access_authority(size_t shard=0,size_t shards=64){
 using namespace fortress::coordinator;using Archive=ArchivedProductionSession;using Env=UnifiedProductionSession::Environment;
 DFConfig cfg{16,16,8,2,42};World w(df_create(&cfg),df_destroy);CHECK(w&&item_modes(w.get()));auto n=w.get();
 CHECK(!df_enable_basalt_recovery(n)&&!df_enable_basalt_logistics(n)&&!df_enable_basalt_provenance(n)&&!df_enable_structural_nutrition(n)&&!df_enable_structural_nutrition_reservations(n));
 CHECK(n->generalAccess&&n->immediateAccess&&!df_designate_structural_workshop(n,4,9,5,4));for(auto xy:std::array<std::pair<int,int>,5>{{{7,7},{6,7},{8,7},{7,6},{7,8}}})CHECK(!df_place_wall(n,xy.first,xy.second,4));
 stage(n,0,7,7,4);stage(n,1,5,7,4);int target=n->index(7,7,4);CHECK(n->burial->bury(1,uint32_t(target),true));n->structural_index();CHECK(checkpoint(n));auto initial=snap(n);
 PhysicalExchange ex(156,42);auto id=ex.import_new(initial);CHECK(id);auto p=ProductionExchange::migrate(ex.snapshot());CHECK(p);auto ps=ProductionSession::migrate(p->snapshot());CHECK(ps);auto us=UnifiedProductionSession::migrate(ps->snapshot());CHECK(us);auto g=Archive::genesis(us->snapshot());CHECK(g);auto ar=Archive::open(g->checkpoint,g->head);CHECK(ar);
 DFNativeProductionEvent rows[128]{};int count=123;CHECK(df_step_access_production_trace(n,nullptr,0,&count)==-2&&count==123&&snap(n)==initial);
#ifdef FE019_BASALT_FAULT_SWEEP
 auto begin=fault::calls;
#endif
 CHECK(ar->step_access(*id));
#ifdef FE019_BASALT_FAULT_SWEEP
 auto allocations=fault::calls-begin;auto committed=ar->tail();size_t rejected=0,recovered=0;CHECK(shards&&shard<shards);
 for(size_t j=shard;j<allocations;j+=shards){auto c=Archive::open(g->checkpoint,g->head);CHECK(c);auto before=c->tail();fault::fired=false;fault::countdown=j;bool ok=c->step_access(*id);fault::countdown=SIZE_MAX;CHECK(fault::fired);if(!ok){++rejected;CHECK(c->tail()==before&&c->step_access(*id));}else ++recovered;CHECK(c->tail()==committed);}
 CHECK(rejected+recovered>0);std::cout<<"FE-030 access allocation points="<<allocations<<" rejected="<<rejected<<" recovered="<<recovered<<" PASS"<<std::endl;
#endif
 CHECK(!df_step_access_production_trace(n,rows,128,&count));std::cout<<"FE-030 first rows="<<count;for(int k=0;k<count;++k)std::cout<<" "<<rows[k].kind<<":"<<rows[k].before_state<<"->"<<rows[k].after_state<<":"<<rows[k].after_type;std::cout<<std::endl;
 CHECK(ar->exchange().adapter().native_checkpoint(*id)==std::optional<std::vector<uint8_t>>(snap(n)));
 auto access=ar->access_observation(*id,1);CHECK(access&&access->event.kind==15&&access->event.recipe==3&&access->event.after_state==1&&access->epoch>=2);
 auto first=ar->seal();CHECK(first&&Archive::verify_link(g->checkpoint,g->head,*first));ar=Archive::open(first->checkpoint,first->head);CHECK(ar&&ar->access_observation(*id,1));
 auto write=[](const char* path,const std::vector<uint8_t>& data){std::ofstream f(path,std::ios::binary);f.write(reinterpret_cast<const char*>(data.data()),data.size());return bool(f);};
 CHECK(write("fe030-access-genesis.fpa",g->checkpoint)&&write("fe030-access-genesis.fep",g->proof)&&write("fe030-access-next.fpa",first->checkpoint)&&write("fe030-access-next.fpt",first->proof));
 // A separate branch from the same seal: external heat cancels the actual
 // access worker, and the normal environment API must preserve its epoch.
 auto hazard=Archive::open(first->checkpoint,first->head);CHECK(hazard);auto cp=hazard->exchange().adapter().native_checkpoint(*id);CHECK(cp);World hn(df_load(cp->data(),cp->size()),df_destroy);CHECK(hn);
 auto worker=hn->dwarves[1];CHECK(!df_add_heat(hn.get(),worker.x,worker.y,worker.z)&&hazard->change_environment(*id,Env::heat,{worker.x,worker.y,worker.z}));auto h=hazard->access_observation(*id,1);CHECK(h&&h->epoch==access->epoch+1&&!h->event.after_state&&!h->event.secondary_uid&&hazard->exchange().adapter().native_checkpoint(*id)==std::optional<std::vector<uint8_t>>(snap(hn.get())));
 auto hs=hazard->seal();CHECK(hs&&Archive::verify_link(first->checkpoint,first->head,*hs));CHECK(write("fe030-hazard-genesis.fpa",g->checkpoint)&&write("fe030-hazard-genesis.fep",g->proof)&&write("fe030-hazard-next.fpa",first->checkpoint)&&write("fe030-hazard-next.fpt",first->proof)&&write("fe030-hazard-final.fpa",hs->checkpoint)&&write("fe030-hazard-final.fpt",hs->proof));
 bool completed=false,direct=false,recoveredVictim=false;for(int t=0;t<40&&!recoveredVictim;++t){CHECK(!df_step_access_production_trace(n,rows,128,&count)&&ar->step_rescue(*id));CHECK(ar->exchange().adapter().native_checkpoint(*id)==std::optional<std::vector<uint8_t>>(snap(n)));for(int k=0;k<count;++k){auto& r=rows[k];if(r.kind==15&&r.secondary_uid==1)completed=true;if(r.kind==14){direct=true;if(r.secondary_uid==1)recoveredVictim=true;}}}
 CHECK(completed&&direct&&recoveredVictim&&!n->burial->buried(1));auto final=ar->seal();CHECK(final&&Archive::verify_link(first->checkpoint,first->head,*final));ar=Archive::open(final->checkpoint,final->head);CHECK(ar&&ar->access_observation(*id,1)&&ar->rescue_observation(*id,1));
 CHECK(write("fe030-access-final.fpa",final->checkpoint)&&write("fe030-access-final.fpt",final->proof));std::cout<<"FE-030 access admission, progress, hazard epoch, completion, direct rescue and cold restore PASS"<<std::endl;return 0;
}

// FE-031: two-wall access route, loss of worker and real scheduler replacement.
static int item_access_path(size_t shard=0,size_t shards=64,bool mandatory=false){
 using namespace fortress::coordinator;using Archive=ArchivedProductionSession;using Env=UnifiedProductionSession::Environment;
 DFConfig cfg{16,16,8,3,42};World w(df_create(&cfg),df_destroy);CHECK(w&&item_modes(w.get()));auto n=w.get();
 CHECK(!df_enable_basalt_recovery(n)&&!df_enable_basalt_logistics(n)&&!df_enable_basalt_provenance(n)&&!df_enable_structural_nutrition(n)&&!df_enable_structural_nutrition_reservations(n));
 CHECK(n->generalAccess&&n->immediateAccess&&!df_designate_structural_workshop(n,4,11,5,4));
 if(mandatory){
  PhysicalExchange idle(161,42);auto iw=idle.import_new(snap(n));CHECK(iw);auto ip=ProductionExchange::migrate(idle.snapshot());CHECK(ip);auto is=ProductionSession::migrate(ip->snapshot());CHECK(is);auto iu=UnifiedProductionSession::migrate(is->snapshot());CHECK(iu);auto ig=Archive::genesis(iu->snapshot());CHECK(ig);auto ia=Archive::open(ig->checkpoint,ig->head);CHECK(ia&&ia->promote_access_geometry(*iw));
  CHECK(ia->has_geometry_authority(*iw)&&!ia->access_path_observation(*iw,1));
  auto mark=ia->seal();CHECK(mark&&Archive::verify_link(ig->checkpoint,ig->head,*mark));ia=Archive::open(mark->checkpoint,mark->head);CHECK(ia&&ia->has_geometry_authority(*iw)&&!ia->access_path_observation(*iw,1));
  auto before=ia->tail();CHECK(!ia->step_access_path(*iw)&&!ia->step(*iw)&&!ia->promote_access_geometry(*iw)&&ia->tail()==before);
  CHECK(ia->change_environment(*iw,Env::heat,{4,4,4})&&ia->records().back().op==23&&ia->step_rescue(*iw)&&ia->records().back().op==24);
  auto end=ia->seal();CHECK(end&&Archive::verify_link(mark->checkpoint,mark->head,*end));std::cout<<"FE-034 marker-only promotion and cold replay PASS"<<std::endl;
 }
 for(int x=5;x<=9;++x)for(int y=5;y<=9;++y)CHECK(!df_place_wall(n,x,y,4));
 stage(n,0,7,7,4);stage(n,1,4,7,4);stage(n,2,10,7,4);CHECK(n->burial->bury(1,uint32_t(n->index(7,7,4)),true));n->structural_index();CHECK(checkpoint(n));auto initial=snap(n);
 PhysicalExchange ex(157,42);auto id=ex.import_new(initial);CHECK(id);auto p=ProductionExchange::migrate(ex.snapshot());CHECK(p);auto ps=ProductionSession::migrate(p->snapshot());CHECK(ps);auto us=UnifiedProductionSession::migrate(ps->snapshot());CHECK(us);auto g=Archive::genesis(us->snapshot());CHECK(g);auto ar=Archive::open(g->checkpoint,g->head);CHECK(ar);
#ifdef FE019_BASALT_FAULT_SWEEP
 auto begin=fault::calls;
#endif
 auto promote=[&](Archive& a){return mandatory?a.promote_access_geometry(*id):a.step_access_path(*id);};
 CHECK(promote(*ar));
#ifdef FE019_BASALT_FAULT_SWEEP
 auto allocations=fault::calls-begin;auto committed=ar->tail();size_t rejected=0,recovered=0;CHECK(shards&&shard<shards);
 for(size_t j=shard;j<allocations;j+=shards){auto c=Archive::open(g->checkpoint,g->head);CHECK(c);auto before=c->tail();fault::fired=false;fault::countdown=j;bool ok=promote(*c);fault::countdown=SIZE_MAX;CHECK(fault::fired);if(!ok){++rejected;CHECK(c->tail()==before&&promote(*c));}else ++recovered;CHECK(c->tail()==committed);}
 CHECK(rejected+recovered>0);std::cout<<"FE-031/034 first-command allocation points="<<allocations<<" rejected="<<rejected<<" recovered="<<recovered<<" PASS"<<std::endl;
#endif
 DFNativeProductionEvent rows[128]{};int count=0;CHECK(!df_step_access_production_trace(n,rows,128,&count));CHECK(ar->exchange().adapter().native_checkpoint(*id)==std::optional<std::vector<uint8_t>>(snap(n)));auto access=ar->access_observation(*id,1);CHECK(access&&access->event.after_state==1);int originalWorker=access->event.after_worker;int path[8]{};int length=df_copy_access_path(n,3,1,nullptr,0);std::cout<<"FE-031 first worker="<<originalWorker<<" path length="<<length<<std::endl;CHECK(length>=2&&length<=8);CHECK(df_copy_access_path(n,3,1,path,1)==-1&&path[0]==0);CHECK(df_copy_access_path(n,3,1,path,8)==length&&path[0]==access->event.after_destination);
 auto first=ar->seal();CHECK(first&&Archive::verify_link(g->checkpoint,g->head,*first));ar=Archive::open(first->checkpoint,first->head);CHECK(ar&&ar->access_path_observation(*id,1)==std::optional<std::vector<int>>(std::vector<int>(path,path+length)));
 auto priorTail=ar->tail();CHECK(ar->has_geometry_authority(*id)==mandatory&&!ar->step_nutrition(*id)&&ar->tail()==priorTail);
 if(mandatory)CHECK(!ar->step_access_path(*id)&&!ar->promote_access_geometry(*id)&&!ar->step(*id)&&ar->tail()==priorTail);
 auto worker=n->dwarves[originalWorker-1];CHECK(!df_add_heat(n,worker.x,worker.y,worker.z)&&ar->change_environment(*id,Env::heat,{worker.x,worker.y,worker.z}));auto cancelled=ar->access_observation(*id,1);CHECK(cancelled&&!cancelled->event.after_state&&!df_copy_access_path(n,3,1,nullptr,0));
 auto hazard=ar->seal();CHECK(hazard&&Archive::verify_link(first->checkpoint,first->head,*hazard));ar=Archive::open(hazard->checkpoint,hazard->head);CHECK(ar&&ar->access_path_observation(*id,1)==std::optional<std::vector<int>>(std::vector<int>{}));
 if(mandatory){
 CHECK(ar->has_geometry_authority(*id));
#ifdef FE019_BASALT_FAULT_SWEEP
 auto probe=Archive::open(hazard->checkpoint,hazard->head);CHECK(probe);auto start=fault::calls;CHECK(probe->step_access(*id));auto points=fault::calls-start;auto exact=probe->tail();CHECK(probe->records().back().op==24);size_t failures=0,success=0;
 for(size_t j=shard;j<points;j+=shards){auto c=Archive::open(hazard->checkpoint,hazard->head);CHECK(c);auto before=c->tail();fault::fired=false;fault::countdown=j;bool ok=c->step_access(*id);fault::countdown=SIZE_MAX;CHECK(fault::fired);if(!ok){++failures;CHECK(c->tail()==before&&c->step_access(*id));}else ++success;CHECK(c->tail()==exact);}
 std::cout<<"FE-034 op24 allocation points="<<points<<" rejected="<<failures<<" recovered="<<success<<std::endl;
#endif
 }
 bool replaced=false,advanced=false,recoveredVictim=false;int replacement=0;for(int t=0;t<65&&!recoveredVictim;++t){CHECK(!df_step_access_production_trace(n,rows,128,&count)&&ar->step_access(*id));CHECK(ar->exchange().adapter().native_checkpoint(*id)==std::optional<std::vector<uint8_t>>(snap(n)));for(int k=0;k<count;++k){auto& r=rows[k];if(r.kind==15&&!r.before_state&&r.after_state&&r.after_worker!=originalWorker){replaced=true;replacement=r.after_worker;}if(r.kind==15&&r.before_state&&r.after_state&&r.before_destination!=r.after_destination)advanced=true;if(r.kind==14&&r.secondary_uid==1)recoveredVictim=true;}}
 std::cout<<"FE-031 replacement="<<replacement<<" multi-face="<<advanced<<" recovered="<<recoveredVictim<<std::endl;CHECK(replaced&&advanced&&recoveredVictim);auto end=ar->seal();CHECK(end&&Archive::verify_link(hazard->checkpoint,hazard->head,*end));ar=Archive::open(end->checkpoint,end->head);CHECK(ar&&ar->rescue_observation(*id,1)&&ar->access_path_observation(*id,1)==std::optional<std::vector<int>>(std::vector<int>{}));
 if(mandatory){CHECK(ar->has_geometry_authority(*id));auto tail=ar->tail();CHECK(!ar->step_access_path(*id)&&ar->tail()==tail&&ar->step_rescue(*id)&&ar->records().back().op==24);}
 auto write=[&](const char* path,const std::vector<uint8_t>& data){std::string name(path);if(mandatory)name.replace(0,10,"fe034-mandatory");std::ofstream f(name,std::ios::binary);f.write(reinterpret_cast<const char*>(data.data()),data.size());return bool(f);};
 CHECK(write("fe031-path-genesis.fpa",g->checkpoint)&&write("fe031-path-genesis.fep",g->proof)&&write("fe031-path-next.fpa",first->checkpoint)&&write("fe031-path-next.fpt",first->proof)&&write("fe031-path-final.fpa",hazard->checkpoint)&&write("fe031-path-final.fpt",hazard->proof)&&write("fe031-path-recovery.fpa",end->checkpoint)&&write("fe031-path-recovery.fpt",end->proof));
 std::cout<<"FE-031 full route, environmental cancellation, replacement, multiple faces and rescue PASS"<<std::endl;return 0;
}

// Native mixed-level access: the remaining route must include a real vertical
// edge after the first movement, survive a seal, and be revoked on flooding.
static int item_cross_level_path(bool full=false){
 using namespace fortress::coordinator;using Archive=ArchivedProductionSession;using Env=UnifiedProductionSession::Environment;
 DFConfig cfg{32,32,8,2,42};World w(df_create(&cfg),df_destroy);CHECK(w&&item_modes(w.get()));auto n=w.get();
 CHECK(!df_enable_basalt_recovery(n)&&!df_enable_basalt_logistics(n)&&!df_enable_basalt_provenance(n)&&!df_enable_structural_nutrition(n)&&!df_enable_structural_nutrition_reservations(n));
 CHECK(n->mixedLevelAccess&&!df_designate_structural_workshop(n,4,22,22,4));
 const int x=14,y=14,z=4,mid=5,sz=6;
 for(auto p:std::array<std::pair<int,int>,4>{{{x+3,sz},{x+3,mid},{x+2,mid},{x+2,z}}}){if(n->solid(n->index(p.first,y,p.second)))CHECK(!df_fluid_excavate(n,p.first,y,p.second));CHECK(!df_set_stairs(n,p.first,y,p.second));}
 for(auto xy:std::array<std::pair<int,int>,4>{{{1,0},{-1,0},{0,1},{0,-1}}})CHECK(!df_place_wall(n,x+xy.first,y+xy.second,z));
 CHECK(!df_place_wall(n,x,y,z));stage(n,0,x,y,z);stage(n,1,x+3,y,sz);CHECK(n->burial->bury(1,uint32_t(n->index(x,y,z)),true));n->structural_index();CHECK(checkpoint(n));
 PhysicalExchange ex(158,42);auto id=ex.import_new(snap(n));CHECK(id);auto p=ProductionExchange::migrate(ex.snapshot());CHECK(p);auto ps=ProductionSession::migrate(p->snapshot());CHECK(ps);auto us=UnifiedProductionSession::migrate(ps->snapshot());CHECK(us);auto g=Archive::genesis(us->snapshot());CHECK(g);auto ar=Archive::open(g->checkpoint,g->head);CHECK(ar);
 DFNativeProductionEvent rows[128]{};int count=0;bool cross=false;unsigned admission_cells=0;
 auto tick=[&](){auto rc=full?df_step_access_geometry_trace(n,rows,128,&count):df_step_access_production_trace(n,rows,128,&count);if(rc)return false;for(int k=0;k<count;++k)if(rows[k].kind==17)++admission_cells;return full?ar->step_access_geometry(*id):ar->step_access_path(*id);};
 if(full){auto before=snap(n);DFNativeProductionEvent sentinel{};sentinel.uid=123;int written=456;CHECK(df_step_access_geometry_trace(n,&sentinel,1,&written)==-2&&sentinel.uid==123&&written==456&&snap(n)==before);}

 for(int t=0;t<12&&!cross;++t){CHECK(tick());CHECK(ar->exchange().adapter().native_checkpoint(*id)==std::optional<std::vector<uint8_t>>(snap(n)));auto route=ar->access_path_observation(*id,1);if(route)for(size_t j=1;j<route->size();++j)if(n->pos((*route)[j-1])[2]!=n->pos((*route)[j])[2])cross=true;}
 std::cout<<"FE-032 cross-level path="<<cross<<" vertical moves="<<n->accessVerticalAdmissions<<std::endl;CHECK(cross);
 auto first=ar->seal();CHECK(first&&Archive::verify_link(g->checkpoint,g->head,*first));ar=Archive::open(first->checkpoint,first->head);CHECK(ar);
 auto route=ar->access_path_observation(*id,1);CHECK(route&&route->size()>=2);
 auto at=n->pos(route->front());CHECK(!df_add_water(n,at[0],at[1],at[2])&&ar->change_environment(*id,Env::water,{at[0],at[1],at[2]}));CHECK(ar->exchange().adapter().native_checkpoint(*id)==std::optional<std::vector<uint8_t>>(snap(n)));CHECK(ar->access_path_observation(*id,1)==std::optional<std::vector<int>>(std::vector<int>{}));
 auto hazard=ar->seal();CHECK(hazard&&Archive::verify_link(first->checkpoint,first->head,*hazard));ar=Archive::open(hazard->checkpoint,hazard->head);CHECK(ar);
 CHECK(!df_drain_water(n,at[0],at[1],at[2])&&ar->change_environment(*id,Env::drain,{at[0],at[1],at[2]}));
 for(int t=0;t<65&&n->burial->buried(1);++t){CHECK(tick());CHECK(ar->exchange().adapter().native_checkpoint(*id)==std::optional<std::vector<uint8_t>>(snap(n)));}
 CHECK(!n->burial->buried(1)&&n->rescueRecovered==1&&ar->access_path_observation(*id,1)==std::optional<std::vector<int>>(std::vector<int>{}));
 auto end=ar->seal();CHECK(end&&Archive::verify_link(hazard->checkpoint,hazard->head,*end));
 CHECK(!full||admission_cells>=4);std::cout<<"admission cells="<<admission_cells<<std::endl;
 auto write=[&](const char* path,const std::vector<uint8_t>& data){std::string name(path);if(full)name.replace(0,11,"fe033-geometry");std::ofstream f(name,std::ios::binary);f.write(reinterpret_cast<const char*>(data.data()),data.size());return bool(f);};
 CHECK(write("fe032-cross-genesis.fpa",g->checkpoint)&&write("fe032-cross-genesis.fep",g->proof)&&write("fe032-cross-next.fpa",first->checkpoint)&&write("fe032-cross-next.fpt",first->proof)&&write("fe032-cross-final.fpa",hazard->checkpoint)&&write("fe032-cross-final.fpt",hazard->proof)&&write("fe032-cross-recovery.fpa",end->checkpoint)&&write("fe032-cross-recovery.fpt",end->proof));
 std::cout<<"FE-032 cross-level path flood, drain, recovery PASS"<<std::endl;return 0;
}

// A compact, nonempty op16 fault/crash fixture. Imported donor mass
// changes from three to two units, rather than merely surviving a turnover.
static int item_mass_change(size_t shard=0,size_t shards=64){
 using namespace fortress::coordinator;using Archive=ArchivedProductionSession;
 DFConfig cfg{16,16,8,1,42};World src(df_create(&cfg),df_destroy),dst(df_create(&cfg),df_destroy);CHECK(src&&dst&&item_modes(src.get())&&item_modes(dst.get()));
 auto a=src.get(),b=dst.get();for(auto n:{a,b})CHECK(!df_enable_basalt_recovery(n)&&!df_enable_basalt_logistics(n)&&!df_enable_basalt_provenance(n)&&!df_designate_structural_workshop(n,4,9,5,4));
 stage(a,0,2,2,4);stage(b,0,5,5,4);b->structural_index();a->structural_index();
 a->create_loose(1,a->index(10,10,4),120,3);a->magmaAdded+=3;a->magmaRemoved+=3;a->basaltHarvested+=3;
 CHECK(!df_designate_structural_stockpile(b,5,5,4));int site=b->index(5,5,4);
 b->create_loose(1,site,160,4);b->create_loose(1,site,80,2);b->magmaAdded+=6;b->magmaRemoved+=6;b->basaltHarvested+=6;
 CHECK(checkpoint(a)&&checkpoint(b));PhysicalExchange ex(159,42);auto wa=ex.import_new(snap(a)),wb=ex.import_new(snap(b));CHECK(wa&&wb&&ex.enroll(*wa,1)==1);
 auto p=ProductionExchange::migrate(ex.snapshot());CHECK(p);auto ps=ProductionSession::migrate(p->snapshot());CHECK(ps);auto us=UnifiedProductionSession::migrate(ps->snapshot());CHECK(us);auto g=Archive::genesis(us->snapshot());CHECK(g);auto ar=Archive::open(g->checkpoint,g->head);CHECK(ar);
 CHECK(ar->depart({{159,1},1,*wa,*wb,{6,5,4}})&&ar->settle({159,1},TransferStage::arrived)&&ar->certify_geological_frontier(*wb));auto first=ar->seal();CHECK(first&&Archive::verify_link(g->checkpoint,g->head,*first));ar=Archive::open(first->checkpoint,first->head);CHECK(ar);
#ifdef FE019_BASALT_FAULT_SWEEP
 auto begin=fault::calls;
#endif
 CHECK(ar->step_consolidation(*wb));CHECK(std::count_if(ar->records().back().trace.begin(),ar->records().back().trace.end(),[](const auto& r){return r.kind==9;})==1);
#ifdef FE019_BASALT_FAULT_SWEEP
 auto allocations=fault::calls-begin;auto committed=ar->tail();size_t rejected=0,recovered=0;CHECK(shards&&shard<shards);
 for(size_t j=shard;j<allocations;j+=shards){auto c=Archive::open(first->checkpoint,first->head);CHECK(c);auto before=c->tail();fault::fired=false;fault::countdown=j;bool ok=c->step_consolidation(*wb);fault::countdown=SIZE_MAX;CHECK(fault::fired);if(!ok){++rejected;CHECK(c->tail()==before&&c->step_consolidation(*wb));}else ++recovered;CHECK(c->tail()==committed);}
 CHECK(rejected+recovered>0);std::cout<<"FE-032 op16 allocation points="<<allocations<<" rejected="<<rejected<<" recovered="<<recovered<<std::endl;
#endif
 auto mass=[&](){auto cp=ar->exchange().adapter().native_checkpoint(*wb);if(!cp)return -1;World raw(df_load(cp->data(),cp->size()),df_destroy);uint32_t units=99;if(!raw||df_get_basalt_units(raw.get(),3,&units))return -1;return int(units);};
 for(int t=0;t<30&&mass()==3;++t)CHECK(ar->step_consolidation(*wb));
 CHECK(mass()==2&&ar->exchange().item(1)->uid==3);
 auto end=ar->seal();CHECK(end&&Archive::verify_link(first->checkpoint,first->head,*end));ar=Archive::open(end->checkpoint,end->head);CHECK(ar&&mass()==2);
 auto write=[](const char* path,const std::vector<uint8_t>& data){std::ofstream f(path,std::ios::binary);f.write(reinterpret_cast<const char*>(data.data()),data.size());return bool(f);};
 CHECK(write("fe032-mass-genesis.fpa",g->checkpoint)&&write("fe032-mass-genesis.fep",g->proof)&&write("fe032-mass-next.fpa",first->checkpoint)&&write("fe032-mass-next.fpt",first->proof)&&write("fe032-mass-final.fpa",end->checkpoint)&&write("fe032-mass-final.fpt",end->proof));
 std::cout<<"FE-032 imported donor mass 3 -> 2 and cold replay PASS"<<std::endl;return 0;
}

// Exercise same-tick release/re-admission receipt chronology for all
// three native geometry modes; this is a verifier test, not a simulated
// scheduler event or mutation of an archived world.
static int item_geometry_lifetimes(){
 using S=fortress::coordinator::UnifiedProductionSession;
 DFConfig cfg{16,16,8,3,42};
 for(int kind=1;kind<=3;++kind){
  std::vector<int> before{100},after{104};if(kind>=2){before.push_back(101);after.push_back(105);}if(kind==3){before.push_back(102);after.push_back(106);}
  std::vector<DFNativeProductionEvent> rows;
  auto add=[&](int k,int site,int btype,int atype,int bs,int as,int bw,int aw,int bd,int ad,int ordinal){rows.push_back({12,uint32_t(rows.size()),k,kind,site,1,btype,atype,bs,as,bw,aw,bd,ad,ordinal});};
  add(15,before[0],2,0,1,0,2,0,before[0],-1,0);
  add(15,after[0],0,0,0,1,0,3,-1,after[0],0);
  for(size_t j=0;j<after.size();++j)add(17,after[j],0,int(after.size()),0,1,0,3,-1,after[j],int(j));
  CHECK(S::test_geometry_lifetime(kind,1,2,before,3,after,rows,cfg));
  auto bad=rows;bad.erase(bad.begin()+2);CHECK(!S::test_geometry_lifetime(kind,1,2,before,3,after,bad,cfg));
  bad=rows;bad[0].before_worker=3;CHECK(!S::test_geometry_lifetime(kind,1,2,before,3,after,bad,cfg));
  bad=rows;std::swap(bad[0],bad[1]);CHECK(!S::test_geometry_lifetime(kind,1,2,before,3,after,bad,cfg));
  bad=rows;bad[2].after_worker=2;CHECK(!S::test_geometry_lifetime(kind,1,2,before,3,after,bad,cfg));
  if(kind!=3){bad=rows;int count=kind==1?2:4;bad.resize(2);for(int j=0;j<count;++j)bad.push_back({12,uint32_t(bad.size()),17,kind,104+j,1,0,count,0,1,0,3,-1,104+j,j});std::vector<int> oversized;for(int j=0;j<count;++j)oversized.push_back(104+j);CHECK(!S::test_geometry_lifetime(kind,1,2,before,3,oversized,bad,cfg));}
 }
 std::cout<<"FE-035 strict same-tick release/re-admission verifier modes=3 PASS"<<std::endl;return 0;
}

// Import a native checkpoint before access-path authority is promoted;
// operation 26 must itself enforce native reservations and occupied hubs.
static int item_hub_guard_case(DFWorld* n,bool occupied=false){
 using namespace fortress::coordinator;using Archive=ArchivedProductionSession;
 CHECK(checkpoint(n));PhysicalExchange ex(164,42);auto id=ex.import_new(snap(n));CHECK(id);
 auto p=ProductionExchange::migrate(ex.snapshot());CHECK(p);auto ps=ProductionSession::migrate(p->snapshot());CHECK(ps);
 auto us=UnifiedProductionSession::migrate(ps->snapshot());CHECK(us);auto g=Archive::genesis(us->snapshot());CHECK(g);auto ar=Archive::open(g->checkpoint,g->head);CHECK(ar&&ar->certify_geological_frontier(*id));
 auto certified=ar->seal();CHECK(certified&&Archive::verify_link(g->checkpoint,g->head,*certified));ar=Archive::open(certified->checkpoint,certified->head);CHECK(ar);
 auto before=ar->tail();auto original=ar->exchange().adapter().native_checkpoint(*id);CHECK(original);
 auto target=occupied?n->pos(n->items[0].tile):n->pos(n->index(5,4,4));
 CHECK(!ar->edit_geological_hub(*id,false,{target[0],target[1],target[2]})&&ar->tail()==before&&ar->exchange().adapter().native_checkpoint(*id)==original);
 if(!occupied){CHECK(!ar->edit_geological_hub(*id,true,{6,4,4})&&ar->tail()==before&&ar->exchange().adapter().native_checkpoint(*id)==original);return 0;}
 CHECK(!ar->edit_geological_hub(*id,true,{5,4,4})&&!ar->edit_geological_hub(*id,true,{-1,5,4})&&!ar->edit_geological_hub(*id,false,{6,4,4})&&ar->tail()==before);
 CHECK(ar->edit_geological_hub(*id,true,{6,4,4}));auto added=ar->seal();CHECK(added&&Archive::verify_link(certified->checkpoint,certified->head,*added));ar=Archive::open(added->checkpoint,added->head);CHECK(ar);
 CHECK(ar->edit_geological_hub(*id,false,{6,4,4}));auto removed=ar->seal();CHECK(removed&&Archive::verify_link(added->checkpoint,added->head,*removed));ar=Archive::open(removed->checkpoint,removed->head);CHECK(ar);auto restored=ar->exchange().adapter().native_checkpoint(*id);CHECK(restored);World inspected(df_load(restored->data(),restored->size()),df_destroy);CHECK(inspected);
 int count=df_copy_stockpiles(inspected.get(),nullptr,0);CHECK(count>0);std::vector<DFStockpile> hubs(static_cast<size_t>(count));CHECK(df_copy_stockpiles(inspected.get(),hubs.data(),count)==count);
 auto hub=std::find_if(hubs.begin(),hubs.end(),[&](const DFStockpile& h){return h.x==target[0]&&h.y==target[1]&&h.z==target[2];});CHECK(hub!=hubs.end()&&hub->occupied==1);
 CHECK(inspected->items.size()==n->items.size()&&inspected->public_id(0)==n->public_id(0)&&inspected->items[0].state==3&&inspected->items[0].tile==n->items[0].tile&&!df_audit_logistics(inspected.get()));
 auto write=[](const char* path,const std::vector<uint8_t>& data){std::ofstream f(path,std::ios::binary);f.write(reinterpret_cast<const char*>(data.data()),data.size());return bool(f);};
 CHECK(write("fe036-hubs-genesis.fpa",g->checkpoint)&&write("fe036-hubs-genesis.fep",g->proof)&&write("fe036-hubs-next.fpa",certified->checkpoint)&&write("fe036-hubs-next.fpt",certified->proof)&&write("fe036-hubs-final.fpa",added->checkpoint)&&write("fe036-hubs-final.fpt",added->proof)&&write("fe036-hubs-export.fpa",removed->checkpoint)&&write("fe036-hubs-export.fpt",removed->proof));
 return 0;
}
static int item_hub_guards(){
 DFConfig cfg{20,16,8,2,42};World w(df_create(&cfg),df_destroy);CHECK(w&&item_modes(w.get()));auto n=w.get();
 CHECK(!df_enable_basalt_recovery(n)&&!df_enable_basalt_logistics(n)&&!df_enable_basalt_provenance(n)&&!df_designate_structural_stockpile(n,5,4,4));
 stage(n,0,2,2,4);stage(n,1,3,2,4);n->structural_index();CHECK(!df_supply_structural_item(n,2,10,10,4));
 for(int i=0;i<100&&n->items[0].state!=1&&n->items[0].state!=2;++i)CHECK(!df_step(n,1));
 CHECK((n->items[0].state==1||n->items[0].state==2)&&!item_hub_guard_case(n));
 for(int i=0;i<150&&n->items[0].state!=3;++i)CHECK(!df_step(n,1));
 CHECK(n->items[0].state==3&&!item_hub_guard_case(n,true));
 CHECK(!df_place_wall(n,7,7,4));stage(n,0,7,7,4);stage(n,1,6,7,4);CHECK(n->burial->bury(1,uint32_t(n->index(7,7,4)),true));n->structural_index();
 for(int i=0;i<5&&df_copy_rescue_reservations(n,nullptr,0)==0;++i)CHECK(!df_step(n,1));
 CHECK(df_copy_rescue_reservations(n,nullptr,0)>0&&!item_hub_guard_case(n));
 std::cout<<"FE-036 active hauling, occupied stockpile, direct rescue and rectangular hub guards PASS"<<std::endl;return 0;
}

// Native scheduler traces from real full ticks, including a falling item
// above the active excavation face. Early access profiles use the same native trace
// observer as the public coupled trace API, without enabling later profiles.
static int item_native_readmission(bool extended=false){
 using namespace fortress::coordinator;using Archive=ArchivedProductionSession;
 for(int kind=1;kind<=3;++kind){
  DFConfig cfg{16,16,8,3,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();
  if(kind==3){CHECK(item_modes(n)&&!df_enable_basalt_recovery(n)&&!df_enable_basalt_logistics(n)&&!df_enable_basalt_provenance(n)&&!df_enable_structural_nutrition(n)&&!df_enable_structural_nutrition_reservations(n)&&!df_designate_structural_workshop(n,4,11,5,4));}
  else {CHECK(setup(n)&&!df_enable_built_kit_provenance(n)&&!df_enable_staircase_support(n)&&!df_enable_unrestricted_hydrology(n)&&!df_enable_flooded_debris_impact(n)&&!df_enable_hydraulic_debris_burial(n)&&!df_enable_extended_hydraulic_displacement(n)&&!df_enable_emergency_access(n));if(kind==2)CHECK(!df_enable_corridor_access(n));}
  int radius=kind==1?1:2;
  for(int x=7-radius;x<=7+radius;++x)for(int y=7-radius;y<=7+radius;++y)CHECK(!df_place_wall(n,x,y,4));
  stage(n,0,7,7,4);stage(n,1,6-radius,7,4);stage(n,2,8+radius,7,4);CHECK(n->burial->bury(1,uint32_t(n->index(7,7,4)),true));n->structural_index();CHECK(checkpoint(n));
  auto path=[&](DFWorld* p){int len=df_copy_access_path(p,kind,1,nullptr,0);std::vector<int> result;if(len>0){result.resize(size_t(len));if(df_copy_access_path(p,kind,1,result.data(),len)!=len)result.clear();}return result;};
  auto worker=[&](DFWorld* p){DFNativeRescueReservation rows[8]{};int count=df_copy_access_reservations(p,kind,rows,8);for(int j=0;j<count;++j)if(rows[j].victim==1)return int(rows[j].worker);return 0;};
  for(int t=0;t<8&&!worker(n);++t)CHECK(!df_step(n,1));int original=worker(n);CHECK(original&&path(n).size()==size_t(radius));
  int alternate=original==2?3:2;stage(n,alternate-1,alternate==2?6-radius:8+radius,7,4);n->structural_index();auto face=n->pos(path(n).front());CHECK(!df_supply_structural_item(n,4,face[0],face[1],face[2]+1));CHECK(checkpoint(n)&&worker(n)==original);
  if(kind==3){
   CHECK(!df_designate_structural_stockpile(n,5,4,4)&&!item_hub_guard_case(n));
   // Stage the previous real scheduler reservation in a heat-unsafe
   // checkpoint, as environmental commands otherwise cancel it eagerly.
   auto prior=n->generalDigs;auto d=n->dwarves[original-1];for(int j=0;j<8;++j)CHECK(!df_add_heat(n,d.x,d.y,d.z));
   n->generalDigs=std::move(prior);CHECK(n->unsafe_heat(n->index(d.x,d.y,d.z))&&checkpoint(n)&&worker(n)==original);
  }
  auto initial=snap(n);World cold(df_load(initial.data(),initial.size()),df_destroy);CHECK(cold);
  std::optional<Archive> ar;std::optional<Archive::Seal> genesis;std::optional<WorldId> id;
  if(kind==3){PhysicalExchange ex(163,42);id=ex.import_new(initial);CHECK(id);auto p=ProductionExchange::migrate(ex.snapshot());CHECK(p);auto ps=ProductionSession::migrate(p->snapshot());CHECK(ps);auto us=UnifiedProductionSession::migrate(ps->snapshot());CHECK(us);genesis=Archive::genesis(us->snapshot());CHECK(genesis);ar=Archive::open(genesis->checkpoint,genesis->head);CHECK(ar);}
  bool sameTick=false;int replacement=0;
  for(int t=0;t<8&&!sameTick;++t){
   auto before=path(n);int prev=worker(n);std::vector<DFNativeProductionEvent> rows;
   if(kind==3){DFNativeProductionEvent buffer[128]{};int count=0;CHECK(!df_step_access_geometry_trace(n,buffer,128,&count));rows.assign(buffer,buffer+count);CHECK(t==0?ar->promote_access_geometry(*id):ar->step_access(*id));CHECK(ar->exchange().adapter().native_checkpoint(*id)==std::optional<std::vector<uint8_t>>(snap(n)));}
   else {struct Observer{Observer(DFWorld* w,std::vector<DFNativeProductionEvent>& rows){DFWorld::productionTraceWorld=w;DFWorld::productionTrace=&rows;DFWorld::accessTrace=true;DFWorld::accessGeometryTrace=true;}~Observer(){DFWorld::productionTraceWorld=nullptr;DFWorld::productionTrace=nullptr;DFWorld::accessTrace=false;DFWorld::accessGeometryTrace=false;}} observer(n,rows);CHECK(!df_step(n,1));}
   CHECK(!df_step(cold.get(),1)&&snap(cold.get())==snap(n)&&!df_audit_logistics(n));
   bool released=false,admitted=false;std::vector<DFNativeProductionEvent> trace;
   for(const auto& r:rows)if((r.kind==15||r.kind==17)&&r.uid==1){trace.push_back(r);if(r.kind==15&&r.before_state&&!r.after_state&&r.before_worker==original)released=true;if(r.kind==15&&!r.before_state&&r.after_state&&released&&r.after_worker!=original){admitted=true;replacement=r.after_worker;}}
   if(released&&admitted){CHECK(prev==original&&worker(n)==replacement&&UnifiedProductionSession::test_geometry_lifetime(kind,1,prev,before,replacement,path(n),trace,cfg));if(extended){auto bad=trace;auto first=std::find_if(bad.begin(),bad.end(),[](const auto& r){return r.kind==15&&r.before_state&&!r.after_state;});CHECK(first!=bad.end());bad.erase(first);CHECK(!UnifiedProductionSession::test_geometry_lifetime(kind,1,prev,before,replacement,path(n),bad,cfg));}sameTick=true;}
   std::cout<<"FE-036 native profile "<<kind<<" tick="<<n->s.tick<<" released="<<released<<" admitted="<<admitted<<" worker="<<worker(n)<<std::endl;
  }
  CHECK(sameTick&&replacement!=original&&n->burial->buried(1));
  if(kind==3){auto seal=ar->seal();CHECK(seal&&Archive::verify_link(genesis->checkpoint,genesis->head,*seal));auto opened=Archive::open(seal->checkpoint,seal->head);CHECK(opened&&opened->has_geometry_authority(*id)&&opened->access_path_observation(*id,1)==std::optional<std::vector<int>>(path(n)));
   auto write=[](const char* path,const std::vector<uint8_t>& data){std::ofstream f(path,std::ios::binary);f.write(reinterpret_cast<const char*>(data.data()),data.size());return bool(f);};
   CHECK(write("fe036-readmission-genesis.fpa",genesis->checkpoint)&&write("fe036-readmission-genesis.fep",genesis->proof)&&write("fe036-readmission-next.fpa",seal->checkpoint)&&write("fe036-readmission-next.fpt",seal->proof));}
 }
 std::cout<<"FE-036 actual native same-tick release/re-admission modes=3 PASS"<<std::endl;return 0;
}

// Find a real post-admission environmental interruption: water above a
// barrier flows during phase four, after the native rescue scheduler.
static int item_ephemeral_access(bool repeat=false,bool topology=false,bool affected=false,bool connected=false,bool environmental=false,bool causal=false,bool integrated=false){
 using namespace fortress::coordinator;using Archive=ArchivedProductionSession;
 DFConfig cfg{16,16,8,2,42};World w(df_create(&cfg),df_destroy);CHECK(w&&item_modes(w.get()));auto n=w.get();
 CHECK(!df_enable_basalt_recovery(n)&&!df_enable_basalt_logistics(n)&&!df_enable_basalt_provenance(n)&&!df_enable_structural_nutrition(n)&&!df_enable_structural_nutrition_reservations(n)&&!df_designate_structural_workshop(n,4,11,5,4));
 for(int x=6;x<=8;++x)for(int y=6;y<=8;++y)CHECK(!df_place_wall(n,x,y,4));
 stage(n,0,7,7,4);stage(n,1,5,7,4);CHECK(n->burial->bury(1,uint32_t(n->index(7,7,4)),true));n->structural_index();CHECK(checkpoint(n));
 auto base=snap(n);bool found=false;
 for(int z:{6,7})for(int units=1;units<=7&&!found;++units){
  World raw(df_load(base.data(),base.size()),df_destroy);CHECK(raw);
  bool ready=true;for(int j=0;j<units;++j)if(df_add_water(raw.get(),6,7,z)){ready=false;break;}if(!ready)continue;
  auto initial=snap(raw.get());CHECK(df_copy_access_reservations(raw.get(),3,nullptr,0)==0);
  DFNativeProductionEvent buffer[128]{};int count=0;CHECK(!df_step_access_geometry_trace(raw.get(),buffer,128,&count));
  std::vector<DFNativeProductionEvent> rows;bool admitted=false,released=false;
  for(int j=0;j<count;++j)if((buffer[j].kind==15||buffer[j].kind==17)&&buffer[j].uid==1){auto r=buffer[j];rows.push_back(r);if(r.kind==15&&!r.before_state&&r.after_state)admitted=true;if(r.kind==15&&r.before_state&&!r.after_state&&admitted)released=true;}
  std::cout<<"FE-037 water z="<<z<<" units="<<units<<" admitted="<<admitted<<" released="<<released<<" terminal="<<df_copy_access_reservations(raw.get(),3,nullptr,0)<<std::endl;
  if(!released||df_copy_access_reservations(raw.get(),3,nullptr,0)!=0)continue;
  CHECK(UnifiedProductionSession::test_geometry_lifetime(3,1,0,{},0,{},rows,cfg));
  auto bad=rows;bad.erase(std::find_if(bad.begin(),bad.end(),[](const auto& r){return r.kind==17;}));CHECK(!UnifiedProductionSession::test_geometry_lifetime(3,1,0,{},0,{},bad,cfg));
  bad=rows;bad.pop_back();CHECK(!UnifiedProductionSession::test_geometry_lifetime(3,1,0,{},0,{},bad,cfg));
  World shortBuffer(df_load(initial.data(),initial.size()),df_destroy);int unchanged=77;CHECK(shortBuffer&&df_step_access_geometry_trace(shortBuffer.get(),nullptr,0,&unchanged)==-2&&unchanged==77&&snap(shortBuffer.get())==initial);
  World cold(df_load(initial.data(),initial.size()),df_destroy);CHECK(cold&&!df_step(cold.get(),1)&&snap(cold.get())==snap(raw.get()));
  PhysicalExchange ex(topology?172:165,42);auto id=ex.import_new(initial);CHECK(id);std::optional<WorldId> source,meal;
  if(connected){World supplier(df_create(&cfg),df_destroy);CHECK(supplier&&item_modes(supplier.get()));auto n=supplier.get();CHECK(!df_enable_basalt_recovery(n)&&!df_enable_basalt_logistics(n)&&!df_enable_basalt_provenance(n)&&!df_designate_structural_workshop(n,4,11,5,4));stage(n,0,3,3,4);n->structural_index();n->create_loose(1,n->index(10,10,4),100,3);n->magmaAdded+=3;n->magmaRemoved+=3;n->basaltHarvested+=3;CHECK(checkpoint(n));if(integrated){n->create_loose(1,n->index(11,10,4),90,2);n->magmaAdded+=2;n->magmaRemoved+=2;n->basaltHarvested+=2;CHECK(checkpoint(n));}source=ex.import_new(snap(n));CHECK(source&&ex.enroll(*source,1)==1);if(integrated)CHECK(ex.enroll(*source,2)==2);}
  if(integrated){DFConfig c{16,16,8,1,42};World food(df_create(&c),df_destroy);CHECK(food&&item_modes(food.get()));auto f=food.get();CHECK(!df_enable_basalt_recovery(f)&&!df_enable_basalt_logistics(f)&&!df_enable_basalt_provenance(f)&&!df_enable_structural_nutrition(f)&&!df_enable_structural_nutrition_reservations(f));stage(f,0,5,5,4);f->dwarves[0].food=2000;f->structural_index();CHECK(!df_designate_structural_workshop(f,4,9,5,4)&&!df_supply_structural_item(f,10,12,5,4)&&checkpoint(f));meal=ex.import_new(snap(f));CHECK(meal);}
  auto p=ProductionExchange::migrate(ex.snapshot());CHECK(p);auto ps=ProductionSession::migrate(p->snapshot());CHECK(ps);auto us=UnifiedProductionSession::migrate(ps->snapshot());CHECK(us);auto g=Archive::genesis(us->snapshot());CHECK(g);auto ar=Archive::open(g->checkpoint,g->head);CHECK(ar);
#ifdef FE019_BASALT_FAULT_SWEEP
  auto start=fault::calls;
#endif
  CHECK(topology?(ar->certify_geological_frontier(*id)&&ar->promote_hub_topology(*id)):ar->promote_access_geometry(*id));
#ifdef FE019_BASALT_FAULT_SWEEP
  auto points=fault::calls-start;auto exact=ar->tail();size_t rejected=0,recovered=0;
  for(size_t j=0;!repeat&&j<points;j+=64){auto probe=Archive::open(g->checkpoint,g->head);CHECK(probe);auto old=probe->tail();fault::fired=false;fault::countdown=j;bool ok=probe->promote_access_geometry(*id);fault::countdown=SIZE_MAX;CHECK(fault::fired);if(!ok){++rejected;CHECK(probe->tail()==old&&probe->promote_access_geometry(*id));}else ++recovered;CHECK(probe->tail()==exact);}
  CHECK(repeat||rejected+recovered>0);std::cout<<"FE-037 ephemeral promotion allocation points="<<points<<" rejected="<<rejected<<" recovered="<<recovered<<std::endl;
#endif
  auto terminal=ar->tail();CHECK(!ar->step(*id)&&ar->tail()==terminal);
  CHECK(ar->exchange().adapter().native_checkpoint(*id)==std::optional<std::vector<uint8_t>>(snap(raw.get())));
  auto next=ar->seal();CHECK(next&&Archive::verify_link(g->checkpoint,g->head,*next));ar=Archive::open(next->checkpoint,next->head);CHECK(ar&&ar->has_geometry_authority(*id)&&(!topology||ar->has_topology_authority(*id)));
  auto epoch=ar->access_observation(*id,1);CHECK(epoch&&epoch->event.after_state==0&&epoch->epoch>=2);
  auto write=[](const char* path,const std::vector<uint8_t>& data){std::ofstream f(path,std::ios::binary);f.write(reinterpret_cast<const char*>(data.data()),data.size());return bool(f);};
  if(repeat){
   using Env=UnifiedProductionSession::Environment;
   const auto terminalEpoch=epoch->epoch;
   // Drain the one actual water unit introduced by the fixture, then
   // recover using ordinary certified access ticks after cold archive open.
   int drained=0;for(int a=0;a<int(raw->tiles.size());++a)if(raw->tiles[a].water){auto at=raw->pos(a);while(raw->tiles[a].water){CHECK(!df_drain_water(raw.get(),at[0],at[1],at[2])&&ar->change_environment(*id,Env::drain,{at[0],at[1],at[2]}));++drained;}}
   CHECK(drained==1&&ar->exchange().adapter().native_checkpoint(*id)==std::optional<std::vector<uint8_t>>(snap(raw.get())));
   bool readmitted=false;for(int j=0;j<8&&!readmitted;++j){int written=0;CHECK(!df_step_access_geometry_trace(raw.get(),buffer,128,&written)&&(environmental&&j==0?ar->promote_ordered_topology(*id):ar->step_access(*id)));
    CHECK(ar->exchange().adapter().native_checkpoint(*id)==std::optional<std::vector<uint8_t>>(snap(raw.get())));
    for(int k=0;k<written;++k)if(buffer[k].kind==15&&buffer[k].uid==1&&!buffer[k].before_state&&buffer[k].after_state)readmitted=true;
   }
   if(environmental)CHECK(ar->promote_hub_lifetimes(*id));
   auto newer=ar->access_observation(*id,1);CHECK(readmitted&&newer&&newer->epoch>terminalEpoch&&newer->event.after_state==1);
   auto final=ar->seal();CHECK(final&&Archive::verify_link(next->checkpoint,next->head,*final));ar=Archive::open(final->checkpoint,final->head);CHECK(ar&&ar->has_geometry_authority(*id));
   if(topology){CHECK(ar->has_topology_authority(*id));auto tail=ar->tail();CHECK(!ar->step_hub_topology(*id)&&!ar->promote_hub_topology(*id)&&!ar->step_consolidation(*id)&&!ar->edit_combined_hub(*id,true,{5,4,4})&&ar->tail()==tail);
    if(!affected)CHECK(write("fe039-access-genesis.fpa",g->checkpoint)&&write("fe039-access-genesis.fep",g->proof)&&write("fe039-access-next.fpa",next->checkpoint)&&write("fe039-access-next.fpt",next->proof)&&write("fe039-access-final.fpa",final->checkpoint)&&write("fe039-access-final.fpt",final->proof));
    if(affected){
     if(connected){CHECK(ar->certify_geological_frontier(*source)&&ar->promote_hub_topology(*source)&&ar->promote_connected_authority(*source)&&ar->promote_connected_authority(*id));auto actor=ar->access_observation(*id,1);CHECK(actor&&actor->event.after_state==1);TilePosition target{4,4,4};CHECK(ar->edit_affected_hub(*id,true,target)&&ar->depart({{172,1},1,*source,*id,target}));auto blocked=ar->tail();CHECK(!ar->settle({172,1},TransferStage::arrived)&&ar->tail()==blocked);
     if(environmental){
      if(integrated){CHECK(ar->certify_geological_frontier(*meal)&&ar->promote_hub_topology(*meal)&&ar->promote_ordered_topology(*meal)&&ar->promote_connected_authority(*meal)&&ar->promote_hub_lifetimes(*meal)&&ar->depart({{172,2},2,*source,*meal,{13,10,4}}));}
      auto escrow=ar->seal();CHECK(escrow&&Archive::verify_link(final->checkpoint,final->head,*escrow));ar=Archive::open(escrow->checkpoint,escrow->head);CHECK(ar);
      auto worker=raw->dwarves.at(actor->event.after_worker-1);auto epoch=actor->epoch;
      if(integrated){
       using A=Archive::ConnectedAction;using E=Archive::EnvironmentalEdit;using H=Archive::HubEdit;using S=Archive::Settlement;
       auto mealClaim=ar->nutrition_observation(*meal,1);CHECK(mealClaim&&mealClaim->event.after_state==9&&ar->reconcile()->transit_basalt_units==5);
       auto mi=ar->exchange().adapter().native_checkpoint(*meal),ai=ar->exchange().adapter().native_checkpoint(*id);CHECK(mi&&ai);World mn(df_load(mi->data(),mi->size()),df_destroy),an(df_load(ai->data(),ai->size()),df_destroy);CHECK(mn&&an);
       std::vector<A> actions;std::vector<std::vector<DFNativeProductionEvent>> observations;auto mworker=mn->dwarves[mealClaim->event.after_worker-1];TilePosition mp{mworker.x,mworker.y,mworker.z},ap{worker.x,worker.y,worker.z};bool accessReleased=false,mealReleased=false;
       for(int j=0;j<8&&(!accessReleased||!mealReleased);++j){for(auto kind:{0,1}){if(kind==0?accessReleased:mealReleased)continue;auto pos=kind==0?ap:mp;auto world=kind==0?*id:*meal;auto native=kind==0?an.get():mn.get();DFNativeProductionEvent rows[128]{};int count=0;CHECK(!df_environment_causal_trace(native,1,pos.x,pos.y,pos.z,rows,128,&count));actions.push_back(E{world,Env::heat,pos});observations.emplace_back(rows,rows+count);for(int k=0;k<count;++k){auto r=rows[k];if(kind==0&&r.kind==15&&r.uid==1&&!r.after_state)accessReleased=true;if(kind==1&&r.kind==13&&r.uid==1&&r.before_state==9&&r.after_state!=9)mealReleased=true;}}}
       CHECK(accessReleased&&mealReleased);
       // One bidirectional hub lifecycle, including a zero-net membership
       // pair, is durable alongside both resource custody settlements.
       TilePosition temporary{12,10,4};actions.push_back(H{*id,true,temporary,0});actions.push_back(H{*id,false,temporary,1});actions.push_back(H{*id,false,target,1});
       actions.push_back(S{{172,1},TransferStage::arrived});actions.push_back(S{{172,2},TransferStage::cancelled});
       auto prior=ar->tail();auto invalid=actions;invalid.push_back(H{*id,true,temporary,1});CHECK(!ar->apply_connected_intervention(invalid)&&ar->tail()==prior&&!ar->apply_connected_intervention({})&&ar->tail()==prior);
       CHECK(!ar->apply_connected_intervention(std::vector<A>(Archive::connected_action_capacity+1,E{*id,Env::heat,ap}))&&!ar->apply_connected_intervention({E{*source,Env::heat,{15,12,4}}})&&!ar->apply_connected_intervention({S{{999,1},TransferStage::arrived}})&&ar->tail()==prior);
       // Production tick is a certified subcommand, with parity against the
       // exact ordinary native step on a separate candidate.
       auto tickProbe=Archive::open(escrow->checkpoint,escrow->head);World tickNative(df_load(mi->data(),mi->size()),df_destroy);CHECK(tickProbe&&tickNative&&tickProbe->apply_connected_intervention({Archive::ProductionTick{*meal}})&&!df_step(tickNative.get(),1)&&tickProbe->exchange().adapter().native_checkpoint(*meal)==std::optional<std::vector<uint8_t>>(snap(tickNative.get())));
#ifdef FE019_BASALT_FAULT_SWEEP
       auto allocStart=fault::calls;
#endif
       CHECK(ar->apply_connected_intervention(actions));
#ifdef FE019_BASALT_FAULT_SWEEP
       auto points=fault::calls-allocStart;auto exact=ar->tail();size_t rejected=0,recovered=0;CHECK(points);
       for(size_t point:{size_t(0),points/2,points-1}){auto fresh=Archive::open(escrow->checkpoint,escrow->head);CHECK(fresh);auto before=fresh->tail();fault::fired=false;fault::countdown=point;bool ok=fresh->apply_connected_intervention(actions);fault::countdown=SIZE_MAX;CHECK(fault::fired);if(!ok){++rejected;CHECK(fresh->tail()==before&&fresh->apply_connected_intervention(actions));}else ++recovered;CHECK(fresh->tail()==exact);}
       std::cout<<"FE-046 connected batch allocation points="<<points<<" rejected="<<rejected<<" recovered="<<recovered<<std::endl;
#endif
       CHECK(ar->records().size()==actions.size()&&ar->hub_epoch(*id,temporary)==2&&ar->hub_epoch(*id,target)==2&&ar->reconcile()->transit_basalt_units==0);
       for(size_t j=0;j<observations.size();++j){auto& trace=ar->records()[j].trace;CHECK(trace.size()>=observations[j].size());for(size_t k=0;k<observations[j].size();++k)CHECK(!std::memcmp(&trace[k],&observations[j][k],sizeof(DFNativeProductionEvent)));}
       auto terminal=ar->tail();CHECK(!ar->apply_connected_intervention({S{{172,1},TransferStage::cancelled}})&&ar->tail()==terminal);
       auto ae=ar->access_observation(*id,1),me=ar->nutrition_observation(*meal,1);CHECK(ae&&ae->epoch==epoch+1&&!ae->event.after_state&&me&&me->epoch==mealClaim->epoch+1&&me->event.after_state!=9);
       CHECK(ar->exchange().receipt(1)->stage==TransferStage::arrived&&ar->exchange().receipt(2)->stage==TransferStage::cancelled);
       auto seal=ar->seal();CHECK(seal&&Archive::verify_link(escrow->checkpoint,escrow->head,*seal));CHECK(write("fe046-connected-base.fpa",escrow->checkpoint)&&write("fe046-connected-final.fpa",seal->checkpoint)&&write("fe046-connected-final.fpt",seal->proof));
       std::cout<<"FE-046 integrated native access/nutrition releases, bidirectional guarded hub lifetime, connected arrival/cancellation PASS commands="<<actions.size()<<std::endl;return 0;
      }
      CHECK(ar->hub_epoch(*id,target)==1&&ar->reconcile()->transit_basalt_units==3);
#ifdef FE019_BASALT_FAULT_SWEEP
      if(causal){auto probe=Archive::open(escrow->checkpoint,escrow->head);CHECK(probe);auto allocStart=fault::calls;CHECK(probe->change_causal_environment(*id,Env::heat,{worker.x,worker.y,worker.z}));auto points=fault::calls-allocStart;auto exact=probe->tail();size_t rejected=0,recovered=0;CHECK(points);
       for(size_t point:{size_t(0),points/2,points-1}){auto fresh=Archive::open(escrow->checkpoint,escrow->head);CHECK(fresh);auto old=fresh->tail();fault::fired=false;fault::countdown=point;bool ok=fresh->change_causal_environment(*id,Env::heat,{worker.x,worker.y,worker.z});fault::countdown=SIZE_MAX;CHECK(fault::fired);if(!ok){++rejected;CHECK(fresh->tail()==old&&fresh->change_causal_environment(*id,Env::heat,{worker.x,worker.y,worker.z}));}else ++recovered;CHECK(fresh->tail()==exact);}
       std::cout<<"FE-045 causal environmental allocation points="<<points<<" rejected="<<rejected<<" recovered="<<recovered<<std::endl;
      }
#endif
      bool released=false;
      for(int j=0;j<8&&!released;++j){
       auto image=ar->exchange().adapter().native_checkpoint(*id);CHECK(image);World observedRaw(df_load(image->data(),image->size()),df_destroy);CHECK(observedRaw);
       DFNativeProductionEvent nativeRows[128]{};int count=0;
       if(causal)CHECK(!df_environment_causal_trace(observedRaw.get(),1,worker.x,worker.y,worker.z,nativeRows,128,&count));
       CHECK((causal&&j==0?ar->change_causal_environment(*id,Env::heat,{worker.x,worker.y,worker.z}):ar->change_environment(*id,Env::heat,{worker.x,worker.y,worker.z}))&&ar->records().back().op==(causal?45u:44u)&&ar->hub_epoch(*id,target)==1&&ar->reconcile()->transit_basalt_units==3);auto obs=ar->access_observation(*id,1);CHECK(obs);released=!obs->event.after_state;if(released)CHECK(obs->epoch==epoch+1);
       if(causal){auto& proof=ar->records().back().trace;CHECK(ar->exchange().adapter().native_checkpoint(*id)==std::optional<std::vector<uint8_t>>(snap(observedRaw.get()))&&proof.size()>=size_t(count));
        for(int k=0;k<count;++k)CHECK(!std::memcmp(&proof[k],&nativeRows[k],sizeof(nativeRows[k])));
        if(count){World shortBuffer(df_load(image->data(),image->size()),df_destroy);int unchanged=77;CHECK(shortBuffer&&df_environment_causal_trace(shortBuffer.get(),1,worker.x,worker.y,worker.z,nullptr,0,&unchanged)==-2&&unchanged==77&&snap(shortBuffer.get())==*image);}
       }
      }
      if(causal)CHECK(ar->change_environment(*id,Env::cool,{worker.x,worker.y,worker.z})&&ar->records().back().op==45);
      CHECK(released&&ar->edit_affected_hub(*id,false,target)&&ar->hub_epoch(*id,target)==2&&ar->settle({172,1},TransferStage::arrived)&&ar->reconcile()->transit_basalt_units==0);
      auto seal=ar->seal();CHECK(seal&&Archive::verify_link(escrow->checkpoint,escrow->head,*seal));
      CHECK(write(causal?"fe045-access-base.fpa":"fe044-access-base.fpa",escrow->checkpoint)&&write(causal?"fe045-access-final.fpa":"fe044-access-final.fpa",seal->checkpoint)&&write(causal?"fe045-access-final.fpt":"fe044-access-final.fpt",seal->proof));
      std::cout<<(causal?"FE-045 native causal release under connected escrow PASS":"FE-044 environmental release of live native access under connected escrow PASS")<<std::endl;return 0;
     }
     CHECK(ar->edit_affected_hub(*id,false,target)&&ar->settle({172,1},TransferStage::arrived));auto observed=ar->access_observation(*id,1);CHECK(observed&&observed->epoch==actor->epoch&&observed->event.after_worker==actor->event.after_worker&&observed->event.after_destination==actor->event.after_destination);auto seal=ar->seal();CHECK(seal&&Archive::verify_link(final->checkpoint,final->head,*seal));auto opened=Archive::open(seal->checkpoint,seal->head);CHECK(opened&&opened->access_observation(*id,1)->epoch==actor->epoch&&opened->reconcile()->transit_basalt_units==0);CHECK(write("fe043-access-base.fpa",final->checkpoint)&&write("fe043-access-final.fpa",seal->checkpoint)&&write("fe043-access-final.fpt",seal->proof));std::cout<<"FE-043 connected custody preserves live general access epoch PASS"<<std::endl;return 0;}
     auto before=ar->tail();auto face=ar->access_observation(*id,1);CHECK(face&&face->event.after_state==1);
     int site=face->event.after_destination;TilePosition reserved{site%cfg.width,(site/cfg.width)%cfg.height,site/(cfg.width*cfg.height)};
     CHECK(!ar->edit_affected_hub(*id,true,reserved)&&ar->tail()==before);
     CHECK(ar->edit_affected_hub(*id,true,{4,4,4}));auto still=ar->access_observation(*id,1);CHECK(still&&still->epoch==face->epoch&&still->event.after_destination==site);
     auto edited=ar->seal();CHECK(edited&&Archive::verify_link(final->checkpoint,final->head,*edited));ar=Archive::open(edited->checkpoint,edited->head);CHECK(ar);
     CHECK(ar->edit_affected_hub(*id,false,{4,4,4}));auto end=ar->seal();CHECK(end&&Archive::verify_link(edited->checkpoint,edited->head,*end));
     CHECK(write("fe041-access-base.fpa",final->checkpoint)&&write("fe041-access-edited.fpa",edited->checkpoint)&&write("fe041-access-edited.fpt",edited->proof)&&write("fe041-access-final.fpa",end->checkpoint)&&write("fe041-access-final.fpt",end->proof));
     std::cout<<"FE-041 unaffected live access epoch preserved, affected face rejected PASS"<<std::endl;
    }
    std::cout<<"FE-039 combined topology/geometry ephemeral re-admission epoch="<<newer->epoch<<" PASS"<<std::endl;return 0;}
   CHECK(write("fe038-repeat-genesis.fpa",g->checkpoint)&&write("fe038-repeat-genesis.fep",g->proof)&&write("fe038-repeat-next.fpa",next->checkpoint)&&write("fe038-repeat-next.fpt",next->proof)&&write("fe038-repeat-final.fpa",final->checkpoint)&&write("fe038-repeat-final.fpt",final->proof));
   std::cout<<"FE-038 sealed ephemeral epoch="<<terminalEpoch<<" readmitted epoch="<<newer->epoch<<" PASS"<<std::endl;return 0;
  }
  CHECK(write("fe037-ephemeral-genesis.fpa",g->checkpoint)&&write("fe037-ephemeral-genesis.fep",g->proof)&&write("fe037-ephemeral-next.fpa",next->checkpoint)&&write("fe037-ephemeral-next.fpt",next->proof));found=true;
 }
 CHECK(found);std::cout<<"FE-037 native ephemeral admission/release and cold archive PASS"<<std::endl;return 0;
}

static int item_mixed_hubs(bool topology=false,bool mutation=false){
 using namespace fortress::coordinator;using Archive=ArchivedProductionSession;using Env=UnifiedProductionSession::Environment;
 DFConfig cfg{20,16,8,1,42};World w(df_create(&cfg),df_destroy);CHECK(w&&item_modes(w.get()));auto n=w.get();
 CHECK(!df_enable_basalt_recovery(n)&&!df_enable_basalt_logistics(n)&&!df_enable_basalt_provenance(n));
 CHECK(!df_designate_structural_stockpile(n,5,4,4)&&!df_supply_structural_item(n,1,8,4,4));stage(n,0,6,4,4);n->structural_index();
 for(int i=0;i<100&&n->items[0].state!=3;++i)CHECK(!df_step(n,1));
 CHECK(n->items[0].state==3&&n->items[0].tile==n->index(5,4,4));
 CHECK(!df_designate_structural_workshop(n,3,10,4,4)&&!df_queue_structural_recipe(n,10,4,4,1)&&checkpoint(n));
 PhysicalExchange ex(mutation?175:topology?169:166,42);auto id=ex.import_new(snap(n));CHECK(id);auto p=ProductionExchange::migrate(ex.snapshot());CHECK(p);auto ps=ProductionSession::migrate(p->snapshot());CHECK(ps);auto us=UnifiedProductionSession::migrate(ps->snapshot());CHECK(us);auto g=Archive::genesis(us->snapshot());CHECK(g);auto ar=Archive::open(g->checkpoint,g->head);CHECK(ar&&ar->certify_geological_frontier(*id));
 auto before=ar->tail();CHECK(!ar->edit_geological_hub(*id,false,{5,4,4})&&ar->tail()==before);
 CHECK(ar->edit_geological_hub(*id,true,{6,4,4})&&ar->edit_geological_hub(*id,true,{7,4,4}));
 auto environment=[&](Env action){return topology?ar->change_hub_environment(*id,action,{15,12,4}):ar->change_environment(*id,action,{15,12,4});};
 CHECK(environment(Env::heat)&&environment(Env::cool));
 bool produced=false;int ticks=0;std::optional<std::vector<uint8_t>> penultimate;
 for(;ticks<100&&!produced;++ticks){
  auto previous=ar->exchange().adapter().native_checkpoint(*id);CHECK(previous);
  CHECK(mutation?(ticks==0?ar->promote_hub_topology(*id):ticks==1?ar->promote_hub_mutation(*id):ar->step_access(*id)):topology?ar->step_hub_topology(*id):ar->step_consolidation(*id));
  for(auto r:ar->records().back().trace){if(r.kind==6)produced=true;if(topology)CHECK(r.kind!=18);}
  if(mutation&&!produced){auto tail=ar->tail();CHECK(!ar->edit_combined_hub(*id,false,{5,4,4})&&ar->tail()==tail);}
  if(mutation&&produced){
   CHECK(penultimate);PhysicalExchange recovery(176,42);auto rid=recovery.import_new(*penultimate);CHECK(rid);auto rp=ProductionExchange::migrate(recovery.snapshot());CHECK(rp);auto rs=ProductionSession::migrate(rp->snapshot());CHECK(rs);auto ru=UnifiedProductionSession::migrate(rs->snapshot());CHECK(ru);auto rg=Archive::genesis(ru->snapshot());CHECK(rg);
   auto write=[](const char* path,const std::vector<uint8_t>& data){std::ofstream f(path,std::ios::binary);f.write(reinterpret_cast<const char*>(data.data()),data.size());return bool(f);};
   CHECK(write("fe040-production-crash-genesis.fpa",rg->checkpoint)&&write("fe040-production-crash-genesis.fep",rg->proof));
  }
  if(mutation)penultimate=previous;
  if(topology&&!mutation&&produced){
   // Exact pre-completion native checkpoint. Durable setup certifies,
   // executes the native completion, edits the environment, then crashes
   // while removing the emptied stockpile from that pending mixed history.
   PhysicalExchange recovery(170,42);auto rid=recovery.import_new(*previous);CHECK(rid);auto rp=ProductionExchange::migrate(recovery.snapshot());CHECK(rp);auto rs=ProductionSession::migrate(rp->snapshot());CHECK(rs);auto ru=UnifiedProductionSession::migrate(rs->snapshot());CHECK(ru);auto rg=Archive::genesis(ru->snapshot());CHECK(rg);
   auto write=[](const char* path,const std::vector<uint8_t>& data){std::ofstream f(path,std::ios::binary);f.write(reinterpret_cast<const char*>(data.data()),data.size());return bool(f);};
   CHECK(write("fe038-production-crash-genesis.fpa",rg->checkpoint)&&write("fe038-production-crash-genesis.fep",rg->proof));
  }
 }
 CHECK(produced);auto raw=ar->exchange().adapter().native_checkpoint(*id);CHECK(raw);World probe(df_load(raw->data(),raw->size()),df_destroy);CHECK(probe);CHECK(probe->items[0].state==4&&probe->freeStockpiles.count(probe->index(5,4,4)));
 #ifdef FE019_BASALT_FAULT_SWEEP
 auto pending=ar->tail();auto start=fault::calls;
#endif
 CHECK(mutation?ar->edit_combined_hub(*id,false,{5,4,4}):ar->edit_geological_hub(*id,false,{5,4,4}));
#ifdef FE019_BASALT_FAULT_SWEEP
 auto points=fault::calls-start;auto exact=ar->tail();CHECK(points>2);size_t rejected=0,recovered=0;
 if(!topology)for(size_t j:{size_t(0),points/2,points-1}){auto trial=Archive::restore(g->checkpoint,g->head,pending);CHECK(trial);fault::fired=false;fault::countdown=j;bool ok=trial->edit_geological_hub(*id,false,{5,4,4});fault::countdown=SIZE_MAX;CHECK(fault::fired);if(!ok){++rejected;CHECK(trial->tail()==pending&&trial->edit_geological_hub(*id,false,{5,4,4}));}else ++recovered;CHECK(trial->tail()==exact);}
 std::cout<<"FE-037 occupied-to-empty removal allocation points="<<points<<" sampled rejects="<<rejected<<" recovered="<<recovered<<std::endl;
#endif
 CHECK(mutation?ar->edit_combined_hub(*id,false,{6,4,4}):ar->edit_geological_hub(*id,false,{6,4,4}));
 CHECK(mutation?ar->edit_combined_hub(*id,true,{8,4,4}):ar->edit_geological_hub(*id,true,{8,4,4}));
 auto next=ar->seal();CHECK(next&&Archive::verify_link(g->checkpoint,g->head,*next));ar=Archive::open(next->checkpoint,next->head);CHECK(ar);
 auto write=[](const char* path,const std::vector<uint8_t>& data){std::ofstream f(path,std::ios::binary);f.write(reinterpret_cast<const char*>(data.data()),data.size());return bool(f);};
 if(mutation){CHECK(ar->has_mutation_authority(*id)&&write("fe040-production-genesis.fpa",g->checkpoint)&&write("fe040-production-genesis.fep",g->proof)&&write("fe040-production-next.fpa",next->checkpoint)&&write("fe040-production-next.fpt",next->proof));std::cout<<"FE-040 combined native production ticks="<<ticks<<" occupied/active rejection then guarded removal PASS"<<std::endl;return 0;}
 if(topology){CHECK(write("fe038-production-genesis.fpa",g->checkpoint)&&write("fe038-production-genesis.fep",g->proof)&&write("fe038-production-next.fpa",next->checkpoint)&&write("fe038-production-next.fpt",next->proof));
  std::cout<<"FE-038 topology-aware mixed production ticks="<<ticks<<" occupied-to-empty removal PASS"<<std::endl;return 0;}
 CHECK(write("fe037-mixed-genesis.fpa",g->checkpoint)&&write("fe037-mixed-genesis.fep",g->proof)&&write("fe037-mixed-next.fpa",next->checkpoint)&&write("fe037-mixed-next.fpt",next->proof));
 std::cout<<"FE-037 mixed hub edits, environmental and native production ticks="<<ticks<<" occupied-to-empty removal PASS"<<std::endl;return 0;
}

// Native construction staging relocation is not a commanded hub edit.
// A falling wall blocks the original stage; the native tick owns relocation.
static int item_hub_topology(){
 using namespace fortress::coordinator;using Archive=ArchivedProductionSession;using Env=UnifiedProductionSession::Environment;
 DFConfig cfg{20,16,8,1,42};World w(df_create(&cfg),df_destroy);CHECK(w&&item_modes(w.get()));auto n=w.get();
 CHECK(!df_enable_basalt_recovery(n)&&!df_enable_basalt_logistics(n)&&!df_enable_basalt_provenance(n));
 stage(n,0,3,3,4);n->structural_index();CHECK(!df_designate_structural_wall(n,8,8,4,2)&&n->constructionTargets.size()==1);
 int old=n->constructionTargets.begin()->first;auto p=n->pos(old);CHECK(!df_place_wall(n,p[0],p[1],p[2]+1)&&checkpoint(n));
 PhysicalExchange ex(167,42);auto id=ex.import_new(snap(n));CHECK(id);auto ep=ProductionExchange::migrate(ex.snapshot());CHECK(ep);auto ps=ProductionSession::migrate(ep->snapshot());CHECK(ps);auto us=UnifiedProductionSession::migrate(ps->snapshot());CHECK(us);auto g=Archive::genesis(us->snapshot());CHECK(g);auto ar=Archive::open(g->checkpoint,g->head);CHECK(ar);
 auto pre=ar->tail();CHECK(!ar->step_hub_topology(*id)&&ar->tail()==pre&&ar->certify_geological_frontier(*id));
 CHECK(ar->edit_geological_hub(*id,true,{5,4,4})&&!df_designate_structural_stockpile(n,5,4,4));
 CHECK(ar->change_hub_environment(*id,Env::heat,{15,12,4})&&!df_add_heat(n,15,12,4));
 CHECK(ar->change_hub_environment(*id,Env::cool,{15,12,4})&&!df_remove_heat(n,15,12,4));
 CHECK(ar->exchange().adapter().native_checkpoint(*id)==std::optional<std::vector<uint8_t>>(snap(n)));
 bool relocated=false;int replacement=-1,ticks=0;
 for(;ticks<21&&!relocated;++ticks){
  auto beforeNative=snap(n);
#ifdef FE019_BASALT_FAULT_SWEEP
  auto pending=ar->tail();
#endif
  DFNativeProductionEvent rows[64]{};int written=0;CHECK(!df_step_consolidation_production_trace(n,rows,64,&written));
#ifdef FE019_BASALT_FAULT_SWEEP
  auto start=fault::calls;
#endif
  CHECK(ar->step_hub_topology(*id));
  CHECK(ar->exchange().adapter().native_checkpoint(*id)==std::optional<std::vector<uint8_t>>(snap(n)));
  auto& trace=ar->records().back().trace;std::vector<DFNativeProductionEvent> hubs;for(auto r:trace)if(r.kind==18)hubs.push_back(r);
  if(!hubs.empty()){CHECK(hubs.size()==2&&hubs[0].site<hubs[1].site&&n->constructionTargets.size()==1&&!n->constructionTargets.count(old));replacement=n->constructionTargets.begin()->first;
   CHECK(std::any_of(hubs.begin(),hubs.end(),[&](auto r){return r.site==old&&r.before_state==1&&r.after_state==0;})&&std::any_of(hubs.begin(),hubs.end(),[&](auto r){return r.site==replacement&&r.before_state==0&&r.after_state==1;}));relocated=true;
#ifdef FE019_BASALT_FAULT_SWEEP
   auto points=fault::calls-start;auto exact=ar->tail();CHECK(points>2);size_t rejected=0,recovered=0,unreached=0;
   for(size_t k:{size_t(0),points/2,points-1}){auto trial=Archive::restore(g->checkpoint,g->head,pending);CHECK(trial);fault::fired=false;fault::countdown=k;bool ok=trial->step_hub_topology(*id);fault::countdown=SIZE_MAX;if(!fault::fired){++unreached;CHECK(ok&&trial->tail()==exact);continue;}
    if(!ok){++rejected;CHECK(trial->tail()==pending&&trial->step_hub_topology(*id));}else ++recovered;CHECK(trial->tail()==exact);}
   CHECK(rejected>0);std::cout<<"FE-038 topology allocation points="<<points<<" sampled rejects="<<rejected<<" recovered="<<recovered<<" unreached="<<unreached<<std::endl;
#endif
   // A separate crash fixture starts from the actual native predecessor
   // of the relocation, avoiding repeated replay of the ten warm-up ticks.
   PhysicalExchange recovery(168,42);auto rid=recovery.import_new(beforeNative);CHECK(rid);auto rp=ProductionExchange::migrate(recovery.snapshot());CHECK(rp);auto rs=ProductionSession::migrate(rp->snapshot());CHECK(rs);auto ru=UnifiedProductionSession::migrate(rs->snapshot());CHECK(ru);
   auto rg=Archive::genesis(ru->snapshot());CHECK(rg);auto ra=Archive::open(rg->checkpoint,rg->head);CHECK(ra&&ra->certify_geological_frontier(*rid)&&ra->step_hub_topology(*rid));
   CHECK(std::count_if(ra->records().back().trace.begin(),ra->records().back().trace.end(),[](auto r){return r.kind==18;})==2);
   auto write=[](const char* path,const std::vector<uint8_t>& data){std::ofstream f(path,std::ios::binary);f.write(reinterpret_cast<const char*>(data.data()),data.size());return bool(f);};
   CHECK(write("fe038-topology-crash-genesis.fpa",rg->checkpoint)&&write("fe038-topology-crash-genesis.fep",rg->proof));
  }
 }
 CHECK(relocated&&replacement!=old&&ar->edit_geological_hub(*id,false,{5,4,4}));
 auto next=ar->seal();CHECK(next&&Archive::verify_link(g->checkpoint,g->head,*next));ar=Archive::open(next->checkpoint,next->head);CHECK(ar);
 auto write=[](const char* path,const std::vector<uint8_t>& data){std::ofstream f(path,std::ios::binary);f.write(reinterpret_cast<const char*>(data.data()),data.size());return bool(f);};
 CHECK(write("fe038-topology-genesis.fpa",g->checkpoint)&&write("fe038-topology-genesis.fep",g->proof)&&write("fe038-topology-next.fpa",next->checkpoint)&&write("fe038-topology-next.fpt",next->proof));
 std::cout<<"FE-038 native staging relocation "<<old<<" -> "<<replacement<<" ticks="<<ticks<<" chronological topology PASS"<<std::endl;return 0;
}

static int item_phase_topology(){
 using namespace fortress::coordinator;using Archive=ArchivedProductionSession;using Env=UnifiedProductionSession::Environment;
 DFConfig cfg{20,16,8,1,42};World w(df_create(&cfg),df_destroy);CHECK(w&&item_modes(w.get()));auto n=w.get();
 CHECK(!df_enable_basalt_recovery(n)&&!df_enable_basalt_logistics(n)&&!df_enable_basalt_provenance(n));
 stage(n,0,3,3,4);n->structural_index();CHECK(!df_designate_structural_wall(n,8,8,4,2)&&n->constructionTargets.size()==1);
 int old=n->constructionTargets.begin()->first;auto at=n->pos(old);CHECK(!df_place_wall(n,at[0],at[1],at[2]+1)&&checkpoint(n));
 for(int j=0;j<10;++j)CHECK(!df_step(n,1));
 auto initial=snap(n);PhysicalExchange ex(171,42);auto id=ex.import_new(initial);CHECK(id);auto p=ProductionExchange::migrate(ex.snapshot());CHECK(p);auto ps=ProductionSession::migrate(p->snapshot());CHECK(ps);auto us=UnifiedProductionSession::migrate(ps->snapshot());CHECK(us);
 auto g=Archive::genesis(us->snapshot());CHECK(g);auto ar=Archive::open(g->checkpoint,g->head);CHECK(ar);
 auto tail=ar->tail();CHECK(!ar->promote_hub_topology(*id)&&ar->tail()==tail&&ar->certify_geological_frontier(*id));
 CHECK(!ar->step_topology_geometry(*id));
 int written=987;DFNativeProductionEvent sentinel{};sentinel.uid=123;CHECK(df_step_hub_phase_trace(n,&sentinel,1,&written)==-2&&written==987&&sentinel.uid==123&&snap(n)==initial);
 DFNativeProductionEvent rows[128]{};CHECK(!df_step_hub_phase_trace(n,rows,128,&written));
#ifdef FE019_BASALT_FAULT_SWEEP
 auto pending=ar->tail();auto start=fault::calls;
#endif
 CHECK(ar->promote_hub_topology(*id)&&ar->has_topology_authority(*id)&&ar->has_geometry_authority(*id));
#ifdef FE019_BASALT_FAULT_SWEEP
 auto points=fault::calls-start;auto exact=ar->tail();size_t rejects=0,recovered=0,unreached=0;
 for(size_t k:{size_t(0),points/2,points-1}){auto trial=Archive::restore(g->checkpoint,g->head,pending);CHECK(trial);fault::fired=false;fault::countdown=k;bool ok=trial->promote_hub_topology(*id);fault::countdown=SIZE_MAX;
  if(!fault::fired){++unreached;CHECK(ok&&trial->tail()==exact);continue;}
  if(!ok){++rejects;CHECK(trial->tail()==pending&&trial->promote_hub_topology(*id));}else ++recovered;CHECK(trial->tail()==exact);}
 CHECK(rejects>0);std::cout<<"FE-039 promotion allocations="<<points<<" rejected="<<rejects<<" recovered="<<recovered<<" unreached="<<unreached<<std::endl;
#endif
 CHECK(ar->exchange().adapter().native_checkpoint(*id)==std::optional<std::vector<uint8_t>>(snap(n)));
 int replacement=n->constructionTargets.begin()->first;CHECK(replacement!=old);
 auto phase=[](const DFNativeProductionEvent& r){return r.kind==19;};
 auto& proof=ar->records().back().trace;std::vector<DFNativeProductionEvent> observed;for(auto r:proof)if(phase(r))observed.push_back(r);
 CHECK(observed.size()==2&&observed[0].recipe==6&&observed[1].recipe==6);
 CHECK(std::any_of(observed.begin(),observed.end(),[&](auto r){return r.site==old&&r.before_state==1&&r.after_state==0;})&&std::any_of(observed.begin(),observed.end(),[&](auto r){return r.site==replacement&&r.before_state==0&&r.after_state==1;}));
 auto next=ar->seal();CHECK(next&&Archive::verify_link(g->checkpoint,g->head,*next));
 // A false phase label preserves topology endpoints and grammar; only
 // native replay can certify the actual phase. Rehash every outer envelope.
 auto forged=*next;size_t pos=8;auto base=detail::get(forged.proof,pos,4);pos+=4;auto commands=detail::get(forged.proof,pos,4);pos+=size_t(base);int mutated=0;
 for(size_t j=0;j<commands;++j){auto op=detail::get(forged.proof,pos,4);pos+=44;auto units=detail::get(forged.proof,pos,4);pos+=size_t(units)*32;auto size=detail::get(forged.proof,pos,4);auto end=pos+size;
  if(op==29){auto count=detail::get(forged.proof,pos,4);pos+=4;for(size_t k=0;k<count;++k){auto at=pos+8;auto kind=detail::get(forged.proof,at,4);if(kind==19){detail::put(forged.proof,at,5,4);++mutated;}pos+=60;}}pos=end;}
 CHECK(mutated==2);pos=forged.proof.size()-4;detail::put(forged.proof,pos,persistence_detail::crc32(forged.proof,pos),4);
 auto hash=archive_sha256(forged.proof);std::copy(hash.begin(),hash.end(),forged.checkpoint.begin()+64);pos=forged.checkpoint.size()-4;detail::put(forged.checkpoint,pos,persistence_detail::crc32(forged.checkpoint,pos),4);
 forged.head=archive_sha256(forged.checkpoint);CHECK(!Archive::verify_link(g->checkpoint,g->head,forged));
 ar=Archive::open(next->checkpoint,next->head);CHECK(ar&&ar->has_topology_authority(*id)&&ar->has_geometry_authority(*id));
 tail=ar->tail();CHECK(!ar->step(*id)&&!ar->step_consolidation(*id)&&!ar->step_hub_topology(*id)&&!ar->change_hub_environment(*id,Env::heat,{15,12,4})&&!ar->promote_hub_topology(*id)&&!ar->promote_access_geometry(*id)&&!ar->edit_geological_hub(*id,true,{5,4,4})&&ar->tail()==tail);
 CHECK(ar->change_environment(*id,Env::heat,{15,12,4})&&!df_add_heat(n,15,12,4)&&ar->records().back().op==31);
 CHECK(ar->step_access(*id)&&!df_step(n,1)&&ar->records().back().op==30&&ar->exchange().adapter().native_checkpoint(*id)==std::optional<std::vector<uint8_t>>(snap(n)));
 auto final=ar->seal();CHECK(final&&Archive::verify_link(next->checkpoint,next->head,*final));
 auto write=[](const char* path,const std::vector<uint8_t>& data){std::ofstream f(path,std::ios::binary);f.write(reinterpret_cast<const char*>(data.data()),data.size());return bool(f);};
 CHECK(write("fe039-phase-genesis.fpa",g->checkpoint)&&write("fe039-phase-genesis.fep",g->proof)&&write("fe039-phase-next.fpa",next->checkpoint)&&write("fe039-phase-next.fpt",next->proof)&&write("fe039-phase-final.fpa",final->checkpoint)&&write("fe039-phase-final.fpt",final->proof));
 std::cout<<"FE-039 phase 6 relocation "<<old<<" -> "<<replacement<<" tick="<<rows[0].tick<<" persistent topology PASS"<<std::endl;return 0;
}

// Native mutation order is deliberately not sorted by site: extraction
// removes the old higher-index stage before insertion of the lower index.
static int item_mutation_topology(bool ordered=false){
 using namespace fortress::coordinator;using Archive=ArchivedProductionSession;using Env=UnifiedProductionSession::Environment;
 DFConfig cfg{20,16,8,1,42};World w(df_create(&cfg),df_destroy);CHECK(w&&item_modes(w.get()));auto n=w.get();
 CHECK(!df_enable_basalt_recovery(n)&&!df_enable_basalt_logistics(n)&&!df_enable_basalt_provenance(n));
 stage(n,0,3,3,4);n->structural_index();CHECK(!df_designate_structural_wall(n,8,8,4,2)&&n->constructionTargets.size()==1);
 int old=n->constructionTargets.begin()->first;auto at=n->pos(old);CHECK(!df_place_wall(n,at[0],at[1],at[2]+1)&&checkpoint(n));
 for(int j=0;j<9;++j)CHECK(!df_step(n,1));
 if(ordered){
  CHECK(!df_enable_structural_nutrition(n)&&!df_enable_structural_nutrition_reservations(n)&&!df_designate_structural_workshop(n,4,11,5,4)&&!df_supply_structural_item(n,10,10,5,4));
  stage(n,0,3,3,4);n->dwarves[0].food=3008;n->dwarves[0].activity=0;n->structural_index();CHECK(checkpoint(n));
 }
 auto initial=snap(n);PhysicalExchange ex(173,42);auto id=ex.import_new(initial),other=ex.import_new(initial);CHECK(id&&other);auto p=ProductionExchange::migrate(ex.snapshot());CHECK(p);auto ps=ProductionSession::migrate(p->snapshot());CHECK(ps);auto us=UnifiedProductionSession::migrate(ps->snapshot());CHECK(us);auto g=Archive::genesis(us->snapshot());CHECK(g);auto ar=Archive::open(g->checkpoint,g->head);CHECK(ar);
 auto pending=ar->tail();CHECK(!ar->edit_combined_hub(*id,true,{5,4,4})&&!ar->promote_hub_mutation(*id)&&ar->tail()==pending);
 CHECK(ar->certify_geological_frontier(*id)&&ar->promote_hub_topology(*id)&&!df_step(n,1));
 CHECK((ordered?ar->edit_affected_hub(*id,true,{5,4,4}):ar->edit_combined_hub(*id,true,{5,4,4}))&&!df_designate_structural_stockpile(n,5,4,4));
 pending=ar->tail();CHECK(!ar->edit_combined_hub(*id,true,{5,4,4})&&!ar->step_hub_mutation(*id)&&ar->tail()==pending);
 auto before=snap(n);int written=987;DFNativeProductionEvent sentinel{};sentinel.uid=123;CHECK(df_step_hub_mutation_trace(n,&sentinel,1,&written)==-2&&written==987&&sentinel.uid==123&&snap(n)==before);
 DFNativeProductionEvent rows[128]{};CHECK(!df_step_hub_mutation_trace(n,rows,128,&written));
#ifdef FE019_BASALT_FAULT_SWEEP
 auto start=fault::calls;
#endif
 CHECK((ordered?ar->promote_ordered_topology(*id):ar->promote_hub_mutation(*id))&&ar->has_mutation_authority(*id));
 if(ordered)CHECK(ar->has_ordered_authority(*id));
#ifdef FE019_BASALT_FAULT_SWEEP
 auto points=fault::calls-start;auto exact=ar->tail();size_t rejected=0,recovered=0,unreached=0;
 for(size_t k:{size_t(0),points/2,points-1}){auto trial=Archive::restore(g->checkpoint,g->head,pending);CHECK(trial);fault::fired=false;fault::countdown=k;bool ok=ordered?trial->promote_ordered_topology(*id):trial->promote_hub_mutation(*id);fault::countdown=SIZE_MAX;
  if(!fault::fired){++unreached;CHECK(ok&&trial->tail()==exact);continue;}if(!ok){++rejected;CHECK(trial->tail()==pending&&(ordered?trial->promote_ordered_topology(*id):trial->promote_hub_mutation(*id)));}else ++recovered;CHECK(trial->tail()==exact);}
 CHECK(rejected>0);std::cout<<"FE-040 mutation promotion allocations="<<points<<" rejected="<<rejected<<" recovered="<<recovered<<" unreached="<<unreached<<std::endl;
#endif
 CHECK(ar->exchange().adapter().native_checkpoint(*id)==std::optional<std::vector<uint8_t>>(snap(n)));
 if(ordered){
  const auto& trace=ar->records().back().trace;CHECK(trace.size()>=size_t(written));bool mutationSeen=false,afterMutation=false;
  for(int j=0;j<written;++j){const auto& r=rows[j];const auto& q=trace[j];
   CHECK(std::tie(r.tick,r.sequence,r.kind,r.recipe,r.site,r.uid,r.before_type,r.after_type,r.before_state,r.after_state,r.before_worker,r.after_worker,r.before_destination,r.after_destination,r.secondary_uid)==
         std::tie(q.tick,q.sequence,q.kind,q.recipe,q.site,q.uid,q.before_type,q.after_type,q.before_state,q.after_state,q.before_worker,q.after_worker,q.before_destination,q.after_destination,q.secondary_uid));
   if(r.kind==20)mutationSeen=true;else if(mutationSeen)afterMutation=true;
  }
  std::cout<<"FE-042 native trace rows="<<written<<" event after hub mutation="<<afterMutation<<std::endl;
  CHECK(mutationSeen&&afterMutation);
 }
 int replacement=n->constructionTargets.begin()->first;CHECK(replacement<old);
 std::vector<DFNativeProductionEvent> mutations;for(auto r:ar->records().back().trace)if(r.kind==20)mutations.push_back(r);
 CHECK(mutations.size()==2&&mutations[0].recipe==6&&mutations[1].recipe==6&&mutations[0].site==old&&mutations[0].before_state==1&&mutations[0].after_state==0&&mutations[1].site==replacement&&mutations[1].before_state==0&&mutations[1].after_state==1);
 // Direct mutation observer also sees a same-site remove/add even when the
 // phase endpoint is unchanged. Exercise actual native set operations.
 std::vector<DFNativeProductionEvent> transient;transient.reserve(8192);auto prior=n->structuralStockpiles;
 {struct Observer{Observer(DFWorld* w,std::vector<DFNativeProductionEvent>& r,std::set<int>& p){DFWorld::productionTraceWorld=w;DFWorld::productionTrace=&r;DFWorld::hubTracePrior=&p;DFWorld::hubMutationTrace=true;DFWorld::hubMutationPhase=6;DFWorld::hubMutationCursor=0;DFWorld::coupledTraceOverflow=false;}
 ~Observer(){DFWorld::productionTraceWorld=nullptr;DFWorld::productionTrace=nullptr;DFWorld::hubTracePrior=nullptr;DFWorld::hubMutationTrace=false;DFWorld::hubMutationPhase=1;DFWorld::hubMutationCursor=0;DFWorld::coupledTraceOverflow=false;}} observer(n,transient,prior);
 CHECK(n->hub_erase(replacement)==1&&n->hub_insert(replacement).second);n->trace_hub_boundary(6);CHECK(!DFWorld::coupledTraceOverflow&&transient.size()==2&&prior==n->structuralStockpiles);}
 CHECK(ar->step_consolidation(*other)); // unrelated legacy world in same archive segment
 auto next=ar->seal();CHECK(next&&Archive::verify_link(g->checkpoint,g->head,*next));
 // Reordering two unrelated membership operations preserves their net
 // endpoint and grammar, but native replay must reject the false order.
 auto forged=*next;size_t pos=8;auto base=detail::get(forged.proof,pos,4);pos+=4;auto commands=detail::get(forged.proof,pos,4);pos+=size_t(base);std::vector<size_t> offsets;
 for(size_t j=0;j<commands;++j){auto op=detail::get(forged.proof,pos,4);pos+=44;auto units=detail::get(forged.proof,pos,4);pos+=size_t(units)*32;auto size=detail::get(forged.proof,pos,4);auto end=pos+size;
  if(op==(ordered?39u:33u)){auto count=detail::get(forged.proof,pos,4);pos+=4;for(size_t k=0;k<count;++k){auto at=pos+8;if(detail::get(forged.proof,at,4)==20)offsets.push_back(pos);pos+=60;}}pos=end;}
 CHECK(offsets.size()==2&&offsets[1]==offsets[0]+60);
 std::swap_ranges(forged.proof.begin()+offsets[0]+8,forged.proof.begin()+offsets[0]+60,forged.proof.begin()+offsets[1]+8);
 pos=forged.proof.size()-4;detail::put(forged.proof,pos,persistence_detail::crc32(forged.proof,pos),4);
 auto hash=archive_sha256(forged.proof);std::copy(hash.begin(),hash.end(),forged.checkpoint.begin()+64);pos=forged.checkpoint.size()-4;detail::put(forged.checkpoint,pos,persistence_detail::crc32(forged.checkpoint,pos),4);forged.head=archive_sha256(forged.checkpoint);
 CHECK(!Archive::verify_link(g->checkpoint,g->head,forged));
 if(ordered){
  // Keep sequence and both final membership changes valid while moving
  // a real nutrition reservation ahead of the second topology mutation.
  auto cross=*next;size_t actor=offsets[1]+60;
  CHECK(actor+60<cross.proof.size());size_t kind=actor+8;CHECK(detail::get(cross.proof,kind,4)==13);
  std::swap_ranges(cross.proof.begin()+offsets[1]+8,cross.proof.begin()+offsets[1]+60,cross.proof.begin()+actor+8);
  pos=cross.proof.size()-4;detail::put(cross.proof,pos,persistence_detail::crc32(cross.proof,pos),4);
  auto digest=archive_sha256(cross.proof);std::copy(digest.begin(),digest.end(),cross.checkpoint.begin()+64);pos=cross.checkpoint.size()-4;detail::put(cross.checkpoint,pos,persistence_detail::crc32(cross.checkpoint,pos),4);cross.head=archive_sha256(cross.checkpoint);
  CHECK(!Archive::verify_link(g->checkpoint,g->head,cross));
 }
 ar=Archive::open(next->checkpoint,next->head);CHECK(ar&&ar->has_mutation_authority(*id)&&ar->has_topology_authority(*id)&&ar->has_geometry_authority(*id));
 if(ordered){CHECK(ar->has_ordered_authority(*id));auto tail=ar->tail();CHECK(!ar->step_hub_mutation(*id)&&!ar->promote_ordered_topology(*id)&&ar->tail()==tail);}
 pending=ar->tail();CHECK(!ar->step_topology_geometry(*id)&&!ar->promote_hub_mutation(*id)&&!ar->edit_geological_hub(*id,false,{5,4,4})&&ar->tail()==pending);
 CHECK((ordered?ar->edit_affected_hub(*id,false,{5,4,4}):ar->edit_combined_hub(*id,false,{5,4,4}))&&!df_remove_structural_stockpile(n,5,4,4));
 CHECK(ar->change_environment(*id,Env::heat,{15,12,4})&&!df_add_heat(n,15,12,4));
 CHECK(ar->step_access(*id)&&!df_step_hub_mutation_trace(n,rows,128,&written)&&ar->records().back().op==(ordered?40u:34u)&&ar->exchange().adapter().native_checkpoint(*id)==std::optional<std::vector<uint8_t>>(snap(n)));
 auto final=ar->seal();CHECK(final&&Archive::verify_link(next->checkpoint,next->head,*final));
 auto write=[](const char* path,const std::vector<uint8_t>& data){std::ofstream f(path,std::ios::binary);f.write(reinterpret_cast<const char*>(data.data()),data.size());return bool(f);};
 if(ordered){CHECK(write("fe042-ordered-genesis.fpa",g->checkpoint)&&write("fe042-ordered-genesis.fep",g->proof)&&write("fe042-ordered-next.fpa",next->checkpoint)&&write("fe042-ordered-next.fpt",next->proof)&&write("fe042-ordered-final.fpa",final->checkpoint)&&write("fe042-ordered-final.fpt",final->proof));return 0;}
 CHECK(write("fe040-mutation-genesis.fpa",g->checkpoint)&&write("fe040-mutation-genesis.fep",g->proof)&&write("fe040-mutation-next.fpa",next->checkpoint)&&write("fe040-mutation-next.fpt",next->proof)&&write("fe040-mutation-final.fpa",final->checkpoint)&&write("fe040-mutation-final.fpt",final->proof));
 std::cout<<"FE-040 actual mutation order "<<old<<" -> "<<replacement<<" phase 6, guarded edits, multi-world and transient observer PASS"<<std::endl;return 0;
}
// Actual phase-six relocation persists a removal tombstone and admission;
// connected escrow observes same-site ABA edits across independent seals.
static int item_hub_lifetimes(bool environment=false){
 using namespace fortress::coordinator;using Archive=ArchivedProductionSession;
 DFConfig cfg{20,16,8,1,42};World a(df_create(&cfg),df_destroy),b(df_create(&cfg),df_destroy);CHECK(a&&b&&item_modes(a.get())&&item_modes(b.get()));
 auto n=a.get(),src=b.get();for(auto p:{n,src})CHECK(!df_enable_basalt_recovery(p)&&!df_enable_basalt_logistics(p)&&!df_enable_basalt_provenance(p));
 stage(n,0,3,3,4);n->structural_index();CHECK(!df_designate_structural_wall(n,8,8,4,2)&&n->constructionTargets.size()==1);
 int old=n->constructionTargets.begin()->first;auto xyz=n->pos(old);TilePosition oldpos{xyz[0],xyz[1],xyz[2]};
 CHECK(!df_place_wall(n,xyz[0],xyz[1],xyz[2]+1)&&checkpoint(n));
 for(int j=0;j<8;++j)CHECK(!df_step(n,1));
 CHECK(!df_designate_structural_workshop(src,4,9,5,4));stage(src,0,3,3,4);src->structural_index();
 src->create_loose(1,src->index(10,10,4),120,3);src->magmaAdded+=3;src->magmaRemoved+=3;src->basaltHarvested+=3;CHECK(checkpoint(src));
 PhysicalExchange ex(178,42);auto dest=ex.import_new(snap(n)),source=ex.import_new(snap(src));CHECK(dest&&source&&ex.enroll(*source,1)==1);
 auto p=ProductionExchange::migrate(ex.snapshot());CHECK(p);auto ps=ProductionSession::migrate(p->snapshot());CHECK(ps);auto us=UnifiedProductionSession::migrate(ps->snapshot());CHECK(us);auto g=Archive::genesis(us->snapshot());CHECK(g);auto ar=Archive::open(g->checkpoint,g->head);CHECK(ar);
 CHECK(ar->certify_geological_frontier(*dest)&&ar->certify_geological_frontier(*source)&&ar->promote_hub_topology(*dest)&&ar->promote_hub_topology(*source)&&ar->promote_ordered_topology(*dest)&&ar->promote_connected_authority(*dest)&&ar->promote_connected_authority(*source));
 CHECK(!df_step(n,2)&&ar->exchange().adapter().native_checkpoint(*dest)==std::optional<std::vector<uint8_t>>(snap(n)));
 CHECK(ar->promote_hub_lifetimes(*dest)&&ar->hub_epoch(*dest,oldpos)==1);
 auto first=ar->seal();CHECK(first&&Archive::verify_link(g->checkpoint,g->head,*first));ar=Archive::open(first->checkpoint,first->head);CHECK(ar&&ar->has_hub_lifetime_authority(*dest));
 CHECK(ar->step_ordered_topology(*dest)&&!df_step(n,1)&&ar->exchange().adapter().native_checkpoint(*dest)==std::optional<std::vector<uint8_t>>(snap(n)));
 int replacement=n->constructionTargets.begin()->first;auto repl=n->pos(replacement);TilePosition newpos{repl[0],repl[1],repl[2]};
 CHECK(replacement!=old&&ar->hub_epoch(*dest,oldpos)==2&&ar->hub_epoch(*dest,newpos)==1);
 TilePosition site{12,10,4};CHECK(ar->hub_epoch(*dest,site)==0&&ar->edit_hub_lifetime(*dest,true,site,0));
 CHECK(ar->depart({{178,1},1,*source,*dest,site})&&ar->hub_epoch(*dest,site)==1);
 auto mid=ar->seal();CHECK(mid&&Archive::verify_link(first->checkpoint,first->head,*mid));ar=Archive::open(mid->checkpoint,mid->head);CHECK(ar&&ar->hub_epoch(*dest,oldpos)==2);
 auto blocked=ar->tail();CHECK(!ar->settle({178,1},TransferStage::arrived)&&!ar->edit_hub_lifetime(*dest,false,site,0)&&ar->tail()==blocked);
 #ifdef FE019_BASALT_FAULT_SWEEP
 auto start=fault::calls;
#endif
 CHECK(ar->edit_hub_lifetime(*dest,false,site,1));
#ifdef FE019_BASALT_FAULT_SWEEP
 auto allocations=fault::calls-start;auto exact=ar->tail();size_t rejected=0,recovered=0;CHECK(allocations>0);
 for(size_t point:{size_t(0),allocations/2,allocations-1}){auto probe=Archive::open(mid->checkpoint,mid->head);CHECK(probe);auto old=probe->tail();fault::fired=false;fault::countdown=point;bool ok=probe->edit_hub_lifetime(*dest,false,site,1);fault::countdown=SIZE_MAX;CHECK(fault::fired);if(!ok){++rejected;CHECK(probe->tail()==old&&probe->edit_hub_lifetime(*dest,false,site,1));}else ++recovered;CHECK(probe->tail()==exact);}
 std::cout<<"FE-043 hub epoch allocation points="<<allocations<<" rejected="<<rejected<<" recovered="<<recovered<<std::endl;
#endif
 CHECK(ar->edit_hub_lifetime(*dest,true,site,2)&&ar->hub_epoch(*dest,site)==3);
 blocked=ar->tail();CHECK(!ar->edit_hub_lifetime(*dest,false,site,1)&&!ar->edit_combined_hub(*dest,false,site)&&ar->tail()==blocked);
 CHECK(ar->edit_affected_hub(*dest,false,site)&&ar->hub_epoch(*dest,site)==4&&ar->settle({178,1},TransferStage::arrived)&&ar->reconcile()->transit_basalt_units==0);
 auto end=ar->seal();CHECK(end&&Archive::verify_link(mid->checkpoint,mid->head,*end));ar=Archive::open(end->checkpoint,end->head);CHECK(ar&&ar->hub_epoch(*dest,site)==4&&ar->hub_epoch(*dest,oldpos)==2&&ar->hub_epoch(*dest,newpos)==1);
 auto write=[](const char* path,const std::vector<uint8_t>& data){std::ofstream f(path,std::ios::binary);f.write(reinterpret_cast<const char*>(data.data()),data.size());return bool(f);};
 CHECK(write("fe043-hubs-genesis.fpa",g->checkpoint)&&write("fe043-hubs-genesis.fep",g->proof)&&write("fe043-hubs-next.fpa",first->checkpoint)&&write("fe043-hubs-next.fpt",first->proof)&&write("fe043-hubs-final.fpa",mid->checkpoint)&&write("fe043-hubs-final.fpt",mid->proof)&&write("fe043-hubs-export.fpa",end->checkpoint)&&write("fe043-hubs-export.fpt",end->proof));
 if(environment){
  using Env=UnifiedProductionSession::Environment;
  auto base=ar->exchange().adapter().native_checkpoint(*dest);CHECK(base);
  World raw(df_load(base->data(),base->size()),df_destroy);CHECK(raw);
  TilePosition envsite{15,12,4};auto before=ar->tail();int count=77;DFNativeProductionEvent sentinel{};sentinel.uid=123;
  CHECK(df_environment_hub_mutation_trace(raw.get(),0,envsite.x,envsite.y,envsite.z,&sentinel,1,&count)==-1&&count==77&&sentinel.uid==123&&snap(raw.get())==*base);
  CHECK(!ar->change_environment(*dest,Env::heat,{-1,0,0})&&ar->tail()==before);
  for(auto action:{Env::heat,Env::cool,Env::water,Env::drain,Env::magma,Env::drain_magma}){
   DFNativeProductionEvent rows[128]{};int written=-1;CHECK(!df_environment_hub_mutation_trace(raw.get(),int(action),envsite.x,envsite.y,envsite.z,rows,128,&written)&&written==0);
   CHECK(ar->change_environment(*dest,action,envsite)&&ar->records().back().op==44&&ar->exchange().adapter().native_checkpoint(*dest)==std::optional<std::vector<uint8_t>>(snap(raw.get()))&&ar->hub_epoch(*dest,site)==4);
  }
  auto final=ar->seal();CHECK(final&&Archive::verify_link(end->checkpoint,end->head,*final));
  CHECK(write("fe044-environment-base.fpa",end->checkpoint)&&write("fe044-environment-final.fpa",final->checkpoint)&&write("fe044-environment-final.fpt",final->proof));
  std::cout<<"FE-044 all six native environmental command receipts and hub tombstone continuity PASS"<<std::endl;
  ar=Archive::open(final->checkpoint,final->head);CHECK(ar);
  auto prior=ar->tail();auto rawBefore=snap(raw.get());count=77;
  CHECK(df_environment_causal_trace(raw.get(),0,envsite.x,envsite.y,envsite.z,&sentinel,1,&count)==-1&&count==77&&sentinel.uid==123&&snap(raw.get())==rawBefore);
  CHECK(!ar->change_causal_environment(*dest,Env::heat,{-1,0,0})&&ar->tail()==prior);
  bool promoted=false;
  for(auto action:{Env::heat,Env::cool,Env::water,Env::drain,Env::magma,Env::drain_magma}){
   DFNativeProductionEvent rows[128]{};int written=-1;CHECK(!df_environment_causal_trace(raw.get(),int(action),envsite.x,envsite.y,envsite.z,rows,128,&written)&&written==0);
   CHECK((promoted?ar->change_environment(*dest,action,envsite):ar->change_causal_environment(*dest,action,envsite))&&ar->records().back().op==45&&ar->exchange().adapter().native_checkpoint(*dest)==std::optional<std::vector<uint8_t>>(snap(raw.get()))&&ar->hub_epoch(*dest,site)==4);promoted=true;
  }
  auto causal=ar->seal();CHECK(causal&&Archive::verify_link(final->checkpoint,final->head,*causal));
  std::cout<<"FE-045 all six causal environmental commands, invalid command rollback and cold replay PASS"<<std::endl;
 }
 std::cout<<"FE-043 native relocation epochs and connected hub ABA, stale edit rejection and cold replay PASS"<<std::endl;return 0;
}

// Native same-tick release/re-admission across all three profiles, then
// a separately observed ephemeral general-profile admission and live custody.
static int item_causal_bridge(const char* fixture){
 std::ifstream f(fixture,std::ios::binary);std::vector<uint8_t> base((std::istreambuf_iterator<char>(f)),{});World w(df_load(base.data(),base.size()),df_destroy);CHECK(w&&w->bridge_disaster_pending());
 auto n=w.get();
 CHECK(!df_enable_access_reassignment(n)&&!df_enable_clearance_lifecycle(n)&&!df_enable_project_clearance(n)&&!df_enable_exhaustion_recovery(n)&&!df_enable_fair_clearance_recovery(n)&&!df_enable_structural_nutrition_reservations(n)&&!df_enable_survivable_bridge_recovery(n)&&!df_enable_component_bridge_recovery(n)&&!df_enable_cross_claim_recovery(n)&&!df_enable_bottom_up_recovery(n)&&!df_enable_gravity_material_delivery(n));
 CHECK(full(n)&&!df_enable_structural_thermal(n));
 auto d=n->dwarves[0];int id=n->reserve_gravity_delivery(0,n->index(d.x,d.y,d.z));CHECK(id>=0&&n->deliveryTemporaryStage>=0);
 int site=n->deliveryTemporaryStage,uid=n->public_id(id);CHECK(checkpoint(n)&&!df_audit_logistics(n));bool removed=false;
 for(int j=0;j<8&&!removed;++j){
  auto prior=snap(n);DFNativeProductionEvent rows[128]{};int count=-1;CHECK(!df_environment_causal_trace(n,1,d.x,d.y,d.z,rows,128,&count));
  int release=-1,erase=-1;for(int k=0;k<count;++k){if(rows[k].kind==12&&rows[k].uid==uid)release=k;if(rows[k].kind==20&&rows[k].site==site&&!rows[k].after_state)erase=k;}
  World raw(df_load(prior.data(),prior.size()),df_destroy);CHECK(raw&&!df_add_heat(raw.get(),d.x,d.y,d.z)&&snap(raw.get())==snap(n));
  if(erase>=0){CHECK(release>=0&&release<erase&&n->deliveryTemporaryStage<0&&!n->structuralStockpiles.count(site));World shortBuffer(df_load(prior.data(),prior.size()),df_destroy);int unchanged=77;CHECK(shortBuffer&&df_environment_causal_trace(shortBuffer.get(),1,d.x,d.y,d.z,nullptr,0,&unchanged)==-2&&unchanged==77&&snap(shortBuffer.get())==prior);removed=true;}
 }
 CHECK(removed&&checkpoint(n));std::cout<<"FE-045 actual temporary gravity hub retirement after native reservation release PASS"<<std::endl;return 0;
}
// FE-050: one native world with simultaneous stone and iron completion;
// the third workshop competes for the sole coal input and remains queued.
static int item_simultaneous_geology(bool early=false){
 using namespace fortress::coordinator;using Archive=ArchivedProductionSession;
 DFConfig cfg{16,16,8,3,42};World w(df_create(&cfg),df_destroy);CHECK(w&&item_modes(w.get()));auto n=w.get();
 CHECK(!df_enable_basalt_recovery(n)&&!df_enable_basalt_logistics(n)&&!df_enable_basalt_provenance(n));
 stage(n,0,5,5,4);stage(n,1,10,5,4);stage(n,2,11,10,4);n->structural_index();
 const int stone=n->index(5,5,4),smelt=n->index(10,5,4),forge=n->index(11,10,4);
 CHECK(!df_designate_structural_workshop(n,3,5,5,4)&&!df_designate_structural_workshop(n,4,10,5,4)&&!df_designate_structural_workshop(n,5,11,10,4));
 CHECK(!df_queue_structural_recipe(n,10,5,4,1));
 if(early)CHECK(!df_queue_structural_recipe(n,11,10,4,1));
 int uid=0;n->create_loose(1,n->index(6,5,4),293,7);n->magmaAdded+=7;n->magmaRemoved+=7;n->basaltHarvested+=7;CHECK(n->items.size()==1&&n->items[0].uid==1&&checkpoint(n));
 CHECK(!df_import_enthalpy_material(n,2,10,6,4,293,&uid)&&uid==2);
 CHECK(!df_import_enthalpy_material(n,5,10,7,4,293,&uid)&&uid==3);
 CHECK(!df_import_enthalpy_material(n,6,12,10,4,293,&uid)&&uid==4);
 if(early){
  CHECK(n->structuralWorkshops.at(smelt).orders==1&&n->structuralWorkshops.at(forge).orders==1&&
        n->structuralWorkshops.at(smelt).progress==0&&n->structuralWorkshops.at(forge).progress==0&&
        n->items[2].state==0&&n->smeltHeld.empty());
 }
 // Delayed-control fixture lets smelting own coal before the competitor;

 // search an ordinary delayed start for exact simultaneous completion.
 for(int k=0;k<200&&!n->structuralWorkshops.at(smelt).progress;++k)CHECK(itick(n));
 CHECK(n->structuralWorkshops.at(smelt).progress);
 if(!early)CHECK(!df_queue_structural_recipe(n,11,10,4,1));
 auto seed=snap(n);bool synchronized=false;
 for(int delay=0;delay<30&&!synchronized;++delay){
  w.reset(df_load(seed.data(),seed.size()));n=w.get();CHECK(n);
  for(int k=0;k<delay;++k)CHECK(itick(n));
  CHECK(!df_queue_structural_recipe(n,5,5,4,1));
  for(int k=0;k<100;++k){
   auto a=n->structuralWorkshops.at(stone),b=n->structuralWorkshops.at(smelt);
   if(a.progress==17&&b.progress==37){synchronized=true;break;}
   if(!a.orders||!b.orders)break;
   CHECK(itick(n));
  }
 }
 CHECK(synchronized&&checkpoint(n)&&n->structuralWorkshops.at(forge).orders==1&&n->structuralWorkshops.at(forge).progress==0);
 PhysicalExchange ex(180,42);auto world=ex.import_new(snap(n));CHECK(world);for(int i=1;i<=4;++i)CHECK(ex.enroll(*world,i)==uint64_t(i));
 auto p=ProductionExchange::migrate(ex.snapshot());CHECK(p);auto ps=ProductionSession::migrate(p->snapshot());CHECK(ps);auto us=UnifiedProductionSession::migrate(ps->snapshot());CHECK(us);
 auto g=Archive::genesis(us->snapshot());CHECK(g);auto ar=Archive::open(g->checkpoint,g->head);CHECK(ar);
 CHECK(ar->certify_geological_frontier(*world)&&ar->promote_hub_topology(*world)&&ar->promote_ordered_topology(*world)&&ar->promote_connected_authority(*world)&&ar->promote_hub_lifetimes(*world));
 auto base=ar->seal();CHECK(base&&Archive::verify_link(g->checkpoint,g->head,*base));ar=Archive::open(base->checkpoint,base->head);CHECK(ar);
 auto image=ar->exchange().adapter().native_checkpoint(*world);CHECK(image);World ref(df_load(image->data(),image->size()),df_destroy);CHECK(ref);
 auto energy=total_heat(ref.get());
 Archive::RecipeTick tick{*world,ref->s.tick+1,{{3,{1},7},{4,{2,3},0}}};
 auto old=ar->tail();auto bad=tick;bad.completions[0].basalt_units=0;CHECK(!ar->apply_connected_intervention({bad})&&ar->tail()==old);
 bad=tick;bad.completions.pop_back();CHECK(!ar->apply_connected_intervention({bad})&&ar->tail()==old);
 bad=tick;bad.completions[1].inputs={1,3};CHECK(!ar->apply_connected_intervention({bad})&&ar->tail()==old);
 bad=tick;++bad.expected_tick;CHECK(!ar->apply_connected_intervention({bad})&&ar->tail()==old);
 CHECK(ar->apply_connected_intervention({tick})&&!df_step(ref.get(),1)&&snap(ref.get())==*ar->exchange().adapter().native_checkpoint(*world)&&total_heat(ref.get())==energy);
 auto& row=ar->records().back();CHECK(row.variable.size()==2&&std::count_if(row.trace.begin(),row.trace.end(),[](auto r){return r.kind==10&&r.before_state==7;})==1);
 CHECK(ar->exchange().item(1)->retired&&ar->exchange().item(2)->retired&&ar->exchange().item(3)->retired&&!ar->exchange().item(4)->retired&&ref->structuralWorkshops.at(forge).orders==1);
 auto end=ar->seal();CHECK(end&&Archive::verify_link(base->checkpoint,base->head,*end));
 auto write=[](const char* file,const std::vector<uint8_t>& b){std::ofstream f(file,std::ios::binary);f.write(reinterpret_cast<const char*>(b.data()),b.size());return bool(f);};
 const std::string prefix=early?"fe052-coal":"fe050-geology";
 auto emit=[&](const char* suffix,const std::vector<uint8_t>& b){return write((prefix+suffix).c_str(),b);};
 CHECK(emit("-genesis.fpa",g->checkpoint)&&emit("-genesis.fep",g->proof)&&emit("-base.fpa",base->checkpoint)&&emit("-base.fpt",base->proof)&&emit("-final.fpa",end->checkpoint)&&emit("-final.fpt",end->proof));
 std::cout<<(early?"FE-052 pre-reservation shared coal contention PASS tick=":"FE-050 simultaneous native basalt/iron production, shared coal contention and exact mass guards PASS tick=")<<ref->s.tick<<std::endl;return 0;
}
// FE-053: certify from the free coal state, rather than importing a winner.
static int item_continuous_arbitration(bool multi=false){
 using namespace fortress::coordinator;using Archive=ArchivedProductionSession;using Env=UnifiedProductionSession::Environment;
 DFConfig cfg{16,16,8,3,42};World w(df_create(&cfg),df_destroy);CHECK(w&&item_modes(w.get()));auto n=w.get();
 CHECK(!df_enable_basalt_recovery(n)&&!df_enable_basalt_logistics(n)&&!df_enable_basalt_provenance(n));
 stage(n,0,5,5,4);stage(n,1,10,5,4);stage(n,2,11,10,4);n->structural_index();
 int stone=n->index(5,5,4),smelt=n->index(10,5,4),forge=n->index(11,10,4);
 CHECK(!df_designate_structural_workshop(n,3,5,5,4)&&!df_designate_structural_workshop(n,4,10,5,4)&&!df_designate_structural_workshop(n,5,11,10,4));
 CHECK(!df_queue_structural_recipe(n,5,5,4,1)&&!df_queue_structural_recipe(n,10,5,4,1)&&!df_queue_structural_recipe(n,11,10,4,1));
 int uid=0;n->create_loose(1,n->index(6,5,4),293,7);n->magmaAdded+=7;n->magmaRemoved+=7;n->basaltHarvested+=7;
 CHECK(!df_import_enthalpy_material(n,2,10,6,4,293,&uid)&&uid==2);
 CHECK(!df_import_enthalpy_material(n,5,10,7,4,293,&uid)&&uid==3);
 CHECK(!df_import_enthalpy_material(n,6,12,10,4,293,&uid)&&uid==4);
 CHECK(checkpoint(n)&&n->items[2].state==0&&n->smeltHeld.empty());
 PhysicalExchange ex(182,42);auto world=ex.import_new(snap(n));CHECK(world);for(int i=1;i<=4;++i)CHECK(ex.enroll(*world,i)==uint64_t(i));
 auto p=ProductionExchange::migrate(ex.snapshot());CHECK(p);auto ps=ProductionSession::migrate(p->snapshot());CHECK(ps);auto us=UnifiedProductionSession::migrate(ps->snapshot());CHECK(us);
 auto g=Archive::genesis(us->snapshot());CHECK(g);auto ar=Archive::open(g->checkpoint,g->head);CHECK(ar);
 CHECK(ar->certify_geological_frontier(*world)&&ar->promote_hub_topology(*world)&&ar->promote_ordered_topology(*world)&&ar->promote_connected_authority(*world)&&ar->promote_hub_lifetimes(*world));
 auto base=ar->seal();CHECK(base&&Archive::verify_link(g->checkpoint,g->head,*base));ar=Archive::open(base->checkpoint,base->head);CHECK(ar);
 auto image=ar->exchange().adapter().native_checkpoint(*world);CHECK(image);w.reset(df_load(image->data(),image->size()));n=w.get();CHECK(n);
 bool acquired=false,released=false,reacquired=false,stoneDone=false,forgeDone=false;int first=-1,second=-1;unsigned guards=0,multiple=0,completions=0;
 for(int k=0;k<220&&!forgeDone;++k){
  DFNativeProductionEvent rows[128]{};int len=0;CHECK(!df_step_hub_mutation_trace(n,rows,128,&len));
  Archive::CustodyTick tick{*world,3,n->s.tick,{}};bool st=false,fg=false;
  for(int j=0;j<len;++j){const auto& r=rows[j];
   if(r.kind==12&&r.uid==3){tick.transitions.push_back({r.site,r.before_state,r.after_state,r.before_worker,r.after_worker,r.before_destination,r.after_destination});
    if((r.before_state==0||r.before_state==3)&&(r.after_state==13||r.after_state==1)){if(!acquired){acquired=true;first=r.site;}else if(released&&!reacquired){reacquired=true;second=r.site;}}
   }
   if(r.kind==6){st|=r.recipe==3;fg|=r.recipe==5;}
  }
  if(multi){
   Archive::MultiInputTick m{*world,n->s.tick,{},{},{}};
   for(uint64_t id=1;id<=4;++id)if(!ar->exchange().item(id)->retired)m.tracked.push_back(id);
   for(int j=0;j<len;++j){const auto& r=rows[j];if(r.kind==12&&r.uid>0&&std::find(m.tracked.begin(),m.tracked.end(),uint64_t(r.uid))!=m.tracked.end())
    m.transitions.push_back({uint64_t(r.uid),{r.site,r.before_state,r.after_state,r.before_worker,r.after_worker,r.before_destination,r.after_destination}});}
   if(st)m.completions.push_back({3,{1},7});
   if(fg)m.completions.push_back({5,{3,4},0});
   auto old=ar->tail();auto bad=m;
   if(k==0){bad.tracked.push_back(bad.tracked.front());CHECK(!ar->apply_connected_intervention({bad})&&ar->tail()==old);
    bad=m;++bad.expected_tick;CHECK(!ar->apply_connected_intervention({bad})&&ar->tail()==old);}
   if(m.transitions.size()>1){++multiple;bad=m;std::swap(bad.transitions.front(),bad.transitions.back());
    CHECK(!ar->apply_connected_intervention({bad})&&ar->tail()==old);}
   if(!m.completions.empty()){++completions;bad=m;bad.completions.clear();CHECK(!ar->apply_connected_intervention({bad})&&ar->tail()==old);
    bad=m;bad.completions.front().basalt_units=st?0:7;CHECK(!ar->apply_connected_intervention({bad})&&ar->tail()==old);}
   if(k==0){for(auto e:m.transitions){auto t=e.transition;std::cout<<"FE054 first "<<e.item<<" "<<t.site<<" "<<t.before_state<<" "<<t.after_state<<" "<<t.before_worker<<" "<<t.after_worker<<" "<<t.before_destination<<" "<<t.after_destination<<std::endl;}}
   CHECK(ar->apply_connected_intervention({m}));++guards;
  }
  else if(!tick.transitions.empty()){auto old=ar->tail();auto bad=tick;++bad.transitions.front().site;CHECK(!ar->apply_connected_intervention({bad})&&ar->tail()==old);CHECK(ar->apply_connected_intervention({tick}));++guards;}
  else if(st)CHECK(ar->apply_connected_intervention({Archive::RecipeTick{*world,n->s.tick,{{3,{1},7}}}}));
  else CHECK(ar->step_ordered_topology(*world));
  CHECK(ar->exchange().adapter().native_checkpoint(*world)==std::optional<std::vector<uint8_t>>(snap(n)));
  stoneDone|=st;forgeDone|=fg;
  if(acquired&&!released){
   CHECK(first==smelt&&n->structuralWorkshops.at(forge).progress==0);
   // Hazard the winning workshop, interrupting the exact native held input
   // before the second order is eligible to acquire the same coal.
   CHECK(ar->change_causal_environment(*world,Env::magma,{10,5,4})&&!df_add_magma(n,10,5,4));
   CHECK(ar->exchange().adapter().native_checkpoint(*world)==std::optional<std::vector<uint8_t>>(snap(n)));
   released=n->items[2].state==0;CHECK(released);
  }
 }
 std::cout<<"FE-053 arbitration first="<<first<<" second="<<second<<" acquired="<<acquired<<" released="<<released<<" reacquired="<<reacquired<<" stone="<<stoneDone<<" forge="<<forgeDone<<" guards="<<guards<<std::endl;
 CHECK(acquired&&released&&reacquired&&second==forge&&stoneDone&&forgeDone&&ar->exchange().item(3)->retired&&ar->exchange().item(4)->retired&&!ar->exchange().item(2)->retired&&n->structuralWorkshops.at(smelt).orders==1);
 if(multi)CHECK(multiple&&completions==2);
 auto end=ar->seal();CHECK(end&&Archive::verify_link(base->checkpoint,base->head,*end));
 auto write=[](const char* file,const std::vector<uint8_t>& b){std::ofstream f(file,std::ios::binary);f.write(reinterpret_cast<const char*>(b.data()),b.size());return bool(f);};
 if(multi){CHECK(write("fe054-multi-genesis.fpa",g->checkpoint)&&write("fe054-multi-genesis.fep",g->proof)&&write("fe054-multi-base.fpa",base->checkpoint)&&write("fe054-multi-base.fpt",base->proof)&&write("fe054-multi-final.fpa",end->checkpoint)&&write("fe054-multi-final.fpt",end->proof));
  std::cout<<"FE-054 multi-input ordered guards PASS ticks="<<guards<<" multiple="<<multiple<<" completions="<<completions<<std::endl;return 0;}
 CHECK(write("fe053-arbitration-genesis.fpa",g->checkpoint)&&write("fe053-arbitration-genesis.fep",g->proof)&&write("fe053-arbitration-base.fpa",base->checkpoint)&&write("fe053-arbitration-base.fpt",base->proof)&&write("fe053-arbitration-final.fpa",end->checkpoint)&&write("fe053-arbitration-final.fpt",end->proof));
 return 0;
}
// FE-051: real magma deposition and native clearance to tracked stone,
// then exact guarded production using the same persistent identity.
static int prepare_geological_chain(World& w){
 DFConfig cfg{16,16,8,2,42};w.reset(df_create(&cfg));CHECK(w&&item_modes(w.get()));auto n=w.get();
 CHECK(!df_enable_basalt_recovery(n)&&!df_enable_basalt_logistics(n)&&!df_enable_basalt_provenance(n)&&basin(n,7,7,4));
 CHECK(!df_place_wall(n,10,7,4)&&!df_place_wall(n,9,6,4)&&!df_place_wall(n,9,8,4));
 stage(n,0,2,2,4);stage(n,1,3,2,4);
 const int left=n->index(7,7,4),right=n->index(9,7,4),face=n->index(8,7,4);
 for(int k=0;k<3;++k)CHECK(!df_add_magma(n,7,7,4));
 for(int k=0;k<4;++k)CHECK(!df_add_magma(n,9,7,4));
 for(int k=0;k<150&&(n->rock[left]!=3||n->rock[right]!=4);++k)CHECK(itick(n));
 CHECK(n->rock[left]==3&&n->rock[right]==4&&!df_fluid_excavate(n,8,7,4)&&!df_fluid_excavate(n,6,7,4)&&!df_fluid_excavate(n,10,7,4)&&cool(n,left)&&cool(n,right)&&cool(n,face)&&cool(n,n->index(6,7,4))&&cool(n,n->index(10,7,4)));
 stage(n,0,8,5,4);stage(n,1,8,5,4);n->structural_index();
 CHECK(!df_designate_structural_wall(n,7,7,4,1)&&!df_designate_structural_wall(n,9,7,4,2));
 CHECK(!df_designate_structural_workshop(n,3,5,5,4)&&!df_queue_structural_recipe(n,5,5,4,1)&&checkpoint(n));
 return 0;
}
static int item_geological_chain(){
 using namespace fortress::coordinator;using Archive=ArchivedProductionSession;
 World w(nullptr,df_destroy);CHECK(!prepare_geological_chain(w));auto n=w.get();
 auto original=snap(n);PhysicalExchange ex(181,42);auto world=ex.import_new(original);CHECK(world);
 auto p=ProductionExchange::migrate(ex.snapshot());CHECK(p);auto ps=ProductionSession::migrate(p->snapshot());CHECK(ps);auto us=UnifiedProductionSession::migrate(ps->snapshot());CHECK(us);
 auto g=Archive::genesis(us->snapshot());CHECK(g);auto ar=Archive::open(g->checkpoint,g->head);CHECK(ar);
 CHECK(ar->certify_geological_frontier(*world)&&ar->promote_hub_topology(*world)&&ar->promote_ordered_topology(*world)&&ar->promote_connected_authority(*world)&&ar->promote_hub_lifetimes(*world));
 auto base=ar->seal();CHECK(base&&Archive::verify_link(g->checkpoint,g->head,*base));ar=Archive::open(base->checkpoint,base->head);CHECK(ar);
 auto im=ar->exchange().adapter().native_checkpoint(*world);CHECK(im);w.reset(df_load(im->data(),im->size()));n=w.get();CHECK(n&&n->basaltHarvested==0);
 bool finished=false;unsigned harvested=0,guarded=0;int recipeTick=0;uint64_t energy=total_heat(n);
 for(int k=0;k<180&&!finished;++k){
  DFNativeProductionEvent rows[128]{};int len=0;CHECK(!df_step_hub_mutation_trace(n,rows,128,&len));
  Archive::HarvestTick ht{*world,n->s.tick,{}};bool production=false;
  for(int j=0;j<len;++j){auto r=rows[j];if(r.kind==11){ht.harvests.push_back({r.uid,r.site,r.before_state,r.after_state});harvested+=unsigned(r.after_state-r.before_state);}if(r.kind==6&&r.recipe==3)production=true;}
  if(!ht.harvests.empty()){
   auto prior=ar->tail();auto bad=ht;++bad.harvests.front().site;CHECK(!ar->apply_connected_intervention({bad})&&ar->tail()==prior);
   CHECK(ar->apply_connected_intervention({ht}));++guarded;
  }else if(production){
   CHECK(harvested==7&&ar->apply_connected_intervention({Archive::RecipeTick{*world,n->s.tick,{{3,{1},7}}}}));finished=true;recipeTick=n->s.tick;
  }else CHECK(ar->step_ordered_topology(*world));
  CHECK(ar->exchange().adapter().native_checkpoint(*world)==std::optional<std::vector<uint8_t>>(snap(n))&&total_heat(n)==energy);
 }
 CHECK(finished&&guarded&&harvested==7&&n->basaltHarvested==7&&ar->exchange().item(1)->retired&&ar->reconcile()->live_by_material[3]==1);
 auto end=ar->seal();CHECK(end&&Archive::verify_link(base->checkpoint,base->head,*end));
 auto write=[](const char* f,const std::vector<uint8_t>& b){std::ofstream o(f,std::ios::binary);o.write(reinterpret_cast<const char*>(b.data()),b.size());return bool(o);};
 CHECK(write("fe051-chain-genesis.fpa",g->checkpoint)&&write("fe051-chain-genesis.fep",g->proof)&&write("fe051-chain-base.fpa",base->checkpoint)&&write("fe051-chain-base.fpt",base->proof)&&write("fe051-chain-final.fpa",end->checkpoint)&&write("fe051-chain-final.fpt",end->proof));
 std::cout<<"FE-051 native magma-to-basalt-to-product chain PASS guarded harvest ticks="<<guarded<<" production="<<recipeTick<<std::endl;return 0;
}
static int item_certified_bridge(const char* fixture,bool fluid=false,bool autonomous=false,bool readmission=false,int integrated=0,int natural=0){
 using namespace fortress::coordinator;using Archive=ArchivedProductionSession;
 std::ifstream f(fixture,std::ios::binary);std::vector<uint8_t> base((std::istreambuf_iterator<char>(f)),{});World w(df_load(base.data(),base.size()),df_destroy);CHECK(w&&w->bridge_disaster_pending());auto n=w.get();
 CHECK(!df_enable_access_reassignment(n)&&!df_enable_clearance_lifecycle(n)&&!df_enable_project_clearance(n)&&!df_enable_exhaustion_recovery(n)&&!df_enable_fair_clearance_recovery(n)&&!df_enable_structural_nutrition_reservations(n)&&!df_enable_survivable_bridge_recovery(n)&&!df_enable_component_bridge_recovery(n)&&!df_enable_cross_claim_recovery(n)&&!df_enable_bottom_up_recovery(n)&&!df_enable_gravity_material_delivery(n));
 CHECK(item_modes(n)&&!df_enable_basalt_recovery(n)&&!df_enable_basalt_logistics(n)&&!df_enable_basalt_provenance(n));
 auto initial=snap(n);CHECK(bridge_custody_envelope(initial)&&checkpoint(n)&&!df_audit_logistics(n));
 std::cout<<"bridge canonical version "<<int(initial[4])<<" nested "<<coupled_profile_version(initial)<<" extended "<<n->extendedCrafting<<" workers "<<n->dwarves.size()<<std::endl;
 DFConfig c{16,16,8,1,42};World source(df_create(&c),df_destroy);CHECK(source&&item_modes(source.get())&&!df_enable_basalt_recovery(source.get())&&!df_enable_basalt_logistics(source.get())&&!df_enable_basalt_provenance(source.get())&&!df_designate_structural_workshop(source.get(),4,9,5,4));auto a=source.get();stage(a,0,3,3,4);a->structural_index();a->create_loose(1,a->index(10,10,4),100,3);a->magmaAdded+=3;a->magmaRemoved+=3;a->basaltHarvested+=3;CHECK(checkpoint(a));
 if(fluid){a->create_loose(1,a->index(11,10,4),90,2);a->magmaAdded+=2;a->magmaRemoved+=2;a->basaltHarvested+=2;CHECK(checkpoint(a));}
 PhysicalExchange ex(179,42);auto wb=ex.import_new(initial),wa=ex.import_new(snap(a));CHECK(wb&&wa&&ex.enroll(*wa,1)==1);
 std::optional<WorldId> food,access,stone,smelt,geology,corridor,rescue,contender;
 std::vector<uint64_t> stoneIds,smeltIds;
 if(fluid){
  CHECK(ex.enroll(*wa,2)==2);World f(df_create(&c),df_destroy);CHECK(f&&item_modes(f.get()));auto m=f.get();
  CHECK(!df_enable_basalt_recovery(m)&&!df_enable_basalt_logistics(m)&&!df_enable_basalt_provenance(m)&&!df_enable_structural_nutrition(m)&&!df_enable_structural_nutrition_reservations(m));
  stage(m,0,5,5,4);m->dwarves[0].food=2000;m->structural_index();CHECK(!df_designate_structural_workshop(m,4,9,5,4)&&!df_supply_structural_item(m,10,12,5,4)&&checkpoint(m));food=ex.import_new(snap(m));CHECK(food);
  DFConfig ac{16,16,8,2,42};World r(df_create(&ac),df_destroy);CHECK(r&&item_modes(r.get()));auto z=r.get();
  CHECK(!df_enable_basalt_recovery(z)&&!df_enable_basalt_logistics(z)&&!df_enable_basalt_provenance(z)&&!df_enable_structural_nutrition(z)&&!df_enable_structural_nutrition_reservations(z)&&!df_designate_structural_workshop(z,4,11,5,4));
  for(int x=6;x<=8;++x)for(int y=6;y<=8;++y)CHECK(!df_place_wall(z,x,y,4));
  stage(z,0,7,7,4);stage(z,1,5,7,4);CHECK(z->burial->bury(1,uint32_t(z->index(7,7,4)),true));z->structural_index();CHECK(checkpoint(z));access=ex.import_new(snap(z));CHECK(access);
 }
 if(autonomous){
  DFConfig pc{16,16,8,2,42};
  for(int recipe:{3,4}){
   if(integrated==2&&recipe==3){DFConfig rc{16,16,8,3,42};
  // Free coal before either native order can claim it (FE-053 geometry).
  World c(df_create(&rc),df_destroy);CHECK(c&&item_modes(c.get()));auto n=c.get();
  CHECK(!df_enable_basalt_recovery(n)&&!df_enable_basalt_logistics(n)&&!df_enable_basalt_provenance(n));
  stage(n,0,5,5,4);stage(n,1,10,5,4);stage(n,2,11,10,4);n->structural_index();
  CHECK(!df_designate_structural_workshop(n,3,5,5,4)&&!df_designate_structural_workshop(n,4,10,5,4)&&!df_designate_structural_workshop(n,5,11,10,4));
  CHECK(!df_queue_structural_recipe(n,5,5,4,1)&&!df_queue_structural_recipe(n,10,5,4,1)&&!df_queue_structural_recipe(n,11,10,4,1));
  n->create_loose(1,n->index(6,5,4),293,7);n->magmaAdded+=7;n->magmaRemoved+=7;n->basaltHarvested+=7;int uid=0;
  CHECK(!df_import_enthalpy_material(n,2,10,6,4,293,&uid)&&uid==2&&!df_import_enthalpy_material(n,5,10,7,4,293,&uid)&&uid==3&&!df_import_enthalpy_material(n,6,12,10,4,293,&uid)&&uid==4&&checkpoint(n));
  contender=ex.import_new(snap(n));CHECK(contender&&contender->value==5);for(int i=1;i<=4;++i)CHECK(ex.enroll(*contender,i)==uint64_t(i+2));stone=contender;
    continue;
   }
   World rw(df_create(&pc),df_destroy);CHECK(rw&&item_modes(rw.get()));auto r=rw.get();
   CHECK(!df_enable_basalt_recovery(r)&&!df_enable_basalt_logistics(r)&&!df_enable_basalt_provenance(r));
   CHECK(!df_designate_structural_workshop(r,recipe,5,5,4)&&!df_queue_structural_recipe(r,5,5,4,1));
   int uid=0;CHECK(!df_import_enthalpy_material(r,recipe==3?1:2,10,5,4,293,&uid)&&uid==1);
   if(recipe==4)CHECK(!df_import_enthalpy_material(r,5,11,5,4,311,&uid)&&uid==2);
   auto site=r->index(5,5,4);auto target=DFWorld::structural_recipe(recipe).ticks-3;
   for(int k=0;k<300&&r->structuralWorkshops.at(site).progress!=target;++k)CHECK(itick(r));
   CHECK(r->structuralWorkshops.at(site).progress==target&&checkpoint(r));
   auto id=ex.import_new(snap(r));CHECK(id);auto& ids=recipe==3?stoneIds:smeltIds;
   for(int k=1;k<=(recipe==3?1:2);++k){auto enrolled=ex.enroll(*id,k);CHECK(enrolled);ids.push_back(*enrolled);}
   (recipe==3?stone:smelt)=id;
  }
 }
 if(integrated){
  World ge(nullptr,df_destroy);CHECK(!prepare_geological_chain(ge));geology=ex.import_new(snap(ge.get()));CHECK(geology&&geology->value==7);
  if(integrated==1){
  DFConfig ac{16,16,8,2,42};World r(df_create(&ac),df_destroy);CHECK(r&&item_modes(r.get()));auto z=r.get();
  CHECK(!df_enable_basalt_recovery(z)&&!df_enable_basalt_logistics(z)&&!df_enable_basalt_provenance(z)&&!df_enable_structural_nutrition(z)&&!df_enable_structural_nutrition_reservations(z)&&!df_designate_structural_workshop(z,4,11,5,4));
  for(int x=5;x<=9;++x)for(int y=5;y<=9;++y)CHECK(!df_place_wall(z,x,y,4));
  stage(z,0,7,7,4);stage(z,1,4,7,4);CHECK(z->burial->bury(1,uint32_t(z->index(7,7,4)),true));z->structural_index();CHECK(checkpoint(z));corridor=ex.import_new(snap(z));CHECK(corridor&&corridor->value==8);
  }
 }
 if(integrated==2){
  DFConfig rc{16,16,8,3,42};World r(df_create(&rc),df_destroy);CHECK(r&&item_modes(r.get()));auto z=r.get();
  CHECK(!df_enable_basalt_recovery(z)&&!df_enable_basalt_logistics(z)&&!df_enable_basalt_provenance(z)&&!df_enable_structural_nutrition(z)&&!df_enable_structural_nutrition_reservations(z));
  CHECK(!df_place_wall(z,7,7,4)&&!df_designate_structural_workshop(z,4,9,5,4));
  stage(z,0,7,7,4);stage(z,1,6,7,4);stage(z,2,10,7,4);CHECK(z->burial->bury(1,uint32_t(z->index(7,7,4)),true));z->structural_index();CHECK(checkpoint(z));rescue=ex.import_new(snap(z));CHECK(rescue&&rescue->value==8);

 }
 auto p=ProductionExchange::migrate(ex.snapshot());CHECK(p);auto ps=ProductionSession::migrate(p->snapshot());CHECK(ps);auto us=UnifiedProductionSession::migrate(ps->snapshot());CHECK(us);auto g=Archive::genesis(us->snapshot());CHECK(g);auto ar=Archive::open(g->checkpoint,g->head);CHECK(ar);
 CHECK(ar->certify_geological_frontier(*wb)&&ar->certify_geological_frontier(*wa));CHECK(ar->promote_hub_topology(*wb));CHECK(ar->promote_hub_topology(*wa));CHECK(ar->promote_ordered_topology(*wb)&&ar->promote_connected_authority(*wb)&&ar->promote_connected_authority(*wa)&&ar->promote_hub_lifetimes(*wb));
 if(fluid){for(auto id:{*food,*access})CHECK(ar->certify_geological_frontier(id)&&ar->promote_hub_topology(id)&&ar->promote_ordered_topology(id)&&ar->promote_connected_authority(id)&&ar->promote_hub_lifetimes(id));
  auto obs=ar->access_observation(*access,1);for(int j=0;j<4&&(!obs||!obs->event.after_state);++j){CHECK(ar->step_ordered_topology(*access));obs=ar->access_observation(*access,1);}CHECK(obs&&obs->event.after_state==1);
  auto meal=ar->nutrition_observation(*food,1);CHECK(meal&&meal->event.after_state==9);
 }
 if(autonomous)for(auto id:{*stone,*smelt})CHECK(ar->certify_geological_frontier(id)&&ar->promote_hub_topology(id)&&ar->promote_ordered_topology(id)&&ar->promote_connected_authority(id)&&ar->promote_hub_lifetimes(id));
 if(integrated){
  CHECK(ar->certify_geological_frontier(*geology)&&ar->promote_hub_topology(*geology)&&ar->promote_ordered_topology(*geology)&&ar->promote_connected_authority(*geology)&&ar->promote_hub_lifetimes(*geology));
  if(integrated==1){
  CHECK(ar->certify_geological_frontier(*corridor)&&ar->promote_hub_topology(*corridor)&&ar->promote_ordered_topology(*corridor)&&ar->promote_connected_authority(*corridor)&&ar->promote_hub_lifetimes(*corridor));
  auto obs=ar->access_observation(*corridor,1);
  for(int j=0;j<8&&(!obs||!obs->event.after_state);++j){CHECK(ar->step_ordered_topology(*corridor));obs=ar->access_observation(*corridor,1);}
  CHECK(obs&&obs->event.after_state==1);
  auto path=ar->access_path_observation(*corridor,1);CHECK(path&&path->size()==2);
  }
  for(int j=0;j<120&&!fe052_fixture::harvest(*ar);++j)CHECK(ar->step_ordered_topology(*geology));
  CHECK(fe052_fixture::harvest(*ar));
 }
 if(integrated==2){
  for(auto id:{*rescue})CHECK(ar->certify_geological_frontier(id)&&ar->promote_hub_topology(id)&&ar->promote_ordered_topology(id)&&ar->promote_connected_authority(id)&&ar->promote_hub_lifetimes(id));
  auto obs=ar->rescue_observation(*rescue,1);CHECK(obs&&obs->event.after_state==1&&obs->event.after_worker==2);
 }
 auto img=ar->exchange().adapter().native_checkpoint(*wb);CHECK(img);World raw(df_load(img->data(),img->size()),df_destroy);CHECK(raw);std::cout<<"bridge after promotion delivery "<<raw->deliveryKit<<" stage "<<raw->deliveryTemporaryStage<<std::endl;
 TilePosition dest{};bool found=false;for(int k=0;k<int(raw->tiles.size())&&!found;++k)if(coupled_exchange_site(*raw,k)&&!raw->itemsByTile.count(k)&&std::none_of(raw->dwarves.begin(),raw->dwarves.end(),[&](auto d){return raw->index(d.x,d.y,d.z)==k;})){auto at=raw->pos(k);dest={at[0],at[1],at[2]};found=true;}CHECK(found&&ar->depart({{179,1},1,*wa,*wb,dest})&&ar->reconcile()->transit_basalt_units==3);
 if(fluid)CHECK(ar->depart({{179,2},2,*wa,*food,{13,10,4}})&&ar->reconcile()->transit_basalt_units==5);
 int worker=0;TilePosition at{};DFNativeProductionEvent expected[128]{};int count=0;std::vector<uint8_t> expectedImage;
 for(int j=0;j<12&&!worker;++j){
  img=ar->exchange().adapter().native_checkpoint(*wb);CHECK(img);raw.reset(df_load(img->data(),img->size()));CHECK(raw);
  for(auto d:raw->dwarves){World candidate(df_load(img->data(),img->size()),df_destroy);CHECK(candidate);int rc=df_bridge_environment_cycle_trace(candidate.get(),d.id,d.x,d.y,d.z,expected,128,&count);
   std::cout<<"bridge cycle candidate tick "<<raw->s.tick<<" worker "<<d.id<<" rc "<<rc<<" haul "<<raw->hauling[d.id-1]<<" activity "<<d.activity<<std::endl;
   if(!rc){worker=d.id;at={d.x,d.y,d.z};expectedImage=snap(candidate.get());break;}}
  if(!worker)CHECK(ar->step_ordered_topology(*wb));
 }
 CHECK(worker&&count==4&&expected[0].kind==20&&expected[1].kind==12&&expected[2].kind==12&&expected[3].kind==20);
 auto before=ar->seal();CHECK(before&&Archive::verify_link(g->checkpoint,g->head,*before));ar=Archive::open(before->checkpoint,before->head);CHECK(ar);
 auto cell=raw->pos(expected[0].site);TilePosition hub{cell[0],cell[1],cell[2]};auto epoch=ar->hub_epoch(*wb,hub);CHECK(epoch&&ar->reconcile()->transit_basalt_units==(fluid?5u:3u));
 if(natural){
  if(natural>=2){
   using Env=UnifiedProductionSession::Environment;
   auto original=ar->exchange().adapter().native_checkpoint(*wb);CHECK(original);World q(df_load(original->data(),original->size()),df_destroy);CHECK(q);
   int center=q->index(hub.x,hub.y,hub.z);DFNativeProductionEvent rows[128]{};int len=0;bool admitted=false;
   for(int j=0;j<10&&!admitted;++j){
    CHECK(!df_step_bridge_fluid_trace(q.get(),rows,128,&len));
    for(int k=0;k<len;++k)if(rows[k].kind==20&&rows[k].site==center&&rows[k].after_state==1)admitted=true;
    if(admitted)CHECK(ar->apply_connected_intervention({Archive::BridgeHubTick{*wb,hub,*epoch,true,8}}));
    else CHECK(ar->step_bridge_fluid(*wb));
    CHECK(ar->exchange().adapter().native_checkpoint(*wb)==std::optional<std::vector<uint8_t>>(snap(q.get())));
   }
   CHECK(admitted&&q->deliveryTemporaryStage==center&&ar->hub_epoch(*wb,hub)==*epoch+1);
   auto active=ar->seal();CHECK(active&&Archive::verify_link(before->checkpoint,before->head,*active));ar=Archive::open(active->checkpoint,active->head);CHECK(ar);
   CHECK(ar->change_causal_environment(*wb,Env::water,hub)&&!df_add_water(q.get(),hub.x,hub.y,hub.z));
   for(int j=0;j<3;++j)CHECK(ar->change_causal_environment(*wb,Env::heat,hub)&&!df_add_heat(q.get(),hub.x,hub.y,hub.z));
   CHECK(ar->exchange().adapter().native_checkpoint(*wb)==std::optional<std::vector<uint8_t>>(snap(q.get())));
   auto wet=ar->seal();CHECK(wet&&Archive::verify_link(active->checkpoint,active->head,*wet));ar=Archive::open(wet->checkpoint,wet->head);CHECK(ar);
   DFPhaseStats initial{},final{};CHECK(!df_get_phase_stats(q.get(),&initial)&&q->tiles[center].water==1);
   bool recovered=false;int ticks=0;
   for(int j=0;j<20&&!recovered;++j){
    auto water=uint32_t(q->tiles[center].water),steam=uint32_t(q->steam[center]);
    auto prior=ar->hub_epoch(*wb,hub);CHECK(prior);
    CHECK(!df_step_bridge_fluid_trace(q.get(),rows,128,&len));
    for(int k=0;k<len;++k)if(rows[k].kind==20&&rows[k].site==center&&rows[k].after_state==1)recovered=true;
    Archive::PhaseRedistributionTick guard{*wb,hub,q->s.tick,water,steam,uint32_t(q->tiles[center].water),uint32_t(q->steam[center])};
    if(recovered){guard.admission_epoch=*prior;
     auto pre=ar->seal();CHECK(pre&&Archive::verify_link(wet->checkpoint,wet->head,*pre));
     auto write=[](const char* f,const std::vector<uint8_t>& b){std::ofstream o(f,std::ios::binary);o.write(reinterpret_cast<const char*>(b.data()),b.size());return bool(o);};
     CHECK(write("fe055-dry-base.fpa",wet->checkpoint)&&write("fe055-dry-active.fpa",pre->checkpoint)&&write("fe055-dry-active.fpt",pre->proof));
     for(int i=0;i<len-1;++i)if(rows[i].kind==20&&rows[i].site==center&&rows[i].after_state==1){auto kit=rows[i+1];guard.kit=Archive::BridgeKitExpectation{kit.uid,kit.after_worker,kit.before_state,kit.before_destination};}
     CHECK(guard.kit);std::cout<<"FE055 dry guard "<<guard.expected_tick<<" "<<guard.before_water<<" "<<guard.before_steam<<" kit "<<guard.kit->uid<<" "<<guard.kit->worker<<" "<<guard.kit->before_state<<" "<<guard.kit->before_destination<<std::endl;
     auto old=ar->tail();auto falseKit=guard;++falseKit.kit->uid;CHECK(!ar->apply_connected_intervention({falseKit})&&ar->tail()==old);auto wrong=guard;++*wrong.admission_epoch;CHECK(!ar->apply_connected_intervention({wrong})&&ar->tail()==old);
     wrong=guard;wrong.after_water=1;CHECK(!ar->apply_connected_intervention({wrong})&&ar->tail()==old);}
    CHECK(ar->apply_connected_intervention({guard})&&ar->exchange().adapter().native_checkpoint(*wb)==std::optional<std::vector<uint8_t>>(snap(q.get())));
    ticks=j+1;
   }
   CHECK(recovered&&q->deliveryTemporaryStage==center&&!q->tiles[center].water&&!q->steam[center]&&!q->unsafe_heat(center)&&ar->hub_epoch(*wb,hub)==*epoch+3&&ar->reconcile()->transit_basalt_units==5);
   CHECK(!df_get_phase_stats(q.get(),&final)&&final.evaporated>initial.evaporated&&final.water_added==initial.water_added&&final.water_removed==initial.water_removed&&uint64_t(final.water)+final.steam==uint64_t(initial.water)+initial.steam);
   auto end=ar->seal();CHECK(end&&Archive::verify_link(wet->checkpoint,wet->head,*end));auto reopened=Archive::open(end->checkpoint,end->head);CHECK(reopened&&reopened->hub_epoch(*wb,hub)==*epoch+3&&reopened->exchange().adapter().native_checkpoint(*wb)==std::optional<std::vector<uint8_t>>(snap(q.get())));
   auto write=[](const char* f,const std::vector<uint8_t>& b){std::ofstream o(f,std::ios::binary);o.write(reinterpret_cast<const char*>(b.data()),b.size());return bool(o);};
   CHECK(write("fe054-dry-prior.fpa",before->checkpoint)&&write("fe054-dry-active.fpa",active->checkpoint)&&write("fe054-dry-active.fpt",active->proof)&&write("fe054-dry-wet.fpa",wet->checkpoint)&&write("fe054-dry-wet.fpt",wet->proof)&&write("fe054-dry-final.fpa",end->checkpoint)&&write("fe054-dry-final.fpt",end->proof));
   if(natural==3){
    // Repeat the same hazard from the authenticated, already-readmitted
    // hub. Do not manufacture a second dry window or require scheduler
    // fairness: record actual eligibility and actual admissions separately.
    ar=Archive::open(end->checkpoint,end->head);CHECK(ar);
    CHECK(ar->change_causal_environment(*wb,Env::water,hub)&&!df_add_water(q.get(),hub.x,hub.y,hub.z));
    for(int j=0;j<3;++j)CHECK(ar->change_causal_environment(*wb,Env::heat,hub)&&!df_add_heat(q.get(),hub.x,hub.y,hub.z));
    auto again=ar->seal();CHECK(again&&Archive::verify_link(end->checkpoint,end->head,*again));ar=Archive::open(again->checkpoint,again->head);CHECK(ar);
    unsigned dry2=0,admitted2=0;bool rejected=false;
    for(int j=0;j<20;++j){
     auto water=uint32_t(q->tiles[center].water),steam=uint32_t(q->steam[center]);auto prior=ar->hub_epoch(*wb,hub);CHECK(prior&&!df_step_bridge_fluid_trace(q.get(),rows,128,&len));
     Archive::PhaseRedistributionTick g2{*wb,hub,q->s.tick,water,steam,uint32_t(q->tiles[center].water),uint32_t(q->steam[center])};
     for(int k=0;k+1<len;++k)if(rows[k].kind==20&&rows[k].site==center&&rows[k].after_state==1){++admitted2;auto kit=rows[k+1];g2.admission_epoch=*prior;g2.kit=Archive::BridgeKitExpectation{kit.uid,kit.after_worker,kit.before_state,kit.before_destination};}
     if(!rejected&&*prior>=4){auto wrong=g2;wrong.admission_epoch=3;wrong.kit=Archive::BridgeKitExpectation{8,1,0,-1};auto old=ar->tail();CHECK(!ar->apply_connected_intervention({wrong})&&ar->tail()==old);rejected=true;}
     CHECK(ar->apply_connected_intervention({g2})&&ar->exchange().adapter().native_checkpoint(*wb)==std::optional<std::vector<uint8_t>>(snap(q.get())));
     dry2+=!q->tiles[center].water&&!q->steam[center]&&!q->unsafe_heat(center);
    }
    CHECK(rejected&&ar->hub_epoch(*wb,hub)>=4);
    auto last=ar->seal();CHECK(last&&Archive::verify_link(again->checkpoint,again->head,*last));
    CHECK(write("fe056-repeat-wet.fpa",again->checkpoint)&&write("fe056-repeat-wet.fpt",again->proof)&&write("fe056-repeat-final.fpa",last->checkpoint)&&write("fe056-repeat-final.fpt",last->proof));
    std::cout<<"FE-056 repeated native hazard contention PASS original epoch="<<*ar->hub_epoch(*wb,hub)<<" dry ticks="<<dry2<<" admissions="<<admitted2<<std::endl;
   }
   std::cout<<"FE-054 original ledge native readmission PASS site="<<center<<" ticks="<<ticks<<" epoch="<<*epoch+3<<std::endl;return 0;
  }
  using Env=UnifiedProductionSession::Environment;
  CHECK(ar->change_causal_environment(*wb,Env::water,hub));
  for(int j=0;j<3;++j)CHECK(ar->change_causal_environment(*wb,Env::heat,hub));
  auto wet=ar->seal();CHECK(wet&&Archive::verify_link(before->checkpoint,before->head,*wet));ar=Archive::open(wet->checkpoint,wet->head);CHECK(ar);
  auto wm=ar->exchange().adapter().native_checkpoint(*wb);CHECK(wm);World q(df_load(wm->data(),wm->size()),df_destroy);CHECK(q);
  int center=q->index(hub.x,hub.y,hub.z);DFPhaseStats initial{},final{};CHECK(!df_get_phase_stats(q.get(),&initial)&&initial.water&&q->tiles[center].water==1);
  bool dry=false;int ticks=0;unsigned changed=0;
  for(int j=0;j<80&&!dry;++j){
   auto water=uint32_t(q->tiles[center].water),steam=uint32_t(q->steam[center]);
   DFNativeProductionEvent rows[128]{};int len=0;CHECK(!df_step_bridge_fluid_trace(q.get(),rows,128,&len));
   Archive::PhaseRedistributionTick guard{*wb,hub,q->s.tick,water,steam,uint32_t(q->tiles[center].water),uint32_t(q->steam[center])};
   if(guard.before_water!=guard.after_water||guard.before_steam!=guard.after_steam){
    auto old=ar->tail();auto wrong=guard;wrong.after_water=(guard.after_water+1)%8;
    CHECK(!ar->apply_connected_intervention({wrong})&&ar->tail()==old);++changed;
   }
   CHECK(ar->apply_connected_intervention({guard}));
   CHECK(ar->exchange().adapter().native_checkpoint(*wb)==std::optional<std::vector<uint8_t>>(snap(q.get())));
   dry=!q->tiles[center].water&&!q->steam[center]&&!q->unsafe_heat(center);ticks=j+1;
  }
  CHECK(dry&&changed&&!df_get_phase_stats(q.get(),&final)&&final.evaporated>initial.evaporated&&
        final.water_added==initial.water_added&&final.water_removed==initial.water_removed&&
        uint64_t(final.water)+final.steam==uint64_t(initial.water)+initial.steam);
  auto end=ar->seal();CHECK(end&&Archive::verify_link(wet->checkpoint,wet->head,*end));
  auto write=[](const char* f,const std::vector<uint8_t>& b){std::ofstream o(f,std::ios::binary);o.write(reinterpret_cast<const char*>(b.data()),b.size());return bool(o);};
  CHECK(write("fe053-natural-prior.fpa",before->checkpoint)&&write("fe053-natural-base.fpa",wet->checkpoint)&&write("fe053-natural-base.fpt",wet->proof)&&write("fe053-natural-final.fpa",end->checkpoint)&&write("fe053-natural-final.fpt",end->proof));
  std::cout<<"FE-053 native phase redistribution and original ledge dry window PASS ticks="<<ticks<<" admission="<<(q->deliveryTemporaryStage==center)<<std::endl;return 0;
 }
 if(autonomous){
  using Env=UnifiedProductionSession::Environment;
  CHECK(ar->change_causal_environment(*wb,Env::water,hub));
  auto flooded=ar->seal();CHECK(flooded);ar=Archive::open(flooded->checkpoint,flooded->head);CHECK(ar);
  auto im=ar->exchange().adapter().native_checkpoint(*wb);CHECK(im);World ref(df_load(im->data(),im->size()),df_destroy);CHECK(ref);
  bool admitted=false;
  for(int j=0;j<25&&!admitted;++j){
   DFNativeProductionEvent rows[128]{};int len=-1;int rc=df_step_bridge_fluid_trace(ref.get(),rows,128,&len);
   std::cout<<"autonomous tick "<<ref->s.tick<<" water "<<int(ref->tiles[ref->index(hub.x,hub.y,hub.z)].water)<<" delivery "<<ref->deliveryKit<<" stage "<<ref->deliveryTemporaryStage<<" rc "<<rc<<" rows "<<len<<std::endl;
   CHECK(!rc);bool ok=ar->step_bridge_fluid(*wb);std::cout<<"coordinator "<<ok<<std::endl;CHECK(ok&&ar->exchange().adapter().native_checkpoint(*wb)==std::optional<std::vector<uint8_t>>(snap(ref.get())));
   for(int k=0;k<len;++k)if(rows[k].kind==20&&rows[k].after_state){std::cout<<"hub admission site "<<rows[k].site<<" phase "<<rows[k].recipe<<std::endl;if(ref->deliveryTemporaryStage==rows[k].site)admitted=true;}
  }
  CHECK(admitted&&ref->deliveryTemporaryStage>=0);
  int stageSite=ref->deliveryTemporaryStage;auto pos=ref->pos(stageSite);TilePosition activeHub{pos[0],pos[1],pos[2]};
  auto activeEpoch=ar->hub_epoch(*wb,activeHub);CHECK(activeEpoch);
  CHECK(ar->change_causal_environment(*wb,Env::water,activeHub)&&!df_add_water(ref.get(),pos[0],pos[1],pos[2]));
  CHECK(ref->deliveryTemporaryStage==stageSite&&ar->exchange().adapter().native_checkpoint(*wb)==std::optional<std::vector<uint8_t>>(snap(ref.get())));
  auto active=ar->seal();CHECK(active&&Archive::verify_link(flooded->checkpoint,flooded->head,*active));ar=Archive::open(active->checkpoint,active->head);CHECK(ar);
  DFNativeProductionEvent rows[128]{};int len=77;auto image=snap(ref.get());
  CHECK(df_step_bridge_fluid_trace(ref.get(),nullptr,0,&len)==-2&&len==77&&snap(ref.get())==image);
  CHECK(!df_step_bridge_fluid_trace(ref.get(),rows,128,&len));
  int release=-1,retire=-1;for(int k=0;k<len;++k){auto r=rows[k];std::cout<<"fluid row "<<r.kind<<" phase/recipe "<<r.recipe<<" site "<<r.site<<" "<<r.before_state<<"->"<<r.after_state<<std::endl;if(r.kind==12&&r.before_state==1&&!r.after_state)release=k;if(r.kind==20&&r.site==stageSite&&!r.after_state)retire=k;}
  CHECK(release>=0&&retire>release&&rows[retire].recipe==4);
  auto expect=[&](WorldId w,int recipe,const std::vector<uint64_t>& ids){auto im=ar->exchange().adapter().native_checkpoint(w);World r(df_load(im->data(),im->size()),df_destroy);return Archive::RecipeTick{w,r->s.tick+1,{{recipe,ids}}};};
  if(integrated){
   if(integrated==2){
    auto batch=fe055_fixture::actions(*ar);CHECK(batch&&batch->size()==9);auto actions=*batch;
    auto m=std::get<Archive::MultiInputTick>(actions[2]);
    auto obs=ar->rescue_observation(*rescue,1);CHECK(obs&&obs->event.after_state==1);
    auto old=ar->tail();auto wrong=actions;auto stale=std::get<Archive::ReservationRelease>(wrong[6]);++stale.epoch;wrong[6]=stale;
    CHECK(!ar->apply_connected_intervention(wrong)&&ar->tail()==old);
    wrong=actions;auto bad=m;std::swap(bad.transitions[0],bad.transitions[1]);wrong[2]=bad;
    CHECK(!ar->apply_connected_intervention(wrong)&&ar->tail()==old);
    auto endOld=ar->records().size();CHECK(ar->apply_connected_intervention(actions)&&ar->records().size()==endOld+9);
    CHECK(ar->rescue_observation(*rescue,1)->epoch==obs->epoch+1&&ar->rescue_observation(*rescue,1)->event.after_state==0&&ar->reconcile()->transit_basalt_units==0&&ar->exchange().item(9));
    auto cn=fe052_fixture::native(*ar,*contender);CHECK(cn);DFItem items[16]{};int num=df_copy_items(cn.get(),items,16);CHECK(num>=4&&items[1].state==1&&items[2].state==13);
    auto end=ar->seal();CHECK(end&&Archive::verify_link(active->checkpoint,active->head,*end));
    auto write=[](const char* f,const std::vector<uint8_t>& b){std::ofstream o(f,std::ios::binary);o.write(reinterpret_cast<const char*>(b.data()),b.size());return bool(o);};
    CHECK(write("fe055-integrated-base.fpa",flooded->checkpoint)&&write("fe055-integrated-active.fpa",active->checkpoint)&&write("fe055-integrated-active.fpt",active->proof)&&write("fe055-integrated-final.fpa",end->checkpoint)&&write("fe055-integrated-final.fpt",end->proof));
    ar=Archive::open(end->checkpoint,end->head);CHECK(ar);
    // Guard exact causal release of the winning native smelt inputs,
    // then follow the same coal identity through competing forge completion.
    auto cp=ar->exchange().adapter().native_checkpoint(*contender);CHECK(cp);World prod(df_load(cp->data(),cp->size()),df_destroy);CHECK(prod);
    DFNativeProductionEvent events[128]{};int count=0;
    CHECK(!df_environment_causal_trace(prod.get(),5,10,5,4,events,128,&count));
    Archive::MultiInputRelease hazard{{*contender,Env::magma,{10,5,4}},prod->s.tick,{3,4,5,6},{}};
    for(int k=0;k<count;++k){auto e=events[k];if(e.kind==12&&e.uid>=1&&e.uid<=4)hazard.transitions.push_back({uint64_t(e.uid+2),{e.site,e.before_state,e.after_state,e.before_worker,e.after_worker,e.before_destination,e.after_destination}});}
    CHECK(hazard.transitions.size()>=2);auto beforeHazard=ar->tail();auto wrongHazard=hazard;++wrongHazard.transitions.front().transition.site;
    CHECK(!ar->apply_connected_intervention({wrongHazard})&&ar->tail()==beforeHazard);
    CHECK(ar->apply_connected_intervention({hazard})&&ar->exchange().adapter().native_checkpoint(*contender)==std::optional<std::vector<uint8_t>>(snap(prod.get())));
    bool forge=false,stoneProduct=false;unsigned ticks=0;
    for(int t=0;t<220&&!forge;++t){
     CHECK(!df_step_hub_mutation_trace(prod.get(),events,128,&count));
     Archive::MultiInputTick tick{*contender,prod->s.tick,{},{},{}};
     for(uint64_t id=3;id<=6;++id)if(!ar->exchange().item(id)->retired)tick.tracked.push_back(id);
     for(int k=0;k<count;++k){auto e=events[k];if(e.kind==12&&e.uid>=1&&e.uid<=4&&std::find(tick.tracked.begin(),tick.tracked.end(),uint64_t(e.uid+2))!=tick.tracked.end())tick.transitions.push_back({uint64_t(e.uid+2),{e.site,e.before_state,e.after_state,e.before_worker,e.after_worker,e.before_destination,e.after_destination}});
      if(e.kind==6&&e.recipe==3){tick.completions.push_back({3,{3},7});stoneProduct=true;}if(e.kind==6&&e.recipe==5){tick.completions.push_back({5,{5,6},0});forge=true;}}
     CHECK(ar->apply_connected_intervention({tick})&&ar->exchange().adapter().native_checkpoint(*contender)==std::optional<std::vector<uint8_t>>(snap(prod.get())));++ticks;
    }
    CHECK(forge&&stoneProduct&&ar->exchange().item(5)->retired&&ar->exchange().item(6)->retired&&!ar->exchange().item(4)->retired);
    auto product=ar->seal();CHECK(product&&Archive::verify_link(end->checkpoint,end->head,*product)&&write("fe056-product.fpa",product->checkpoint)&&write("fe056-product.fpt",product->proof));
    std::cout<<"FE-056 integrated hazard to forge lineage PASS ticks="<<ticks<<std::endl;
    std::cout<<"FE-055 integrated eight-world nine-command authority PASS"<<std::endl;return 0;
   }
   auto actions=fe052_fixture::actions(*ar);CHECK(actions&&actions->size()==9);
   auto old=ar->tail();auto wrong=*actions;auto stale=std::get<Archive::ReservationRelease>(wrong[6]);++stale.epoch;wrong[6]=stale;
   CHECK(!ar->apply_connected_intervention(wrong)&&ar->tail()==old);
   wrong=*actions;auto bad=std::get<Archive::HarvestTick>(wrong[0]);++bad.harvests[1].site;wrong[0]=bad;
   CHECK(!ar->apply_connected_intervention(wrong)&&ar->tail()==old);
   wrong=*actions;auto bridge=std::get<Archive::BridgeHubTick>(wrong[1]);++bridge.epoch;wrong[1]=bridge;
   CHECK(!ar->apply_connected_intervention(wrong)&&ar->tail()==old);
   auto native=fe052_fixture::native(*ar,*geology);CHECK(native);DFNativeProductionEvent harvest[128]{};int count=0;
   CHECK(!df_step_hub_mutation_trace(native.get(),harvest,128,&count));
   CHECK(ar->apply_connected_intervention(*actions)&&ar->records().size()==9&&ar->hub_epoch(*wb,activeHub)==*activeEpoch+1&&ar->reconcile()->transit_basalt_units==0);
   CHECK(ar->exchange().adapter().native_checkpoint(*geology)==std::optional<std::vector<uint8_t>>(snap(native.get()))&&ar->exchange().item(6)&&!ar->exchange().item(6)->retired);
   CHECK(ar->access_observation(*access,1)->event.after_state==0&&ar->access_observation(*corridor,1)->event.after_state==0&&ar->access_path_observation(*corridor,1)->empty()&&ar->nutrition_observation(*food,1)->event.after_state!=9);
   auto end=ar->seal();CHECK(end&&Archive::verify_link(active->checkpoint,active->head,*end));
   auto write=[](const char* f,const std::vector<uint8_t>& b){std::ofstream o(f,std::ios::binary);o.write(reinterpret_cast<const char*>(b.data()),b.size());return bool(o);};
   CHECK(write("fe052-connected-base.fpa",flooded->checkpoint)&&write("fe052-connected-active.fpa",active->checkpoint)&&write("fe052-connected-active.fpt",active->proof)&&write("fe052-connected-active.tail",Archive::open(active->checkpoint,active->head)->tail())&&write("fe052-connected-final.fpa",end->checkpoint)&&write("fe052-connected-final.fpt",end->proof));
   // The exact newly harvested identity must later be consumed by its own native recipe.
   ar=Archive::open(end->checkpoint,end->head);CHECK(ar);
   bool finished=false;
   for(int j=0;j<100&&!finished;++j){
    CHECK(!df_step_hub_mutation_trace(native.get(),harvest,128,&count));
    for(int k=0;k<count;++k)if(harvest[k].kind==6&&harvest[k].recipe==3)finished=true;
    DFStats stats{};CHECK(!df_get_stats(native.get(),&stats));
    if(finished)CHECK(ar->apply_connected_intervention({Archive::RecipeTick{*geology,stats.tick,{{3,{6},7}}}}));
    else CHECK(ar->step_ordered_topology(*geology));
    CHECK(ar->exchange().adapter().native_checkpoint(*geology)==std::optional<std::vector<uint8_t>>(snap(native.get())));
   }
   CHECK(finished&&ar->exchange().item(6)->retired);
   auto product=ar->seal();CHECK(product&&Archive::verify_link(end->checkpoint,end->head,*product)&&write("fe052-connected-product.fpa",product->checkpoint)&&write("fe052-connected-product.fpt",product->proof));
   std::cout<<"FE-052 integrated harvest, bridge, multi-recipe and access reservation release PASS"<<std::endl;return 0;
  }
  if(readmission){
   auto old=ar->tail();CHECK(!ar->apply_connected_intervention({Archive::BridgeHubTick{*wb,activeHub,*activeEpoch+1,false,4}})&&ar->tail()==old);
   CHECK(ar->apply_connected_intervention({Archive::BridgeHubTick{*wb,activeHub,*activeEpoch,false,4}})&&ar->exchange().adapter().native_checkpoint(*wb)==std::optional<std::vector<uint8_t>>(snap(ref.get())));
   CHECK(ar->change_causal_environment(*wb,Env::drain,activeHub)&&!df_drain_water(ref.get(),pos[0],pos[1],pos[2]));
   bool recovered=false;
   for(int j=0;j<25&&!recovered;++j){
    CHECK(!df_step_bridge_fluid_trace(ref.get(),rows,128,&len));
    for(int k=0;k<len;++k)if(rows[k].kind==20&&rows[k].site==stageSite&&rows[k].after_state==1&&rows[k].recipe==8)recovered=true;
    if(recovered){auto epoch=ar->hub_epoch(*wb,activeHub);CHECK(epoch&&ar->apply_connected_intervention({Archive::BridgeHubTick{*wb,activeHub,*epoch,true,8}}));}
    else CHECK(ar->step_bridge_fluid(*wb));
    std::cout<<"FE-051 ledge tick="<<ref->s.tick<<" stage="<<ref->deliveryTemporaryStage<<" expected="<<stageSite<<" recovered="<<recovered<<std::endl;
    CHECK(ar->exchange().adapter().native_checkpoint(*wb)==std::optional<std::vector<uint8_t>>(snap(ref.get())));
   }
   CHECK(recovered&&ar->hub_epoch(*wb,activeHub)==*activeEpoch+2&&ar->reconcile()->transit_basalt_units==5);
   auto end=ar->seal();CHECK(end&&Archive::verify_link(active->checkpoint,active->head,*end));
   auto write=[](const char* f,const std::vector<uint8_t>& b){std::ofstream o(f,std::ios::binary);o.write(reinterpret_cast<const char*>(b.data()),b.size());return bool(o);};
   CHECK(write("fe051-readmission-base.fpa",active->checkpoint)&&write("fe051-readmission-final.fpa",end->checkpoint)&&write("fe051-readmission-final.fpt",end->proof));
   std::cout<<"FE-051 guarded same-ledge retirement and autonomous readmission PASS"<<std::endl;return 0;
  }
  auto a=expect(*stone,3,stoneIds),b=expect(*smelt,4,smeltIds);
  auto accessObs=ar->access_observation(*access,1);auto meal=ar->nutrition_observation(*food,1);CHECK(accessObs&&meal);
  auto hazard=[&](WorldId w,int worker){auto im=ar->exchange().adapter().native_checkpoint(w);World r(df_load(im->data(),im->size()),df_destroy);auto d=r->dwarves.at(worker-1);return Archive::EnvironmentalEdit{w,Env::magma,{d.x,d.y,d.z}};};
  std::vector<Archive::ConnectedAction> actions{Archive::BridgeFluidTick{*wb},a,b,hazard(*food,meal->event.after_worker),hazard(*access,accessObs->event.after_worker),Archive::Settlement{{179,1},TransferStage::arrived},Archive::Settlement{{179,2},TransferStage::cancelled}};
  auto old=ar->tail();auto wrong=actions;auto bad=b;bad.completions[0].inputs[0]=stoneIds[0];wrong[2]=bad;
  CHECK(!ar->apply_connected_intervention(wrong)&&ar->tail()==old);
  CHECK(ar->apply_connected_intervention(actions)&&ar->hub_epoch(*wb,activeHub)==*activeEpoch+1&&ar->reconcile()->transit_basalt_units==0);
  const auto& records=ar->records();CHECK(records.size()==actions.size()&&records[0].op==48&&records[1].variable.size()==1&&records[2].variable.size()==1);
  CHECK(records[1].variable[0].material==3&&records[2].variable[0].material==6);
  auto end=ar->seal();CHECK(end&&Archive::verify_link(active->checkpoint,active->head,*end));
  auto write=[](const char* file,const std::vector<uint8_t>& bytes){std::ofstream f(file,std::ios::binary);f.write(reinterpret_cast<const char*>(bytes.data()),bytes.size());return bool(f);};
  CHECK(write("fe049-autonomous-base.fpa",flooded->checkpoint)&&write("fe049-autonomous-active.fpa",active->checkpoint)&&write("fe049-autonomous-active.fpt",active->proof)&&write("fe049-autonomous-active.tail",Archive::open(active->checkpoint,active->head)->tail())&&write("fe049-autonomous-final.fpa",end->checkpoint)&&write("fe049-autonomous-final.fpt",end->proof));
  std::cout<<"FE-049 autonomous bridge and guarded multi-recipe connected settlement PASS"<<std::endl;return 0;
 }
 if(fluid){
  using Env=UnifiedProductionSession::Environment;
  auto write=[](const char* file,const std::vector<uint8_t>& bytes){std::ofstream f(file,std::ios::binary);f.write(reinterpret_cast<const char*>(bytes.data()),bytes.size());return bool(f);};
  CHECK(write("fe048-bridge-genesis.fpa",g->checkpoint)&&write("fe048-bridge-genesis.fep",g->proof));
  std::cout<<"fluid worker "<<worker<<" at "<<at.x<<","<<at.y<<","<<at.z<<" hub "<<hub.x<<","<<hub.y<<","<<hub.z<<" destination "<<dest.x<<","<<dest.y<<","<<dest.z<<std::endl;
  for(auto pair:{std::make_pair(Env::water,Env::drain),std::make_pair(Env::magma,Env::drain_magma)}){
   auto trial=Archive::open(before->checkpoint,before->head);CHECK(trial&&trial->change_causal_environment(*wb,pair.first,hub));
   if(pair.first==Env::magma){auto hot=trial->tail();CHECK(!trial->bridge_fluid_admission(*wb,pair.second,worker,hub)&&trial->tail()==hot);CHECK(trial->change_causal_environment(*wb,Env::cool,hub));}
   auto flooded=trial->seal();CHECK(flooded);trial=Archive::open(flooded->checkpoint,flooded->head);CHECK(trial);
   auto image=trial->exchange().adapter().native_checkpoint(*wb);CHECK(image);World reference(df_load(image->data(),image->size()),df_destroy);CHECK(reference);
   DFNativeProductionEvent rows[128]{};int written=77;auto old=trial->tail();CHECK(!trial->bridge_fluid_admission(*wb,pair.second,worker,at)&&trial->tail()==old);
   CHECK(df_bridge_fluid_admission_trace(reference.get(),int(pair.second),worker,hub.x,hub.y,hub.z,nullptr,0,&written)==-2&&written==77&&snap(reference.get())==*image);
   int rc=df_bridge_fluid_admission_trace(reference.get(),int(pair.second),worker,hub.x,hub.y,hub.z,rows,128,&written);
   std::cout<<"fluid admission "<<int(pair.second)<<" rc "<<rc<<" rows "<<written<<std::endl;CHECK(!rc&&written==2&&rows[0].kind==20&&rows[1].kind==12);
   auto wrong=trial->tail();CHECK(!trial->apply_connected_intervention({Archive::BridgeAdmission{*wb,pair.second,worker,hub},Archive::HubEdit{*wb,false,hub,*epoch}})&&trial->tail()==wrong);
#ifdef FE019_BASALT_FAULT_SWEEP
   auto allocStart=fault::calls;
#endif
   CHECK(trial->bridge_fluid_admission(*wb,pair.second,worker,hub));
#ifdef FE019_BASALT_FAULT_SWEEP
   auto points=fault::calls-allocStart;auto exact=trial->tail();size_t rejects=0,recovered=0;CHECK(points);
   for(size_t j:{size_t(0),points/2,points-1}){auto probe=Archive::open(flooded->checkpoint,flooded->head);CHECK(probe);auto old=probe->tail();fault::fired=false;fault::countdown=j;bool ok=probe->bridge_fluid_admission(*wb,pair.second,worker,hub);fault::countdown=SIZE_MAX;CHECK(fault::fired);if(!ok){++rejects;CHECK(probe->tail()==old&&probe->bridge_fluid_admission(*wb,pair.second,worker,hub));}else ++recovered;CHECK(probe->tail()==exact);}
   std::cout<<"fluid admission allocation points="<<points<<" rejected="<<rejects<<" recovered="<<recovered<<std::endl;
#endif
   CHECK(trial->hub_epoch(*wb,hub)==*epoch+1&&trial->exchange().adapter().native_checkpoint(*wb)==std::optional<std::vector<uint8_t>>(snap(reference.get())));
   CHECK(trial->reconcile()->transit_basalt_units==5);auto& receipt=trial->records().back().trace;CHECK(receipt.size()>=2&&!std::memcmp(receipt.data(),rows,2*sizeof(rows[0])));
   auto active=trial->seal();CHECK(active&&Archive::verify_link(flooded->checkpoint,flooded->head,*active));trial=Archive::open(active->checkpoint,active->head);CHECK(trial);
   auto oldNative=trial->exchange().adapter().native_checkpoint(*wb);CHECK(oldNative);World interrupt(df_load(oldNative->data(),oldNative->size()),df_destroy);CHECK(interrupt);
   written=0;CHECK(!df_environment_causal_trace(interrupt.get(),int(Env::magma),at.x,at.y,at.z,rows,128,&written));
   int release=-1,retire=-1;for(int j=0;j<written;++j){if(rows[j].kind==12&&rows[j].before_state==1&&!rows[j].after_state)release=j;if(rows[j].kind==20&&!rows[j].after_state)retire=j;}CHECK(release>=0&&retire>release);
   auto ae=trial->access_observation(*access,1);auto me=trial->nutrition_observation(*food,1);CHECK(ae&&ae->event.after_state==1&&me&&me->event.after_state==9);
   auto actionFor=[&](WorldId w,int worker)->std::optional<Archive::EnvironmentalEdit>{auto im=trial->exchange().adapter().native_checkpoint(w);if(!im)return {};World ref(df_load(im->data(),im->size()),df_destroy);if(!ref||worker<1||size_t(worker)>ref->dwarves.size())return {};auto d=ref->dwarves.at(worker-1);return Archive::EnvironmentalEdit{w,Env::magma,{d.x,d.y,d.z}};};
   auto mealEdit=actionFor(*food,me->event.after_worker),accessEdit=actionFor(*access,ae->event.after_worker);CHECK(mealEdit&&accessEdit);
   std::vector<Archive::ConnectedAction> actions{Archive::EnvironmentalEdit{*wb,Env::magma,at},*mealEdit,*accessEdit,Archive::Settlement{{179,1},TransferStage::arrived},Archive::Settlement{{179,2},TransferStage::cancelled}};
   auto saved=trial->tail();auto late=actions;late.push_back(Archive::BridgeCycle{*wb,worker,at});CHECK(!trial->apply_connected_intervention(late)&&trial->tail()==saved);
   CHECK(trial->apply_connected_intervention(actions)&&trial->hub_epoch(*wb,hub)==*epoch+2&&trial->reconcile()->transit_basalt_units==0);
   auto finalA=trial->access_observation(*access,1);auto finalM=trial->nutrition_observation(*food,1);CHECK(finalA&&finalA->epoch==ae->epoch+1&&!finalA->event.after_state&&finalM&&finalM->epoch==me->epoch+1&&finalM->event.after_state!=9);
   auto end=trial->seal();CHECK(end&&Archive::verify_link(active->checkpoint,active->head,*end));
   auto prefix=pair.first==Env::water?std::string("fe048-water"):std::string("fe048-magma");
   CHECK(write((prefix+"-base.fpa").c_str(),flooded->checkpoint)&&write((prefix+"-active.fpa").c_str(),active->checkpoint)&&write((prefix+"-active.fpt").c_str(),active->proof)&&write((prefix+"-final.fpa").c_str(),end->checkpoint)&&write((prefix+"-final.fpt").c_str(),end->proof));
  }
  std::cout<<"FE-048 water/magma bridge admission, retirement and connected arrival PASS"<<std::endl;return 0;
 }
 World shortBuffer(df_load(img->data(),img->size()),df_destroy);int unchanged=77;CHECK(shortBuffer&&df_bridge_environment_cycle_trace(shortBuffer.get(),worker,at.x,at.y,at.z,nullptr,0,&unchanged)==-2&&unchanged==77&&snap(shortBuffer.get())==*img);
 auto tail=ar->tail();CHECK(!ar->bridge_environment_cycle(*wb,worker,{-1,0,0})&&ar->tail()==tail);
 CHECK(df_bridge_environment_cycle_trace(shortBuffer.get(),worker,at.x+16,at.y-1,at.z,expected,128,&unchanged)!=0&&unchanged==77&&snap(shortBuffer.get())==*img);
#ifdef FE019_BASALT_FAULT_SWEEP
 auto start=fault::calls;
#endif
 CHECK(ar->bridge_environment_cycle(*wb,worker,at));
#ifdef FE019_BASALT_FAULT_SWEEP
 auto points=fault::calls-start;auto exact=ar->tail();size_t rejected=0,recovered=0;CHECK(points>0);
 for(size_t j:{size_t(0),points/2,points-1}){auto probe=Archive::open(before->checkpoint,before->head);CHECK(probe);auto old=probe->tail();fault::fired=false;fault::countdown=j;bool ok=probe->bridge_environment_cycle(*wb,worker,at);fault::countdown=SIZE_MAX;CHECK(fault::fired);if(!ok){++rejected;CHECK(probe->tail()==old&&probe->bridge_environment_cycle(*wb,worker,at));}else ++recovered;CHECK(probe->tail()==exact);}
 std::cout<<"bridge allocation points="<<points<<" rejected="<<rejected<<" recovered="<<recovered<<std::endl;
#endif
 CHECK(ar->records().back().op==46&&ar->hub_epoch(*wb,hub)==*epoch+2&&ar->exchange().adapter().native_checkpoint(*wb)==std::optional<std::vector<uint8_t>>(expectedImage)&&ar->reconcile()->transit_basalt_units==3);
 auto& trace=ar->records().back().trace;CHECK(trace.size()>=4);for(int k=0;k<4;++k)CHECK(!std::memcmp(&trace[k],&expected[k],sizeof(expected[k])));
 CHECK(ar->settle({179,1},TransferStage::arrived)&&ar->reconcile()->transit_basalt_units==0);
 auto end=ar->seal();CHECK(end&&Archive::verify_link(before->checkpoint,before->head,*end));auto cold=Archive::open(end->checkpoint,end->head);CHECK(cold&&cold->hub_epoch(*wb,hub)==*epoch+2&&cold->exchange().receipt(1)->basalt_units==3);
 auto settled=cold->exchange().adapter().native_checkpoint(*wb);CHECK(settled&&bridge_custody_envelope(*settled)&&coupled_profile_version(*settled)==179);PhysicalExchange unauth(180,42);CHECK(!unauth.import_new(*settled));
 auto write=[](const char* path,const std::vector<uint8_t>& data){std::ofstream f(path,std::ios::binary);f.write(reinterpret_cast<const char*>(data.data()),data.size());return bool(f);};
 CHECK(write("fe047-bridge-base.fpa",before->checkpoint)&&write("fe047-bridge-final.fpa",end->checkpoint)&&write("fe047-bridge-final.fpt",end->proof));
 std::cout<<"FE-047 certified native bridge, intra-command hub/kit cycle and connected escrow arrival PASS"<<std::endl;return 0;
}
static int item_ephemeral_profiles(){
 if(item_native_readmission(true))return 1;
 return item_ephemeral_access(true,true,true,true);
}
static int item_connected_custody(bool marked=false){
 using namespace fortress::coordinator;using Archive=ArchivedProductionSession;
 DFConfig cfg{16,16,8,1,42};World src(df_create(&cfg),df_destroy),dst(df_create(&cfg),df_destroy);CHECK(src&&dst&&item_modes(src.get())&&item_modes(dst.get()));
 auto a=src.get(),b=dst.get();for(auto n:{a,b}){CHECK(!df_enable_basalt_recovery(n)&&!df_enable_basalt_logistics(n)&&!df_enable_basalt_provenance(n)&&!df_designate_structural_workshop(n,4,9,5,4));stage(n,0,3,3,4);n->structural_index();}
 a->create_loose(1,a->index(10,10,4),120,3);a->create_loose(1,a->index(11,10,4),80,2);a->magmaAdded+=5;a->magmaRemoved+=5;a->basaltHarvested+=5;
 CHECK(checkpoint(a)&&checkpoint(b));PhysicalExchange ex(175,42);auto wa=ex.import_new(snap(a)),wb=ex.import_new(snap(b));CHECK(wa&&wb&&ex.enroll(*wa,1)==1&&ex.enroll(*wa,2)==2);auto wc=marked?ex.import_new(snap(b)):std::optional<WorldId>{};auto wd=marked?ex.import_new(snap(a)):std::optional<WorldId>{};if(marked)CHECK(wc&&wd&&ex.enroll(*wd,1)==3);
 auto p=ProductionExchange::migrate(ex.snapshot());CHECK(p);auto ps=ProductionSession::migrate(p->snapshot());CHECK(ps);auto us=UnifiedProductionSession::migrate(ps->snapshot());CHECK(us);auto g=Archive::genesis(us->snapshot());CHECK(g);auto ar=Archive::open(g->checkpoint,g->head);CHECK(ar);
 CHECK(ar->certify_geological_frontier(*wa));
 CHECK(ar->certify_geological_frontier(*wb));
 CHECK(ar->promote_hub_topology(*wa));
 CHECK(ar->promote_hub_topology(*wb));
 if(marked){
  CHECK(ar->promote_connected_authority(*wa)&&ar->promote_connected_authority(*wb)&&ar->has_connected_authority(*wa)&&ar->has_connected_authority(*wb));
  auto before=ar->tail();CHECK(!ar->depart({{175,1},1,*wa,*wc,{8,8,4}})&&!ar->promote_connected_authority(*wa)&&!ar->promote_connected_authority(*wc)&&ar->tail()==before);
 }

 auto ready=ar->seal();CHECK(ready&&Archive::verify_link(g->checkpoint,g->head,*ready));ar=Archive::open(ready->checkpoint,ready->head);CHECK(ar);
 CHECK(ar->edit_affected_hub(*wb,true,{8,8,4})&&ar->depart({{175,1},1,*wa,*wb,{8,8,4}})&&ar->records().back().op==36);
 auto before=ar->tail();CHECK(!ar->settle({175,1},TransferStage::arrived)&&ar->tail()==before);
 CHECK(ar->depart({{175,2},2,*wa,*wb,{9,8,4}})&&ar->reconcile()->transit_basalt_units==5);
 if(marked){
  CHECK(ar->depart({{175,3},3,*wd,*wc,{9,8,4}})&&ar->records().back().op==3);
  CHECK(ar->certify_geological_frontier(*wd)&&ar->promote_hub_topology(*wd));
  auto tail=ar->tail();CHECK(!ar->promote_connected_authority(*wd)&&ar->tail()==tail); // would strand mixed escrow
 }
 auto mid=ar->seal();CHECK(mid&&Archive::verify_link(ready->checkpoint,ready->head,*mid));
 if(marked){auto forged=*mid;size_t pos=8;auto base=detail::get(forged.proof,pos,4);pos+=4;auto commands=detail::get(forged.proof,pos,4);pos+=size_t(base);bool found=false;
  for(size_t j=0;j<commands;++j){auto at=pos;auto op=detail::get(forged.proof,pos,4);if(op==36){detail::put(forged.proof,at,3,4);found=true;break;}pos+=44;auto units=detail::get(forged.proof,pos,4);pos+=size_t(units)*32;auto size=detail::get(forged.proof,pos,4);pos+=size;}
  CHECK(found);pos=forged.proof.size()-4;detail::put(forged.proof,pos,persistence_detail::crc32(forged.proof,pos),4);auto hash=archive_sha256(forged.proof);std::copy(hash.begin(),hash.end(),forged.checkpoint.begin()+64);pos=forged.checkpoint.size()-4;detail::put(forged.checkpoint,pos,persistence_detail::crc32(forged.checkpoint,pos),4);forged.head=archive_sha256(forged.checkpoint);CHECK(!Archive::verify_link(ready->checkpoint,ready->head,forged));}
 ar=Archive::open(mid->checkpoint,mid->head);CHECK(ar);
 CHECK(ar->edit_affected_hub(*wb,false,{8,8,4})&&ar->settle({175,1},TransferStage::arrived)&&ar->records().back().op==37);
 CHECK(ar->settle({175,2},TransferStage::cancelled)&&ar->records().back().op==38);
 if(marked){CHECK(ar->settle({175,3},TransferStage::arrived)&&ar->records().back().op==4&&ar->exchange().item(3)->owner.value==wc->value);CHECK(ar->promote_connected_authority(*wd));}

 CHECK(ar->exchange().receipt(1)->basalt_units==3&&ar->exchange().receipt(2)->basalt_units==2&&ar->exchange().item(1)->owner.value==wb->value&&ar->exchange().item(2)->owner.value==wa->value&&ar->reconcile()->transit_basalt_units==0);
 auto end=ar->seal();CHECK(end&&Archive::verify_link(mid->checkpoint,mid->head,*end));ar=Archive::open(end->checkpoint,end->head);CHECK(ar&&ar->has_topology_authority(*wa)&&ar->has_topology_authority(*wb));if(marked)CHECK(ar->has_connected_authority(*wa)&&ar->has_connected_authority(*wb));
 auto write=[](const char* path,const std::vector<uint8_t>& data){std::ofstream f(path,std::ios::binary);f.write(reinterpret_cast<const char*>(data.data()),data.size());return bool(f);};
 if(marked){CHECK(write("fe042-custody-genesis.fpa",g->checkpoint)&&write("fe042-custody-genesis.fep",g->proof)&&write("fe042-custody-next.fpa",ready->checkpoint)&&write("fe042-custody-next.fpt",ready->proof)&&write("fe042-custody-final.fpa",mid->checkpoint)&&write("fe042-custody-final.fpt",mid->proof)&&write("fe042-custody-export.fpa",end->checkpoint)&&write("fe042-custody-export.fpt",end->proof));return 0;}
 CHECK(write("fe041-custody-genesis.fpa",g->checkpoint)&&write("fe041-custody-genesis.fep",g->proof)&&write("fe041-custody-next.fpa",ready->checkpoint)&&write("fe041-custody-next.fpt",ready->proof)&&write("fe041-custody-final.fpa",mid->checkpoint)&&write("fe041-custody-final.fpt",mid->proof)&&write("fe041-custody-export.fpa",end->checkpoint)&&write("fe041-custody-export.fpt",end->proof));
 std::cout<<"FE-041 connected departure, guarded arrival, cancellation and sealed mass conservation PASS"<<std::endl;return 0;
}
static int item_mutation_merge(){
 using namespace fortress::coordinator;using Archive=ArchivedProductionSession;
 DFConfig cfg{16,16,8,1,42};World w(df_create(&cfg),df_destroy);CHECK(w&&item_modes(w.get()));auto n=w.get();
 CHECK(!df_enable_basalt_recovery(n)&&!df_enable_basalt_logistics(n)&&!df_enable_basalt_provenance(n)&&!df_designate_structural_workshop(n,4,9,5,4));
 stage(n,0,5,5,4);n->structural_index();int tile=n->index(5,5,4);
 n->create_loose(1,tile,120,3);n->create_loose(1,tile,80,2);n->magmaAdded+=5;n->magmaRemoved+=5;n->basaltHarvested+=5;CHECK(checkpoint(n));
 PhysicalExchange ex(174,42);auto id=ex.import_new(snap(n));CHECK(id&&ex.enroll(*id,1)==1&&ex.enroll(*id,2)==2);auto p=ProductionExchange::migrate(ex.snapshot());CHECK(p);auto ps=ProductionSession::migrate(p->snapshot());CHECK(ps);auto us=UnifiedProductionSession::migrate(ps->snapshot());CHECK(us);auto g=Archive::genesis(us->snapshot());CHECK(g);auto ar=Archive::open(g->checkpoint,g->head);CHECK(ar&&ar->certify_geological_frontier(*id)&&ar->promote_hub_topology(*id));
 CHECK(ar->edit_combined_hub(*id,true,{5,5,4})&&ar->promote_hub_mutation(*id));
 CHECK(std::any_of(ar->records().back().trace.begin(),ar->records().back().trace.end(),[](auto r){return r.kind==9;}));
 CHECK(ar->exchange().item(2)->retired&&!ar->exchange().item(1)->retired);
 auto cp=ar->exchange().adapter().native_checkpoint(*id);CHECK(cp);World native(df_load(cp->data(),cp->size()),df_destroy);uint32_t mass=0;CHECK(native&&!df_get_basalt_units(native.get(),1,&mass)&&mass==5);
 CHECK(ar->edit_combined_hub(*id,false,{5,5,4}));auto next=ar->seal();CHECK(next&&Archive::verify_link(g->checkpoint,g->head,*next));
 auto write=[](const char* path,const std::vector<uint8_t>& data){std::ofstream f(path,std::ios::binary);f.write(reinterpret_cast<const char*>(data.data()),data.size());return bool(f);};
 CHECK(write("fe040-merge-genesis.fpa",g->checkpoint)&&write("fe040-merge-genesis.fep",g->proof)&&write("fe040-merge-next.fpa",next->checkpoint)&&write("fe040-merge-next.fpt",next->proof));
 std::cout<<"FE-040 combined local geological merge 3+2=5, retired donor, quiet removal PASS"<<std::endl;return 0;
}

// Both imported identities participate in a native consolidation; the
// grown receiver must export at its certified new mass and the donor retire.
static int item_bidirectional_geology(size_t shard=0,size_t shards=64){
 using namespace fortress::coordinator;using Archive=ArchivedProductionSession;
 DFConfig cfg{16,16,8,1,42};World src(df_create(&cfg),df_destroy),dst(df_create(&cfg),df_destroy);CHECK(src&&dst&&item_modes(src.get())&&item_modes(dst.get()));
 auto a=src.get(),b=dst.get();for(auto n:{a,b})CHECK(!df_enable_basalt_recovery(n)&&!df_enable_basalt_logistics(n)&&!df_enable_basalt_provenance(n)&&!df_designate_structural_workshop(n,4,9,5,4));
 stage(a,0,2,2,4);stage(b,0,5,5,4);a->structural_index();b->structural_index();
 a->create_loose(1,a->index(10,10,4),120,3);a->create_loose(1,a->index(11,10,4),80,2);a->magmaAdded+=5;a->magmaRemoved+=5;a->basaltHarvested+=5;
 CHECK(checkpoint(a)&&checkpoint(b));PhysicalExchange ex(160,42);auto wa=ex.import_new(snap(a)),wb=ex.import_new(snap(b));CHECK(wa&&wb&&ex.enroll(*wa,1)==1&&ex.enroll(*wa,2)==2);
 auto p=ProductionExchange::migrate(ex.snapshot());CHECK(p);auto ps=ProductionSession::migrate(p->snapshot());CHECK(ps);auto us=UnifiedProductionSession::migrate(ps->snapshot());CHECK(us);auto g=Archive::genesis(us->snapshot());CHECK(g);auto ar=Archive::open(g->checkpoint,g->head);CHECK(ar);
 for(uint64_t j=1;j<=2;++j)CHECK(ar->depart({{160,j},j,*wa,*wb,{5,5,4}})&&ar->settle({160,j},TransferStage::arrived));
 auto before=ar->tail();CHECK(!ar->edit_geological_hub(*wb,true,{5,5,4})&&ar->tail()==before);
 CHECK(ar->certify_geological_frontier(*wb));auto ready=ar->seal();CHECK(ready&&Archive::verify_link(g->checkpoint,g->head,*ready));
 // Keep the historical FE-034 proof unchanged: the sweep uses the ready
 // checkpoint, while the main chain retains its original genesis ancestry.
#ifdef FE019_BASALT_FAULT_SWEEP
 auto sweep=[&](const Archive::Seal& baseline,bool add){auto probe=Archive::open(baseline.checkpoint,baseline.head);CHECK(probe);auto start=fault::calls;
  CHECK(probe->edit_geological_hub(*wb,add,{5,5,4}));auto points=fault::calls-start;auto exact=probe->tail();size_t rejected=0,recovered=0;CHECK(shards&&shard<shards);
  for(size_t j=shard;j<points;j+=shards){auto c=Archive::open(baseline.checkpoint,baseline.head);CHECK(c);auto old=c->tail();fault::fired=false;fault::countdown=j;bool ok=c->edit_geological_hub(*wb,add,{5,5,4});fault::countdown=SIZE_MAX;CHECK(fault::fired);if(!ok){++rejected;CHECK(c->tail()==old&&c->edit_geological_hub(*wb,add,{5,5,4}));}else ++recovered;CHECK(c->tail()==exact);}
  std::cout<<"FE-035 op26 "<<(add?"add":"remove")<<" points="<<points<<" rejected="<<rejected<<" recovered="<<recovered<<std::endl;return 0;};
 CHECK(!sweep(*ready,true));
#endif
 CHECK(ar->edit_geological_hub(*wb,true,{5,5,4}));
 before=ar->tail();CHECK(!ar->edit_geological_hub(*wb,true,{5,5,4})&&ar->tail()==before);
 auto first=ar->seal();CHECK(first&&Archive::verify_link(g->checkpoint,g->head,*first));ar=Archive::open(first->checkpoint,first->head);CHECK(ar);
 CHECK(ar->step_consolidation(*wb));CHECK(ar->exchange().item(2)->retired&&!ar->exchange().item(1)->retired);
 auto cp=ar->exchange().adapter().native_checkpoint(*wb);CHECK(cp);World native(df_load(cp->data(),cp->size()),df_destroy);uint32_t receiver=99,donor=99;CHECK(native&&!df_get_basalt_units(native.get(),1,&receiver)&&receiver==5&&!df_get_basalt_units(native.get(),2,&donor)&&!donor);
 auto mid=ar->seal();CHECK(mid&&Archive::verify_link(first->checkpoint,first->head,*mid));ar=Archive::open(mid->checkpoint,mid->head);CHECK(ar);
 #ifdef FE019_BASALT_FAULT_SWEEP
 CHECK(!sweep(*mid,false));
#endif
 CHECK(ar->edit_geological_hub(*wb,false,{5,5,4})&&!ar->depart({{160,3},2,*wb,*wa,{8,10,4}}));
 CHECK(ar->depart({{160,3},1,*wb,*wa,{8,10,4}})&&ar->settle({160,3},TransferStage::arrived)&&ar->exchange().receipt(3)->basalt_units==5);
 auto end=ar->seal();CHECK(end&&Archive::verify_link(mid->checkpoint,mid->head,*end));ar=Archive::open(end->checkpoint,end->head);CHECK(ar&&ar->exchange().item(1)->owner.value==wa->value&&ar->exchange().item(2)->retired&&ar->reconcile()->transit_basalt_units==0);
 auto write=[](const char* path,const std::vector<uint8_t>& data){std::ofstream f(path,std::ios::binary);f.write(reinterpret_cast<const char*>(data.data()),data.size());return bool(f);};
 CHECK(write("fe034-binding-genesis.fpa",g->checkpoint)&&write("fe034-binding-genesis.fep",g->proof)&&write("fe034-binding-next.fpa",first->checkpoint)&&write("fe034-binding-next.fpt",first->proof)&&write("fe034-binding-final.fpa",mid->checkpoint)&&write("fe034-binding-final.fpt",mid->proof)&&write("fe034-binding-export.fpa",end->checkpoint)&&write("fe034-binding-export.fpt",end->proof));
 std::cout<<"FE-034 imported receiver 3 -> 5, donor 2 -> 0 retired; certified re-export 5 PASS"<<std::endl;return 0;
}

// One archive chain: imported receiver grows, donor retires, then more
// than two complete native ring horizons pass before the receiver returns.
static int item_extended_binding(){
 using namespace fortress::coordinator;using Archive=ArchivedProductionSession;
 DFConfig sc{16,16,8,1,42},dc{16,16,8,1000,42};World src(df_create(&sc),df_destroy),dst(df_create(&dc),df_destroy);CHECK(src&&dst&&item_modes(src.get())&&item_modes(dst.get()));
 auto a=src.get(),b=dst.get();for(auto n:{a,b})CHECK(!df_enable_basalt_recovery(n)&&!df_enable_basalt_logistics(n)&&!df_enable_basalt_provenance(n)&&!df_designate_structural_workshop(n,4,9,5,4));
 stage(a,0,2,2,4);a->structural_index();
 a->create_loose(1,a->index(10,10,4),120,3);a->create_loose(1,a->index(11,10,4),80,2);a->magmaAdded+=5;a->magmaRemoved+=5;a->basaltHarvested+=5;
 const std::array<std::pair<int,int>,4> hubs{{{5,5},{7,5},{5,7},{7,7}}};
 for(size_t j=0;j<999;++j)stage(b,j,hubs[j%4].first,hubs[j%4].second,4);
 for(int x=10;x<=12;++x)for(int y=9;y<=11;++y)if(x!=11||y!=10)CHECK(!df_place_wall(b,x,y,4));
 stage(b,999,11,10,4);b->structural_index();
 for(auto xy:hubs){CHECK(!df_designate_structural_stockpile(b,xy.first,xy.second,4));for(int k=0;k<4500;++k){b->create_loose(1,b->index(xy.first,xy.second,4),40,1);++b->magmaAdded;++b->magmaRemoved;++b->basaltHarvested;}}
 CHECK(checkpoint(a)&&checkpoint(b));PhysicalExchange ex(162,42);auto wa=ex.import_new(snap(a)),wb=ex.import_new(snap(b));CHECK(wa&&wb&&ex.enroll(*wa,1)==1&&ex.enroll(*wa,2)==2);
 auto p=ProductionExchange::migrate(ex.snapshot());CHECK(p);auto ps=ProductionSession::migrate(p->snapshot());CHECK(ps);auto us=UnifiedProductionSession::migrate(ps->snapshot());CHECK(us);auto g=Archive::genesis(us->snapshot());CHECK(g);auto ar=Archive::open(g->checkpoint,g->head);CHECK(ar);
 for(uint64_t j=1;j<=2;++j)CHECK(ar->depart({{162,j},j,*wa,*wb,{11,10,4}})&&ar->settle({162,j},TransferStage::arrived));
 CHECK(ar->certify_geological_frontier(*wb)&&ar->edit_geological_hub(*wb,true,{11,10,4}));
 auto first=ar->seal();CHECK(first&&Archive::verify_link(g->checkpoint,g->head,*first));ar=Archive::open(first->checkpoint,first->head);CHECK(ar);
 auto inspect=[&](uint64_t total){auto cp=ar->exchange().adapter().native_checkpoint(*wb);CHECK(cp);World n(df_load(cp->data(),cp->size()),df_destroy);CHECK(n);uint32_t receiver=0,donor=99;uint64_t count=0;
  CHECK(df_copy_basalt_transfers(n.get(),nullptr,0,&count)==int(std::min<uint64_t>(total,4096))&&count==total&&!df_get_basalt_units(n.get(),18001,&receiver)&&receiver==5&&!df_get_basalt_units(n.get(),18002,&donor)&&donor==0&&n->audit_basalt()&&ar->exchange().item(2)->retired);return 0;};
 CHECK(ar->step_consolidation(*wb));unsigned total=0;
 for(const auto& r:ar->records().back().trace)if(r.kind==9)++total;
 CHECK(total==1000&&!inspect(total));auto mid=ar->seal();CHECK(mid&&Archive::verify_link(first->checkpoint,first->head,*mid));ar=Archive::open(mid->checkpoint,mid->head);CHECK(ar);
 for(int t=0;t<9;++t){CHECK(ar->step_consolidation(*wb));unsigned merges=0;for(const auto& r:ar->records().back().trace)if(r.kind==9)++merges;CHECK(merges==999);total+=merges;std::cout<<"FE-035 frontier="<<total<<std::endl;}
 CHECK(total==9991&&!inspect(total));auto roll=ar->seal();CHECK(roll&&Archive::verify_link(mid->checkpoint,mid->head,*roll));ar=Archive::open(roll->checkpoint,roll->head);CHECK(ar);
 auto old=ar->tail();CHECK(!ar->depart({{162,3},2,*wb,*wa,{8,10,4}})&&ar->tail()==old);
 CHECK(ar->edit_geological_hub(*wb,false,{11,10,4})&&ar->depart({{162,3},1,*wb,*wa,{8,10,4}})&&ar->settle({162,3},TransferStage::arrived)&&ar->exchange().receipt(3)->basalt_units==5);
 auto end=ar->seal();CHECK(end&&Archive::verify_link(roll->checkpoint,roll->head,*end));ar=Archive::open(end->checkpoint,end->head);CHECK(ar&&ar->exchange().item(1)->owner.value==wa->value&&ar->exchange().item(2)->retired&&ar->reconcile()->transit_basalt_units==0);
 auto write=[](const char* path,const std::vector<uint8_t>& data){std::ofstream f(path,std::ios::binary);f.write(reinterpret_cast<const char*>(data.data()),data.size());return bool(f);};
 CHECK(write("fe035-extended-genesis.fpa",g->checkpoint)&&write("fe035-extended-genesis.fep",g->proof)&&write("fe035-extended-next.fpa",first->checkpoint)&&write("fe035-extended-next.fpt",first->proof)&&write("fe035-extended-final.fpa",mid->checkpoint)&&write("fe035-extended-final.fpt",mid->proof)&&write("fe035-extended-export.fpa",roll->checkpoint)&&write("fe035-extended-export.fpt",roll->proof)&&write("fe035-extended-return.fpa",end->checkpoint)&&write("fe035-extended-return.fpt",end->proof));
 std::cout<<"FE-035 imported receiver 3 -> 5, donor retired, 8991 subsequent merges and re-export PASS"<<std::endl;return 0;
}

// FE-026: initial physical fragments are staged, but all post-certificate
// merges are native scheduler ticks under the coordinator's new dialect.
static int item_multi_turnover(bool changing=false){
 using namespace fortress::coordinator;using Archive=ArchivedProductionSession;
 DFConfig sourceConfig{16,16,8,1,42},destinationConfig{16,16,8,1000,42};
 World src(df_create(&sourceConfig),df_destroy),dst(df_create(&destinationConfig),df_destroy);
 CHECK(src&&dst&&item_modes(src.get())&&item_modes(dst.get()));
 auto a=src.get(),b=dst.get();for(auto n:{a,b})CHECK(!df_enable_basalt_recovery(n)&&!df_enable_basalt_logistics(n)&&!df_enable_basalt_provenance(n));
 CHECK(basin(a,10,10,4));stage(a,0,2,2,4);int rock=a->index(10,10,4);
 for(int k=0;k<3;++k)CHECK(!df_add_magma(a,10,10,4));
 for(int t=0;t<150&&a->rock[rock]!=3;++t)CHECK(itick(a));
 CHECK(a->rock[rock]==3&&!df_fluid_excavate(a,9,10,4)&&cool(a,rock)&&cool(a,a->index(9,10,4))&&!df_harvest_partial_basalt(a,10,10,4));
 const std::array<std::pair<int,int>,4> hubs{{{5,5},{7,5},{5,7},{7,7}}};
 for(size_t j=0;j<b->dwarves.size();++j)stage(b,j,hubs[j%4].first,hubs[j%4].second,4);
 if(changing){
  // Seed the synthetic initial logical time so the bounded native UID scan
  // reaches the late imported item while the other 999 workers merge locally.
  b->s.tick=16998;
  for(int x=10;x<=13;++x)for(int y=9;y<=11;++y)if(y!=10||x==10||x==13)CHECK(!df_place_wall(b,x,y,4));
  stage(b,999,11,10,4);CHECK(!df_designate_structural_stockpile(b,11,10,4));int site=b->index(11,10,4);
  b->create_loose(1,site,160,4);b->create_loose(1,site,80,2);b->magmaAdded+=6;b->magmaRemoved+=6;b->basaltHarvested+=6;
 }
 b->structural_index();
 for(auto xy:hubs){
  CHECK(!df_designate_structural_stockpile(b,xy.first,xy.second,4));int site=b->index(xy.first,xy.second,4);
  for(unsigned k=0;k<(changing?4500u:2750u);++k){b->create_loose(1,site,40,1);++b->magmaAdded;++b->magmaRemoved;++b->basaltHarvested;}
 }
 CHECK(!df_designate_structural_workshop(a,4,5,5,4)&&!df_designate_structural_workshop(b,4,9,5,4));
 CHECK(b->basaltTransferTotal==0&&b->audit_basalt()&&checkpoint(b));
 PhysicalExchange ex(149,42);auto wa=ex.import_new(snap(a)),wb=ex.import_new(snap(b));CHECK(wa&&wb&&ex.enroll(*wa,1)==1);
 auto p=ProductionExchange::migrate(ex.snapshot());CHECK(p);auto ps=ProductionSession::migrate(p->snapshot());CHECK(ps);auto us=UnifiedProductionSession::migrate(ps->snapshot());CHECK(us);
 auto g=Archive::genesis(us->snapshot());CHECK(g);auto ar=Archive::open(g->checkpoint,g->head);CHECK(ar);
 CHECK(ar->depart({{149,1},1,*wa,*wb,{changing?12:11,10,4}})&&ar->settle({149,1},TransferStage::arrived)&&ar->certify_geological_frontier(*wb));
 auto binding=ar->exchange().item(1);CHECK(binding&&binding->uid==(changing?18003:11001)&&ar->exchange().snapshot()[4]==5);
 auto first=ar->seal();CHECK(first&&Archive::verify_link(g->checkpoint,g->head,*first));ar=Archive::open(first->checkpoint,first->head);CHECK(ar);
 auto image=ar->exchange().adapter().native_checkpoint(*wb);CHECK(image);
 World probe(df_load(image->data(),image->size()),df_destroy);CHECK(probe);
 DFNativeProductionEvent sentinel{};sentinel.uid=123;int written=456;
 CHECK(df_step_consolidation_production_trace(probe.get(),&sentinel,1,&written)==-2&&sentinel.uid==123&&written==456&&snap(probe.get())==*image);
 auto write=[&](const char* path,const std::vector<uint8_t>& data){std::string name(path);if(changing)name.replace(0,11,"fe033-scale");std::ofstream f(name,std::ios::binary);f.write(reinterpret_cast<const char*>(data.data()),data.size());return bool(f);};
 CHECK(write("fe026-scale-genesis.fpa",g->checkpoint)&&write("fe026-scale-genesis.fep",g->proof)&&write("fe026-scale-next.fpa",first->checkpoint)&&write("fe026-scale-next.fpt",first->proof));
 unsigned merges=0;std::optional<Archive::Seal> middle;
 for(int tick=0;tick<(changing?14:9);++tick){
  CHECK(ar->step_consolidation(*wb));
  unsigned n=0;std::set<int> workers;
  for(const auto& r:ar->records().back().trace){if(r.kind==9)++n;if(r.kind==12&&r.before_state==0&&r.after_state==1)CHECK(workers.insert(r.after_worker).second);}
  merges+=n;std::cout<<(changing?"FE-033":"FE-026")<<" coordinator tick="<<tick+1<<" merged="<<n<<" total="<<merges<<" workers="<<workers.size()<<std::endl;
  CHECK((changing?n>=999:n==1000)&&workers.size()>=(changing?999u:1000u)&&ar->exchange().item(1)->uid==binding->uid);
  if(tick==4){
   if(changing){auto im=ar->exchange().adapter().native_checkpoint(*wb);CHECK(im);World mid(df_load(im->data(),im->size()),df_destroy);uint32_t units=99;CHECK(mid&&!df_get_basalt_units(mid.get(),binding->uid,&units)&&units==2);}
   middle=ar->seal();CHECK(middle&&Archive::verify_link(first->checkpoint,first->head,*middle));ar=Archive::open(middle->checkpoint,middle->head);CHECK(ar);
   CHECK(write("fe026-scale-final.fpa",middle->checkpoint)&&write("fe026-scale-final.fpt",middle->proof));
  }
 }
 CHECK(merges==(changing?13988u:9000u)&&middle);
 auto cp=ar->exchange().adapter().native_checkpoint(*wb);CHECK(cp);World finalNative(df_load(cp->data(),cp->size()),df_destroy);CHECK(finalNative);
 uint64_t total=0;uint32_t mass=0;CHECK(df_copy_basalt_transfers(finalNative.get(),nullptr,0,&total)==4096&&total==merges&&!df_get_basalt_units(finalNative.get(),binding->uid,&mass)&&mass==(changing?2u:3u));
 CHECK(finalNative->audit_basalt()&&total_heat(finalNative.get())==total_heat(probe.get()));
 auto last=ar->seal();CHECK(last&&Archive::verify_link(middle->checkpoint,middle->head,*last));ar=Archive::open(last->checkpoint,last->head);CHECK(ar);
 CHECK(write("fe026-scale-export.fpa",last->checkpoint)&&write("fe026-scale-export.fpt",last->proof));
 if(changing){std::cout<<"FE-033 imported donor mass 2 after "<<merges<<" native merges PASS"<<std::endl;return 0;}
 CHECK(ar->depart({{149,2},1,*wb,*wa,{8,10,4}})&&ar->settle({149,2},TransferStage::arrived)&&ar->exchange().item(1)->owner.value==wa->value&&ar->reconcile()->transit_basalt_units==0);
 auto returned=ar->seal();CHECK(returned&&Archive::verify_link(last->checkpoint,last->head,*returned));
 CHECK(write("fe026-scale-return.fpa",returned->checkpoint)&&write("fe026-scale-return.fpt",returned->proof));
 std::cout<<"FE-026 9000 coordinator-authorized native merges, two complete overwrites, retained imported UID, re-export PASS"<<std::endl;return 0;
}

static int item_continuous_ring(){
 using namespace fortress::coordinator;
 DFConfig cfg{16,16,8,1,42};World w(df_create(&cfg),df_destroy);CHECK(w&&item_modes(w.get()));auto n=w.get();
 CHECK(!df_enable_basalt_recovery(n)&&!df_enable_basalt_logistics(n)&&!df_enable_basalt_provenance(n));
 stage(n,0,7,5,4);n->structural_index();CHECK(!df_designate_structural_stockpile(n,7,5,4));int site=n->index(7,5,4);
 // Actual native merge implementation, with physical fragments staged
 // exactly as the previous rollover fixture (not fabricated ring rows).
 constexpr unsigned total=12289;
 for(unsigned j=0;j<total;++j){
  int receiver=n->create_loose(1,site,120,3),donor=n->create_loose(1,site,160,4);
  n->magmaAdded+=7;n->magmaRemoved+=7;n->basaltHarvested+=7;
  auto& v=n->items[donor];v.state=2;v.worker=1;v.destination=site;n->looseItems.erase(donor);n->free_destination_erase(site);n->hauling[0]=donor;n->log_begin(0,donor);
  n->finish_basalt_haul(0,donor,site);
  CHECK(n->basaltTransferTotal==j+1&&n->items[receiver].basaltUnits==7&&n->items[donor].state==4);
 }
 CHECK(n->audit_basalt()&&checkpoint(n)&&n->basaltTransferHead==1);
 auto image=snap(n);World cold(df_load(image.data(),image.size()),df_destroy);CHECK(cold&&snap(cold.get())==image);
 std::vector<uint32_t> rows(4096*8);uint64_t sequence=0;
 CHECK(df_copy_basalt_transfers(cold.get(),rows.data(),int(rows.size()),&sequence)==4096&&sequence==total);
 for(unsigned j=0;j<4096;++j){
  const unsigned ordinal=total-4096+j+1;auto k=8*j;
  CHECK(rows[k+1]==2*ordinal&&rows[k+2]==2*ordinal-1&&rows[k+3]==uint32_t(site)&&rows[k+4]==4&&rows[k+6]==4&&rows[k+7]==3);
 }
 for(unsigned j=0;j<total;++j){uint32_t mass=99;CHECK(!df_get_basalt_units(cold.get(),int(2*j+1),&mass)&&mass==7);CHECK(!df_get_basalt_units(cold.get(),int(2*j+2),&mass)&&mass==0);}
 uint32_t sentinel=99;CHECK(df_get_basalt_units(cold.get(),int(2*total+1),&sentinel)==-2&&sentinel==99);
 // An untrusted truncated native ring alone is never sufficient to create
 // a certified coordinator frontier. Either onboarding or advancing fails.
 PhysicalExchange ex(147,42);auto id=ex.import_new(image);
 if(id){auto p=ProductionExchange::migrate(ex.snapshot());CHECK(p);auto ps=ProductionSession::migrate(p->snapshot());CHECK(ps);auto us=UnifiedProductionSession::migrate(ps->snapshot());CHECK(us);
  auto prior=us->snapshot();CHECK(!us->certify_geological_frontier(*id)&&!us->step_continuous(*id)&&us->snapshot()==prior);}
 std::cout<<"FE-023 native actual merge ring 12289 rows, exact retained 4096 suffix, two turnovers, cold restore and uncertified history rejection PASS"<<std::endl;return 0;
}
static int item_continuous_harvest(){
 using namespace fortress::coordinator;using Archive=ArchivedProductionSession;
 DFConfig cfg{16,16,8,2,42};World w(df_create(&cfg),df_destroy);CHECK(w&&item_modes(w.get()));auto n=w.get();
 CHECK(!df_enable_basalt_recovery(n)&&!df_enable_basalt_logistics(n)&&!df_enable_basalt_provenance(n)&&basin(n,7,7,4));
 CHECK(!df_place_wall(n,10,7,4)&&!df_place_wall(n,9,6,4)&&!df_place_wall(n,9,8,4));
 stage(n,0,2,2,4);stage(n,1,3,2,4);
 const int left=n->index(7,7,4),right=n->index(9,7,4),face=n->index(8,7,4);
 for(int k=0;k<3;++k)CHECK(!df_add_magma(n,7,7,4));
 for(int k=0;k<4;++k)CHECK(!df_add_magma(n,9,7,4));
 for(int k=0;k<150&&(n->rock[left]!=3||n->rock[right]!=4);++k)CHECK(itick(n));
 CHECK(n->rock[left]==3&&n->rock[right]==4&&!df_fluid_excavate(n,8,7,4)&&!df_fluid_excavate(n,6,7,4)&&!df_fluid_excavate(n,10,7,4)&&cool(n,left)&&cool(n,right)&&cool(n,face)&&cool(n,n->index(6,7,4))&&cool(n,n->index(10,7,4)));
 stage(n,0,8,7,4);stage(n,1,8,7,4);n->structural_index();
 // Both pending targets share the only clear face. Each worker executes
 // native geological clearance, accumulating into one physical UID.
 CHECK(!df_designate_structural_wall(n,7,7,4,1)&&!df_designate_structural_wall(n,9,7,4,2));
 CHECK(checkpoint(n));auto before=snap(n);World control(df_load(before.data(),before.size()),df_destroy);CHECK(control);
 DFNativeProductionEvent rows[16]{};int count=-1;CHECK(!df_step_continuous_production_trace(control.get(),rows,16,&count));
 std::cout<<"FE-023 same UID harvest rows="<<count;for(int j=0;j<count;++j)std::cout<<" "<<rows[j].kind<<":"<<rows[j].uid<<":"<<rows[j].before_state<<"->"<<rows[j].after_state;std::cout<<std::endl;
 CHECK(count==2&&rows[0].kind==11&&rows[1].kind==11&&rows[0].uid==rows[1].uid&&rows[0].before_state==0&&rows[0].after_state==rows[1].before_state&&rows[1].after_state==7);
 CHECK(control->items.size()==1&&control->items[0].basaltUnits==7&&control->basaltHarvested==7);
 PhysicalExchange ex(146,42);auto id=ex.import_new(before);CHECK(id);auto p=ProductionExchange::migrate(ex.snapshot());CHECK(p);auto ps=ProductionSession::migrate(p->snapshot());CHECK(ps);auto us=UnifiedProductionSession::migrate(ps->snapshot());CHECK(us);
 auto g=Archive::genesis(us->snapshot());CHECK(g);auto ar=Archive::open(g->checkpoint,g->head);CHECK(ar&&ar->step_continuous(*id)&&ar->exchange().item_count()==1&&ar->exchange().adapter().native_checkpoint(*id)==std::optional<std::vector<uint8_t>>(snap(control.get())));
 auto sealed=ar->seal();CHECK(sealed&&Archive::verify_link(g->checkpoint,g->head,*sealed));
 auto write=[](const char* path,const std::vector<uint8_t>& data){std::ofstream f(path,std::ios::binary);f.write(reinterpret_cast<const char*>(data.data()),data.size());return bool(f);};
 CHECK(write("fe023-harvest-genesis.fpa",g->checkpoint)&&write("fe023-harvest-genesis.fep",g->proof)&&write("fe023-harvest-next.fpa",sealed->checkpoint)&&write("fe023-harvest-next.fpt",sealed->proof));
 std::cout<<"FE-023 actual same-tick double harvest into one UID, canonical adoption and exact replay PASS"<<std::endl;return 0;
}
static int item_environment_fault(){
 using namespace fortress::coordinator;using Archive=ArchivedProductionSession;
 DFConfig cfg{16,16,8,1,42};World w(df_create(&cfg),df_destroy);CHECK(w&&item_modes(w.get()));
 auto n=w.get();CHECK(!df_designate_structural_workshop(n,3,5,5,4)&&!df_queue_structural_recipe(n,5,5,4,1));
 int uid=0;CHECK(!df_import_enthalpy_material(n,1,10,5,4,293,&uid)&&uid==1);
 PhysicalExchange ex(141,42);auto world=ex.import_new(snap(n));CHECK(world&&ex.enroll(*world,1)==1);
 auto p=ProductionExchange::migrate(ex.snapshot());CHECK(p);auto ps=ProductionSession::migrate(p->snapshot());CHECK(ps);auto u=UnifiedProductionSession::migrate(ps->snapshot());CHECK(u);auto g=Archive::genesis(u->snapshot());CHECK(g);auto ar=Archive::open(g->checkpoint,g->head);CHECK(ar);
 // Acquire the real structural claim first; heat the reserved destination.
 std::optional<UnifiedProductionSession::Token> token;
 for(int k=0;k<30&&!token;++k){CHECK(ar->step_variable(*world));token=ar->claim(1);}
 CHECK(token);auto sealed=ar->seal();CHECK(sealed&&Archive::verify_link(g->checkpoint,g->head,*sealed));
 ar=Archive::open(sealed->checkpoint,sealed->head);CHECK(ar&&ar->claim(1)==token);
 auto before=ar->tail();
 auto invoke=[&](Archive& target){return target.change_environment(*world,UnifiedProductionSession::Environment::heat,{5,5,4});};
#ifdef FE019_BASALT_FAULT_SWEEP
 auto start=fault::calls;
#endif
 CHECK(invoke(*ar));
#ifdef FE019_BASALT_FAULT_SWEEP
 // Count only the staged transaction.
 auto count=fault::calls-start;auto after=ar->tail();size_t rejected=0,recovered=0;
 for(size_t j=0;j<count;++j){
  auto c=Archive::open(sealed->checkpoint,sealed->head);CHECK(c);
  fault::fired=false;fault::countdown=j;bool rc=invoke(*c);fault::countdown=SIZE_MAX;
  CHECK(fault::fired);
  if(!rc){++rejected;CHECK(c->tail()==before&&c->claim(1)==token&&invoke(*c));}else ++recovered;
  CHECK(c->tail()==after&&!c->claim(1));
 }
 CHECK(rejected>0);std::cout<<"FE-020 coupled environment allocations="<<count<<" rejected="<<rejected<<" recovered="<<recovered<<" PASS"<<std::endl;
#endif
 CHECK(!ar->claim(1));
 std::cout<<"FE-020 coupled environmental release PASS\n";return 0;
}
#ifndef FE_STRUCTURAL_ITEM_NO_MAIN
int main(int argc,char** argv){using fortress::coordinator::energy_balance;CHECK(energy_balance(UINT64_MAX,5,5,UINT64_MAX)&&!energy_balance(UINT64_MAX,6,5,0)&&!energy_balance(0,0,1,UINT64_MAX)&&energy_balance(6,0,5,1)&&!fortress::coordinator::observe_coupled_energy(nullptr));std::string m=argc>1?argv[1]:"activation";return m=="activation"?item_activation():m=="industry"?item_industry():m=="disaster"?item_disaster():m=="basalt"?item_basalt():m=="transport"?item_transport():m=="authority"?item_authority():m=="epochs"?item_epochs():m=="variable"?item_variable():m=="custody"?item_basalt_custody():m=="provenance"?item_basalt_production():m=="environment_fault"?item_environment_fault():m=="geology"?item_geological(false,argc>2?std::stoull(argv[2]):0,argc>3?std::stoull(argv[3]):1):m=="geology_split"?item_geological(true):m=="history_rollover"?item_history_rollover():m=="chronological_production"?item_basalt_production(true):m=="chronological_split"?item_geological(true,0,1,true):m=="chronological_rollover"?item_history_rollover(true):m=="chronological_geology"?item_geological(false,argc>2?std::stoull(argv[2]):0,argc>3?std::stoull(argv[3]):1,true):m=="chronological_combined"?item_chronological_combined():m=="continuous_production"?item_basalt_production(2):m=="continuous_split"?item_geological(true,0,1,2):m=="continuous_rollover"?item_history_rollover(2):m=="continuous_claim"?item_continuous_claim():m=="continuous_harvest"?item_continuous_harvest():m=="continuous_variable"?item_variable(true):m=="continuous_ring"?item_continuous_ring():m=="certified_rollover"?item_history_rollover(3):m=="hazard_reacquire"?item_hazard_reacquire():m=="certified_production"?item_basalt_production(3,argc>2?std::stoull(argv[2]):0,argc>3?std::stoull(argv[3]):1):m=="changing_turnover"?item_multi_turnover(true):m=="multi_turnover"?item_multi_turnover():m=="nutrition_authority"?item_nutrition_authority(argc>2?std::stoull(argv[2]):0,argc>3?std::stoull(argv[3]):1):m=="mass_change"?item_mass_change(argc>2?std::stoull(argv[2]):0,argc>3?std::stoull(argv[3]):64):m=="access_geometry"?item_cross_level_path(true):m=="cross_level_path"?item_cross_level_path():m=="mutation_production"?item_mixed_hubs(true,true):m=="mutation_topology"?item_mutation_topology():m=="hub_lifetimes"?item_hub_lifetimes():m=="integrated_custody"?item_ephemeral_access(true,true,true,true,true,true,true):m=="causal_environment"?item_ephemeral_access(true,true,true,true,true,true):m=="geological_chain"?item_geological_chain():m=="connected_rescue"?item_connected_rescue():m=="multi_input"?item_continuous_arbitration(true):m=="continuous_arbitration"?item_continuous_arbitration():m=="precontend_geology"?item_simultaneous_geology(true):m=="simultaneous_geology"?item_simultaneous_geology():m=="certified_bridge"&&argc==3?item_certified_bridge(argv[2]):m=="fluid_bridge"&&argc==3?item_certified_bridge(argv[2],true):m=="dry_readmission"&&argc==3?item_certified_bridge(argv[2],true,true,false,false,3):m=="natural_bridge"&&argc==3?item_certified_bridge(argv[2],true,true,false,false,true):m=="integrated_arbitration"&&argc==3?item_certified_bridge(argv[2],true,true,false,2):m=="integrated_harvest"&&argc==3?item_certified_bridge(argv[2],true,true,false,true):m=="bridge_readmission"&&argc==3?item_certified_bridge(argv[2],true,true,true):m=="autonomous_bridge"&&argc==3?item_certified_bridge(argv[2],true,true):m=="causal_bridge"&&argc==3?item_causal_bridge(argv[2]):m=="environment_hub_lifetimes"?(item_hub_lifetimes(true)||item_ephemeral_access(true,true,true,true,true)):m=="ephemeral_profiles"?item_ephemeral_profiles():m=="ordered_topology"?item_mutation_topology(true):m=="marked_custody"?item_connected_custody(true):m=="connected_custody"?item_connected_custody():m=="affected_access"?item_ephemeral_access(true,true,true):m=="mutation_merge"?item_mutation_merge():m=="phase_topology"?item_phase_topology():m=="topology_access"?item_ephemeral_access(true,true):m=="topology_production"?item_mixed_hubs(true):m=="ephemeral_repeat"?item_ephemeral_access(true):m=="hub_topology"?item_hub_topology():m=="ephemeral_access"?item_ephemeral_access():m=="mixed_hubs"?item_mixed_hubs():m=="hub_guards"?item_hub_guards():m=="native_readmission"?item_native_readmission():m=="geometry_lifetimes"?item_geometry_lifetimes():m=="extended_binding"?item_extended_binding():m=="bidirectional_geology"?item_bidirectional_geology(argc>2?std::stoull(argv[2]):0,argc>3?std::stoull(argv[3]):64):m=="mandatory_geometry"?item_access_path(argc>2?std::stoull(argv[2]):0,argc>3?std::stoull(argv[3]):64,true):m=="access_path"?item_access_path(argc>2?std::stoull(argv[2]):0,argc>3?std::stoull(argv[3]):64):m=="access_authority"?item_access_authority(argc>2?std::stoull(argv[2]):0,argc>3?std::stoull(argv[3]):64):m=="environment_rescue"?item_environment_rescue(argc>2?std::stoull(argv[2]):0,argc>3?std::stoull(argv[3]):64):m=="rescue_authority"?item_rescue_authority(argc>2?std::stoull(argv[2]):0,argc>3?std::stoull(argv[3]):1):1;}

#endif
