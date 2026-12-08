#include <string>
#define FE_VERTICAL_ACCESS_NO_MAIN
#include "structural_vertical_access.cpp"
#undef FE_VERTICAL_ACCESS_NO_MAIN
static int mixed_route(bool down,int interruption){
 DFConfig c{32,32,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();const int x=14,y=14,z=n->dwarves[0].z,dir=down?1:-1,mid=z+dir,sz=z+2*dir;
 CHECK(df_enable_mixed_level_access(n)==-2&&vertical_enable(n)&&!df_enable_stacked_access(n));auto old=snap(n);CHECK(!df_journal_begin(n)&&!df_enable_mixed_level_access(n)&&!df_enable_mixed_level_access(n)&&replay(n,old)&&write_extended_fixture(n,old,"mixed_level_activation"));
 for(auto p:std::array<std::pair<int,int>,4>{{{x+3,sz},{x+3,mid},{x+2,mid},{x+2,z}}}){if(n->solid(n->index(p.first,y,p.second)))CHECK(!df_fluid_excavate(n,p.first,y,p.second));CHECK(!df_set_stairs(n,p.first,y,p.second));}
 n->dwarves[0].x=x;n->dwarves[0].y=y;n->dwarves[0].z=z;n->dwarves[1].x=x+3;n->dwarves[1].y=y;n->dwarves[1].z=sz;
 std::vector<int> prefix;CHECK(!n->access_stair_prefix(n->index(x+3,y,sz),z,prefix));
 auto initial=snap(n);CHECK(initial[4]==93);w.reset(df_load(initial.data(),initial.size()));CHECK(w&&snap(w.get())==initial);n=w.get();CHECK(!df_journal_begin(n));
 for(auto xy:std::array<std::pair<int,int>,4>{{{1,0},{-1,0},{0,1},{0,-1}}})CHECK(!df_place_wall(n,x+xy.first,y+xy.second,z));CHECK(!df_supply_structural_item(n,4,x,y,z+1));
 bool cross=false;for(int t=0;t<12&&!cross;++t){CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&n->accessSearchOps<=4096);cross=!n->generalDigs.empty()&&n->dwarves[1].z==mid;}
 CHECK(cross&&n->accessVerticalAdmissions==1&&n->dwarves[1].x==x+3&&n->generalDigs[0].path.front()==n->index(x+2,y,mid));
 std::cout<<"first vertical transition tick="<<n->s.tick<<" probes="<<n->accessSearchOps<<std::endl;
 auto cp=snap(n);World restored(df_load(cp.data(),cp.size()),df_destroy);CHECK(restored&&snap(restored.get())==cp&&cp[12]==1);
 {auto bad=cp;overwrite(bad,4,92);World invalid(df_load(bad.data(),bad.size()),df_destroy);CHECK(!invalid);}
 {auto bad=cp;overwrite(bad,32,UINT32_MAX);World invalid(df_load(bad.data(),bad.size()),df_destroy);CHECK(!invalid);}
 DFCommand malformed{0,119,1,0,0};CHECK(!df_replay(initial.data(),initial.size(),&malformed,1,0));
 auto stepBoth=[&](){return !df_step(n,1)&&!df_step(restored.get(),1)&&!df_audit_logistics(n)&&n->accessSearchOps<=4096&&snap(n)==snap(restored.get());};
 if(interruption==1){for(auto q:{n,restored.get()})CHECK(!df_remove_stairs(q,x+2,y,mid)&&q->generalDigs.empty());CHECK(stepBoth()&&stepBoth());for(auto q:{n,restored.get()})CHECK(!df_set_stairs(q,x+2,y,mid));}
 if(interruption==2){for(auto q:{n,restored.get()})CHECK(!df_add_water(q,x+2,y,mid)&&q->generalDigs.empty()&&!df_drain_water(q,x+2,y,mid));}
 bool horizontal=false;for(int t=0;t<65&&n->burial->buried(1);++t){CHECK(stepBoth());if(n->dwarves[1].z==mid&&n->dwarves[1].x==x+2)horizontal=true;}
 CHECK(horizontal&&!n->burial->buried(1)&&n->rescueRecovered==1&&n->items.size()==1&&n->items[0].uid==1&&n->dwarves[0].health&&n->dwarves[1].health);
 CHECK(checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,interruption==1?"mixed_level_repair":interruption==2?"mixed_level_drain":down?"mixed_level_descent":"mixed_level_ascent"));
 std::cout<<"recovered tick="<<n->s.tick<<" vertical moves="<<n->accessVerticalAdmissions<<" original UID="<<n->items[0].uid<<" PASS"<<std::endl;return 0;
}
static int mixed_saturation(){
 DFConfig c{64,64,8,1000,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();int z=n->dwarves[0].z;CHECK(vertical_enable(n)&&!df_enable_stacked_access(n)&&!df_enable_mixed_level_access(n));
 constexpr int count=8;int xs[count],ys[count];
 for(int i=0;i<count;++i){int x=xs[i]=8+14*(i%4),y=ys[i]=14+24*(i/4),dir=i%2?1:-1,mid=z+dir,sz=z+2*dir;
  for(auto p:std::array<std::pair<int,int>,4>{{{x+3,sz},{x+3,mid},{x+2,mid},{x+2,z}}}){if(n->solid(n->index(p.first,y,p.second)))CHECK(!df_fluid_excavate(n,p.first,y,p.second));CHECK(!df_set_stairs(n,p.first,y,p.second));}
  auto& v=n->dwarves[2*i];auto& r=n->dwarves[2*i+1];v.x=x;v.y=y;v.z=z;r.x=x+3;r.y=y;r.z=sz;
 }
 for(size_t j=2*count;j<n->dwarves.size();++j){auto& d=n->dwarves[j];d.x=60;d.y=60;d.z=z;}
 auto initial=snap(n);w.reset(df_load(initial.data(),initial.size()));CHECK(w&&snap(w.get())==initial);n=w.get();CHECK(!df_journal_begin(n));
 for(int i=0;i<count;++i){for(auto xy:std::array<std::pair<int,int>,4>{{{1,0},{-1,0},{0,1},{0,-1}}})CHECK(!df_place_wall(n,xs[i]+xy.first,ys[i]+xy.second,z));CHECK(!df_supply_structural_item(n,4,xs[i],ys[i],z+1));}
 CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&n->accessSearchOps<=4096);
 auto cp=snap(n);World restored(df_load(cp.data(),cp.size()),df_destroy);CHECK(restored&&snap(restored.get())==cp);
 size_t peak=n->generalDigs.size();unsigned probes=n->accessSearchOps;
 for(int t=0;t<100&&n->rescueRecovered<count;++t){CHECK(!df_step(n,1)&&!df_step(restored.get(),1)&&snap(n)==snap(restored.get())&&!df_audit_logistics(n)&&n->accessSearchOps<=4096);peak=std::max(peak,n->generalDigs.size());probes=std::max(probes,n->accessSearchOps);}
 std::cout<<"workers="<<n->dwarves.size()<<" recovered="<<n->rescueRecovered<<" tick="<<n->s.tick<<" peak routes="<<peak<<" peak counted probes="<<probes<<" vertical moves="<<n->accessVerticalAdmissions<<std::endl;
 CHECK(peak==8&&n->rescueRecovered==count&&n->accessVerticalAdmissions==2*count&&n->items.size()==count&&std::all_of(n->dwarves.begin(),n->dwarves.end(),[](const auto& d){return d.health>0;}));
 for(int i=0;i<count;++i)CHECK(n->items[i].uid==unsigned(i+1)&&!n->burial->buried(2*i+1));
 CHECK(checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,"mixed_level_saturation_1000"));return 0;
}
int main(int argc,char** argv){std::string mode=argc>1?argv[1]:"up";return mode=="saturation"?mixed_saturation():mixed_route(mode=="down",mode=="repair"?1:mode=="drain"?2:0);}
