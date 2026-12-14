#define FE_STAGE542_NO_MAIN
#include "../stage542/qualification.cpp"
static bool project_modes(DFWorld* w){
 return modes(w)&&!df_enable_structural_history(w)&&!df_enable_strict_repair_claims(w)&&!df_enable_fair_construction_scheduling(w)&&!enable_construction_projects(w);
}
static int mixed(){
 DFConfig cfg{24,24,8,8,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();
 auto origin=snap(n);CHECK(!origin.empty()&&!df_journal_begin(n)&&project_modes(n));
 int z=n->dwarves[0].z;std::array<std::pair<int,int>,8> sites{};std::array<int,8> recipes{};
 std::set<int> occupied;
 // Select independently supported workfaces; a pending support cannot
 // satisfy the existing construction preflight.
 for(int r=7;r<=14;++r){
  bool found=false;
  for(int y=3;y<21&&!found;++y)for(int x=3;x<20&&!found;++x){
   int a=n->index(x,y,z),b=n->index(x+1,y,z);
   if(occupied.count(a)||occupied.count(b)||n->bridge_footprint(a)||construction_pair_preflight(n,a,b,r,false,false))continue;
   bool separated=true;for(int t:occupied)if(n->distance(a,t)<3||n->distance(b,t)<3)separated=false;
   for(auto d:n->dwarves)if(n->index(d.x,d.y,d.z)==a||n->index(d.x,d.y,d.z)==b)separated=false;
   if(!separated)continue;
   sites[r-7]={a,b};recipes[r-7]=r;occupied.insert(a);occupied.insert(b);found=true;
  }
  CHECK(found);
 }
 auto cp=snap(n);uint32_t id=99;auto bad=recipes;bad[7]=15;
 CHECK(designate_construction_blueprint(n,1,sites.data(),8,nullptr,0,&id,bad.data())==-1&&id==99&&snap(n)==cp);
 CHECK(!designate_construction_blueprint(n,1,sites.data(),8,nullptr,0,&id,recipes.data())&&id==1);
 auto p=n->constructionProjects->find(id);CHECK(p&&p->targets.size()==8&&n->constructionProjects->typed()&&n->constructionProjects->encode()[0]==2);
 for(size_t i=0;i<8;++i){int stage=n->explicit_construction_stage(int(p->targets[i]));CHECK(stage>=0&&uint32_t(n->structuralWorkshops.at(stage).recipe)==p->recipe_at(i));}
 CHECK(checkpoint(n)&&!df_audit_logistics(n));
 for(int i=0;i<8;++i)CHECK(!df_supply_structural_item(n,4,1+i%4,1+i/4,z));
 for(int t=0;t<12;++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));
 for(auto v:n->items)CHECK(v.state==0||v.state==3);
 CHECK(!df_activate_construction_project(n,id));
 uint32_t info[7]{};bool partial=false;
 for(int t=0;t<1200;++t){
  CHECK(df_copy_construction_project_info(n,id,info,7)==7);
  if(info[4]==8)break;
  if(info[4]&&!partial){auto before=snap(n);CHECK(df_cancel_construction_project(n,id)==-2&&df_complete_construction_project(n,id)==-2&&snap(n)==before&&checkpoint(n));partial=true;}
  CHECK(!df_step(n,1)&&!df_audit_logistics(n));
 }
 CHECK(partial&&info[4]==8&&!df_complete_construction_project(n,id));
 std::set<int> uids;for(int i=0;i<8;++i){auto pos=n->pos(sites[i].first);int r=0,u=0;CHECK(df_get_construction_provenance(n,pos[0],pos[1],pos[2],&r,&u)==2&&r==recipes[i]&&u>0&&uids.insert(u).second);}
 CHECK(uids.size()==8&&n->items.size()==8&&checkpoint(n)&&replay_equal(n,origin));
 auto commands=journal_of(n);bool changed=false;for(auto& c:commands)if(c.kind==213&&c.b>=8){c.b=0;changed=true;break;}
 CHECK(changed);World invalid(df_replay(origin.data(),uint32_t(origin.size()),commands.data(),int(commands.size()),n->s.tick),df_destroy);CHECK(!invalid);
 std::cout<<"PASS Stage581 mixed recipes=8 unique_kits=8 partial_completion=PASS draft_gate=PASS checkpoint_replay=PASS typed_frame_rejection=PASS tick="<<n->s.tick<<"\n";return 0;
}
static bool reject_registry(const std::vector<uint32_t>& v){try{(void)fortress::ConstructionProjects::decode(v,128);return false;}catch(const std::invalid_argument&){return true;}}
static int codec(){
 using R=fortress::ConstructionProjects;R r(128);
 CHECK(r.create(1,{8,4})==1);auto legacy=r.encode();CHECK(legacy[0]==1&&R::decode(legacy,128).encode()==legacy);
 CHECK(!r.create(1,{10,9},{},{8,9})&&!r.create(1,{9},{},{15})&&r.encode()==legacy);
 CHECK(r.create(2,{9,10},{1},{8,14})==2);auto typed=r.encode();CHECK(typed[0]==2&&typed.size()==r.encoded_words());
 auto q=R::decode(typed,128);CHECK(q.encode()==typed&&q.find(1)->recipe_at(0)==7&&q.find(2)->recipe_at(0)==8&&q.find(2)->recipe_at(1)==14);
 for(size_t i=0;i<typed.size();++i){auto bad=typed;bad.resize(i);CHECK(reject_registry(bad));}
 auto bad=typed;bad.back()=15;CHECK(reject_registry(bad));bad=typed;bad[bad.size()-1]=7;bad[bad.size()-2]=7;CHECK(reject_registry(bad));
 CHECK(q.cancel(2)&&R::decode(q.encode(),128).find(2)->recipe_at(1)==14);
 std::cout<<"PASS Stage581 codec v1_exact=PASS v2_roundtrip=PASS recipe_bounds=PASS terminal_recipe=PASS truncations="<<typed.size()<<"\n";return 0;
}
int main(int argc,char** argv){std::string mode=argc>1?argv[1]:"mixed";return mode=="mixed"?mixed():mode=="codec"?codec():1;}
