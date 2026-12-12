#define FE_STAGE544_NO_MAIN
#include "../stage544/qualification.cpp"

static int public_group(){
 DFConfig cfg{16,16,8,3,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();
 auto origin=snap(n);CHECK(!origin.empty()&&!df_journal_begin(n)&&modes(n)&&!df_enable_structural_history(n));
 int z=n->dwarves[0].z,a=n->index(5,5,z),b=n->index(10,5,z),sa=n->index(5,6,z),sb=n->index(10,6,z);
 CHECK(!df_designate_structural_wall(n,5,5,z,4)&&!df_designate_structural_wall(n,10,5,z,4));
 CHECK(!df_supply_structural_item(n,4,1,1,z)&&!df_supply_structural_item(n,4,2,1,z));
 int ia=-1,ib=-1;
 for(int t=0;t<300;++t){
  CHECK(!df_step(n,1)&&!df_audit_logistics(n));ia=ib=-1;
  for(int i=0;i<int(n->items.size());++i){const auto& v=n->items[i];if(v.state==2){if(v.destination==sa)ia=i;if(v.destination==sb)ib=i;}}
  if(ia>=0&&ib>=0)break;
 }
 CHECK(ia>=0&&ib>=0&&ia!=ib&&n->items[ia].worker!=n->items[ib].worker);
 DFPoint sites[2]={{5,5,z},{10,5,z}},dupes[2]={{5,5,z},{5,5,z}},absent[2]={{5,5,z},{0,0,z}},bad[2]={{5,5,z},{-1,0,z}};
 auto cp=snap(n);auto j=journal_of(n);
 forbid_alloc=true;
 int r1=df_abandon_structural_construction_group(n,dupes,2),r2=df_abandon_structural_construction_group(n,absent,2),r3=df_abandon_structural_construction_group(n,bad,2),r4=df_abandon_structural_construction_group(n,nullptr,2),r5=df_abandon_structural_construction_group(n,sites,33),r6=df_abandon_structural_construction_group(n,sites,0);
 forbid_alloc=false;
 CHECK(r1==-1&&r2==-2&&r3==-1&&r4==-1&&r5==-1&&r6==-1&&snap(n)==cp&&command_equal(j,journal_of(n)));
 auto apply=[&](DFWorld* q){return df_abandon_structural_construction_group(q,sites,2);};
 CHECK(!group_faults(n,apply,"public_framed_group",3,true));
 World seq(df_load(cp.data(),uint32_t(cp.size())),df_destroy);CHECK(seq&&!edit(seq.get(),a,false)&&!edit(seq.get(),b,false));
 int pa=n->items[ia].tile,pb=n->items[ib].tile;
 CHECK(!apply(n)&&snap(n)==snap(seq.get())&&released_site(n,a,sa)&&released_site(n,b,sb)&&n->items[ia].tile==pa&&n->items[ib].tile==pb&&n->items[ia].state==0&&n->items[ib].state==0);
 auto full=journal_of(n);CHECK(full.size()==j.size()+3);
 std::vector<DFCommand> frame(full.end()-3,full.end());
 CHECK(frame[0].kind==208&&frame[0].a==2&&frame[1].kind==209&&frame[1].a==a&&frame[2].kind==209&&frame[2].a==b&&frame[0].tick==frame[1].tick&&frame[1].tick==frame[2].tick);
 auto reject=[&](const std::vector<DFCommand>& v){World q(df_replay(cp.data(),uint32_t(cp.size()),v.data(),int(v.size()),n->s.tick),df_destroy);return !q;};
 for(size_t k=1;k<frame.size();++k)CHECK(reject(std::vector<DFCommand>(frame.begin(),frame.begin()+k)));
 CHECK(reject(std::vector<DFCommand>(frame.begin()+1,frame.end())));
 for(int k=0;k<9;++k){auto q=frame;
  switch(k){case 0:q[0].a=0;break;case 1:q[0].a=33;break;case 2:q[0].b=1;break;case 3:q[1].kind=127;break;case 4:q[2].tick++;break;case 5:q[1].c=1;break;case 6:q[2].a=q[1].a;break;case 7:q[2].a=-1;break;case 8:q[2].a=n->index(0,0,z);break;}
  CHECK(reject(q));
 }
 CHECK(checkpoint(n)&&replay_equal(n,origin));
 CHECK(!df_designate_structural_wall(n,5,5,z,4)&&!df_designate_structural_wall(n,10,5,z,4));
 int cr=0,cu=0,fr=0,fu=0;
 for(int t=0;t<500;++t){if(df_get_construction_provenance(n,5,5,z,&cr,&cu)==2&&df_get_construction_provenance(n,10,5,z,&fr,&fu)==2)break;CHECK(!df_step(n,1)&&!df_audit_logistics(n));}
 CHECK(cr==7&&fr==7&&cu!=fu&&std::set<int>({cu,fu})==std::set<int>({1,2})&&n->items.size()==2&&checkpoint(n)&&replay_equal(n,origin)&&paged_exact(n));
 std::cout<<"PUBLIC_GROUP frame=208,209,209 malformed_rejected=12 invalid_inputs=6 canonical_legacy_equivalence=PASS physical_uid_set=PASS replay=PASS tick="<<n->s.tick<<"\n";return 0;
}
// A deliberately synthetic journal prefix isolates the exact cap boundary;
// physical sites are admitted via the real public API. Only the suffix is
// replayed; the synthetic prefix is not a historical replay receipt.
static int maximum_group(){
 DFConfig cfg{32,32,8,3,42};World w(df_create(&cfg),df_destroy);CHECK(w);auto n=w.get();
 CHECK(modes(n)&&!df_enable_structural_history(n));
 int z=n->dwarves[0].z;std::vector<DFPoint> sites;
 for(int y=2;y<30&&sites.size()<32;y+=3)for(int x=2;x<30&&sites.size()<32;x+=3){
  if(df_designate_structural_wall(n,x,y,z,4)==0){CHECK(state(n,x,y,z,1,7,0));sites.push_back({x,y,z});}
 }
 CHECK(sites.size()==32&&!df_audit_logistics(n));auto cp=snap(n);CHECK(!cp.empty()&&!df_journal_begin(n));
 DFCommand marker{n->s.tick,127,0,0,0};
 n->journal.assign(999968,marker);
 CHECK(df_abandon_structural_construction_group(n,sites.data(),32)==-2&&n->recording&&n->journal.size()==999968&&snap(n)==cp);
 CHECK(std::all_of(n->journal.begin(),n->journal.end(),[&](const DFCommand& c){return c.tick==marker.tick&&c.kind==marker.kind&&c.a==0&&c.b==0&&c.c==0;}));
 n->journal.pop_back();
 CHECK(!df_abandon_structural_construction_group(n,sites.data(),32)&&n->recording&&n->journal.size()==1000000&&!df_audit_logistics(n));
 CHECK(std::all_of(n->journal.begin(),n->journal.begin()+999967,[&](const DFCommand& c){return c.tick==marker.tick&&c.kind==marker.kind&&c.a==0&&c.b==0&&c.c==0;}));
 const auto* frame=n->journal.data()+999967;CHECK(frame[0].tick==n->s.tick&&frame[0].kind==208&&frame[0].a==32&&!frame[0].b&&!frame[0].c);
 for(int i=0;i<32;++i){auto p=sites[i];CHECK(state(n,p.x,p.y,p.z,0,0,0)&&frame[i+1].tick==n->s.tick&&frame[i+1].kind==209&&frame[i+1].a==n->index(p.x,p.y,p.z)&&!frame[i+1].b&&!frame[i+1].c);}
 auto after=snap(n);World rp(df_replay(cp.data(),uint32_t(cp.size()),frame,33,n->s.tick),df_destroy);CHECK(rp&&snap(rp.get())==after&&!df_audit_logistics(rp.get())&&checkpoint(n));
 World silent(df_load(cp.data(),uint32_t(cp.size())),df_destroy);CHECK(silent&&!silent->recording&&!df_abandon_structural_construction_group(silent.get(),sites.data(),32)&&!df_journal_count(silent.get())&&snap(silent.get())==after);
 std::cout<<"PUBLIC_GROUP_CAP sites=32 journal=1000000 insufficient_space_rollback=PASS exact_capacity=PASS suffix_replay=PASS recording_disabled=PASS\n";return 0;
}
int main(){lifecycle_diagnostics();std::cout<<std::unitbuf;std::cerr<<std::unitbuf;int rc=public_group();if(!rc)rc=maximum_group();if(!rc)std::cout<<"PASS Stage546 public group\n";return rc;}
