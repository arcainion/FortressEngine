#define FE012_FIXTURE_ONLY
#include "environmental_archive.cpp"
using Env=Session::Environment;
using Resolution=Store::Resolution;
static NativeWorld native(const Archive& a,WorldId w){
 auto b=a.exchange().adapter().native_checkpoint(w);CHECK(b);NativeWorld raw(df_load(b->data(),uint32_t(b->size())));CHECK(raw);return raw;
}
static void interrupted(const char* prefix){
 auto w=thermal(23,1);DFDwarf d{};CHECK(df_copy_dwarves(w.get(),&d,1)==1);
 CHECK(add(w.get(),1,{d.x,d.y,d.z})==1&&!df_designate_stonework(w.get(),3,3,1)&&!df_queue_recipe(w.get(),1,3,3,1));
 PhysicalExchange ex(91,42);auto a=ex.import_new(save(w.get()));CHECK(a&&ex.enroll(*a,1)==1);
 auto s=migrate(ex);auto g=Archive::genesis(s.snapshot());CHECK(g);auto u=Archive::open(g->checkpoint,g->head);CHECK(u);
 for(int i=0;i<30&&!u->claim(1);++i)CHECK(u->step(*a));
 auto token=u->claim(1);CHECK(token);
 auto raw=native(*u,*a);CHECK(df_copy_dwarves(raw.get(),&d,1)==1);TilePosition at{d.x,d.y,d.z};
 auto original=u->tail();CHECK(!u->change_environment(*a,Env::heat,{-1,0,0})&&u->tail()==original);
 CHECK(!u->change_environment(*a,static_cast<Env>(99),at)&&u->tail()==original);
 auto wrong=*a;++wrong.generation;CHECK(!u->change_environment(wrong,Env::heat,at)&&u->tail()==original);
 Session::fail_publication(true);CHECK(!u->change_environment(*a,Env::heat,at)&&u->tail()==original);Session::fail_publication(false);
 auto base_energy=energy(raw.get());
 for(int i=0;i<4;++i){CHECK(u->change_environment(*a,Env::heat,at)&&u->claim(1)==token);CHECK(u->records().back().op==9&&u->records().back().trace.empty());}
 CHECK(energy(*u,*a).energy_added==base_energy.energy_added+3200);
 auto hot=u->tail();auto altered=hot;
 // FPT1 command framing: change the last intervention's action, then repair CRC.
 // Each environmental record has 56 bytes of command framing plus 8 receipt bytes.
 auto word=[&](std::size_t p){return uint32_t(altered[p])|(uint32_t(altered[p+1])<<8)|(uint32_t(altered[p+2])<<16)|(uint32_t(altered[p+3])<<24);};
 std::size_t last=altered.size()-4-word(12)-64;CHECK(word(last)==9&&word(last+12)==1);altered[last+12]=2;
 auto crc=persistence_detail::crc32(altered,altered.size()-4);for(unsigned i=0;i<4;++i)altered[altered.size()-4+i]=uint8_t(crc>>(8*i));
 CHECK(!Archive::restore(g->checkpoint,g->head,altered));
 auto recovered=Archive::restore(g->checkpoint,g->head,hot);CHECK(recovered&&recovered->claim(1)==token&&recovered->tail()==hot);
 CHECK(recovered->step(*a)&&!recovered->claim(1));
 CHECK(!recovered->cancel_claim(*token)&&recovered->reconcile()->live_by_material[1]==1&&recovered->reconcile()->retired==0);
 bool released=false;for(const auto& r:recovered->records().back().trace)released|=r.uid==1&&r.kind==3;CHECK(released);
 auto seal=recovered->seal();CHECK(seal&&Archive::verify_link(g->checkpoint,g->head,*seal));
 if(prefix){std::string p(prefix);write(p+"-genesis.fpa",g->checkpoint);write(p+"-genesis.fep",g->proof);write(p+"-next.fpa",seal->checkpoint);write(p+"-next.fpt",seal->proof);}
 auto cold=Archive::open(seal->checkpoint,seal->head);CHECK(cold&&!cold->claim(1)&&!cold->cancel_claim(*token));
 bool completed=false,reclaimed=false;
 for(int i=0;i<250&&!completed;++i){
  CHECK(cold->step(*a));auto t=cold->claim(1);if(t){CHECK(t->epoch>token->epoch&&!cold->cancel_claim(*token));reclaimed=true;}
  for(auto p:cold->records().back().production){CHECK(p.first==1&&p.output==1&&p.output_material==3);completed=true;}
 }
 CHECK(reclaimed&&completed&&cold->reconcile()->live_by_material[3]==1);energy(*cold,*a);
 auto end=cold->seal();CHECK(end&&Archive::verify_link(seal->checkpoint,seal->head,*end));
 std::cout<<"native thermal interruption, release, stale epoch, cross-seal reacquisition and completion PASS\n";
}
static void transfer(){
 auto w=thermal(23),target=thermal(23);CHECK(add(w.get(),3)==1);
 PhysicalExchange ex(92,42);auto a=ex.import_new(save(w.get())),b=ex.import_new(save(target.get()));CHECK(a&&b&&ex.enroll(*a,1)==1);
 auto s=migrate(ex);auto g=Archive::genesis(s.snapshot());CHECK(g);auto u=Archive::open(g->checkpoint,g->head);CHECK(u);
 TilePosition at{4,4,1};CHECK(u->depart({{92,1},1,*a,*b,at}));
 CHECK(u->change_environment(*b,Env::heat,at));auto hot=u->tail();CHECK(!u->settle({92,1},TransferStage::arrived)&&u->tail()==hot);
 CHECK(u->change_environment(*b,Env::cool,at));CHECK(u->settle({92,1},TransferStage::arrived));
 CHECK(u->reconcile()->live_by_material[3]==1&&same_world(u->exchange().item(1)->owner,*b));energy(*u,*b);
 auto x=fixture();CHECK(!df_enable_unrestricted_hydrology(x.get())); // hydraulics without thermal
 auto y=fixture();CHECK(add(y.get(),3)==1);
 PhysicalExchange hydraulic(93,42);auto h=hydraulic.import_new(save(x.get())),source=hydraulic.import_new(save(y.get()));CHECK(h&&source&&hydraulic.enroll(*source,1)==1);auto hs=migrate(hydraulic);
 CHECK(hs.depart({{93,1},1,*source,*h,at}));
 CHECK(hs.change_environment(*h,Env::water,at));auto image=hs.exchange().adapter().native_checkpoint(*h);CHECK(image);
 NativeWorld wet(df_load(image->data(),uint32_t(image->size())));DFFluidStats stats{};CHECK(wet&&!df_get_fluid_stats(wet.get(),&stats)&&stats.volume==1&&stats.added==1);
 auto wet_tail=hs.snapshot();CHECK(!hs.settle({93,1},TransferStage::arrived)&&hs.snapshot()==wet_tail);
 CHECK(hs.change_environment(*h,Env::drain,at)&&hs.settle({93,1},TransferStage::arrived));auto drained=hs.snapshot();CHECK(Session::restore(drained)->snapshot()==drained);
 auto invalid=hs.snapshot();CHECK(!hs.change_environment(*h,Env::heat,at)&&hs.snapshot()==invalid);
 auto seal=u->seal();CHECK(seal&&Archive::verify_link(g->checkpoint,g->head,*seal));
 std::cout<<"in-transit heat rejection, cooling/arrival, hydraulic commands and replay PASS\n";
}
struct FaultAuthority final:Store::Authority {
 Store::FileAuthority real;enum Mode{normal,read_lost,before,after} mode=normal;
 explicit FaultAuthority(const fs::path& p):real(p){}
 std::optional<Store::Head> read()const override{if(mode==read_lost)throw std::runtime_error("read lost");return real.read();}
 bool compare_exchange(const std::optional<Store::Head>& expected,const Store::Head& next)override{
  if(mode==before)throw std::runtime_error("request lost");bool ok=real.compare_exchange(expected,next);
  if(mode==after)throw std::runtime_error("ack lost");return ok;
 }
};
static void resolution(const fs::path& root){
 CHECK(!fs::exists(root));fs::create_directories(root/"data");fs::create_directories(root/"local");fs::create_directories(root/"witness");
 auto w=thermal(23);CHECK(add(w.get(),3)==1);PhysicalExchange ex(94,42);auto a=ex.import_new(save(w.get()));CHECK(a&&ex.enroll(*a,1)==1);
 auto s=migrate(ex);auto g=Archive::genesis(s.snapshot());CHECK(g);
 FaultAuthority authority(root/"witness");Store store(root/"data",root/"local",authority);Store::Attempt init_try;
 authority.mode=FaultAuthority::after;CHECK(store.initialize(*g,&init_try)==Result::indeterminate&&init_try.candidate);
 authority.mode=FaultAuthority::read_lost;CHECK(store.resolve(init_try)==Resolution::unavailable&&!store.head());
 authority.mode=FaultAuthority::normal;CHECK(store.resolve(init_try)==Resolution::confirmed);auto h=store.head();CHECK(h==init_try.candidate);
 auto cmd=[&](Archive& u){return u.change_environment(*a,Env::heat,{4,4,1});};
 Store::Attempt rejected;authority.mode=FaultAuthority::before;
 CHECK(store.append(*h,cmd,&rejected)==Result::indeterminate&&rejected.candidate&&store.resolve(rejected)==Resolution::unchanged);
 authority.mode=FaultAuthority::after;Store::Attempt ambiguous;CHECK(store.append(*h,cmd,&ambiguous)==Result::indeterminate&&ambiguous.candidate==rejected.candidate);
 authority.mode=FaultAuthority::normal;CHECK(store.resolve(ambiguous)==Resolution::confirmed&&store.head()==ambiguous.candidate);
 auto recovered=store.recover(*ambiguous.candidate);CHECK(recovered&&energy(*recovered,*a).energy_added==800);
 auto advanced=*store.head();Store::Attempt seal_try;authority.mode=FaultAuthority::after;
 CHECK(store.seal(advanced,&seal_try)==Result::indeterminate&&seal_try.candidate);
 authority.mode=FaultAuthority::normal;CHECK(store.resolve(seal_try)==Resolution::confirmed&&store.resolve(ambiguous)==Resolution::superseded);
 CHECK(store.append(advanced,cmd,&ambiguous)==Result::conflict&&!ambiguous.candidate);
 CHECK(store.resolve(ambiguous)==Resolution::unavailable&&!fs::exists(root/"local"/"head"));
 fs::remove_all(root);std::cout<<"authority request loss, acknowledgement loss, read outage, exact recovery and supersession PASS\n";
}
int main(int argc,char** argv){
 CHECK(argc==2||argc==3);interrupted(argc==3?argv[2]:nullptr);transfer();resolution(argv[1]);std::cout<<"FE-013 PASS checks="<<checks<<"\n";
}
