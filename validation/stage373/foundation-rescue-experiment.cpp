// Independent opt-in platform acceptance test; the frozen 307-test CTest inventory is unchanged.
#define FE_SCHEDULED_DEMOLITION_NO_MAIN
#include "structural_scheduled_demolition.cpp"
#undef FE_SCHEDULED_DEMOLITION_NO_MAIN
int main(){
 DFConfig c{16,16,8,3,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();CHECK(general(n)&&!df_enable_fatal_recovery(n)&&!df_enable_structural_history(n)&&!df_enable_structural_history_causes(n));
 int x=7,y=7,z=n->dwarves[0].z,h=z+1,b=n->index(x+1,y,z),bridge=n->index(x,y,h),vx=x+1,vy=y+3;
 CHECK(!df_place_wall(n,x-1,y,z)&&stairs(n,x-2,y,z)&&stairs(n,x-2,y,h));
 CHECK(!df_designate_structural_wall(n,x+1,y,z,2)&&!df_supply_structural_item(n,4,1,1,z));for(int t=0;t<400&&!live(n,b);++t)CHECK(run_ticks(n,1));CHECK(live(n,b));
 CHECK(!df_designate_structural_infrastructure(n,x,y,h,1,3)&&!df_supply_structural_item(n,4,1,1,z));for(int t=0;t<500&&!infra_live(n,bridge,3);++t)CHECK(run_ticks(n,1));std::cout<<"bridge build tick="<<n->s.tick<<" live="<<infra_live(n,bridge,3)<<std::endl;for(auto d:n->dwarves)std::cout<<"worker "<<d.id<<" xyz="<<d.x<<","<<d.y<<","<<d.z<<" health="<<d.health<<std::endl;for(auto a:n->items)std::cout<<"item "<<a.uid<<" state="<<a.state<<" tile="<<a.tile<<" dest="<<a.destination<<std::endl;CHECK(infra_live(n,bridge,3));
 // Support a separate upper victim island. The only horizontal crossing is the bridge.
 CHECK(!df_place_wall(n,x+1,y+1,z));for(int i=x;i<=x+2;++i)for(int j=y+2;j<=y+4;++j)CHECK(!df_place_wall(n,i,j,z));
 CHECK(!df_designate_structural_stockpile(n,x+2,y+1,z)&&!df_designate_structural_stockpile(n,x,y+1,z));
 CHECK(!df_supply_structural_item(n,4,x+2,y,z)&&!df_supply_structural_item(n,4,x-1,y,h));
 for(size_t j=0;j<3;++j){n->release(j);n->drop_haul(j);n->release_build(j);n->release_nutrition(j);auto& d=n->dwarves[j];d.x=j==0?vx:j==1?x-1:x+2;d.y=j==0?vy:y;d.z=j==2?z:h;d.health=d.food=d.drink=d.sleep=d.social=d.stamina=10000;}
 auto initial=snap(n);w.reset(df_load(initial.data(),initial.size()));CHECK(w);n=w.get();CHECK(!df_journal_begin(n));
 CHECK(!df_fluid_excavate(n,x+1,y,z)&&!live(n,b)&&!infra_live(n,bridge,3));CHECK(disaster(n,vx,vy,h));
 CHECK(run_ticks(n,1)&&n->burial->buried(1));auto cp=snap(n);World disabled(df_load(cp.data(),cp.size()),df_destroy),r(df_load(cp.data(),cp.size()),df_destroy);CHECK(disabled&&r&&!df_journal_begin(disabled.get())&&!df_set_reconstruction_enabled(disabled.get(),x+1,y,z,0));
 int wall=-1,span=-1,recovered=-1;
 for(int i=0;i<180;++i){if(wall<0&&live(n,b))wall=n->s.tick;if(span<0&&infra_live(n,bridge,3))span=n->s.tick;if(recovered<0&&!n->burial->buried(1))recovered=n->s.tick;
 if(i%5==0)std::cout<<"tick="<<n->s.tick<<" health="<<n->dwarves[0].health<<" bank="<<live(n,b)<<" bridge="<<infra_live(n,bridge,3)<<" routes="<<n->generalDigs.size()<<" disabled health="<<disabled->dwarves[0].health<<" disabled buried="<<disabled->burial->buried(1)<<std::endl;
 CHECK(disabled->burial->buried(1)&&disabled->dwarves[0].health&&disabled->rescueRecovered==0&&!live(disabled.get(),b)&&!infra_live(disabled.get(),bridge,3));
 if(!infra_live(n,bridge,3))CHECK(n->burial->buried(1)&&n->rescueRecovered==0);
 if(recovered>=0)break;
 CHECK(run_ticks(n,1)&&run_ticks(disabled.get(),1)&&run_ticks(r.get(),1)&&snap(n)==snap(r.get()));}
 std::cout<<"wall="<<wall<<" bridge="<<span<<" recovered="<<recovered<<"\n";
 CHECK(wall>83&&span>wall&&recovered>span&&n->dwarves[0].health&&n->rescueRecovered==1&&disabled->dwarves[0].health&&checkpoint(n)&&checkpoint(disabled.get())&&replay(n,initial)&&replay(disabled.get(),cp));
 for(unsigned uid=1;uid<=5;++uid){CHECK(std::count_if(n->items.begin(),n->items.end(),[&](const auto& a){return a.uid==uid;})==1);CHECK(std::count_if(disabled->items.begin(),disabled->items.end(),[&](const auto& a){return a.uid==uid;})==1);}
 for(auto a:n->items)std::cout<<"final item uid="<<a.uid<<" state="<<a.state<<" tile="<<a.tile<<std::endl;
 std::cout<<"FOUNDATION_DEPENDENT_RESCUE_PASS wall="<<wall<<" bridge="<<span<<" recovered="<<recovered<<" health="<<n->dwarves[0].health<<" disabledHealth="<<disabled->dwarves[0].health<<" retainedUIDs=5 checkpoints=2 replays=2"<<std::endl;return 0;
}
