#define main recovery_test_main
#include "physical_bridge_recovery.cpp"
#undef main
#include <algorithm>
static uint32_t read32(const std::vector<uint8_t>& b,size_t off){uint32_t v=0;for(int i=0;i<4;++i)v|=uint32_t(b.at(off+i))<<(8*i);return v;}
static int active_cancel(bool source=false,bool upper=false,bool replacement=false){
 DFConfig c{12,8,8,replacement?4:2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();auto initial=snap(n);CHECK(!df_journal_begin(n)&&(replacement?thermal_modes(n):modes(n)));std::vector<DFDwarf> ds(c.dwarves);CHECK(df_copy_dwarves(n,ds.data(),c.dwarves)==c.dwarves);int z=ds[0].z;
 auto tick=[&](){return !df_step(n,1)&&!df_audit_logistics(n);};auto prov=[&](int x,int y,int zz,int& r,int& u){return df_get_construction_provenance(n,x,y,zz,&r,&u);};
 for(int y=0;y<8;++y)for(int x=3;x<=6;++x)CHECK(!df_fluid_excavate(n,x,y,z-1));CHECK(!df_fluid_excavate(n,2,2,z-1));
 CHECK(!df_enable_automatic_bridge_spans(n)&&!df_enable_automatic_salvage_access(n)&&!df_enable_managed_salvage_projects(n)&&!df_enable_resilient_salvage_projects(n)&&!df_enable_transactional_support_salvage(n));
 if(source||upper||replacement)CHECK(!df_enable_cascading_bridge_recovery(n));if(replacement)CHECK(!df_enable_clearance_aware_recovery(n));CHECK(!df_designate_bridge_span(n,2,0,7,0,z));for(int i=0;i<4;++i)CHECK(!df_supply_structural_item(n,4,0,0,z));
 auto count=[&](){int sum=0;for(int x=3;x<=6;++x){int r=0,u=0;sum+=prov(x,0,z,r,u)==2;}return sum;};for(int t=0;t<800&&count()!=4;++t)CHECK(tick());CHECK(count()==4);
 int r=0,u=0;CHECK(prov(4,0,z,r,u)==2);int original=u;
 CHECK(!df_set_bridge_span_intent(n,3,0,z,1)&&!df_salvage_bridge_segment(n,4,0,z)&&!df_set_bridge_span_intent(n,3,0,z,0));
 for(int y=5;y<=7;++y)CHECK(!df_designate_structural_stockpile(n,0,y,z));for(int i=0;i<2;++i)CHECK(!df_supply_structural_item(n,4,0,source?7:4,z));
 auto item=[&](int uid){std::vector<DFItem> it(df_copy_items(n,nullptr,0));df_copy_items(n,it.data(),it.size());for(auto v:it)if(v.id==uid)return v;return DFItem{};};
 int kit=0;DFItem v{};for(int t=0;t<400;++t){CHECK(tick());auto b=snap(n);if(read32(b,28)==UINT32_MAX)continue;kit=int(read32(b,upper?44:40)+1);v=item(kit);if(kit>0&&v.state==(source?1:2)&&v.destination==int(read32(b,upper?36:32)))break;}
 CHECK(kit>0&&v.state==(source?1:2)&&v.worker>0&&v.destination==int(read32(snap(n),upper?36:32))&&checkpoint(n));int owner=v.worker;std::cout<<"active haul UID="<<kit<<" worker="<<owner<<"\n";
 CHECK(!df_set_bridge_span_intent(n,3,0,z,1));auto paused=snap(n);CHECK(read32(paused,28)!=UINT32_MAX&&checkpoint(n));
 if(const char* prefix=std::getenv("FE_BRIDGE_FIXTURE")){std::ofstream f(std::string(prefix)+".checkpoint",std::ios::binary);f.write(reinterpret_cast<const char*>(paused.data()),paused.size());CHECK(bool(f));}
 for(int t=0;t<20&&read32(snap(n),28)!=UINT32_MAX;++t)CHECK(tick());CHECK(read32(snap(n),28)==UINT32_MAX&&checkpoint(n));v=item(kit);CHECK(v.state!=4);std::cout<<"cancelled original carrier, state="<<v.state<<" worker="<<v.worker<<"\n";
 if(replacement){CHECK(df_copy_dwarves(n,ds.data(),c.dwarves)==c.dwarves);auto d=ds[owner-1];std::cout<<"previous carrier at "<<d.x<<","<<d.y<<","<<d.z<<" released kit at "<<v.x<<","<<v.y<<","<<v.z<<"\n";if(d.x!=v.x||d.y!=v.y||d.z!=v.z){for(int k=0;k<12;++k)CHECK(!df_add_heat(n,d.x,d.y,d.z));}}CHECK(!df_set_bridge_span_intent(n,3,0,z,0));int replacementOwner=0;for(int t=0;t<900&&count()!=4;++t){CHECK(tick());if(replacement){auto v=item(kit);if((v.state==1||v.state==2)&&v.worker!=owner&&v.worker>0)replacementOwner=v.worker;}}CHECK(count()==4&&prov(4,0,z,r,u)==2&&u==original);if(replacement){std::cout<<"cancelled carrier="<<owner<<" replacement="<<replacementOwner<<" kit="<<kit<<"\n";CHECK(replacementOwner>0);}CHECK(finish(n,initial));return 0;
}
int main(int argc,char** argv){
 if(argc>1&&std::string(argv[1])=="replacement_cancel")return active_cancel(true,false,true);
 if(argc>1&&std::string(argv[1])=="active_cancel")return active_cancel();
 if(argc>1&&std::string(argv[1])=="source_cancel")return active_cancel(true,false);
 if(argc>1&&std::string(argv[1])=="upper_cancel")return active_cancel(false,true);
 bool pier=argc>1&&std::string(argv[1])=="pier";
 DFConfig c{12,8,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();auto initial=snap(n);
 CHECK(df_enable_transactional_support_salvage(nullptr)==-1&&df_enable_transactional_support_salvage(n)==-2&&snap(n)==initial);
 CHECK(!df_journal_begin(n)&&thermal_modes(n));DFDwarf ds[2];CHECK(df_copy_dwarves(n,ds,2)==2);int z=ds[0].z,x=pier?4:2;
 auto tick=[&](){return !df_step(n,1)&&audit(n);};auto prov=[&](int a,int b,int zz,int& r,int& u){return df_get_construction_provenance(n,a,b,zz,&r,&u);};
 for(int y=0;y<8;++y)for(int a=3;a<=6;++a)CHECK(!df_fluid_excavate(n,a,y,z-1));
 CHECK(!df_fluid_excavate(n,2,4,z-1)&&!df_set_stairs(n,2,4,z-1)&&!df_set_stairs(n,2,4,z));
 if(!pier)CHECK(!df_fluid_excavate(n,2,0,z-1));
 CHECK(!df_designate_structural_infrastructure(n,x,0,z-1,pier?2:0,4)&&!df_supply_structural_item(n,4,0,0,z));
 int r=0,u=0;for(int t=0;t<350&&prov(x,0,z-1,r,u)!=2;++t)CHECK(tick());CHECK(prov(x,0,z-1,r,u)==2&&r==14&&u==1);
 CHECK(!df_enable_automatic_bridge_spans(n)&&!df_enable_automatic_salvage_access(n)&&!df_enable_managed_salvage_projects(n)&&!df_enable_resilient_salvage_projects(n));
 auto legacy=snap(n);CHECK(legacy[4]==129&&!df_enable_transactional_support_salvage(n));auto enabled=snap(n);CHECK(enabled[4]==130&&checkpoint(n));DFStats st{};CHECK(!df_get_stats(n,&st));DFCommand bad{st.tick,163,1,0,0};CHECK(!df_replay(legacy.data(),uint32_t(legacy.size()),&bad,1,st.tick));auto jc=df_journal_count(n);CHECK(!df_enable_transactional_support_salvage(n)&&df_journal_count(n)==jc&&snap(n)==enabled);
 CHECK(!df_designate_bridge_span(n,2,0,7,0,z));for(int i=0;i<4;++i)CHECK(!df_supply_structural_item(n,4,0,0,z));
 auto decks=[&](){int sum=0;for(int a=3;a<=6;++a){int rr=0,uu=0;sum+=prov(a,0,z,rr,uu)==2&&rr==13;}return sum;};
 for(int t=0;t<900&&decks()!=4;++t)CHECK(tick());CHECK(decks()==4&&checkpoint(n));
 CHECK(df_copy_dwarves(n,ds,2)==2);std::cout<<"workers before remove: "<<ds[0].z<<","<<ds[1].z<<" top="<<z<<"\n";
 CHECK(ds[0].z==z&&ds[1].z==z);CHECK(!df_remove_stairs(n,2,4,z)&&!df_remove_stairs(n,2,4,z-1));
 if(pier)CHECK(!df_fluid_excavate(n,2,2,z-1));
 for(int y=5;y<=7;++y)CHECK(!df_designate_structural_stockpile(n,0,y,z));
 for(int t=0;t<150&&prov(x,0,z-1,r,u)==2;++t){for(int k=0;k<10;++k)CHECK(!df_add_heat(n,x,0,z-1));CHECK(tick());}
 CHECK(prov(x,0,z-1,r,u)!=2&&u==1&&checkpoint(n));std::cout<<"support destroyed, state="<<prov(x,0,z-1,r,u)<<" deck="<<decks()<<"\n";
 for(int i=0;i<2;++i)CHECK(!df_supply_structural_item(n,4,0,4,z));
 bool project=false,carry=false;int wallRecipe=0,wallUID=0;uint32_t shaft=0,kit1=0,kit2=0;
 for(int t=0;t<1400&&(prov(x,0,z-1,r,u)!=2||decks()!=4);++t){
  for(int a=std::max(0,x-1);a<=x+1;++a)for(int y=0;y<=1;++y)for(int zz=z-1;zz<=z;++zz){DFThermalTile temp{};CHECK(!df_get_thermal_tile(n,a,y,zz,&temp));for(int k=0;k<30&&temp.temperature>300;++k)CHECK(!df_remove_heat(n,a,y,zz)&&!df_get_thermal_tile(n,a,y,zz,&temp));}
  CHECK(tick());auto b=snap(n);if(read32(b,28)!=UINT32_MAX&&!project){project=true;shaft=read32(b,28);kit1=read32(b,40)+1;kit2=read32(b,44)+1;std::cout<<"project lower="<<read32(b,28)<<" kits="<<read32(b,40)+1<<","<<read32(b,44)+1<<"\n";CHECK(kit1>1&&kit2>1&&kit1!=kit2&&checkpoint(n));auto malformed=b;for(int k=0;k<4;++k)malformed[44+k]=malformed[40+k];uint32_t hash=2166136261u;for(size_t k=0;k+4<malformed.size();++k)hash=(hash^malformed[k])*16777619u;for(int k=0;k<4;++k)malformed[malformed.size()-4+k]=uint8_t(hash>>(8*k));World rejected(df_load(malformed.data(),uint32_t(malformed.size())),df_destroy);CHECK(!rejected);CHECK(!df_designate_structural_wall(n,1,1,z,1));}
  std::vector<DFItem> it(df_copy_items(n,nullptr,0));df_copy_items(n,it.data(),it.size());for(auto v:it)if(v.id==1&&v.state==2)carry=true;
 }
 std::cout<<"final support="<<prov(x,0,z-1,r,u)<<" UID="<<u<<" decks="<<decks()<<" project="<<project<<" carried="<<carry<<"\n";
 CHECK(project&&carry&&prov(x,0,z-1,r,u)==2&&u==1&&r==14&&decks()==4);
 CHECK(prov(1,1,z,wallRecipe,wallUID)!=2);int sx=int(shaft%12),sy=int(shaft/12%8),sz=int(shaft/96);CHECK(prov(sx,sy,sz,r,u)==2&&r==8&&u==int(kit1));CHECK(prov(sx,sy,sz+1,r,u)==2&&r==9&&u==int(kit2));CHECK(finish(n,initial));return 0;
}
