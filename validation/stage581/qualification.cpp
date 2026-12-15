#define FE_STAGE542_NO_MAIN
#include "../stage542/qualification.cpp"
static bool stage581_project_modes(DFWorld* w){
 return modes(w)&&!df_enable_structural_history(w)&&!df_enable_strict_repair_claims(w)&&!df_enable_fair_construction_scheduling(w)&&!enable_construction_projects(w);
}
static int stage581_mixed_projects(){
 DFConfig cfg{24,24,8,8,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();
 auto origin=snap(n);CHECK(!origin.empty()&&!df_journal_begin(n)&&stage581_project_modes(n));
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
  if(!found)std::cerr<<"Stage581 no independent workface for recipe "<<r<<'\n';
  CHECK(found);
  std::cout<<"Stage581 selected recipe="<<r<<" target="<<sites[r-7].first<<" stage="<<sites[r-7].second<<'\n';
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
 if(info[4]!=8){for(size_t i=0;i<8;++i){auto pos=n->pos(sites[i].first);int r=0,u=0;int status=df_get_construction_provenance(n,pos[0],pos[1],pos[2],&r,&u);std::cerr<<"Stage581 incomplete diagnostic recipe="<<recipes[i]<<" target="<<sites[i].first<<" provenance="<<status<<" uid="<<u<<'\n';}}
 CHECK(partial&&info[4]==8&&!df_complete_construction_project(n,id));
 std::set<int> uids;for(int i=0;i<8;++i){auto pos=n->pos(sites[i].first);int r=0,u=0;CHECK(df_get_construction_provenance(n,pos[0],pos[1],pos[2],&r,&u)==2&&r==recipes[i]&&u>0&&uids.insert(u).second);}
 CHECK(uids.size()==8&&n->items.size()==8&&checkpoint(n)&&replay_equal(n,origin));
 auto commands=journal_of(n);bool changed=false;for(auto& c:commands)if(c.kind==213&&c.b>=8){c.b=0;changed=true;break;}
 CHECK(changed);World invalid(df_replay(origin.data(),uint32_t(origin.size()),commands.data(),int(commands.size()),n->s.tick),df_destroy);CHECK(!invalid);
 std::cout<<"PASS Stage581 mixed recipes=8 unique_kits=8 partial_completion=PASS draft_gate=PASS checkpoint_replay=PASS typed_frame_rejection=PASS tick="<<n->s.tick<<"\n";return 0;
}
int main(int argc,char** argv){std::cout<<std::unitbuf;std::cerr<<std::unitbuf;return argc==2&&std::string(argv[1])=="mixed"?stage581_mixed_projects():1;}
