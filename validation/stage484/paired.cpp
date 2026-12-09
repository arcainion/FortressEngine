#define main previous_stage_main
#include "../../tests/large_world_terrain_commit_profile.cpp"
#undef main
int main(int argc,char** argv){
 CHECK(argc==2);const int side=std::atoi(argv[1]);CHECK(side==128||side==256);
 DFConfig cfg{side,side,side/4,side==256?1000:100,42};
 World w(df_create(&cfg),df_destroy);CHECK(w);w->surfaceNavigation=true;
 for(int trial=0;trial<7;++trial){
  for(int mode=0;mode<2;++mode){
   if(mode==0){w->local.clear();w->components.clear();w->boundary.clear();w->regions.clear();w->dirtyChunks.clear();}
   else {int z=cfg.levels/2,a=w->index(15,16,z);auto& t=w->tiles[a];t.water=t.water==7?0:7;w->tiles.changed(a);w->dirtyChunks.insert(w->chunk(a));}
   w->connectivityDirty=true;
   begin();auto start=Clock::now();w->ensure_connectivity();double ms=std::chrono::duration<double,std::milli>(Clock::now()-start).count();measuring=false;
   std::cout<<"PAIR side="<<side<<" trial="<<trial<<" dirty="<<mode<<" ms="<<ms<<" calls="<<calls<<" peak="<<peak<<" requested="<<total<<" components="<<w->nav.components<<" portals="<<w->graph.portal_edges<<std::endl;
  }
  begin();auto start=Clock::now();{World copy(new DFWorld(*w),df_destroy);CHECK(copy->graph.portal_edges==w->graph.portal_edges);}double ms=std::chrono::duration<double,std::milli>(Clock::now()-start).count();measuring=false;
  std::cout<<"COPY side="<<side<<" trial="<<trial<<" ms="<<ms<<" calls="<<calls<<" peak="<<peak<<" requested="<<total<<std::endl;
 }
 std::cout<<"PASS paired traversal and copy probe"<<std::endl;return 0;
}
