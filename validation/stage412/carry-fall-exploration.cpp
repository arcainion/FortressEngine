#define main recovery_test_main
#include "physical_bridge_recovery.cpp"
#undef main
static bool probe(uint32_t seed,int itemy,int stairy,int population){
 DFConfig c{8,8,8,population,seed};World w(df_create(&c),df_destroy);if(!w)return false;auto n=w.get();auto initial=snap(n);if(df_journal_begin(n)||!thermal_modes(n))return false;
 std::vector<DFDwarf> workers(population);if(df_copy_dwarves(n,workers.data(),population)!=population)return false;int z=workers[0].z;
 for(int y=0;y<8;++y)for(int x=2;x<=5;++x)if(df_fluid_excavate(n,x,y,z-1))return false;
 if(df_fluid_excavate(n,1,stairy,z-1)||df_fluid_excavate(n,0,stairy,z-1)||df_set_stairs(n,1,stairy,z-1)||df_set_stairs(n,1,stairy,z))return false;
 if(df_enable_automatic_bridge_spans(n)||df_designate_bridge_span(n,1,0,6,0,z)||df_supply_structural_item(n,4,0,itemy,z))return false;
 auto tick=[&](){return !df_step(n,1)&&audit(n);};DFItem item{};int owner=0;
 for(int t=0;t<150&&!owner;++t){if(!tick()||df_copy_items(n,&item,1)!=1||df_copy_dwarves(n,workers.data(),population)!=population)return false;if(item.state!=2)continue;auto d=workers[item.worker-1];if(d.x==0&&d.y==itemy&&d.z==z)owner=item.worker;}
 if(owner<=0||owner>population)return false;auto d=workers[owner-1];for(auto other:workers)if(other.id!=owner&&d.x==other.x&&d.y==other.y&&d.z==other.z)return false;
 // Join the new fall cell to the existing lower staircase with a one-cell-wide trench.
 // Only the final excavation removes the carrier's support. All excavation is commanded.
 if(df_fluid_excavate(n,d.x,d.y,d.z-1)||!tick()||df_copy_items(n,&item,1)!=1||df_copy_dwarves(n,workers.data(),population)!=population||item.state==4||item.worker==owner||workers[owner-1].z>=z||item.z>=z)return false;
 int replacement=0;int r=0,uid=0;
 for(int t=0;t<450;++t){if(!tick())return false;if(df_get_construction_provenance(n,2,0,z,&r,&uid)==2)break;if(df_copy_items(n,&item,1)!=1)return false;if((item.state==1||item.state==2)&&item.worker>0&&item.worker!=owner)replacement=item.worker;}
 if(!replacement||df_get_construction_provenance(n,2,0,z,&r,&uid)!=2||uid!=1||!finish(n,initial))return false;
 std::cout<<"FOUND seed="<<seed<<" itemy="<<itemy<<" stairy="<<stairy<<" population="<<population<<" owner="<<owner<<" replacement="<<replacement<<"\n";return true;
}
int main(){for(int population:{3,4,5,6,8})for(int seed:{42,43,44,45,46,47,48,49,50,51,52,53,54,55,56,57,58,59,60})for(int itemy=2;itemy<=7;++itemy)for(int stairy:{itemy-1,itemy+1})if(stairy>=1&&stairy<8&&probe(seed,itemy,stairy,population))return 0;return 1;}
