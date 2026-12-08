#define FE_THERMAL_EGRESS_NO_MAIN
#include "structural_thermal_egress.cpp"
#undef FE_THERMAL_EGRESS_NO_MAIN
static int integrated387(){DFConfig c{16,16,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();CHECK(modes384(n)&&!df_enable_fair_thermal_egress(n));
 // Begin with a trapped worker, a rescuer, and a wet/magma-bearing ceiling
 // collapse well away from the industrial construction site.
 int rx=10,ry=10,rz=4,rb=n->index(rx,ry,rz),ra=n->index(rx,ry,rz+1);
 stage(n,0,rx,ry,rz);stage(n,1,rx+2,ry,rz);auto initial=snap(n);CHECK(checkpoint(n)&&!df_journal_begin(n));
 CHECK(!df_place_wall(n,rx,ry,rz+1)&&basin(n,rx,ry,rz));
 for(int k=0;k<12;++k)CHECK(!df_add_heat(n,rx,ry,rz+1));
 for(int k=0;k<2;++k)CHECK(!df_add_water(n,rx,ry,rz));
 for(int k=0;k<3;++k)CHECK(!df_add_magma(n,rx,ry,rz));
 CHECK(n->tiles[rb].water==2&&n->magma[rb]==3&&n->solid(ra));
 int buried=-1;for(int t=0;t<50;++t){CHECK(itick(n));if(n->burial->buried(1)){buried=n->s.tick;break;}}
 CHECK(buried>0&&n->solid(rb)&&!n->tiles[rb].water&&!n->magma[rb]&&!n->steam[rb]&&checkpoint(n));
 for(int t=0;t<3;++t)CHECK(itick(n)&&n->burial->buried(1));
 for(auto p:std::vector<std::array<int,3>>{{{rx,ry,rz}},{{rx+1,ry,rz}},{{rx-1,ry,rz}},{{rx,ry+1,rz}},{{rx,ry-1,rz}},{{rx,ry,rz+1}}}){int at=n->index(p[0],p[1],p[2]);for(int k=0;k<20&&n->temperature(at)>330&&n->heat[at]>=n->latent(at)+800;++k)CHECK(!df_remove_heat(n,p[0],p[1],p[2]));}
 for(int t=0;t<150&&n->burial->buried(1);++t)CHECK(itick(n));
 CHECK(!n->burial->buried(1)&&n->dwarves[0].health&&n->rescueRecovered==1&&checkpoint(n));
 std::cout<<"wet magma burial tick="<<buried<<" autonomous rescue tick="<<n->s.tick<<" pre-industry items="<<n->items.size()<<std::endl;
 const int base=int(n->items.size());
 int x=7,y=7,z=4,a=n->index(x,y,z+1),bank=n->index(x+1,y,z),dest=n->index(x-3,y,z),src=n->index(x+1,y,z+1);
 CHECK(!df_place_wall(n,x-1,y,z)&&stairs(n,x-2,y,z)&&stairs(n,x-2,y,z+1)&&!df_designate_structural_wall(n,x+1,y,z,2)&&!df_supply_structural_item(n,4,1,1,z));for(int t=0;t<300&&!live(n,bank);++t)CHECK(itick(n));CHECK(live(n,bank));CHECK(!df_designate_structural_infrastructure(n,x,y,z+1,1,3)&&!df_supply_structural_item(n,4,1,1,z));for(int t=0;t<400&&!infra_live(n,a,3);++t)CHECK(itick(n));CHECK(infra_live(n,a,3));CHECK(!df_designate_structural_workshop(n,4,x-3,y,z)&&!df_queue_structural_recipe(n,x-3,y,z,1)&&!df_supply_structural_item(n,2,x+1,y,z+1)&&!df_supply_structural_item(n,5,x+1,y,z+1));int active=-1;for(int t=0;t<200&&active<0;++t){CHECK(itick(n));for(int i=base+2;i<=base+3;++i)if(n->items[i].state==2&&n->items[i].tile==a&&n->smeltHeld.size()==1)active=i;}CHECK(active>=base+2&&n->smeltHeld.size()==1);int worker=n->items[active].worker,held=n->smeltHeld.begin()->second;CHECK(held!=active&&n->items[held].state==13&&n->items[held].tile==src);int at=n->s.tick;uint32_t activeHeat=n->items[active].enthalpy,heldHeat=n->items[held].enthalpy;uint64_t energy=total_heat(n);CHECK(!df_fluid_excavate(n,x+1,y,z)&&!live(n,bank)&&!infra_live(n,a,3)&&total_heat(n)==energy);CHECK(n->items[active].enthalpy==activeHeat&&n->items[held].enthalpy==heldHeat);int landed=n->gravity_landing(a),heldLanding=n->gravity_landing(src);CHECK(landed!=a&&heldLanding!=src);CHECK(!df_designate_structural_stockpile(n,x+1,y+1,z)&&!df_designate_structural_stockpile(n,x,y+1,z));CHECK(itick(n)&&total_heat(n)==energy&&n->dwarves[worker-1].z<z+1&&n->items[active].tile==landed&&n->items[held].tile==heldLanding&&n->items[active].uid==active+1&&n->items[held].uid==held+1&&n->smeltHeld.empty());
 // Actual magma exposure of a recovered input after gravity: a public phase addition
 // introduces heat, then an externally commanded drain/cooling allows recovery.
 auto pos=n->pos(heldLanding);for(int k=0;k<20;++k)CHECK(!df_add_heat(n,pos[0],pos[1],pos[2]));CHECK(!df_add_magma(n,pos[0],pos[1],pos[2]));CHECK(itick(n)&&n->magma[heldLanding]==1&&!n->rock[heldLanding]);uint32_t heated=n->items[held].enthalpy;CHECK(heated>heldHeat&&n->items[held].uid==held+1);for(int tile:{landed,heldLanding}){auto q=n->pos(tile);while(n->magma[tile])CHECK(!df_drain_magma(n,q[0],q[1],q[2]));CHECK(cool(n,tile));}auto cp=snap(n);World r(df_load(cp.data(),cp.size()),df_destroy);CHECK(r);energy=total_heat(n);int bankTick=-1,bridgeTick=-1,done=-1;for(int t=0;t<650;++t){if(bankTick<0&&live(n,bank))bankTick=n->s.tick;if(bridgeTick<0&&infra_live(n,a,3))bridgeTick=n->s.tick;if(done<0&&n->items.size()==size_t(base+5))done=n->s.tick;if(bankTick>0&&bridgeTick>0&&done>0)break;CHECK(itick(n)&&itick(r.get())&&snap(n)==snap(r.get())&&total_heat(n)==energy);}for(auto& v:n->items)std::cout<<"uid="<<v.uid<<" state="<<v.state<<" type="<<v.type<<" tile="<<v.tile<<" heat="<<v.enthalpy<<"\n";std::cout<<"bank rock="<<int(n->rock[bank])<<" bank magma="<<int(n->magma[bank])<<" bank water="<<n->tiles[bank].water<<"\n";std::cout<<"fall="<<at+1<<" magma-exposed input heat="<<heated<<" bank="<<bankTick<<" bridge="<<bridgeTick<<" smelt="<<done<<" items="<<n->items.size()<<std::endl;CHECK(bankTick>at&&bridgeTick>bankTick&&done>at&&n->items.size()==size_t(base+5)&&n->items[base+2].uid==uint32_t(base+3)&&n->items[base+3].uid==uint32_t(base+4)&&n->items[base+2].state==4&&n->items[base+3].state==4&&n->items[base+4].type==6&&n->items[base+4].uid==uint32_t(base+5)&&checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,"closure_combined_disaster"));return 0;}

int main(){return integrated387();}
