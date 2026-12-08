#include <map>
#define main recovery_test_main
#include "physical_bridge_recovery.cpp"
#undef main

static int bank_claim(){
 DFConfig c{8,8,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();auto initial=snap(n);CHECK(!df_journal_begin(n)&&thermal_modes(n));DFDwarf workers[2];CHECK(df_copy_dwarves(n,workers,2)==2);int z=workers[0].z;
 auto tick=[&](){return !df_step(n,1)&&audit(n);};auto status=[&](int x,int y,int zz,int type){int k=0;int rc=df_get_structural_infrastructure(n,x,y,zz,&k);return k==type?rc:0;};
 for(int y=0;y<8;++y)for(int x=2;x<=5;++x)CHECK(!df_fluid_excavate(n,x,y,z-1));
 CHECK(!df_fluid_excavate(n,1,0,z-1)&&!df_fluid_excavate(n,1,1,z-1)&&!df_set_stairs(n,1,1,z-1)&&!df_set_stairs(n,1,1,z));
 CHECK(!df_designate_structural_infrastructure(n,1,0,z-1,2,4)&&!df_supply_structural_item(n,4,0,0,z));
 for(int t=0;t<350&&status(1,0,z-1,4)!=2;++t)CHECK(tick());int r=0,uid=0;CHECK(df_get_construction_provenance(n,1,0,z-1,&r,&uid)==2&&r==14&&uid==1);
 CHECK(!df_enable_automatic_bridge_spans(n)&&!df_designate_bridge_span(n,1,0,6,0,z));for(int k=0;k<4;++k)CHECK(!df_supply_structural_item(n,4,0,0,z));
 auto count=[&](){int sum=0;for(int x=2;x<=5;++x)sum+=status(x,0,z,3)==2;return sum;};for(int t=0;t<800&&count()!=4;++t)CHECK(tick());CHECK(count()==4);
 CHECK(!df_set_reconstruction_enabled(n,1,0,z-1,0));for(int y=2;y<=5;++y)CHECK(!df_designate_structural_stockpile(n,0,y,z));
 for(int t=0;t<150&&status(1,0,z-1,4)==2;++t){for(int k=0;k<10;++k)CHECK(!df_add_heat(n,1,0,z-1));CHECK(tick());}CHECK(df_get_construction_provenance(n,1,0,z-1,&r,&uid)==3&&uid==1&&count()==4);
 // Cool the failed bank, then offer a competing wall. Its only masonry would
 // be the protected original support kit, even while reconstruction is disabled.
 for(int t=0;t<100;++t){for(int x=0;x<=2;++x)for(int zz=z-1;zz<=z;++zz){DFThermalTile temp{};CHECK(!df_get_thermal_tile(n,x,0,zz,&temp));for(int k=0;k<30&&temp.temperature>300;++k)CHECK(!df_remove_heat(n,x,0,zz)&&!df_get_thermal_tile(n,x,0,zz,&temp));}CHECK(tick());}
 CHECK(!df_designate_structural_wall(n,1,7,z,1));for(int t=0;t<150;++t)CHECK(tick());int wall=0;CHECK(df_get_construction_provenance(n,1,7,z,&r,&wall)!=2);
 std::vector<DFItem> live(df_copy_items(n,nullptr,0));CHECK(df_copy_items(n,live.data(),int(live.size()))==int(live.size()));bool protected_live=false;for(auto i:live)if(i.id==uid&&i.type==4)protected_live=true;CHECK(protected_live&&checkpoint(n));
 std::cout<<"bank kit "<<uid<<" remains live under competing wall demand\n";
 CHECK(!df_supply_structural_item(n,4,0,7,z));for(int t=0;t<500&&df_get_construction_provenance(n,1,7,z,&r,&wall)!=2;++t)CHECK(tick());CHECK(df_get_construction_provenance(n,1,7,z,&r,&wall)==2&&wall==6);
 CHECK(!df_set_reconstruction_enabled(n,1,0,z-1,1));int rebuilt=0;for(int t=0;t<600&&df_get_construction_provenance(n,1,0,z-1,&r,&rebuilt)!=2;++t)CHECK(tick());CHECK(df_get_construction_provenance(n,1,0,z-1,&r,&rebuilt)==2&&rebuilt==uid&&r==14&&count()==4);
 std::cout<<"wall UID="<<wall<<" rebuilt bank UID="<<rebuilt<<"\n";CHECK(finish(n,initial));return 0;
}

static int industry(){
 DFConfig c{16,8,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();auto initial=snap(n);CHECK(!df_journal_begin(n)&&modes(n));DFDwarf workers[2];CHECK(df_copy_dwarves(n,workers,2)==2);int z=workers[0].z;
 auto tick=[&](){return !df_step(n,1)&&!df_audit_logistics(n);};auto status=[&](int x){int k=0;int rc=df_get_structural_infrastructure(n,x,0,z,&k);return k==3?rc:0;};auto count=[&](){int n=0;for(int x:{2,3,4,5,8,9,10,11})n+=status(x)==2;return n;};
 for(int y=0;y<8;++y)for(int x:{2,3,4,5,8,9,10,11})CHECK(!df_fluid_excavate(n,x,y,z-1));
 CHECK(!df_enable_automatic_bridge_spans(n)&&!df_designate_bridge_span(n,1,0,6,0,z)&&!df_designate_bridge_span(n,7,0,12,0,z));
 for(int k=0;k<8;++k)CHECK(!df_supply_structural_item(n,4,0,0,z));
 for(int t=0;t<1500&&count()!=8;++t)CHECK(tick());std::cout<<"completed segments="<<count()<<"\n";CHECK(count()==8&&checkpoint(n));
 std::map<int,int> kits;int r=0,uid=0;for(int x:{2,3,4,5,8,9,10,11}){CHECK(df_get_construction_provenance(n,x,0,z,&r,&uid)==2&&r==13);kits[x]=uid;}
 CHECK(df_connected(n,0,0,z,14,0,z)==1);
 CHECK(!df_set_bridge_span_intent(n,2,0,z,1)&&!df_set_bridge_span_intent(n,8,0,z,1));
 CHECK(!df_salvage_bridge_segment(n,3,0,z));CHECK(df_connected(n,0,0,z,14,0,z)==0);
 CHECK(!df_salvage_bridge_segment(n,9,0,z));CHECK(count()==6&&checkpoint(n));
 CHECK(!df_designate_structural_workshop(n,4,14,0,z)&&!df_queue_structural_recipe(n,14,0,z,1));
 CHECK(!df_supply_structural_item(n,2,0,0,z)&&!df_supply_structural_item(n,5,0,0,z));
 for(int t=0;t<60;++t)CHECK(tick());
 auto inputs=[&](){std::vector<DFItem> a(df_copy_items(n,nullptr,0));df_copy_items(n,a.data(),int(a.size()));return a;};
 auto no_iron=[&](){int ore=0,coal=0;for(auto i:inputs()){if(i.type==6)return false;if(i.id==9&&i.type==2)++ore;if(i.id==10&&i.type==5)++coal;}return ore==1&&coal==1;};CHECK(no_iron());
 // Stairways are explicitly provided at the near side of each trench. They do
 // not create an alternate route between opposing banks.
 CHECK(!df_fluid_excavate(n,1,1,z-1)&&!df_set_stairs(n,1,1,z-1)&&!df_set_stairs(n,1,1,z));
 CHECK(!df_fluid_excavate(n,7,1,z-1)&&!df_set_stairs(n,7,1,z-1)&&!df_set_stairs(n,7,1,z));
 CHECK(df_connected(n,0,0,z,14,0,z)==0);
 for(int y=2;y<=5;++y){CHECK(!df_designate_structural_stockpile(n,0,y,z));CHECK(!df_designate_structural_stockpile(n,7,y,z));}
 CHECK(!df_set_bridge_span_intent(n,2,0,z,0));for(int t=0;t<900&&status(3)!=2;++t)CHECK(tick());CHECK(status(3)==2&&status(9)!=2&&df_connected(n,0,0,z,14,0,z)==0&&no_iron());
 CHECK(!df_set_bridge_span_intent(n,8,0,z,0));for(int t=0;t<900&&status(9)!=2;++t)CHECK(tick());CHECK(count()==8&&df_connected(n,0,0,z,14,0,z)==1);
 for(auto e:kits){int got=0;CHECK(df_get_construction_provenance(n,e.first,0,z,&r,&got)==2&&got==e.second);}
 bool ore_cross=false,coal_cross=false,iron=false;int iron_uid=0;
 for(int t=0;t<700&&!iron;++t){for(auto i:inputs()){if(i.id==9&&i.x>=12&&i.z==z)ore_cross=true;if(i.id==10&&i.x>=12&&i.z==z)coal_cross=true;if(i.type==6){iron=true;iron_uid=i.id;}}if(!iron)CHECK(tick());}
 std::cout<<"crossed ore="<<ore_cross<<" coal="<<coal_cross<<" iron="<<iron_uid<<"\n";CHECK(iron&&ore_cross&&coal_cross);for(auto i:inputs())CHECK(i.id!=9&&i.id!=10);CHECK(finish(n,initial));return 0;
}
static int fall_replacement(){
 DFConfig c{8,8,8,3,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();auto initial=snap(n);CHECK(!df_journal_begin(n)&&thermal_modes(n));
 DFDwarf workers[3];CHECK(df_copy_dwarves(n,workers,3)==3);int z=workers[0].z;
 for(int y=0;y<8;++y)for(int x=2;x<=5;++x)CHECK(!df_fluid_excavate(n,x,y,z-1));
 CHECK(!df_fluid_excavate(n,1,1,z-1)&&!df_fluid_excavate(n,0,1,z-1)&&!df_set_stairs(n,1,1,z-1)&&!df_set_stairs(n,1,1,z));
 CHECK(!df_enable_automatic_bridge_spans(n)&&!df_designate_bridge_span(n,1,0,6,0,z)&&!df_supply_structural_item(n,4,0,2,z));
 auto tick=[&](){return !df_step(n,1)&&audit(n);};DFItem item{};int owner=0;
 for(int t=0;t<150&&!owner;++t){CHECK(tick()&&df_copy_items(n,&item,1)==1&&df_copy_dwarves(n,workers,3)==3);if(item.state!=2)continue;auto d=workers[item.worker-1];if(d.x==0&&d.y==2&&d.z==z)owner=item.worker;}
 CHECK(owner==3&&item.id==1&&item.state==2&&checkpoint(n));auto d=workers[owner-1];for(auto other:workers)if(other.id!=owner)CHECK(d.x!=other.x||d.y!=other.y||d.z!=other.z);
 // Excavate actual supporting terrain after pickup. No worker or item teleport.
 CHECK(!df_fluid_excavate(n,d.x,d.y,d.z-1)&&tick()&&df_copy_items(n,&item,1)==1&&df_copy_dwarves(n,workers,3)==3);
 CHECK(item.id==1&&item.state!=4&&item.worker!=owner&&workers[owner-1].z<z&&item.z<z&&checkpoint(n));
 std::cout<<"carrier="<<owner<<" fell from level "<<z<<" to "<<workers[owner-1].z<<" original kit at level "<<item.z<<" state="<<item.state<<"\n";
 int replacement=0,last=0,r=0,uid=0;
 for(int t=0;t<450;++t){CHECK(tick());if(df_get_construction_provenance(n,2,0,z,&r,&uid)==2)break;CHECK(df_copy_items(n,&item,1)==1&&item.id==1);if(item.state==1||item.state==2){if(item.worker>0&&item.worker!=owner)replacement=item.worker;if(item.state==2)last=item.worker;}}
 std::cout<<"replacement="<<replacement<<" last carrier="<<last<<" installed UID="<<uid<<"\n";
 CHECK(replacement==2&&last==2&&df_get_construction_provenance(n,2,0,z,&r,&uid)==2&&uid==1&&r==13&&finish(n,initial));return 0;
}
int main(int argc,char** argv){if(argc!=2)return 2;std::string mode=argv[1];if(mode=="bank")return bank_claim();if(mode=="industry")return industry();if(mode=="fall")return fall_replacement();return 2;}
