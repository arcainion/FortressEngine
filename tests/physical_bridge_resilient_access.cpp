#define main recovery_test_main
#include "physical_bridge_recovery.cpp"
#undef main
#include <array>
static uint32_t u32(const std::vector<uint8_t>& b,size_t off){uint32_t v=0;for(int k=0;k<4;++k)v|=uint32_t(b.at(off+k))<<(8*k);return v;}
static void put(std::vector<uint8_t>& b,size_t off,uint32_t v){for(int k=0;k<4;++k)b.at(off+k)=uint8_t(v>>(8*k));}
static bool rejected(std::vector<uint8_t> b){uint32_t h=2166136261u;for(size_t i=0;i+4<b.size();++i)h=(h^b[i])*16777619u;put(b,b.size()-4,h);World q(df_load(b.data(),uint32_t(b.size())),df_destroy);return !q;}
int main(int argc,char** argv){
 bool active=argc>1&&std::string(argv[1])=="active_retarget";bool worker=argc>1&&std::string(argv[1])=="worker";bool collapse=argc>1&&std::string(argv[1])=="collapse";bool alternate=argc>1&&std::string(argv[1])=="alternate";
 DFConfig c{12,8,8,worker?4:2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();auto initial=snap(n);
 CHECK(df_enable_resilient_salvage_projects(nullptr)==-1&&df_enable_resilient_salvage_projects(n)==-2&&snap(n)==initial);
 CHECK(!df_journal_begin(n)&&(worker?thermal_modes(n):modes(n)));std::vector<DFDwarf> workers(c.dwarves);CHECK(df_copy_dwarves(n,workers.data(),c.dwarves)==c.dwarves);int z=workers[0].z;
 auto tick=[&](){int rc=df_step(n,1),a=df_audit_logistics(n);if(worker&&!audit(n))a=-2;if(rc||a){DFStats st{};df_get_stats(n,&st);std::cerr<<"tick="<<st.tick<<" step="<<rc<<" audit="<<a<<"\n";}return !rc&&!a;};
 auto prov=[&](int x,int y,int zz,int& r,int& uid){return df_get_construction_provenance(n,x,y,zz,&r,&uid);};
 auto count=[&](){int s=0;for(int x=3;x<=6;++x){int k=0;s+=df_get_structural_infrastructure(n,x,0,z,&k)==2&&k==3;}return s;};
 for(int y=0;y<8;++y)for(int x=3;x<=6;++x)CHECK(!df_fluid_excavate(n,x,y,z-1));
 int shaft=alternate?1:2, damaged=alternate?3:4;
 CHECK(!df_fluid_excavate(n,2,shaft,z-1));if(alternate)CHECK(!df_fluid_excavate(n,2,3,z-1));
 CHECK(!df_enable_automatic_bridge_spans(n)&&!df_enable_automatic_salvage_access(n)&&!df_enable_managed_salvage_projects(n));auto legacy=snap(n);CHECK(legacy[4]==128);
 CHECK(!df_enable_resilient_salvage_projects(n));auto enabled=snap(n);CHECK(enabled[4]==129&&checkpoint(n));auto jc=df_journal_count(n);CHECK(!df_enable_resilient_salvage_projects(n)&&df_journal_count(n)==jc&&snap(n)==enabled);
 DFCommand invalid{0,162,1,0,0};CHECK(!df_replay(legacy.data(),uint32_t(legacy.size()),&invalid,1,0));if(active)CHECK(!df_enable_transactional_support_salvage(n)&&!df_enable_cascading_bridge_recovery(n));
 CHECK(!df_designate_bridge_span(n,2,0,7,0,z));for(int i=0;i<4;++i)CHECK(!df_supply_structural_item(n,4,0,0,z));
 for(int t=0;t<800&&count()!=4;++t)CHECK(tick());CHECK(count()==4);
 int r=0,uid=0;CHECK(prov(damaged,0,z,r,uid)==2&&r==13);int original=uid;
 CHECK(!df_set_bridge_span_intent(n,3,0,z,1)&&!df_salvage_bridge_segment(n,damaged,0,z)&&!df_set_bridge_span_intent(n,3,0,z,0));
 for(int y=5;y<=7;++y)CHECK(!df_designate_structural_stockpile(n,0,y,z));
 for(int i=0;i<2;++i)CHECK(!df_supply_structural_item(n,4,0,4,z));
 int lower=2+shaft*12+(z-1)*96;std::vector<uint8_t> pending;
 for(int t=0;t<500;++t){CHECK(tick());auto b=snap(n);if(u32(b,28)==uint32_t(lower)){pending=b;break;}}
 CHECK(!pending.empty()&&checkpoint(n));uint32_t first=u32(pending,32),second=u32(pending,36),kit1=u32(pending,40),kit2=u32(pending,44);
 CHECK(first!=second&&kit1!=kit2&&prov(2,shaft,z-1,r,uid)==1);std::cout<<"initial project lower="<<lower<<" first="<<first<<" second="<<second<<" kits="<<kit1+1<<","<<kit2+1<<"\n";
 auto bad=pending;put(bad,44,kit1);CHECK(rejected(bad));bad=pending;put(bad,36,uint32_t(2+z*96));CHECK(rejected(bad));bad=pending;put(bad,44,0);CHECK(rejected(bad)); // UID 1 is embedded in an unrelated live bridge segment.
 if(const char* prefix=std::getenv("FE_BRIDGE_FIXTURE")){std::ofstream f(std::string(prefix)+".checkpoint",std::ios::binary);f.write(reinterpret_cast<const char*>(pending.data()),std::streamsize(pending.size()));CHECK(bool(f));}
 if(worker){
  auto get=[&](){std::vector<DFItem> a(df_copy_items(n,nullptr,0));df_copy_items(n,a.data(),int(a.size()));for(auto i:a)if(i.id==int(kit1+1))return i;return DFItem{};};
  int owner=0;DFItem kit{};DFDwarf carrier{};
  for(int t=0;t<180&&!owner;++t){CHECK(tick());kit=get();if(kit.state==2){CHECK(df_copy_dwarves(n,workers.data(),c.dwarves)==c.dwarves);carrier=workers[kit.worker-1];if(carrier.x<3&&carrier.y>=3)owner=kit.worker;}}
  CHECK(owner>0&&checkpoint(n));std::cout<<"stair carrier="<<owner<<" at "<<carrier.x<<","<<carrier.y<<","<<carrier.z<<" kit="<<kit.id<<"\n";
  for(int t=0;t<15&&kit.worker==owner;++t){for(int k=0;k<12;++k)CHECK(!df_add_heat(n,carrier.x,carrier.y,carrier.z));CHECK(tick());kit=get();}
  CHECK(kit.id==int(kit1+1)&&kit.worker!=owner&&kit.state!=4&&checkpoint(n));std::cout<<"interrupted carrier state="<<kit.state<<" worker="<<kit.worker<<"\n";
  bool replacement=kit.worker>0&&kit.worker!=owner;int lo=0,up=0;
  for(int t=0;t<900&&count()!=4;++t){for(int x=0;x<3;++x)for(int y=std::max(0,carrier.y-1);y<=std::min(7,carrier.y+1);++y){DFThermalTile temp{};CHECK(!df_get_thermal_tile(n,x,y,z,&temp));for(int k=0;k<30&&temp.temperature>300;++k)CHECK(!df_remove_heat(n,x,y,z)&&!df_get_thermal_tile(n,x,y,z,&temp));}CHECK(tick());kit=get();if(kit.worker>0&&kit.worker!=owner&&(kit.state==1||kit.state==2)){if(!replacement)std::cout<<"replacement="<<kit.worker<<"\n";replacement=true;}}
  std::cout<<"worker recovery count="<<count()<<" replacement="<<replacement<<"\n";CHECK(replacement&&count()==4&&prov(damaged,0,z,r,uid)==2&&uid==original&&prov(2,shaft,z-1,r,lo)==2&&lo==int(kit1+1)&&prov(2,shaft,z,r,up)==2&&up==int(kit2+1)&&finish(n,initial));return 0;
 }
 int activeOwner=0;
 if(active){for(int t=0;t<200&&!activeOwner;++t){CHECK(tick());auto b=snap(n);CHECK(u32(b,28)==uint32_t(lower)&&u32(b,36)==second);std::vector<DFItem> items(df_copy_items(n,nullptr,0));df_copy_items(n,items.data(),int(items.size()));for(auto v:items)if(v.id==int(kit1+1)&&v.state==2&&v.destination==int(first))activeOwner=v.worker;}CHECK(activeOwner>0&&checkpoint(n));std::cout<<"active lower carrier="<<activeOwner<<" kit="<<kit1+1<<"\n";}
 if(alternate){CHECK(!df_fluid_excavate(n,first%12,first/12%8,z-1));}else if(collapse){CHECK(!df_fluid_excavate(n,second%12,second/12%8,z-1));}else CHECK(!df_designate_structural_stockpile(n,second%12,second/12%8,z));
 if(const char* prefix=std::getenv("FE_BRIDGE_FIXTURE")){auto b=snap(n);std::ofstream f(std::string(prefix)+".blocked.checkpoint",std::ios::binary);f.write(reinterpret_cast<const char*>(b.data()),std::streamsize(b.size()));CHECK(bool(f));}
 bool retarget=false,cancelled=false,carried=false;uint32_t newStage=0,newLower=0;int loUID=0,upUID=0;
 for(int t=0;t<1200&&count()!=4;++t){CHECK(tick());auto b=snap(n);uint32_t l=u32(b,28),a=u32(b,32),s=u32(b,36);
  if(l==UINT32_MAX)cancelled=true;
  if(!retarget&&l!=UINT32_MAX&&(l!=uint32_t(lower)||s!=second)){
   newStage=s;newLower=l;retarget=true;std::cout<<"retarget lower="<<l<<" first="<<a<<" second="<<s<<" cancelled="<<cancelled<<"\n";
   if(!alternate){CHECK(l==uint32_t(lower)&&a==first&&u32(b,40)==kit1&&u32(b,44)==kit2&&!cancelled&&prov(2,shaft,z-1,r,uid)==1);}
   else CHECK(l!=uint32_t(lower)&&cancelled);
   CHECK(checkpoint(n));if(active){std::vector<DFItem> it(df_copy_items(n,nullptr,0));df_copy_items(n,it.data(),int(it.size()));bool retained=false;for(auto v:it)if(v.id==int(kit1+1)&&v.state==2&&v.worker==activeOwner&&v.destination==int(first))retained=true;CHECK(retained);}
  }
  std::vector<DFItem> items(df_copy_items(n,nullptr,0));df_copy_items(n,items.data(),int(items.size()));for(auto i:items)if(i.id==original&&i.state==2&&i.z==z-1)carried=true;
 }
 std::cout<<"final count="<<count()<<" retarget="<<retarget<<" cancelled="<<cancelled<<" carried="<<carried<<" project="<<u32(snap(n),28)<<"\n";
 if(!retarget){DFDwarf ds[2];df_copy_dwarves(n,ds,2);for(auto d:ds)std::cout<<"worker "<<d.id<<" pos="<<d.x<<","<<d.y<<","<<d.z<<" hp="<<d.health<<"\n";std::vector<DFItem> it(df_copy_items(n,nullptr,0));df_copy_items(n,it.data(),it.size());for(auto v:it)std::cout<<"item "<<v.id<<" state="<<v.state<<" pos="<<v.x<<","<<v.y<<","<<v.z<<" worker="<<v.worker<<"\n";}
 CHECK(retarget&&carried&&count()==4&&prov(damaged,0,z,r,uid)==2&&uid==original);
 int x=newLower%12,y=newLower/12%8;CHECK(prov(x,y,z-1,r,loUID)==2&&r==8);CHECK(prov(x,y,z,r,upUID)==2&&r==9&&loUID!=upUID);
 if(!alternate)CHECK(loUID==int(kit1+1)&&upUID==int(kit2+1));
 std::cout<<"reconstructed original UID="<<original<<" stairs="<<loUID<<","<<upUID<<" replacement stage="<<newStage<<"\n";CHECK(finish(n,initial));return 0;
}
