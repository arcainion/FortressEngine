#define FE_STAGE552_NO_MAIN
#include "../stage552/qualification.cpp"

// Public first-impact fixture. Same physical falling-masonry mechanism as
// Stage567, but capture the empty-ledger boundary BEFORE the impact.
// Only read internal state; setup, replay, and mutation use the public API.
static int first_impact(bool maximum){
 DFConfig cfg{24,24,12,5,42};
 if(maximum){cfg.width=256;cfg.height=256;cfg.levels=64;}
 World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();
 auto fresh=snap(n);CHECK(!fresh.empty()&&!df_journal_begin(n)&&modes(n)&&!df_enable_structural_history(n)&&!df_enable_strict_repair_claims(n));
 int z=n->dwarves[0].z;
 CHECK(!df_designate_structural_wall(n,5,5,z,4)&&!df_supply_structural_item(n,4,0,0,z)&&wait_built(n,5,5,z,7,1));
 CHECK(!df_designate_structural_wall(n,1,1,z,4)&&!df_supply_structural_item(n,4,0,0,z)&&wait_built(n,1,1,z,7,2));
 CHECK(full_access(n)&&!n->automaticOverload&&n->burial&&!n->burial->size()&&!n->strict_falling_impact_pending());
 int cell=-1;uint32_t victim=0;
 for(int t=0;t<100&&cell<0;++t){
  std::map<int,std::vector<uint32_t>> occupied;
  for(const auto& d:n->dwarves)if(d.health)occupied[n->index(d.x,d.y,d.z)].push_back(uint32_t(d.id));
  for(auto& e:occupied){
   int p=e.first,above=n->neighbors(p)[5],below=n->neighbors(p)[4];
   if(e.second.size()!=1||!n->pass(p)||n->tiles[p].stairs||n->tiles[p].water||n->tiles[p].designation||
     n->construction_owned(p)||n->structuralStockpiles.count(p)||above<0||!n->pass(above)||
     n->tiles[above].stairs||n->gravity_landing(above)!=p||below<0||!n->solid(below)||!n->graph_grounded(below))continue;
   cell=p;victim=e.second.front();break;
  }
  if(cell<0)CHECK(!df_step(n,1)&&!df_audit_logistics(n));
 }
 CHECK(cell>=0&&victim>0);auto at=n->pos(cell);
 CHECK(!df_supply_structural_item(n,4,at[0],at[1],at[2]+1));
 int slot=int(n->items.size()-1),uid=n->public_id(slot),source=n->items[slot].tile;
 CHECK(source!=cell&&n->gravity_landing(source)==cell&&n->strict_falling_impact_pending()&&!n->burial->size());
 auto before=snap(n);auto commands=journal_of(n);const auto tick=n->s.tick;
 CHECK(!before.empty()&&!commands.empty()&&!df_audit_logistics(n));
 // Check the live world's actual nonempty command journal on a preflight
 // failure, then execute the authoritative first-impact tick.
 arm_lifecycle_fault("first_impact_live_journal",0);
 int liveRC=df_step(n,1);disarm_lifecycle_fault();
 CHECK(liveRC==-3&&snap(n)==before&&command_equal(commands,journal_of(n))&&n->s.tick==tick);
 CHECK(!df_step(n,1)&&n->s.tick==tick+1&&n->burial->buried(victim)&&n->solid(cell)&&
  n->tiles[cell].hardness==1&&n->public_id(slot)==uid&&n->items[slot].tile==cell&&
  !n->materialAvailable[4].count(slot)&&!df_audit_logistics(n)&&command_equal(commands,journal_of(n)));
 auto after=snap(n);CHECK(!after.empty());
 CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&command_equal(commands,journal_of(n)));
 auto next=snap(n);CHECK(!next.empty());w.reset();
 auto load=[&](){return World(df_load(before.data(),uint32_t(before.size())),df_destroy);};
 World control=load();CHECK(control&&snap(control.get())==before&&!df_journal_begin(control.get()));
 CHECK(!control->burial->size()&&control->strict_falling_impact_pending());
 auto begin=scalar_allocations;auto started=std::chrono::steady_clock::now();int rc=df_step(control.get(),1);
 auto ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-started).count();
 size_t count=scalar_allocations-begin;
 CHECK(!rc&&count>8&&snap(control.get())==after&&df_journal_count(control.get())==0&&control->burial->buried(victim));
 CHECK(!df_step(control.get(),1)&&snap(control.get())==next&&!df_audit_logistics(control.get()));
 control.reset();
 std::set<size_t> points;
 if(maximum){for(size_t k:{size_t(0),size_t(1),count/4,count/2,count-2,count-1})points.insert(k);}
 else for(size_t k=0;k<count;++k)points.insert(k);
 unsigned rejected=0,completed=0;
 for(size_t k:points){
  World clone=load();CHECK(clone&&!df_journal_begin(clone.get()));
  arm_lifecycle_fault("first_impact_public_tick",long(k));
  int rc=df_step(clone.get(),1);disarm_lifecycle_fault();
  if(rc){
   CHECK(rc==-3&&clone->s.tick==tick&&snap(clone.get())==before&&df_journal_count(clone.get())==0&&
    !clone->burial->size()&&clone->items[slot].tile==source&&!clone->solid(cell)&&!df_audit_logistics(clone.get()));
   ++rejected;CHECK(!df_step(clone.get(),1));
  }else ++completed;
  CHECK(snap(clone.get())==after&&df_journal_count(clone.get())==0&&!df_audit_logistics(clone.get()));
  CHECK(!df_step(clone.get(),1)&&snap(clone.get())==next&&!df_audit_logistics(clone.get()));
 }
 CHECK(rejected>0&&rejected+completed==points.size()&&(maximum||points.size()==count));
 // A two-tick call commits the first impact, then fails at the first
 // allocation of the next protected tick. The committed prefix must survive.
 World prefix=load();CHECK(prefix&&!df_journal_begin(prefix.get()));
 arm_lifecycle_fault("first_impact_committed_prefix",long(count));
 int prefixRC=df_step(prefix.get(),2);disarm_lifecycle_fault();
 CHECK(prefixRC==-3&&prefix->s.tick==tick+1&&snap(prefix.get())==after&&df_journal_count(prefix.get())==0&&!df_audit_logistics(prefix.get()));
 CHECK(!df_step(prefix.get(),1)&&snap(prefix.get())==next&&!df_audit_logistics(prefix.get()));
 prefix.reset();
 World replay(df_replay(fresh.data(),uint32_t(fresh.size()),commands.data(),int(commands.size()),tick+2),df_destroy);
 CHECK(replay&&snap(replay.get())==next&&!df_audit_logistics(replay.get()));
 std::cout<<"FIRST_IMPACT cells="<<replay->tiles.size()<<" tick="<<tick+1<<" victim="<<victim<<" uid="<<uid
  <<" exhaustive="<<!maximum<<" allocations="<<count<<" tested="<<points.size()<<" rejected="<<rejected<<" completed="<<completed
  <<" tick_ms="<<ms<<" peak_bytes="<<peak_rss()<<" rollback=PASS live_journal=PASS retry=PASS next_tick=PASS committed_prefix=PASS replay=PASS\n";
 return 0;
}
int main(int argc,char** argv){
 lifecycle_diagnostics();std::cout<<std::unitbuf;std::cerr<<std::unitbuf;
 std::string mode=argc>1?argv[1]:"firstImpactSmall";
 int rc=mode=="firstImpactSmall"?first_impact(false):mode=="firstImpactMax"?first_impact(true):1;
 if(!rc)std::cout<<"PASS Stage568 "<<mode<<"\n";return rc;
}
