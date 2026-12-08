// Supplemental Linux-only measurement; frozen production/test inputs unchanged.
#include <cstdio>
#include <fcntl.h>
#include <unistd.h>
#include <malloc.h>
#define FE_CLOSURE_NO_MAIN
#include "../../tests/structural_closure_disaster.cpp"
#undef FE_CLOSURE_NO_MAIN
// GNU ld wraps direct executable calls including frozen scalar new/delete.
// Shared-library internal allocations are not intercepted.
static bool measuring=false;
static long long live_delta=0, peak_delta=0;
static unsigned long long usable_traffic=0;
extern "C" void* __real_malloc(size_t);
extern "C" void __real_free(void*);
extern "C" void* __wrap_malloc(size_t n){void* p=__real_malloc(n);if(measuring&&p){auto s=malloc_usable_size(p);usable_traffic+=s;live_delta+=static_cast<long long>(s);peak_delta=std::max(peak_delta,live_delta);}return p;}
extern "C" void __wrap_free(void* p){if(measuring&&p)live_delta-=static_cast<long long>(malloc_usable_size(p));__real_free(p);}
struct Memory {long long rss=-1,hwm=-1;};
static Memory memory(){Memory m;char line[256];FILE* f=fopen("/proc/self/status","r");if(!f)return m;while(fgets(line,sizeof line,f)){long long x;if(sscanf(line,"VmRSS: %lld kB",&x)==1)m.rss=x; if(sscanf(line,"VmHWM: %lld kB",&x)==1)m.hwm=x;}fclose(f);return m;}
static bool reset_peak(){int fd=open("/proc/self/clear_refs",O_WRONLY);if(fd<0)return false;bool ok=write(fd,"5\n",2)==2;close(fd);return ok;}
int main(){
 DFConfig c{256,256,64,1000,42};World w(df_create(&c),df_destroy);CHECK(w&&modes384(w.get()));auto n=w.get();int x=128,y=128,z=32,a=n->index(x,y,z+1),b=n->index(x,y,z);stage(n,0,x,y,z);CHECK(!df_place_wall(n,x,y,z+1)&&basin(n,x,y,z));for(int k=0;k<12;++k)CHECK(!df_add_heat(n,x,y,z+1));for(int k=0;k<2;++k)CHECK(!df_add_water(n,x,y,z));for(int k=0;k<3;++k)CHECK(!df_add_magma(n,x,y,z));n->structural_index();CHECK(itick(n));if(!n->solid(b)){stage(n,0,x,y,z);n->structural_index();}CHECK(n->structuralStage==1&&!n->solid(b)&&n->solid(a));

 unsigned prep=0;while(!(n->structuralStage==4&&n->structuralCursor<=uint32_t(a)&&uint64_t(n->structuralCursor)+4096>uint32_t(a))&&prep<4096){CHECK(!n->solid(b)&&n->solid(a));n->structural_step_unchecked();++prep;}CHECK(prep<4096);auto initial=snap(n);CHECK(!initial.empty());w.reset(df_load(initial.data(),initial.size()));CHECK(w);n=w.get();initial.clear();initial.shrink_to_fit();
 std::cout<<"repeated-profile preparation phases="<<prep<<" lattice_payload_bytes="<<(4*n->heat.size()+n->steam.size()+n->rock.size()+n->magma.size()+n->coupledHot.size())<<" navigation_label_bytes="<<sizeof(int)*(n->local.size()+n->components.size())<<std::endl;
 auto clone=[&](){auto q=std::make_unique<DFWorld>(*n);q->tiles.changedChunks.reserve(n->tiles.changedChunks.capacity());q->tiles.accessChangedChunks.reserve(n->tiles.accessChangedChunks.capacity());q->tiles.wakeTiles.reserve(n->tiles.wakeTiles.capacity());q->structuralFrontier.reserve(n->structuralFrontier.capacity());q->structuralEvents.reserve(n->structuralEvents.capacity());q->corridorDigs.reserve(n->corridorDigs.capacity());q->generalDigs.reserve(n->generalDigs.capacity());return q;};
 auto control=clone();control->structural_step_unchecked();CHECK(control->solid(b)&&!control->solid(a)&&control->burial->buried(1)&&item_audit(control.get()));auto expected=snap(control.get());CHECK(!expected.empty());control.reset();

 long long maxrss=0,maxheap=0; unsigned long long maxtraffic=0;
 for(int i=0;i<5;++i){auto q=clone();CHECK(reset_peak());auto before=memory();CHECK(before.rss>0&&before.hwm>=before.rss);live_delta=peak_delta=0;usable_traffic=0;measuring=true;q->structural_step();measuring=false;auto after=memory();CHECK(after.rss>0&&after.hwm>=after.rss);auto rise=std::max(0LL,after.hwm-before.rss);maxrss=std::max(maxrss,rise);maxheap=std::max(maxheap,peak_delta);maxtraffic=std::max(maxtraffic,usable_traffic);
 CHECK(q->solid(b)&&!q->solid(a)&&q->burial->buried(1)&&!df_audit_logistics(q.get()));CHECK(q->thermalEnergy==n->thermalEnergy&&q->fluidVolume==n->fluidVolume&&q->magmaVolume==n->magmaVolume);CHECK(snap(q.get())==expected);if(i==0||i==4)CHECK(checkpoint(q.get()));
 std::cout<<"trial="<<i+1<<" baseline_rss_kib="<<before.rss<<" phase_hwm_kib="<<after.hwm<<" rss_growth_kib="<<rise<<" wrapped_heap_peak_net_usable_bytes="<<peak_delta<<" wrapped_heap_usable_traffic_bytes="<<usable_traffic<<" wrapped_heap_end_net_usable_bytes="<<live_delta<<" burial_ownership_checkpoint=PASS"<<std::endl;}
 std::cout<<"max_rss_growth_kib="<<maxrss<<" max_wrapped_heap_peak_net_usable_bytes="<<maxheap<<" max_wrapped_heap_usable_traffic_bytes="<<maxtraffic<<" trials=5 checkpoint_restore_first_last=PASS"<<std::endl;
 CHECK(maxrss<=256*1024&&maxheap<=256LL*1024*1024&&maxtraffic>0);return 0;
}
