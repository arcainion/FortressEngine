#define main previous_stage_main
#include "../../tests/large_world_terrain_commit_profile.cpp"
#undef main
int main(int argc,char** argv){
 CHECK(argc==3);const int side=std::atoi(argv[1]);CHECK(side==128||side==256);
 DFConfig cfg{side,side,side/4,0,42};World w(df_create(&cfg),df_destroy);CHECK(w);
 CHECK(df_enable_hydrology(w.get())==0);
 const int x=15,y=5,z=cfg.levels/2,a=w->index(x,y,z);
 for(int trial=0;trial<7;++trial){
  CHECK(df_place_wall(w.get(),x,y,z)==0);w->ensure_connectivity();
  CHECK(df_journal_begin(w.get())==0);
  begin();auto start=Clock::now();int rc=df_fluid_excavate(w.get(),x,y,z);double ms=std::chrono::duration<double,std::milli>(Clock::now()-start).count();measuring=false;
  CHECK(rc==0&&w->pass(a)&&!w->connectivityDirty&&df_journal_count(w.get())==1);
  std::cout<<"EDIT side="<<side<<" trial="<<trial<<" ms="<<ms<<" calls="<<calls<<" peak="<<peak<<" requested="<<total<<std::endl;
  w->recording=false;
 }
 auto bytes=snap(w.get());CHECK(!bytes.empty());std::ofstream out(argv[2],std::ios::binary);out.write(reinterpret_cast<const char*>(bytes.data()),bytes.size());CHECK(out.good());out.close();
 std::cout<<"PASS paired actual excavation"<<std::endl;return 0;
}
