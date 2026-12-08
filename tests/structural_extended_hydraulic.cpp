#define FE_HYDRAULIC_DEBRIS_NO_MAIN
#include "structural_hydraulic_debris.cpp"
#undef FE_HYDRAULIC_DEBRIS_NO_MAIN
#include <fstream>
#include <string>
static void fix_checksum(std::vector<uint8_t>& b){auto sum=checksum(b.data(),b.size()-4);for(int k=0;k<4;++k)b[b.size()-4+k]=uint8_t(sum>>(8*k));}
static bool write_extended_fixture(DFWorld* n,const std::vector<uint8_t>& initial,const char* name){
 const char* dir=std::getenv("FE_EXTENDED_HYDRAULIC_FIXTURES");if(!dir)return true;
 std::string base=std::string(dir)+"/"+name;auto final=snap(n);std::vector<DFCommand> j(df_journal_count(n));if(df_journal_copy(n,j.data(),j.size())!=int(j.size()))return false;
 auto write=[&](const char* ext,const void* data,size_t len){std::ofstream f(base+ext,std::ios::binary);f.write(static_cast<const char*>(data),len);return bool(f);};
 std::ofstream f(base+".journal",std::ios::binary);uint32_t tick=n->s.tick,ct=uint32_t(j.size());f.write(reinterpret_cast<char*>(&tick),4);f.write(reinterpret_cast<char*>(&ct),4);f.write(reinterpret_cast<char*>(j.data()),j.size()*sizeof(DFCommand));return bool(f)&&write(".initial",initial.data(),initial.size())&&write(".expected",final.data(),final.size());
}
// Public-command fixture. The original landing has no free immediate capacity;
// a saturated vertical column connects it to a further receiving volume.
static int extended_column(bool extended,bool sealed){
 DFConfig c{12,12,8,4,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();auto initial=snap(n);
 CHECK(df_enable_extended_hydraulic_displacement(n)==-2&&!df_journal_begin(n)&&setup(n)&&!df_enable_unrestricted_hydrology(n)&&!df_enable_flooded_debris_impact(n)&&!df_enable_hydraulic_debris_burial(n));
 if(extended)CHECK(!df_enable_extended_hydraulic_displacement(n)&&!df_enable_extended_hydraulic_displacement(n));
 int z=n->dwarves[0].z;CHECK(!df_designate_structural_stockpile(n,9,9,z)&&!df_supply_structural_item(n,7,5,5,z));
 for(int t=0;t<150&&n->items[0].state!=2;++t)CHECK(!df_step(n,1));CHECK(n->items[0].state==2);auto victim=n->items[0].worker;auto d=n->dwarves[victim-1];int a=n->index(d.x,d.y,d.z),upper=a+144;CHECK(d.z+2<8&&n->solid(a-144)&&n->gravity_landing(upper)==a);
 // Contain immediate horizontal neighbors; keep the second upper layer open
 // unless testing the sealed-volume injury-only fallback.
 for(int base:{a,upper})for(int k:{0,1,2,3}){int b=n->neighbors(base)[k];if(b<0||n->solid(b))continue;auto p=n->pos(b);CHECK(!df_place_wall(n,p[0],p[1],p[2]));}
 if(sealed){auto p=n->pos(upper+144);if(!n->solid(upper+144))CHECK(!df_place_wall(n,p[0],p[1],p[2]));}
 else if(n->solid(upper+144)){auto p=n->pos(upper+144);CHECK(!df_fluid_excavate(n,p[0],p[1],p[2]));}
 // No tick occurs between supply and impact. The remote receiver is dry.
 CHECK(!df_supply_structural_item(n,4,d.x,d.y,d.z+1));
 for(int k=0;k<(sealed?6:7);++k)CHECK(!df_add_water(n,d.x,d.y,d.z+1));
 for(int k=0;k<3;++k)CHECK(!df_add_water(n,d.x,d.y,d.z));
 CHECK(conserved(n));auto before=n->waterAdded;bool burialExpected=extended&&!sealed;
 if(sealed){auto prior=snap(n);CHECK(!n->hydraulic_masonry_burial(a)&&snap(n)==prior);std::cout<<"partial-capacity failed preflight leaves authoritative bytes unchanged\n";}
 CHECK(!df_step(n,1)&&conserved(n)&&n->waterAdded==before&&!n->waterRemoved&&!df_audit_logistics(n));
 CHECK(n->burial->buried(victim)==burialExpected&&n->solid(a)==burialExpected&&n->items[0].uid==1&&n->items[1].uid==2&&n->items.size()==2);
 CHECK(checkpoint(n)&&replay(n,initial));auto cp=snap(n);CHECK(cp[4]==(extended?76:75));
 if(extended){auto bad=cp;bad[8]^=1;fix_checksum(bad);CHECK(!df_load(bad.data(),bad.size()));bad=cp;bad[16]=74;fix_checksum(bad);CHECK(!df_load(bad.data(),bad.size()));DFCommand cmd{0,102,1,0,0};CHECK(!df_replay(initial.data(),initial.size(),&cmd,1,0));}
 // The extended case has an occupied, isolated burial cell. Open the side walls
 // via an ordinary excavation command to provide a safe rescuer approach.
 if(burialExpected){World r(df_load(cp.data(),cp.size()),df_destroy);CHECK(r);for(int base:{a,upper})for(int k:{0,1,2,3}){int b=n->neighbors(base)[k];if(b<0||!n->solid(b))continue;auto p=n->pos(b);CHECK(!df_fluid_excavate(n,p[0],p[1],p[2])&&!df_fluid_excavate(r.get(),p[0],p[1],p[2]));}for(int t=0;t<250&&n->burial->buried(victim);++t)CHECK(!df_step(n,1)&&!df_step(r.get(),1)&&snap(n)==snap(r.get())&&conserved(n)&&!df_audit_logistics(n));std::cout<<"recovery tick="<<n->s.tick<<" health="<<n->dwarves[victim-1].health<<" buried="<<n->burial->buried(victim)<<" recovered="<<n->rescueRecovered<<std::endl;CHECK(!n->burial->buried(victim)&&n->dwarves[victim-1].health&&n->rescueRecovered&&replay(n,initial));}
 CHECK(write_extended_fixture(n,initial,!extended?"legacy_local_control":sealed?"extended_sealed_partial":"extended_remote"));
 std::cout<<"extended="<<extended<<" sealed="<<sealed<<" burial="<<burialExpected<<" volume="<<n->fluidVolume<<" tick="<<n->s.tick<<" PASS\n";return 0;
}
// A live rescue reservation is interrupted by loss of the foundation of a
// completed, provenance-tracked physical staircase used as the rescue face.
static int rescue_stair_failure(){
 DFConfig c{12,12,8,8,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();auto initial=snap(n);CHECK(!df_journal_begin(n)&&setup(n)&&!df_enable_built_kit_provenance(n)&&!df_enable_staircase_support(n)&&!df_enable_unrestricted_hydrology(n)&&!df_enable_flooded_debris_impact(n)&&!df_enable_hydraulic_debris_burial(n)&&!df_enable_extended_hydraulic_displacement(n));
 int z=n->dwarves[0].z,x=5,y=5,target=n->index(x,y,z),stair=n->index(x+1,y,z),landing=stair-144;
 CHECK(!df_designate_structural_stair(n,x+1,y,z,0,1)&&!df_supply_structural_item(n,4,1,1,z));
 for(int t=0;t<500&&!n->builtKits.count(stair);++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));CHECK(n->builtKits.count(stair)&&!n->builtKits.at(stair).destroyed);int kit=n->items[0].uid;
 CHECK(!df_fluid_excavate(n,x+1,y+1,z-1)&&!df_set_stairs(n,x+1,y+1,z-1)&&!df_set_stairs(n,x+1,y+1,z));
 for(int a:n->neighbors(target)){if(a<0||a==stair||n->solid(a)||n->pos(a)[2]!=z)continue;auto p=n->pos(a);CHECK(!df_place_wall(n,p[0],p[1],p[2]));}
 CHECK(!df_designate_structural_stockpile(n,9,9,z)&&!df_supply_structural_item(n,7,x,y,z));for(int t=0;t<300&&n->items[1].state!=2;++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));CHECK(n->items[1].state==2&&n->items[1].tile==target);uint32_t victim=n->items[1].worker;
 CHECK(!df_supply_structural_item(n,4,x,y,z+1)&&!df_step(n,1)&&n->burial->buried(victim));
 uint32_t worker=0;for(int t=0;t<100&&!worker;++t){for(auto e:n->rescueJobs.jobs()){auto d=n->dwarves[e.second.worker-1];if(e.second.victim==victim&&n->index(d.x,d.y,d.z)==stair){worker=e.second.worker;break;}}if(!worker)CHECK(!df_step(n,1)&&!df_audit_logistics(n));}
 std::cout<<"stair rescue face: victim="<<victim<<" assigned="<<worker<<" tick="<<n->s.tick<<std::endl;CHECK(worker&&n->burial->buried(victim));
 CHECK(!df_fluid_excavate(n,x+1,y,z-1)&&n->builtKits.at(stair).destroyed);for(int k=0;k<3;++k)CHECK(!df_add_water(n,x+1,y,z-1));
 CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&conserved(n));CHECK(n->burial->buried(worker)&&n->items[0].uid==kit&&n->items[0].tile==landing);for(auto e:n->rescueJobs.jobs())CHECK(e.second.worker!=worker);
 auto cp=snap(n);World r(df_load(cp.data(),cp.size()),df_destroy);CHECK(r&&snap(r.get())==cp);
 CHECK(!df_fluid_excavate(n,x-1,y,z)&&!df_fluid_excavate(r.get(),x-1,y,z));bool replacement=false;
 for(int t=0;t<400&&(n->burial->buried(worker)||n->burial->buried(victim));++t){for(auto e:n->rescueJobs.jobs())replacement|=e.second.victim==victim&&e.second.worker!=worker;CHECK(!df_step(n,1)&&!df_step(r.get(),1)&&snap(n)==snap(r.get())&&conserved(n)&&!df_audit_logistics(n));}
 std::cout<<"stair collapse recovery: replacement="<<replacement<<" recovered="<<n->rescueRecovered<<" tick="<<n->s.tick<<std::endl;
 CHECK(replacement&&!n->burial->buried(victim)&&!n->burial->buried(worker)&&n->dwarves[victim-1].health&&n->dwarves[worker-1].health&&n->rescueRecovered>=2&&n->items[0].uid==kit&&checkpoint(n)&&replay(n,initial));
 for(int sx:{7,8})CHECK(!df_designate_structural_stockpile(n,sx,9,z)&&!df_designate_structural_stockpile(r.get(),sx,9,z));
 for(int t=0;t<300&&std::any_of(n->items.begin(),n->items.end(),[](const auto& i){return i.state!=3;});++t)CHECK(!df_step(n,1)&&!df_step(r.get(),1)&&snap(n)==snap(r.get())&&conserved(n)&&!df_audit_logistics(n));
 CHECK(n->items.size()==3&&n->items[0].uid==kit&&n->items[0].state==3&&n->items[1].state==3&&n->items[2].state==3&&checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,"extended_actual_rescuer_collapse"));
 std::cout<<"all three original physical items stored tick="<<n->s.tick<<" PASS\n";return 0;
}

#ifndef FE_EXTENDED_HYDRAULIC_NO_MAIN
int main(){return extended_column(false,false)||extended_column(true,false)||extended_column(true,true)||rescue_stair_failure();}

#endif
