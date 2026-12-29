#define FE_EXTENDED_HYDRAULIC_NO_MAIN
#include "structural_extended_hydraulic.cpp"
#undef FE_EXTENDED_HYDRAULIC_NO_MAIN
static void put_word(std::vector<uint8_t>& b,size_t off,uint32_t v){for(int k=0;k<4;++k)b[off+k]=uint8_t(v>>(8*k));}
static int corridor_scenario(int pop,bool interrupt){
 DFConfig c{64,64,8,pop,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();int z=n->dwarves[0].z;
 const int xs[]={20,40},ys[]={20,40},lengths[]={3,2};
 for(int i=0;i<2;++i){auto& v=n->dwarves[2*i];auto& d=n->dwarves[2*i+1];v.x=xs[i];v.y=ys[i];d.x=xs[i]+lengths[i]+1;d.y=ys[i];}
 auto initial=snap(n);CHECK(df_enable_corridor_access(n)==-2&&!df_journal_begin(n)&&setup(n)&&!df_enable_built_kit_provenance(n)&&!df_enable_staircase_support(n)&&!df_enable_unrestricted_hydrology(n)&&!df_enable_flooded_debris_impact(n)&&!df_enable_hydraulic_debris_burial(n)&&!df_enable_extended_hydraulic_displacement(n)&&!df_enable_emergency_access(n)&&!df_enable_corridor_access(n)&&!df_enable_corridor_access(n));
 for(int i=0;i<2;++i){int x=xs[i],y=ys[i];CHECK(!df_place_wall(n,x-1,y,z)&&!df_place_wall(n,x,y-1,z)&&!df_place_wall(n,x,y+1,z));for(int j=1;j<=lengths[i];++j)CHECK(!df_place_wall(n,x+j,y,z));CHECK(!df_supply_structural_item(n,4,x,y,z+1));}
 CHECK(!df_step(n,1)&&n->burial->buried(1)&&n->burial->buried(3)&&n->corridorDigs.size()==2&&!df_audit_logistics(n));
 CHECK(n->corridorDigs[0].victim==1&&n->corridorDigs[0].worker==2&&n->corridorDigs[1].victim==3&&n->corridorDigs[1].worker==4);
 for(int i=0;i<2;++i){
  int32_t path[4]={-7,-7,-7,-7};uint32_t victim=2*i+1;
  CHECK(df_copy_access_path(n,2,victim,nullptr,0)==lengths[i]&&df_copy_access_path(n,2,victim,path,lengths[i]-1)==-1&&path[0]==-7);
  CHECK(df_copy_access_path(n,2,victim,path,4)==lengths[i]&&path[lengths[i]]==-7);
  for(int j=0;j<lengths[i];++j)CHECK(path[j]==n->index(xs[i]+lengths[i]-j,ys[i],z));
 }
 CHECK(!df_step(n,3)&&n->corridorDigs.size()==2&&n->corridorDigs[0].progress==4&&n->corridorDigs[1].progress==4);
 auto cp=snap(n);CHECK(cp[4]==78);World r(df_load(cp.data(),cp.size()),df_destroy);CHECK(r&&snap(r.get())==cp);
 auto reject_word=[&](size_t off,uint32_t v){auto bad=cp;put_word(bad,off,v);fix_checksum(bad);World invalid(df_load(bad.data(),bad.size()),df_destroy);return !invalid;};
 CHECK(reject_word(12,9)&&reject_word(16+12,10)&&reject_word(32,1)&&reject_word(36,2)&&reject_word(24,uint32_t(n->index(xs[0]+2,ys[0],z)))&&reject_word(48+4,76));
 DFCommand cmd{0,104,1,0,0};CHECK(!df_replay(initial.data(),initial.size(),&cmd,1,0));
 auto step=[&](){return !df_step(n,1)&&!df_step(r.get(),1)&&snap(n)==snap(r.get())&&!df_audit_logistics(n);};
 if(interrupt){ // Obstruction above the innermost wall: the first wall must not be opened.
  CHECK(!df_place_wall(n,xs[0]+1,ys[0],z+1)&&!df_place_wall(r.get(),xs[0]+1,ys[0],z+1));CHECK(step()&&n->corridorDigs.size()==1&&n->corridorDigs[0].victim==3&&df_copy_access_path(n,2,1,nullptr,0)==0&&n->corridorDigs[0].progress==5&&n->solid(n->index(xs[0]+3,ys[0],z)));
  CHECK(!df_fluid_excavate(n,xs[0]+1,ys[0],z+1)&&!df_fluid_excavate(r.get(),xs[0]+1,ys[0],z+1));CHECK(step());std::cerr<<"after repair tick="<<n->s.tick<<" count="<<n->corridorDigs.size()<<" worker2="<<n->dwarves[1].x<<","<<n->dwarves[1].y<<" health="<<n->dwarves[0].health<<" jobs="<<n->rescueJobs.jobs().size()<<"\n";for(auto d:n->corridorDigs)std::cerr<<d.victim<<":"<<d.worker<<":"<<d.progress<<"\n";CHECK(n->corridorDigs.size()==2&&n->corridorDigs[0].progress==0&&n->corridorDigs[1].progress==6);
 }
 bool boundary=false;unsigned peak=0;for(int t=0;t<140&&(n->burial->buried(1)||n->burial->buried(3));++t){CHECK(step());peak=std::max(peak,unsigned(n->corridorDigs.size()));for(auto d:n->corridorDigs)if(!d.progress){auto b=snap(n);World restored(df_load(b.data(),b.size()),df_destroy);CHECK(restored&&snap(restored.get())==b);boundary=true;}}
 CHECK(boundary&&peak==2&&!n->burial->buried(1)&&!n->burial->buried(3)&&n->rescueRecovered==2&&n->corridorDigs.empty());
 for(int i=0;i<2;++i)for(int j=1;j<=lengths[i];++j)CHECK(!n->solid(n->index(xs[i]+j,ys[i],z)));
 auto rescued=n->s.tick;CHECK(!df_designate_structural_stockpile(n,24,24,z)&&!df_designate_structural_stockpile(r.get(),24,24,z)&&!df_designate_structural_stockpile(n,44,44,z)&&!df_designate_structural_stockpile(r.get(),44,44,z));
 for(int t=0;t<250&&(n->items[0].state!=3||n->items[1].state!=3);++t)CHECK(step());
 CHECK(n->items.size()==2&&n->items[0].uid==1&&n->items[1].uid==2&&n->items[0].state==3&&n->items[1].state==3&&std::all_of(n->dwarves.begin(),n->dwarves.end(),[](const auto& d){return d.health>0;})&&checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,interrupt?"corridor_interruption":"corridor_512"));
 std::cout<<"corridor pop="<<pop<<" interrupted="<<interrupt<<" peak="<<peak<<" five walls opened, two victims recovered tick="<<rescued<<" storage tick="<<n->s.tick<<" PASS\n";return 0;
}
static int corridor_capacity(){
 DFConfig c{64,64,8,18,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();int z=n->dwarves[0].z;
 for(int i=0;i<9;++i){int x=10+16*(i%3),y=10+16*(i/3);n->dwarves[2*i].x=x;n->dwarves[2*i].y=y;n->dwarves[2*i+1].x=x+2;n->dwarves[2*i+1].y=y;}
 auto initial=snap(n);CHECK(!df_journal_begin(n)&&setup(n)&&!df_enable_built_kit_provenance(n)&&!df_enable_staircase_support(n)&&!df_enable_unrestricted_hydrology(n)&&!df_enable_flooded_debris_impact(n)&&!df_enable_hydraulic_debris_burial(n)&&!df_enable_extended_hydraulic_displacement(n)&&!df_enable_emergency_access(n)&&!df_enable_corridor_access(n));
 for(int i=0;i<9;++i){int x=10+16*(i%3),y=10+16*(i/3);CHECK(!df_place_wall(n,x-1,y,z)&&!df_place_wall(n,x,y-1,z)&&!df_place_wall(n,x,y+1,z)&&!df_place_wall(n,x+1,y,z)&&!df_supply_structural_item(n,4,x,y,z+1));}
 CHECK(!df_step(n,1)&&n->corridorDigs.size()==8&&!df_audit_logistics(n));for(int i=0;i<9;++i)CHECK(n->burial->buried(2*i+1));
 for(unsigned k=0;k<8;++k)CHECK(n->corridorDigs[k].victim==2*k+1&&n->corridorDigs[k].progress==1);
 auto cp=snap(n);World r(df_load(cp.data(),cp.size()),df_destroy);CHECK(r&&snap(r.get())==cp);
 bool ninth=false;for(int t=0;t<100&&n->rescueRecovered<9;++t){CHECK(!df_step(n,1)&&!df_step(r.get(),1)&&snap(n)==snap(r.get())&&!df_audit_logistics(n)&&n->corridorDigs.size()<=8&&n->accessSearchOps<=4096);for(auto d:n->corridorDigs)ninth|=d.victim==17;}
 std::cout<<"capacity peak 8, ninth admitted="<<ninth<<" rescued="<<n->rescueRecovered<<" tick="<<n->s.tick<<"\n";CHECK(ninth&&n->rescueRecovered==9&&n->corridorDigs.empty()&&std::all_of(n->dwarves.begin(),n->dwarves.end(),[](const auto& d){return d.health>0;})&&checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,"corridor_capacity"));return 0;
}
int main(int argc,char**){if(argc>1)return corridor_scenario(4,true);return corridor_scenario(4,true)||corridor_scenario(512,false)||corridor_capacity();}
