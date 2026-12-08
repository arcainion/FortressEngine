#include <string>
#define FE_VERTICAL_ACCESS_NO_MAIN
#include "structural_vertical_access.cpp"
#undef FE_VERTICAL_ACCESS_NO_MAIN
static int stacked(bool down,bool maximum,bool interrupt){
 DFConfig c{maximum?64:32,maximum?64:32,8,maximum?1000:2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();const int z=n->dwarves[0].z;CHECK(df_enable_stacked_access(n)==-2&&vertical_enable(n));
 auto old=snap(n);CHECK(!df_journal_begin(n)&&!df_enable_stacked_access(n)&&!df_enable_stacked_access(n)&&replay(n,old));
 CHECK(write_extended_fixture(n,old,"stacked_activation"));
 const int count=maximum?2:1;int xs[]={14,44},ys[]={14,44};
 for(int i=0;i<count;++i){int x=xs[i],y=ys[i],dir=(down||i)?1:-1,sz=z+dir*3;CHECK(sz>=0&&sz<c.levels);for(int k=0;k<=3;++k){int a=z+dir*k;if(n->solid(n->index(x+2,y,a)))CHECK(!df_fluid_excavate(n,x+2,y,a));CHECK(!df_set_stairs(n,x+2,y,a));}auto& v=n->dwarves[2*i];auto& r=n->dwarves[2*i+1];v.x=x;v.y=y;v.z=z;r.x=x+2;r.y=y;r.z=sz;std::vector<int> path;CHECK(n->access_stair_prefix(n->index(r.x,r.y,r.z),z,path)&&path.size()==3);}
 for(size_t i=2*count;i<n->dwarves.size();++i){auto& d=n->dwarves[i];d.x=60;d.y=4;d.z=z;}
 auto initial=snap(n);CHECK(initial[4]==92&&initial[12]==0);w.reset(df_load(initial.data(),initial.size()));CHECK(w&&snap(w.get())==initial);n=w.get();CHECK(!df_audit_logistics(n)&&!df_journal_begin(n));
 for(int i=0;i<count;++i){for(auto xy:std::array<std::pair<int,int>,4>{{{1,0},{-1,0},{0,1},{0,-1}}})CHECK(!df_place_wall(n,xs[i]+xy.first,ys[i]+xy.second,z));CHECK(!df_supply_structural_item(n,4,xs[i],ys[i],z+1));}
 CHECK(!df_step(n,1)&&!df_audit_logistics(n));std::cout<<"tick 1 routes="<<n->generalDigs.size()<<" vertical steps="<<n->accessVerticalAdmissions<<" worker z="<<n->dwarves[1].z<<std::endl;
 CHECK(n->accessVerticalAdmissions==unsigned(count)&&n->generalDigs.size()==size_t(count)&&n->dwarves[1].z==z+(down?2:-2));
 auto cp=snap(n);CHECK(cp[12]==count);World restored(df_load(cp.data(),cp.size()),df_destroy);CHECK(restored&&snap(restored.get())==cp&&!df_audit_logistics(restored.get()));
 for(auto badWord:std::array<std::pair<size_t,uint32_t>,5>{{{16,0},{20,0},{24,1},{28,9},{32,UINT32_MAX}}}){auto bad=cp;overwrite(bad,badWord.first,badWord.second);World invalid(df_load(bad.data(),bad.size()),df_destroy);CHECK(!invalid);}
 DFCommand malformed{0,118,1,0,0};CHECK(!df_replay(initial.data(),initial.size(),&malformed,1,0));
 if(interrupt){int a=z+(down?1:-1);CHECK(!df_remove_stairs(n,xs[0]+2,ys[0],a)&&!df_remove_stairs(restored.get(),xs[0]+2,ys[0],a));CHECK(n->generalDigs.empty()&&!df_audit_logistics(n)&&snap(n)==snap(restored.get()));CHECK(!df_set_stairs(n,xs[0]+2,ys[0],a)&&!df_set_stairs(restored.get(),xs[0]+2,ys[0],a));}
 {World flooded(df_load(cp.data(),cp.size()),df_destroy);CHECK(flooded&&!df_add_water(flooded.get(),xs[0]+2,ys[0],z+(down?1:-1)));CHECK(flooded->generalDigs.size()==size_t(count-1)&&!df_audit_logistics(flooded.get())&&checkpoint(flooded.get()));}
 for(int t=0;t<60&&n->rescueRecovered<unsigned(count);++t){CHECK(!df_step(n,1)&&!df_step(restored.get(),1)&&!df_audit_logistics(n)&&n->accessSearchOps<=4096);CHECK(snap(n)==snap(restored.get()));}
 CHECK(n->rescueRecovered==unsigned(count)&&n->accessVerticalAdmissions==unsigned(count*3)&&n->items.size()==size_t(count));for(int i=0;i<count;++i)CHECK(n->items[i].uid==unsigned(i+1)&&!n->burial->buried(2*i+1));CHECK(std::all_of(n->dwarves.begin(),n->dwarves.end(),[](const auto& d){return d.health>0;}));
 CHECK(checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,maximum?"stacked_maximum":interrupt?"stacked_interruption":down?"stacked_descent":"stacked_ascent"));
 std::cout<<"recovered="<<n->rescueRecovered<<" tick="<<n->s.tick<<" workers="<<n->dwarves.size()<<" vertical steps="<<n->accessVerticalAdmissions<<" PASS"<<std::endl;return 0;
}
int main(int argc,char** argv){std::string m=argc>1?argv[1]:"up";return stacked(m=="down",m=="maximum",m=="interrupt");}
