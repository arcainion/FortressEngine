#define main previous_stage_main
#include "../../tests/large_world_terrain_commit_profile.cpp"
#undef main
int main(){
 RollbackPages<int> v;v.assign_uniform_shared(8193,INT32_MIN);
 CHECK(v.size()==8193&&v.page_identity(0)==v.page_identity(4096)&&v.page_identity(0)==v.page_identity(8192));
 auto old=v;v[4096]=17;
 CHECK(std::as_const(v)[4096]==17&&std::as_const(old)[4096]==INT32_MIN&&std::as_const(v)[0]==INT32_MIN);
 CHECK(v.page_identity(0)==old.page_identity(0)&&v.page_identity(4096)!=old.page_identity(4096));
 const auto identity=v.page_identity(0);
 fail_after=0;bool rejected=false;try{v[0]=99;}catch(const std::bad_alloc&){rejected=true;}fail_after=-1;
 CHECK(rejected&&v.page_identity(0)==identity&&std::as_const(v)[0]==INT32_MIN);
 fail_after=0;rejected=false;try{v.assign_uniform_shared(32768,7);}catch(const std::bad_alloc&){rejected=true;}fail_after=-1;
 CHECK(rejected&&v.size()==8193&&std::as_const(v)[4096]==17);
 v.assign_uniform_shared(0,0);CHECK(v.empty());
 std::cout<<"PASS uniform sentinel copy-on-write and allocation rejection"<<std::endl;
 return 0;
}
