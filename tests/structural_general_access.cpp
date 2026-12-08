#include <string>
#define FE_EXTENDED_HYDRAULIC_NO_MAIN
#include "structural_extended_hydraulic.cpp"
#undef FE_EXTENDED_HYDRAULIC_NO_MAIN
static void put_word(std::vector<uint8_t>& b,size_t off,uint32_t v){for(int k=0;k<4;++k)b[off+k]=uint8_t(v>>(8*k));}
static int bent(int pop,bool weighted=false){
 DFConfig c{64,64,8,pop,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();int z=n->dwarves[0].z;
 const int xs[]={18,46},ys[]={18,46};for(int i=0;i<2;++i){auto& v=n->dwarves[2*i];auto& d=n->dwarves[2*i+1];v.x=xs[i];v.y=ys[i];d.x=xs[i]+4;d.y=ys[i]+2;}
 auto initial=snap(n);CHECK(df_enable_general_access(n)==-2&&!df_journal_begin(n)&&setup(n)&&!df_enable_built_kit_provenance(n)&&!df_enable_staircase_support(n)&&!df_enable_unrestricted_hydrology(n)&&!df_enable_flooded_debris_impact(n)&&!df_enable_hydraulic_debris_burial(n)&&!df_enable_extended_hydraulic_displacement(n)&&!df_enable_emergency_access(n)&&!df_enable_corridor_access(n)&&!df_enable_general_access(n)&&!df_enable_general_access(n)&&(!weighted||!df_enable_cost_aware_access(n)));
 for(int i=0;i<2;++i){for(int x=-2;x<=2;++x)for(int y=-2;y<=2;++y)if(x||y)CHECK(!df_place_wall(n,xs[i]+x,ys[i]+y,z));CHECK(!df_supply_structural_item(n,4,xs[i],ys[i],z+1));}
 CHECK(!df_step(n,1)&&n->burial->buried(1)&&n->burial->buried(3));std::cout<<"initial general records="<<n->generalDigs.size()<<" probes="<<n->accessSearchOps<<"\n";
 CHECK(n->generalDigs.size()==2&&!df_audit_logistics(n));
 bool bend=false;unsigned walls=0;for(auto& r:n->generalDigs){auto& d=n->dwarves[r.worker-1];auto a=n->index(d.x,d.y,d.z);int last=-1;unsigned count=0;for(auto b:r.path){auto ns=n->neighbors(a);int dir=int(std::find(ns.begin(),ns.begin()+4,b)-ns.begin());bend|=last>=0&&last!=dir;last=dir;count+=n->solid(b);a=b;}walls+=count;std::cout<<"victim="<<r.victim<<" worker="<<r.worker<<" steps="<<r.path.size()<<" walls="<<count<<"\n";}
 CHECK(bend&&walls==4);
 for(int t=0;t<8&&std::none_of(n->generalDigs.begin(),n->generalDigs.end(),[](auto& r){return r.progress>0;});++t)CHECK(!df_step(n,1));CHECK(n->generalDigs.size()==2&&n->generalDigs[0].progress>0);
 auto cp=snap(n);CHECK(cp[4]==(weighted?80:79));World r(df_load(cp.data(),cp.size()),df_destroy);CHECK(r&&snap(r.get())==cp);
 if(!weighted){
 auto reject=[&](size_t off,uint32_t v){auto bad=cp;put_word(bad,off,v);fix_checksum(bad);World invalid(df_load(bad.data(),bad.size()),df_destroy);return !invalid;};
 CHECK(reject(12,9)&&reject(16,0)&&reject(20,1)&&reject(24,10)&&reject(28,9)&&reject(32,UINT32_MAX));if(n->generalDigs[0].path.size()>1)CHECK(reject(36,uint32_t(n->generalDigs[0].path[0])));
 DFCommand cmd{0,105,1,0,0};CHECK(!df_replay(initial.data(),initial.size(),&cmd,1,0));
 }
 bool intermediate=false;for(int t=0;t<120&&n->rescueRecovered<2;++t){CHECK(!df_step(n,1)&&!df_step(r.get(),1)&&!df_audit_logistics(n)&&n->accessSearchOps<=4096);if(pop<10||t%10==0)CHECK(snap(n)==snap(r.get()));for(auto& e:n->generalDigs)intermediate|=e.progress==0;}
 std::cout<<"recovered="<<n->rescueRecovered<<" tick="<<n->s.tick<<" remaining="<<n->generalDigs.size()<<"\n";CHECK(intermediate&&n->rescueRecovered==2&&n->generalDigs.empty()&&snap(n)==snap(r.get()));
 for(int i=0;i<2;++i)CHECK(!df_designate_structural_stockpile(n,xs[i]+5,ys[i]+3,z));
 for(int t=0;t<250&&(n->items[0].state!=3||n->items[1].state!=3);++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));
 CHECK(n->items.size()==2&&n->items[0].uid==1&&n->items[1].uid==2&&n->items[0].state==3&&n->items[1].state==3&&std::all_of(n->dwarves.begin(),n->dwarves.end(),[](const auto& d){return d.health>0;})&&checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,weighted?"cost_aware_bent_512":pop==512?"general_bent_512":"general_bent_small"));
 std::cout<<"bent corridor pop="<<pop<<" four walls, two victims, storage tick="<<n->s.tick<<" PASS\n";return 0;
}
static int interruption(){
 DFConfig c{32,32,8,4,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();int x=14,y=14,z=n->dwarves[0].z;
 const int dx[]={0,4,5,4},dy[]={0,2,2,3};for(int i=0;i<4;++i){n->dwarves[i].x=x+dx[i];n->dwarves[i].y=y+dy[i];}
 auto initial=snap(n);CHECK(!df_journal_begin(n)&&setup(n)&&!df_enable_built_kit_provenance(n)&&!df_enable_staircase_support(n)&&!df_enable_unrestricted_hydrology(n)&&!df_enable_flooded_debris_impact(n)&&!df_enable_hydraulic_debris_burial(n)&&!df_enable_extended_hydraulic_displacement(n)&&!df_enable_emergency_access(n)&&!df_enable_corridor_access(n)&&!df_enable_general_access(n));
 for(int a=-2;a<=2;++a)for(int b=-2;b<=2;++b)if(a||b)CHECK(!df_place_wall(n,x+a,y+b,z));CHECK(!df_supply_structural_item(n,4,x,y,z+1));
 CHECK(!df_step(n,1)&&n->generalDigs.size()==1);for(int t=0;t<10&&n->generalDigs[0].progress<4;++t)CHECK(!df_step(n,1)&&n->generalDigs.size()==1);
 auto active=n->generalDigs[0];CHECK(active.progress==4&&active.victim==1);auto d=n->dwarves[active.worker-1];std::cout<<"interrupt worker="<<active.worker<<" tick="<<n->s.tick<<" at "<<d.x<<","<<d.y<<"\n";
 CHECK(!df_supply_structural_item(n,4,d.x,d.y,d.z+1)&&!df_step(n,1)&&n->burial->buried(active.worker)&&n->burial->buried(1)&&!df_audit_logistics(n));
 CHECK(std::none_of(n->generalDigs.begin(),n->generalDigs.end(),[&](auto& r){return r.worker==active.worker;}));
 auto cp=snap(n);World r(df_load(cp.data(),cp.size()),df_destroy);CHECK(r&&snap(r.get())==cp);
 bool replacement=false;for(auto& e:n->generalDigs)replacement|=e.victim==1&&e.worker!=active.worker;
 for(int t=0;t<100&&n->rescueRecovered<2;++t){CHECK(!df_step(n,1)&&!df_step(r.get(),1)&&!df_audit_logistics(n)&&snap(n)==snap(r.get()));for(auto& e:n->generalDigs)replacement|=e.victim==1&&e.worker!=active.worker;}
 std::cout<<"replacement="<<replacement<<" rescued="<<n->rescueRecovered<<" tick="<<n->s.tick<<"\n";
 CHECK(replacement&&n->rescueRecovered==2&&n->generalDigs.empty()&&std::all_of(n->dwarves.begin(),n->dwarves.end(),[](auto& d){return d.health>0;})&&n->items.size()==2&&n->items[0].uid==1&&n->items[1].uid==2&&checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,"general_replacement"));return 0;
}
int main(int argc,char** argv){return argc>1?(std::string(argv[1])=="interrupt"?interruption():bent(512,std::string(argv[1])=="weighted")):bent(4);}
