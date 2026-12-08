#define main previous_main
#include "structural_hauling.cpp"
#undef main
static int scenario(bool enabled){
 DFConfig c{8,8,8,3,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();auto initial=snap(n);CHECK(df_enable_debris_impact(n)==-2);CHECK(!df_journal_begin(n));int z=n->dwarves[0].z;
 CHECK(!df_enable_populated_structural(n)&&!df_enable_incremental_structural(n)&&!df_enable_localized_structural(n)&&!df_enable_structural_cooldown(n)&&!df_enable_burial(n)&&!df_enable_burial_survival(n)&&!df_enable_rescue(n)&&!df_enable_rescue_pathfinding(n)&&!df_enable_concurrent_rescue(n)&&!df_enable_persistent_rescue(n)&&!df_enable_adaptive_rescue(n)&&!df_enable_structural_evacuation(n)&&!df_enable_structural_hauling(n)&&!df_enable_structural_nutrition(n)&&!df_enable_destructible_stockpiles(n)&&!df_enable_dynamic_construction_staging(n)&&!df_enable_resilient_logistics(n)&&!df_enable_logistics_audit(n)&&!df_enable_surface_navigation(n)&&!df_enable_surface_gravity(n)&&!df_enable_foundation_support(n)&&!df_enable_support_graph(n)&&!df_enable_structural_debris(n)&&!df_enable_surface_debris(n));
 if(enabled)CHECK(!df_enable_debris_impact(n)&&!df_enable_debris_impact(n));
 int x=3,y=2,top=n->index(x,y,z),bottom=n->index(x,y,z-1);
 CHECK(!df_fluid_excavate(n,x,y+1,z-1));CHECK(!df_set_stairs(n,x,y+1,z)&&!df_set_stairs(n,x,y+1,z-1));
 CHECK(!df_designate_structural_infrastructure(n,x,y,z,1,1));CHECK(!df_supply_structural_item(n,4,0,1,z));
 for(int i=0;i<300&&!n->surfaceKits.count(top);++i)CHECK(!df_step(n,1)&&!df_audit_logistics(n));CHECK(n->surfaceKits.count(top));auto kit=n->items[0].uid;
 CHECK(!df_designate_structural_stockpile(n,0,3,z));CHECK(!df_supply_structural_item(n,7,x,y,z));
 for(int i=0;i<300&&!(n->items[1].state==2&&n->items[1].tile==top);++i)CHECK(!df_step(n,1)&&!df_audit_logistics(n));CHECK(n->items[1].state==2&&n->items[1].tile==top);int victim=n->items[1].worker;auto resource=n->items[1].uid;int hp=n->dwarves[victim-1].health;
 CHECK(!df_fluid_excavate(n,x,y,z-1)&&n->destroyedSurfaces.count(top));CHECK(!df_step(n,1)&&!df_audit_logistics(n));CHECK(n->items[0].uid==kit&&n->items[0].tile==bottom&&n->items[0].state==0);std::cerr<<"mode="<<enabled<<" victim="<<victim<<" cargo state="<<n->items[1].state<<" tile="<<n->items[1].tile<<" bottom="<<bottom<<" buried="<<n->burial->buried(victim)<<" hp="<<n->dwarves[victim-1].health<<"\n";CHECK(n->items[1].uid==resource);if(enabled)CHECK(n->items[1].state==0&&n->items[1].tile==bottom);
 CHECK(n->burial->buried(victim)==enabled);CHECK(n->solid(bottom)==enabled);CHECK(n->dwarves[victim-1].health<=hp-(enabled?1250:250));
 auto cp=snap(n);CHECK(!cp.empty()&&cp[4]==(enabled?66:65));World loaded(df_load(cp.data(),cp.size()),df_destroy);CHECK(loaded&&snap(loaded.get())==cp&&loaded->debrisImpact==enabled);if(enabled){CHECK(!n->materialAvailable[4].count(0)&&!n->materialAvailable[7].count(1));auto bad=cp;bad[8]^=1;uint32_t crc=checksum(bad.data(),bad.size()-4);for(int i=0;i<4;++i)bad[bad.size()-4+i]=uint8_t(crc>>(8*i));CHECK(!df_load(bad.data(),bad.size()));
 bool assigned=false;for(int i=0;i<100&&n->burial->buried(victim);++i){for(auto r:n->rescueJobs.jobs())assigned|=r.second.victim==uint32_t(victim);CHECK(!df_step(n,1)&&!df_audit_logistics(n));}CHECK(assigned&&n->rescueRecovered==1&&!n->burial->buried(victim)&&!n->solid(bottom)&&n->dwarves[victim-1].health>0);CHECK(n->items[0].uid==kit&&n->items[1].uid==resource&&n->items.size()==2);
 CHECK(!df_designate_structural_stockpile(n,1,3,z));for(int i=0;i<150&&n->items[1].state!=3;++i)CHECK(!df_step(n,1)&&!df_audit_logistics(n));std::cerr<<"post-rescue cargo="<<n->items[1].state<<" kit="<<n->items[0].state<<" tick="<<n->s.tick<<"\n";CHECK(n->items[1].state==3&&n->items[1].uid==resource);
 // Rebuild a bridge using only the original recovered floor kit.
 for(int i=0;i<100&&n->items[0].state!=3;++i)CHECK(!df_step(n,1)&&!df_audit_logistics(n));CHECK(n->items[0].state==3);auto stored=n->pos(n->items[0].tile);CHECK(!df_remove_structural_stockpile(n,stored[0],stored[1],stored[2]));
 int bridge=n->index(5,3,z);CHECK(!df_fluid_excavate(n,5,3,z-1));CHECK(!df_designate_structural_infrastructure(n,5,3,z,1,3));bool carried=false;
 for(int i=0;i<300&&!n->surfaceKits.count(bridge);++i){CHECK(!df_step(n,1)&&!df_audit_logistics(n));carried|=n->items[0].state==2;}
 CHECK(carried&&n->surfaceKits.at(bridge)==0&&n->items[0].state==4&&n->items[0].uid==kit&&n->items.size()==2);CHECK(n->constructed_surface(bridge)==13&&n->walkable(bridge));
 auto reused=snap(n);World built(df_load(reused.data(),reused.size()),df_destroy);CHECK(built&&snap(built.get())==reused&&!df_audit_logistics(built.get()));
 for(auto p:std::vector<std::array<int,2>>{{4,3},{6,3},{5,2},{5,4}})CHECK(!df_fluid_excavate(n,p[0],p[1],z-1));CHECK(n->destroyedSurfaces.count(bridge)&&n->items[0].state==0&&n->items[0].uid==kit);CHECK(!df_step(n,1)&&!df_audit_logistics(n));CHECK(n->items.size()==2&&n->items[0].uid==kit&&n->pos(n->items[0].tile)[2]<z);std::cout<<"original recovered floor kit reused in bridge and released again PASS\n";}

 cp=snap(n);World end(df_load(cp.data(),cp.size()),df_destroy);CHECK(end&&snap(end.get())==cp);std::vector<DFCommand> j(df_journal_count(n));CHECK(df_journal_copy(n,j.data(),j.size())==int(j.size()));World replay(df_replay(initial.data(),initial.size(),j.data(),j.size(),n->s.tick),df_destroy);CHECK(replay&&snap(replay.get())==cp);std::cout<<(enabled?"debris burial, autonomous rescue and original cargo recovery":"legacy non-impact behavior")<<" PASS tick="<<n->s.tick<<'\n';return 0;
}
int main(){if(scenario(false))return 1;return scenario(true);}
