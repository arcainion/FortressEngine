#define FE_STAGE542_NO_MAIN
#include "../stage542/qualification.cpp"

static bool project_modes(DFWorld* w){
 return modes(w)&&!df_enable_structural_history(w)&&!df_enable_strict_repair_claims(w)&&!df_enable_fair_construction_scheduling(w)&&!enable_construction_projects(w);
}
static int blueprint(){
 DFConfig cfg{16,16,8,4,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();
 auto origin=snap(n);CHECK(!origin.empty()&&!df_journal_begin(n)&&project_modes(n));
 int z=n->dwarves[0].z,a=n->index(7,7,z),b=n->index(11,7,z),c=n->index(7,11,z);
 int sa=n->index(8,7,z),sb=n->index(12,7,z),sc=n->index(8,11,z);
 std::pair<int,int> sites[2]={{b,sb},{a,sa}},ordered[2]={{a,sa},{b,sb}};
 auto start=snap(n);World twin(df_load(start.data(),uint32_t(start.size())),df_destroy);CHECK(twin&&!df_journal_begin(twin.get()));
 int j=df_journal_count(n);uint32_t id=999,other=0;
 std::pair<int,int> overlap[2]={{a,sa},{n->index(9,7,z),sa}};
 std::pair<int,int> cross[2]={{a,sa},{sa,n->index(9,7,z)}};
 std::pair<int,int> invalid[2]={{a,sa},{b,-1}};
 CHECK(designate_construction_blueprint(n,1,overlap,2,nullptr,0,&id)==-1);
 CHECK(designate_construction_blueprint(n,1,cross,2,nullptr,0,&id)==-1);
 CHECK(designate_construction_blueprint(n,1,invalid,2,nullptr,0,&id)==-1);
 uint32_t missing=77;CHECK(designate_construction_blueprint(n,1,sites,2,&missing,1,&id)==-2);
 CHECK(id==999&&snap(n)==start&&df_journal_count(n)==j);
 CHECK(!designate_construction_blueprint(n,1,sites,2,nullptr,0,&id)&&id==1);
 CHECK(!designate_construction_blueprint(twin.get(),1,ordered,2,nullptr,0,&other)&&other==1&&snap(n)==snap(twin.get()));
 auto commands=journal_of(n),canonical=journal_of(twin.get());
 CHECK(commands.size()==size_t(j+5)&&canonical.size()==5);
 CHECK(command_equal(std::vector<DFCommand>(commands.begin()+j,commands.end()),canonical));
 CHECK(n->explicit_construction_stage(a)==sa&&n->explicit_construction_stage(b)==sb&&n->project_draft_target(a)&&n->project_draft_target(b));
 auto before=snap(n);j=df_journal_count(n);CHECK(designate_construction_blueprint(n,1,sites,2,nullptr,0,&id)==-2&&snap(n)==before&&df_journal_count(n)==j&&id==1);
 std::pair<int,int> dependent={c,sc};uint32_t second=0;
 CHECK(!designate_construction_blueprint(n,9,&dependent,1,&id,1,&second)&&second==2);
 CHECK(change_construction_project(n,second,215)==-2);
 CHECK(!df_supply_structural_item(n,4,1,1,z)&&!df_supply_structural_item(n,4,1,2,z)&&!df_supply_structural_item(n,4,2,1,z));
 for(int t=0;t<12;++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));
 for(const auto& v:n->items)CHECK(v.state==0||v.state==3);
 CHECK(!change_construction_project(n,id,215));
 auto built=[&](int t){auto p=n->pos(t);int r=0,u=0;return df_get_construction_provenance(n,p[0],p[1],p[2],&r,&u)==2&&r==7&&u>0;};
 bool overlapSeen=false;World restored(nullptr,df_destroy);
 for(int t=0;t<500&&!(built(a)&&built(b));++t){
  CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&!built(c));
  if(restored)CHECK(!df_step(restored.get(),1)&&snap(n)==snap(restored.get()));
  unsigned held=0;for(auto v:n->items)held+=v.state==1||v.state==2;
  if(!overlapSeen&&held>=2){auto cp=snap(n);restored.reset(df_load(cp.data(),uint32_t(cp.size())));CHECK(restored&&snap(restored.get())==cp);overlapSeen=true;}
 }
 CHECK(overlapSeen&&built(a)&&built(b)&&!built(c)&&!change_construction_project(n,id,216)&&!change_construction_project(n,second,215));
 for(int t=0;t<500&&!built(c);++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));
 CHECK(built(c)&&!change_construction_project(n,second,216)&&checkpoint(n)&&replay_equal(n,origin));
 std::cout<<"PASS Stage578 blueprint canonical_order=PASS overlap_rejection=PASS dependency=PASS concurrent_workers=PASS checkpoint_replay=PASS tick="<<n->s.tick<<"\n";return 0;
}
static int blueprint_faults(){
 DFConfig cfg{16,16,8,2,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();CHECK(project_modes(n));
 int z=n->dwarves[0].z;std::pair<int,int> sites[2]={{n->index(7,7,z),n->index(8,7,z)},{n->index(11,7,z),n->index(12,7,z)}};
 auto cp=snap(n);CHECK(!cp.empty());World ctrl(df_load(cp.data(),uint32_t(cp.size())),df_destroy);CHECK(ctrl&&!df_journal_begin(ctrl.get()));
 uint32_t id=0;size_t base=scalar_allocations;CHECK(!designate_construction_blueprint(ctrl.get(),1,sites,2,nullptr,0,&id)&&id==1);
 size_t allocs=scalar_allocations-base;auto expected=snap(ctrl.get());auto commands=journal_of(ctrl.get());CHECK(allocs>16&&commands.size()==5);
 std::set<size_t> points;for(size_t i=0;i<12;++i)points.insert(i);for(size_t i=1;i<=12;++i)points.insert(allocs-i);for(size_t i=1;i<16;++i)points.insert(allocs*i/16);
 unsigned rejected=0,completed=0;
 for(auto k:points){
  World q(df_load(cp.data(),uint32_t(cp.size())),df_destroy);CHECK(q&&!df_journal_begin(q.get()));id=999;
  arm_lifecycle_fault("blueprint",long(k));int rc=designate_construction_blueprint(q.get(),1,sites,2,nullptr,0,&id);disarm_lifecycle_fault();
  if(rc){++rejected;CHECK(rc==-3&&id==999&&snap(q.get())==cp&&df_journal_count(q.get())==0&&q->constructionProjects->next_id()==1&&!df_audit_logistics(q.get()));CHECK(!designate_construction_blueprint(q.get(),1,sites,2,nullptr,0,&id));}
  else ++completed;
  CHECK(id==1&&snap(q.get())==expected&&command_equal(journal_of(q.get()),commands)&&!df_audit_logistics(q.get()));
 }
 CHECK(rejected>=8);std::cout<<"PASS Stage578 faults allocations="<<allocs<<" sampled="<<points.size()<<" rejected="<<rejected<<" completed="<<completed<<" rollback_retry=PASS\n";return 0;
}
// Write one little-endian word, independent of host endianness. The bounds
// check prevents the corruption fixture from writing beyond its checkpoint.
static void stage578_patch32(std::vector<uint8_t>& bytes,size_t off,uint32_t value){
 if(off>bytes.size()||bytes.size()-off<4)throw std::out_of_range("Stage578 word offset");
 for(size_t i=0;i<4;++i)bytes[off+i]=uint8_t(value>>(8*i));
}
static int corrupt(){
 std::vector<uint8_t> helper(6,0xaa);stage578_patch32(helper,1,0x12345678u);
 CHECK((helper==std::vector<uint8_t>{0xaa,0x78,0x56,0x34,0x12,0xaa}));
 for(size_t off:{size_t(3),size_t(-1)}){bool caught=false;try{stage578_patch32(helper,off,0);}catch(const std::out_of_range&){caught=true;}CHECK(caught);}
 DFConfig cfg{16,16,8,2,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();CHECK(project_modes(n));
 int z=n->dwarves[0].z,a=n->index(7,7,z),b=n->index(11,7,z);std::pair<int,int> sites[2]={{a,n->index(8,7,z)},{b,n->index(12,7,z)}};
 uint32_t id=0;CHECK(!designate_construction_blueprint(n,1,sites,2,nullptr,0,&id));
 auto cp=snap(n);CHECK(!cp.empty()&&cp[4]==173&&checkpoint(n));
 // Header: magic, envelope, inner length, word count. Registry begins at 16.
 // Registry: version, tiles, next ID, records, id, priority, state, targets, deps, target0,target1.
 auto reject_word=[&](size_t word,uint32_t v){auto bad=cp;stage578_patch32(bad,word*4,v);stage578_patch32(bad,bad.size()-4,checksum(bad.data(),bad.size()-4));World q(df_load(bad.data(),uint32_t(bad.size())),df_destroy);return !q;};
 CHECK(reject_word(1,174)&&reject_word(2,1)&&reject_word(3,0)&&reject_word(4,2)&&reject_word(5,1)&&reject_word(6,99)&&reject_word(7,257)&&reject_word(8,0)&&reject_word(9,256)&&reject_word(10,4)&&reject_word(11,33)&&reject_word(12,65)&&reject_word(13,uint32_t(b))&&reject_word(14,uint32_t(b+1)));
 auto bad=cp;bad.back()^=1;World crc(df_load(bad.data(),uint32_t(bad.size())),df_destroy);CHECK(!crc);
 for(size_t cut:{size_t(0),size_t(8),size_t(16),cp.size()-1}){World truncated(df_load(cp.data(),uint32_t(cut)),df_destroy);CHECK(!truncated);}
 CHECK(snap(n)==cp&&checkpoint(n));
 std::cout<<"PASS Stage578 corrupt checksummed_mutations=14 checksum=PASS truncations=4 physical_membership=PASS word_helper=PASS\n";return 0;
}
int main(int argc,char** argv){lifecycle_diagnostics();std::cout<<std::unitbuf;std::cerr<<std::unitbuf;std::string mode=argc>1?argv[1]:"blueprint";return mode=="blueprint"?blueprint():mode=="faults"?blueprint_faults():mode=="corrupt"?corrupt():1;}
