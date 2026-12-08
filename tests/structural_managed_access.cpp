#define FE_DYNAMIC_ACCESS_NO_MAIN
#include "structural_dynamic_access.cpp"
#undef FE_DYNAMIC_ACCESS_NO_MAIN
static bool managed_enable(DFWorld* n){return dynamic_enable(n)&&!df_enable_fair_access(n)&&!df_enable_durable_access(n)&&!df_enable_immediate_access(n)&&!df_enable_managed_access(n)&&!df_enable_managed_access(n);}
static uint32_t word(const std::vector<uint8_t>& a,size_t off){uint32_t v=0;for(int k=0;k<4;++k)v|=uint32_t(a[off+k])<<(8*k);return v;}
static void overwrite(std::vector<uint8_t>& a,size_t off,uint32_t v){for(int k=0;k<4;++k)a[off+k]=uint8_t(v>>(8*k));fix_checksum(a);}
static int cap(){
 DFConfig c{96,96,8,73,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();int z=n->dwarves[0].z;
 for(int i=0;i<72;++i){n->dwarves[i].x=7+10*(i%9);n->dwarves[i].y=7+10*(i/9);}n->dwarves[72].x=9;n->dwarves[72].y=7;
 auto initial=snap(n);CHECK(df_enable_managed_access(n)==-2&&!df_journal_begin(n)&&managed_enable(n));
 for(int i=0;i<72;++i){auto d=n->dwarves[i];for(auto xy:std::array<std::pair<int,int>,4>{{{1,0},{-1,0},{0,1},{0,-1}}}){CHECK(!df_place_wall(n,d.x+xy.first,d.y+xy.second,z));if(!i)CHECK(!df_place_wall(n,d.x+xy.first,d.y+xy.second,z+1));}CHECK(!df_supply_structural_item(n,4,d.x,d.y,z+1));}
 for(auto xy:std::array<std::pair<int,int>,3>{{{10,7},{9,6},{9,8}}})CHECK(!df_place_wall(n,xy.first,xy.second,z));
 size_t peak=0;bool cursorEvicted=false;for(int t=0;t<75&&!cursorEvicted;++t){CHECK(!df_step(n,1)&&!df_audit_logistics(n)&&n->accessSearchOps<=4096&&n->accessFrontiers.size()<=64);peak=std::max(peak,n->accessFrontiers.size());cursorEvicted=n->evictedAccess.count(1);if(t%5==0||cursorEvicted)std::cout<<"tick="<<n->s.tick<<" live="<<n->accessFrontiers.size()<<" evictions="<<n->accessEvictions<<" deferrals="<<n->accessCapacityDeferrals<<" saved="<<n->evictedAccess.size()<<" victim1 cursor="<<(n->accessFrontiers.count(1)?n->accessFrontiers.at(1).durableWorker:0)<<std::endl;}
 CHECK(peak==64&&n->accessEvictions&&cursorEvicted&&n->evictedAccess.at(1).second==73&&n->burial->buried(1));
 auto cp=snap(n);CHECK(word(cp,4)==86&&word(cp,12)>=1&&word(cp,16)==1&&word(cp,24)==73);World restored(df_load(cp.data(),cp.size()),df_destroy);CHECK(restored&&snap(restored.get())==cp&&restored->evictedAccess==n->evictedAccess);
 for(auto badWord:std::array<std::pair<size_t,uint32_t>,5>{{{12,1001},{16,0},{20,UINT32_MAX},{24,1},{24,74}}}){auto bad=cp;overwrite(bad,badWord.first,badWord.second);World invalid(df_load(bad.data(),bad.size()),df_destroy);CHECK(!invalid);}
 for(auto q:{n,restored.get()})CHECK(!df_fluid_excavate(q,8,7,z+1));
 bool admitted=false;for(int t=0;t<60&&n->burial->buried(1);++t){CHECK(!df_step(n,1)&&!df_step(restored.get(),1)&&!df_audit_logistics(n)&&n->accessFrontiers.size()<=64&&n->accessSearchOps<=4096);CHECK(snap(n)==snap(restored.get()));for(auto& d:n->generalDigs)admitted|=d.victim==1&&d.worker==73;}
 std::cout<<"cap="<<peak<<" evictions="<<n->accessEvictions<<" deferrals="<<n->accessCapacityDeferrals<<" admitted="<<admitted<<" recovered tick="<<n->s.tick<<std::endl;
 CHECK(admitted&&!n->burial->buried(1)&&n->dwarves[0].health&&!n->evictedAccess.count(1)&&checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,"managed_access_capacity"));return 0;
}
static int internal_water(){
 DFConfig c{64,64,8,4,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();int z=n->dwarves[0].z;
 const int xs[]={18,46},ys[]={18,46};for(int i=0;i<2;++i){auto& v=n->dwarves[2*i];auto& d=n->dwarves[2*i+1];v.x=xs[i];v.y=ys[i];d.x=xs[i]+4;d.y=ys[i]+2;}
 auto initial=snap(n);CHECK(!df_journal_begin(n)&&managed_enable(n));
 for(int i=0;i<2;++i){for(int x=-2;x<=2;++x)for(int y=-2;y<=2;++y)if(x||y)CHECK(!df_place_wall(n,xs[i]+x,ys[i]+y,z));CHECK(!df_supply_structural_item(n,4,xs[i],ys[i],z+1));}
 for(int t=0;t<15;++t){CHECK(!df_step(n,1)&&!df_audit_logistics(n));if(n->generalDigs.size()==2&&n->generalDigs[0].progress>=3&&n->generalDigs[1].progress>=3)break;}
 CHECK(n->generalDigs.size()==2);auto a=n->generalDigs[0],b=n->generalDigs[1];CHECK(a.progress>=3&&a.progress<9&&b.progress>=3&&b.progress<9&&n->solid(a.path.front()));auto p=n->pos(a.path.front());
 // Two levels above the barrier: public placement is safe, actual gravity flow floods its overhead cell inside tick().
 CHECK(z+2<c.levels&&!df_add_water(n,p[0],p[1],z+2)&&n->generalDigs.size()==2&&n->general_route_safe(a));
 auto cp=snap(n);World r(df_load(cp.data(),cp.size()),df_destroy);CHECK(r&&snap(r.get())==cp&&word(cp,12)==0);
 World legacy(df_load(cp.data()+16,cp.size()-20),df_destroy);CHECK(legacy&&legacy->immediateAccess&&!legacy->managedAccess);
 DFCommand malformed{n->s.tick,112,1,0,0};CHECK(!df_replay(cp.data(),cp.size(),&malformed,1,n->s.tick));
 CHECK(!df_step(n,1)&&!df_step(r.get(),1)&&!df_step(legacy.get(),1)&&snap(n)==snap(r.get())&&!df_audit_logistics(n));
 CHECK(legacy->generalDigs.size()==2&&legacy->generalDigs[0].victim==a.victim&&legacy->generalDigs[0].progress==a.progress+1&&legacy->tiles[legacy->index(p[0],p[1],z+1)].water==1);
 CHECK(n->accessInternalCancellations==1&&n->generalDigs.size()==1&&n->generalDigs[0].victim==b.victim&&n->generalDigs[0].progress==b.progress+1&&n->solid(a.path.front()));
 CHECK(n->tiles[n->index(p[0],p[1],z+1)].water==1&&n->fluidVolume==1);
 std::cout<<"internal water cancellation tick="<<n->s.tick<<" independent progress="<<n->generalDigs[0].progress<<" water="<<n->fluidVolume<<std::endl;
 for(auto q:{n,r.get()})CHECK(!df_drain_water(q,p[0],p[1],z+1));
 for(int t=0;t<100&&n->rescueRecovered<2;++t)CHECK(!df_step(n,1)&&!df_step(r.get(),1)&&snap(n)==snap(r.get())&&!df_audit_logistics(n));
 CHECK(n->rescueRecovered==2&&n->fluidVolume==0&&n->items.size()==2&&checkpoint(n)&&replay(n,initial)&&write_extended_fixture(n,initial,"managed_access_internal_water"));std::cout<<"both recovered tick="<<n->s.tick<<std::endl;return 0;
}
#ifndef FE_MANAGED_ACCESS_NO_MAIN
int main(int argc,char** argv){return argc>1?internal_water():cap();}
#endif
