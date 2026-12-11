#define FE_STAGE535_NO_MAIN
#include "../stage535/qualification.cpp"

static int repeated_recovery(){
 DFConfig cfg{64,64,17,3,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();CHECK(modes(n));
 int z=n->dwarves[0].z;
 for(int x:{1,5})CHECK(!df_designate_structural_wall(n,x,1,z,4)&&!df_supply_structural_item(n,4,0,0,z)&&wait_built(n,x,1,z,7,x==1?1:2));
 CHECK(!df_designate_structural_wall(n,5,5,z,4)&&!df_supply_structural_item(n,4,0,0,z)&&wait_built(n,5,5,z,7,3));
 CHECK(local_storage(n,z,32));
 while(n->s.tick%10)CHECK(!df_step(n,1)&&!df_audit_logistics(n));
 auto origin=snap(n);CHECK(!origin.empty()&&!df_journal_begin(n));
 int a=n->index(1,1,z),b=n->index(5,1,z),c=n->index(5,5,z);
 std::set<int> ids;std::vector<uint8_t> between;int prefix=0;
 for(int wave=0;wave<2;++wave){
  CHECK(n->solid(a)&&n->solid(b)&&n->solid(c)&&wall_identity(n,1,z,2,1)&&wall_identity(n,5,z,2,2));
  while(n->s.tick%10)CHECK(!df_step(n,1)&&!df_audit_logistics(n));
  for(int x:{1,5})for(int i=0;i<(x==1?7:5);++i){
   CHECK(!df_supply_structural_item(n,7,x,1,z+1));
   CHECK(ids.insert(n->public_id(int(n->items.size()-1))).second);
  }
  int tile=-1,uid=0;uint64_t excess=0;CHECK(get(n,tile,uid,excess)&&tile==a&&uid==1);
  if(!wave)CHECK(!df_set_automatic_overload(n,1));
  CHECK(df_get_automatic_overload(n)==1);
  const int j=df_journal_count(n);const auto start=n->s.tick;
  if(!wave){auto before=snap(n);fail_after=0;int rc=df_step(n,1);fail_after=-1;CHECK(rc==-3&&snap(n)==before&&df_journal_count(n)==j);}
  int first=-1,second=-1,ra=-1,rb=-1;bool pendingTogether=false;size_t peak=0;
  for(int t=0;t<800;++t){
   bool active=rescue_active(n);auto previous=n->s.tick;
   CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&df_journal_count(n)==j&&n->solid(c));
   if(first<0&&!n->solid(a)){CHECK(!active&&previous%10==0&&n->solid(b)&&wall_identity(n,1,z,4,1));first=n->s.tick;}
   if(second<0&&!n->solid(b)){CHECK(first>0&&!active&&previous%10==0&&wall_identity(n,5,z,4,2));second=n->s.tick;CHECK(checkpoint(n)&&replay_equal(n,origin));}
   pendingTogether|=wall_identity(n,1,z,4,1)&&wall_identity(n,5,z,4,2);
   size_t carrying=0;std::set<uint32_t> carriers;
   for(const auto& item:n->items)if(item.state==2&&(item.uid==1||item.uid==2)){CHECK(item.worker&&carriers.insert(uint32_t(item.worker)).second);++carrying;}
   peak=std::max(peak,carrying);
   if(second>0&&wall_identity(n,1,z,2,1)&&ra<0)ra=n->s.tick;
   if(second>0&&wall_identity(n,5,z,2,2)&&rb<0)rb=n->s.tick;
   if(t%50==0)std::cout<<"REPEAT_PROGRESS wave="<<wave+1<<" tick="<<n->s.tick<<" failures="<<first<<","<<second<<" rebuilt="<<ra<<","<<rb<<" carriers="<<carrying<<"\n";
   if(ra>0&&rb>0&&n->solid(a)&&n->solid(b))break;
  }
  CHECK(first==int(start+1)&&second==first+10&&pendingTogether&&peak>0&&ra>0&&rb>0);
  for(int t=0;t<20;++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&wall_identity(n,1,z,2,1)&&wall_identity(n,5,z,2,2)&&n->solid(c));
  CHECK(get(n,tile,uid,excess)&&tile==-1&&!uid&&!excess&&paged_exact(n));
  std::vector<DFItem> items(df_copy_items(n,nullptr,0));CHECK(items.size()==ids.size()&&df_copy_items(n,items.data(),int(items.size()))==int(items.size()));
  std::set<int> actual;for(auto v:items)CHECK(v.type==7&&actual.insert(v.id).second);CHECK(actual==ids);
  CHECK(df_journal_count(n)==j&&checkpoint(n)&&replay_equal(n,origin));
  std::cout<<"REPEAT_WAVE wave="<<wave+1<<" failures="<<first<<","<<second<<" rebuilt="<<ra<<","<<rb<<" peak_carriers="<<peak<<" cargo="<<actual.size()<<" stable_ticks=20 original_kits=PASS replay=PASS\n";
  if(!wave){between=snap(n);prefix=j;}
 }
 const int j=df_journal_count(n);std::vector<DFCommand> cmds(j);CHECK(df_journal_copy(n,cmds.data(),j)==j&&prefix>0&&prefix<j);
 int toggles=0;for(auto c:cmds){CHECK(c.kind!=206);toggles+=c.kind==207;}CHECK(toggles==1&&ids.size()==24);
 auto final=snap(n);World suffix(df_replay(between.data(),uint32_t(between.size()),cmds.data()+prefix,j-prefix,n->s.tick),df_destroy);
 CHECK(suffix&&snap(suffix.get())==final&&!df_audit_logistics(suffix.get()));
 CHECK(wall_identity(suffix.get(),1,z,2,1)&&wall_identity(suffix.get(),5,z,2,2));
 std::cout<<"REPEATED_RECOVERY cells="<<n->tiles.size()<<" waves=2 root_failures=4 original_kits=2 cargo=24 continuous_activation=PASS suffix=PASS replay=PASS tick="<<n->s.tick<<"\n";
 return 0;
}
int main(int argc,char** argv){
 std::cout<<std::unitbuf;std::cerr<<std::unitbuf;std::string mode=argc>1?argv[1]:"repeated";
 int rc=mode=="repeated"?repeated_recovery():mode=="dual"?dual_falling_rescue():mode=="medium"?scaled_recovery(false):1;
 if(!rc)std::cout<<"PASS Stage536 "<<mode<<'\n';return rc;
}
