#define FE_STAGE533_NO_MAIN
#include "../stage533/qualification.cpp"

static int integrated_recovery(){
 // Actual floor-kit impact with full structural/overload modes, then two
 // independent wall failures, clearance and original-kit reconstruction.
 DFConfig cfg{8,8,8,3,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();
 auto initial=snap(n);CHECK(!initial.empty()&&!df_journal_begin(n)&&modes(n));
 int z=n->dwarves[0].z;
 CHECK(!df_designate_structural_wall(n,5,5,z,4)&&!df_supply_structural_item(n,4,0,0,z)&&wait_built(n,5,5,z,7,1));
 CHECK(!df_designate_structural_wall(n,1,1,z,4)&&!df_supply_structural_item(n,4,0,0,z)&&wait_built(n,1,1,z,7,2));
 const int x=3,y=2,top=n->index(x,y,z),bottom=n->index(x,y,z-1);
 CHECK(!df_fluid_excavate(n,x,y+1,z-1)&&!df_set_stairs(n,x,y+1,z)&&!df_set_stairs(n,x,y+1,z-1));
 CHECK(!df_designate_structural_infrastructure(n,x,y,z,1,1)&&!df_supply_structural_item(n,4,0,1,z)&&wait_built(n,x,y,z,11,3));
 // Suppress only the intentionally excavated victim floor, not either wall.
 CHECK(!df_set_reconstruction_enabled(n,x,y,z,0));
 CHECK(!df_designate_structural_stockpile(n,0,3,z)&&!df_supply_structural_item(n,7,x,y,z));
 int victim=0;
 for(int i=0;i<300&&!victim;++i){
  CHECK(!df_step(n,1)&&!df_audit_logistics(n));
  for(const auto& item:n->items)if(item.uid==4&&item.state==2&&item.tile==top)victim=item.worker;
 }
 CHECK(victim>0&&!df_fluid_excavate(n,x,y,z-1)&&n->destroyedSurfaces.count(top));
 bool assigned=false;
 for(int i=0;i<100&&!assigned;++i){
  CHECK(!df_step(n,1)&&!df_audit_logistics(n));
  assigned=n->burial&&n->burial->buried(victim)&&!n->rescueJobs.jobs().empty();
 }
 CHECK(assigned&&n->solid(bottom));
 // All interventions end at activation. Storage is added only after the
 // observed physical burial to avoid perturbing the preceding haul.
 CHECK(reserve_recovery_storage(n,z,16));
 std::set<int> loads;
 for(auto pos:std::array<std::pair<int,int>,2>{{{5,5},{1,1}}}){
  for(int i=0;i<(pos.first==5?7:5);++i){
   CHECK(!df_supply_structural_item(n,7,pos.first,pos.second,z+1));
   CHECK(loads.insert(n->public_id(int(n->items.size()-1))).second);
  }
 }
 CHECK(loads.size()==12);
 const int a=n->index(5,5,z),b=n->index(1,1,z);
 int tile=-1,uid=0;uint64_t excess=0;
 CHECK(get(n,tile,uid,excess)&&tile==a&&uid==1);
 CHECK(!df_set_automatic_overload(n,1));
 int journal=df_journal_count(n);auto active=snap(n);auto rescueStart=n->s.tick;
 CHECK(!automatic_overload_boundary(n)&&snap(n)==active&&df_journal_count(n)==journal);
 CHECK(checkpoint(n)&&replay_equal(n,initial));
 World restored(df_load(active.data(),uint32_t(active.size())),df_destroy);CHECK(restored&&snap(restored.get())==active);
 auto live=[&](int xx,int yy,int id){int r=0,u=0;return df_get_construction_provenance(n,xx,yy,z,&r,&u)==2&&r==7&&u==id;};
 auto pending=[&](int xx,int yy,int id){int r=0,u=0;return df_get_construction_provenance(n,xx,yy,z,&r,&u)==4&&r==7&&u==id;};
 int first=-1,second=-1,recovered=-1;bool concurrent=false;size_t peak=0;unsigned deferred=0;
 for(int i=0;i<800;++i){
  bool wasActive=rescue_active(n);
  CHECK(!df_step(n,1)&&!df_step(restored.get(),1)&&!df_audit_logistics(n)&&!df_audit_logistics(restored.get())&&snap(n)==snap(restored.get())&&df_journal_count(n)==journal);
  if(wasActive&&first<0){++deferred;CHECK(n->solid(a)&&n->solid(b));}
  if(recovered<0&&!n->burial->buried(victim)&&n->rescueRecovered>0){CHECK(n->dwarves[victim-1].health>0);recovered=n->s.tick;}
  if(first<0&&!n->solid(a)){CHECK(recovered>0&&!wasActive&&n->solid(b)&&pending(5,5,1));first=n->s.tick;CHECK(checkpoint(n)&&replay_equal(n,initial));}
  if(second<0&&!n->solid(b)){CHECK(first>0&&!wasActive&&pending(1,1,2));second=n->s.tick;CHECK(checkpoint(n)&&replay_equal(n,initial));}
  concurrent|=pending(5,5,1)&&pending(1,1,2);
  size_t carrying=0;for(size_t slot=0;slot<n->items.size();++slot)if(n->items[slot].state==2&&(n->public_id(int(slot))==1||n->public_id(int(slot))==2))++carrying;
  peak=std::max(peak,carrying);
  if(i%25==0)std::cout<<"INTEGRATED_PROGRESS tick="<<n->s.tick<<" recovered="<<recovered<<" first="<<first<<" second="<<second<<" pending="<<pending(5,5,1)<<","<<pending(1,1,2)<<" carried="<<carrying<<"\n";
  if(second>0&&live(5,5,1)&&live(1,1,2))break;
 }
 CHECK(deferred>0&&recovered>=int(rescueStart)&&first>recovered&&second>first&&concurrent&&peak>0&&live(5,5,1)&&live(1,1,2));
 for(int i=0;i<20;++i){
  CHECK(!df_step(n,1)&&!df_step(restored.get(),1)&&!df_audit_logistics(n)&&snap(n)==snap(restored.get()));
  CHECK(live(5,5,1)&&live(1,1,2));
 }
 CHECK(get(n,tile,uid,excess)&&tile==-1&&!uid&&!excess);
 std::vector<DFItem> cargo(df_copy_items(n,nullptr,0));CHECK(df_copy_items(n,cargo.data(),int(cargo.size()))==int(cargo.size()));
 for(auto v:cargo)if(v.type==7)loads.erase(v.id);
 CHECK(loads.empty()&&n->dwarves[victim-1].health>0&&!n->burial->buried(victim)&&!rescue_active(n));
 CHECK(df_journal_count(n)==journal&&checkpoint(n)&&replay_equal(n,initial)&&paged_exact(n));
 std::vector<DFCommand> commands(journal);CHECK(df_journal_copy(n,commands.data(),journal)==journal);for(auto c:commands)CHECK(c.kind!=206);
 std::cout<<"INTEGRATED_RECOVERY deferred="<<deferred<<" victim="<<victim<<" recovered_tick="<<recovered<<" first_root="<<first<<" second_root="<<second<<" peak_carriers="<<peak<<" original_kits=PASS cargo=PASS stable_ticks=20 replay=PASS\n";
 return 0;
}
int main(int argc,char** argv){
 std::cout<<std::unitbuf;std::cerr<<std::unitbuf;std::string mode=argc>1?argv[1]:"integrated";
 int rc=mode=="integrated"?integrated_recovery():mode=="recovery"?recovery_pair():mode=="overlap"?overlapping_rescue():1;
 if(!rc)std::cout<<"PASS Stage534 "<<mode<<'\n';return rc;
}
