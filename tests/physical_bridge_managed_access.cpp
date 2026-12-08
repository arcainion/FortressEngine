#define main recovery_test_main
#include "physical_bridge_recovery.cpp"
#undef main
#include <map>
static int thermal_industry(){
 DFConfig c{16,8,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();auto initial=snap(n);CHECK(!df_journal_begin(n)&&thermal_modes(n));DFDwarf workers[2];CHECK(df_copy_dwarves(n,workers,2)==2);int z=workers[0].z;
 auto tick=[&](){return !df_step(n,1)&&audit(n);};auto status=[&](int x){int k=0;int rc=df_get_structural_infrastructure(n,x,0,z,&k);return k==3?rc:0;};auto count=[&](){int n=0;for(int x:{2,3,4,5,8,9,10,11})n+=status(x)==2;return n;};
 for(int y=0;y<8;++y)for(int x:{2,3,4,5,8,9,10,11})CHECK(!df_fluid_excavate(n,x,y,z-1));
 CHECK(!df_fluid_excavate(n,1,1,z-1)&&!df_fluid_excavate(n,7,1,z-1));
 CHECK(!df_enable_automatic_bridge_spans(n)&&!df_enable_automatic_salvage_access(n)&&!df_enable_managed_salvage_projects(n)&&!df_designate_bridge_span(n,1,0,6,0,z)&&!df_designate_bridge_span(n,7,0,12,0,z));
 for(int k=0;k<8;++k)CHECK(!df_supply_structural_item(n,4,0,0,z));
 for(int t=0;t<1500&&count()!=8;++t)CHECK(tick());std::cout<<"completed segments="<<count()<<"\n";CHECK(count()==8&&checkpoint(n));
 std::map<int,int> kits;int r=0,uid=0;for(int x:{2,3,4,5,8,9,10,11}){CHECK(df_get_construction_provenance(n,x,0,z,&r,&uid)==2&&r==13);kits[x]=uid;}
 CHECK(df_connected(n,0,0,z,14,0,z)==1);
 CHECK(!df_set_bridge_span_intent(n,2,0,z,1)&&!df_set_bridge_span_intent(n,8,0,z,1));
 uint64_t failures=0,lost=0,weak=0;CHECK(!df_get_structural_strength_stats(n,&failures,&lost,&weak));auto prior=failures;
 for(int t=0;t<150&&(status(3)==2||status(9)==2);++t){for(int x:{3,9})if(status(x)==2)for(int k=0;k<10;++k)CHECK(!df_add_heat(n,x,0,z));CHECK(tick());}
 CHECK(!df_get_structural_strength_stats(n,&failures,&lost,&weak));std::cout<<"thermal failures="<<failures-prior<<" remaining="<<count()<<"\n";
 CHECK(failures>=prior+2&&count()==6&&df_connected(n,0,0,z,14,0,z)==0&&checkpoint(n));
 for(int x:{3,9}){int got=0;CHECK(df_get_construction_provenance(n,x,0,z,&r,&got)==3&&got==kits[x]);}
 // Cool both damaged sections while repair remains paused.
 for(int t=0;t<150;++t){for(int x:{2,3,4,8,9,10})for(int zz=z-1;zz<=z;++zz){DFThermalTile temp{};CHECK(!df_get_thermal_tile(n,x,0,zz,&temp));for(int k=0;k<30&&temp.temperature>300;++k)CHECK(!df_remove_heat(n,x,0,zz)&&!df_get_thermal_tile(n,x,0,zz,&temp));}CHECK(tick());}
 CHECK(!df_designate_structural_workshop(n,4,14,0,z)&&!df_queue_structural_recipe(n,14,0,z,1));
 CHECK(!df_supply_structural_item(n,2,0,0,z)&&!df_supply_structural_item(n,5,0,0,z));
 for(int t=0;t<60;++t)CHECK(tick());
 auto inputs=[&](){std::vector<DFItem> a(df_copy_items(n,nullptr,0));df_copy_items(n,a.data(),int(a.size()));return a;};
 auto no_iron=[&](){int ore=0,coal=0;for(auto i:inputs()){if(i.type==6)return false;if(i.id==9&&i.type==2)++ore;if(i.id==10&&i.type==5)++coal;}return ore==1&&coal==1;};CHECK(no_iron());
 // Two independent disconnected originals demand access simultaneously.
 for(int y=3;y<=6;++y){CHECK(!df_designate_structural_stockpile(n,0,y,z));CHECK(!df_designate_structural_stockpile(n,7,y,z));}
 for(int i=0;i<4;++i)CHECK(!df_supply_structural_item(n,4,0,0,z));
 CHECK(!df_set_bridge_span_intent(n,2,0,z,0)&&!df_set_bridge_span_intent(n,8,0,z,0));
 bool partial=false;for(int t=0;t<1800&&count()!=8;++t){CHECK(tick());if(count()==7){partial=true;CHECK(no_iron()&&df_connected(n,0,0,z,14,0,z)==0);}}
 std::cout<<"repaired segments="<<count()<<" partial="<<partial<<"\n";CHECK(count()==8&&partial&&df_connected(n,0,0,z,14,0,z)==1);
 for(int x:{1,7})for(int zz:{z-1,z}){int got=0;CHECK(df_get_construction_provenance(n,x,1,zz,&r,&got)==2&&r==(zz==z-1?8:9)&&got>=11);}
 for(auto e:kits){int got=0;CHECK(df_get_construction_provenance(n,e.first,0,z,&r,&got)==2&&got==e.second);}
 bool ore_cross=false,coal_cross=false,iron=false;int iron_uid=0;
 for(int t=0;t<700&&!iron;++t){for(auto i:inputs()){if(i.id==9&&i.x>=12&&i.z==z)ore_cross=true;if(i.id==10&&i.x>=12&&i.z==z)coal_cross=true;if(i.type==6){iron=true;iron_uid=i.id;}}if(!iron)CHECK(tick());}
 std::cout<<"crossed ore="<<ore_cross<<" coal="<<coal_cross<<" iron="<<iron_uid<<"\n";CHECK(iron&&ore_cross&&coal_cross);for(auto i:inputs())CHECK(i.id!=9&&i.id!=10);CHECK(finish(n,initial));return 0;
}


int main(int argc,char** argv){
 if(argc>1&&std::string(argv[1])=="thermal")return thermal_industry();
 bool competing=argc>1&&std::string(argv[1])=="competing"; bool paused=argc>1&&std::string(argv[1])=="pause"; bool conflict=argc>1&&std::string(argv[1])=="conflict"; bool support=argc>1&&std::string(argv[1])=="support";
 DFConfig c{8,8,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();auto initial=snap(n);CHECK(df_enable_automatic_salvage_access(n)==-2&&snap(n)==initial);CHECK(!df_journal_begin(n)&&modes(n));
 DFDwarf workers[2];CHECK(df_copy_dwarves(n,workers,2)==2);int z=workers[0].z;
 auto tick=[&](){return !df_step(n,1)&&!df_audit_logistics(n);};
 auto prov=[&](int x,int y,int zz,int& r,int& uid){return df_get_construction_provenance(n,x,y,zz,&r,&uid);};
 auto status=[&](int x,int y){int k=0;int rc=df_get_structural_infrastructure(n,x,y,z,&k);return k==3?rc:0;};
 auto count=[&](){int sum=0;for(int x=2;x<=5;++x)sum+=status(x,0)==2;return sum;};
 for(int y=0;y<8;++y)for(int x=2;x<=5;++x)CHECK(!df_fluid_excavate(n,x,y,z-1));
 // Existing open shaft at the bank, with separate safe upper ledges. No stair command.
 CHECK(!df_fluid_excavate(n,1,1,z-1));
 CHECK(!df_enable_automatic_bridge_spans(n)&&!df_enable_automatic_salvage_access(n)&&!df_enable_managed_salvage_projects(n));
 auto active=snap(n);CHECK(active[4]==128&&checkpoint(n));auto jc=df_journal_count(n);CHECK(!df_enable_automatic_salvage_access(n)&&!df_enable_managed_salvage_projects(n)&&df_journal_count(n)==jc&&snap(n)==active);
 CHECK(!df_designate_bridge_span(n,1,0,6,0,z));for(int i=0;i<4;++i)CHECK(!df_supply_structural_item(n,4,0,0,z));
 for(int t=0;t<800&&count()!=4;++t)CHECK(tick());CHECK(count()==4);
 int r=0,uid=0;CHECK(prov(3,0,z,r,uid)==2&&r==13);int original=uid;
 CHECK(!df_set_bridge_span_intent(n,2,0,z,1)&&!df_salvage_bridge_segment(n,3,0,z)&&!df_set_bridge_span_intent(n,2,0,z,0));
 CHECK(df_connected(n,0,0,z,3,0,z-1)==0&&checkpoint(n));
 auto malformed=snap(n);CHECK(malformed[4]==128&&malformed[12]==1);malformed[24]=3;uint32_t sum=2166136261u;for(size_t i=0;i+4<malformed.size();++i)sum=(sum^malformed[i])*16777619u;for(int i=0;i<4;++i)malformed[malformed.size()-4+i]=uint8_t(sum>>(8*i));World bad(df_load(malformed.data(),uint32_t(malformed.size())),df_destroy);CHECK(!bad);
 for(int t=0;t<50;++t)CHECK(tick());CHECK(prov(3,0,z,r,uid)!=2&&prov(1,1,z-1,r,uid)==0);
 if(competing){CHECK(!df_designate_structural_wall(n,1,7,z,1));for(int t=0;t<50;++t)CHECK(tick());CHECK(prov(1,7,z,r,uid)!=2);}
 for(int y=3;y<=6;++y)CHECK(!df_designate_structural_stockpile(n,0,y,z));
 for(int i=0;i<2;++i)CHECK(!df_supply_structural_item(n,4,0,2,z));
 if(argc>1&&std::string(argv[1])=="basic")if(const char* prefix=std::getenv("FE_BRIDGE_FIXTURE")){auto cp=snap(n);std::ofstream f(std::string(prefix)+".checkpoint",std::ios::binary);f.write(reinterpret_cast<const char*>(cp.data()),std::streamsize(cp.size()));CHECK(bool(f));}
 bool pending=false,lower=false,upper=false,carried=false,interrupted=false;int loUID=0,upUID=0;
 for(int t=0;t<1200&&count()!=4;++t){CHECK(tick());
  int lr=0,lu=0,ur=0,uu=0;int l=prov(1,1,z-1,lr,lu),u=prov(1,1,z,ur,uu);
  if(l==1&&!pending){pending=true;CHECK(checkpoint(n));std::cout<<"pending lower stair checkpoint PASS\n";
   auto bad=snap(n); // two kit identities may not alias (envelope header + one plan + project fields).
   for(int k=0;k<4;++k)bad[44+k]=bad[40+k];uint32_t hash=2166136261u;for(size_t k=0;k+4<bad.size();++k)hash=(hash^bad[k])*16777619u;for(int k=0;k<4;++k)bad[bad.size()-4+k]=uint8_t(hash>>(8*k));World reject(df_load(bad.data(),uint32_t(bad.size())),df_destroy);CHECK(!reject);
   if(conflict||support){auto cp=snap(n);auto u32=[&](int off){uint32_t v=0;for(int k=0;k<4;++k)v|=uint32_t(cp[off+k])<<(8*k);return v;};int stage=int(u32(36)),sx=stage%8,sy=stage/8%8,sz=stage/64;CHECK(sz==z);std::cout<<"second stage="<<sx<<","<<sy<<","<<sz<<"\n";
    if(conflict)CHECK(!df_designate_structural_stockpile(n,sx,sy,sz));else CHECK(!df_fluid_excavate(n,sx,sy,sz-1));
    for(int j=0;j<10;++j)CHECK(tick());CHECK(prov(1,1,z-1,lr,lu)==0&&checkpoint(n));std::cout<<"unsafe project cancelled\n";
    if(support){CHECK(!df_set_bridge_span_intent(n,2,0,z,1));CHECK(!df_designate_structural_wall(n,1,7,z,1));for(int j=0;j<500&&prov(1,7,z,r,uid)!=2;++j)CHECK(tick());CHECK(prov(1,7,z,r,uid)==2&&(uid==5||uid==6)&&finish(n,initial));return 0;}
    CHECK(!df_remove_structural_stockpile(n,sx,sy,sz));interrupted=true;
   }
   if(paused){CHECK(!df_set_bridge_span_intent(n,2,0,z,1));for(int j=0;j<20;++j)CHECK(tick());CHECK(prov(1,1,z-1,lr,lu)==0&&checkpoint(n));CHECK(!df_set_bridge_span_intent(n,2,0,z,0));interrupted=true;std::cout<<"pause cancelled pending stair; resumed demand\n";}
  }
  if(l==2&&!lower){lower=true;loUID=lu;CHECK(lr==8&&lu!=original&&checkpoint(n));std::cout<<"lower stair UID="<<lu<<"\n";}
  if(u==2&&!upper){upper=true;upUID=uu;CHECK(ur==9&&uu!=original&&uu!=loUID&&df_connected(n,0,0,z,3,0,z-1)==1&&checkpoint(n));std::cout<<"upper stair UID="<<uu<<"\n";}
  std::vector<DFItem> a(df_copy_items(n,nullptr,0));df_copy_items(n,a.data(),int(a.size()));for(auto i:a)if(i.id==original&&i.state==2&&i.z==z-1)carried=true;
 }
 std::cout<<"count="<<count()<<" pending="<<pending<<" lower="<<lower<<" upper="<<upper<<" carried="<<carried<<"\n";
 CHECK(pending&&lower&&upper&&carried&&count()==4&&prov(3,0,z,r,uid)==2&&uid==original);
 if(paused||conflict)CHECK(interrupted);
 if(competing){CHECK(prov(1,7,z,r,uid)!=2);CHECK(!df_supply_structural_item(n,4,0,2,z));for(int t=0;t<500&&prov(1,7,z,r,uid)!=2;++t)CHECK(tick());CHECK(prov(1,7,z,r,uid)==2&&uid!=original&&uid!=loUID&&uid!=upUID);}
 CHECK(finish(n,initial));return 0;
}
