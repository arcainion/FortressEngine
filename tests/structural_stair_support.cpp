#define main previous_main
#include "structural_hauling.cpp"
#undef main
static bool setup(DFWorld* n){return !df_enable_populated_structural(n)&&!df_enable_incremental_structural(n)&&!df_enable_localized_structural(n)&&!df_enable_structural_cooldown(n)&&!df_enable_burial(n)&&!df_enable_burial_survival(n)&&!df_enable_rescue(n)&&!df_enable_rescue_pathfinding(n)&&!df_enable_concurrent_rescue(n)&&!df_enable_persistent_rescue(n)&&!df_enable_adaptive_rescue(n)&&!df_enable_structural_evacuation(n)&&!df_enable_structural_hauling(n)&&!df_enable_structural_nutrition(n)&&!df_enable_destructible_stockpiles(n)&&!df_enable_dynamic_construction_staging(n)&&!df_enable_resilient_logistics(n)&&!df_enable_logistics_audit(n)&&!df_enable_surface_navigation(n)&&!df_enable_surface_gravity(n)&&!df_enable_foundation_support(n)&&!df_enable_support_graph(n)&&!df_enable_structural_debris(n)&&!df_enable_surface_debris(n)&&!df_enable_debris_impact(n);}
static bool conserved(DFWorld* n){uint64_t sum=0;for(size_t a=0;a<n->tiles.size();++a){auto t=n->tiles[a];if(t.water&&t.material)return false;sum+=t.water;}return sum==n->fluidVolume&&n->waterAdded==n->waterRemoved+sum;}
static bool checkpoint(DFWorld* n){auto cp=snap(n);World r(df_load(cp.data(),cp.size()),df_destroy);return r&&snap(r.get())==cp&&!df_audit_logistics(r.get());}
static bool replay(DFWorld* n,const std::vector<uint8_t>& initial){std::vector<DFCommand> j(df_journal_count(n));if(df_journal_copy(n,j.data(),j.size())!=int(j.size()))return false;World r(df_replay(initial.data(),initial.size(),j.data(),j.size(),n->s.tick),df_destroy);return r&&snap(r.get())==snap(n);}
static bool record(DFWorld* n,int a,uint32_t uid,int state){auto p=n->pos(a);uint32_t u=0;int v=0;return !df_get_built_kit(n,p[0],p[1],p[2],&u,&v)&&u==uid&&v==state;}
static bool build(DFWorld* n,int a,int recipe,bool supply){auto p=n->pos(a);int rc=recipe==7?df_designate_structural_wall(n,p[0],p[1],p[2],0):df_designate_structural_stair(n,p[0],p[1],p[2],0,recipe-7);if(rc)return false;if(supply){auto d=n->dwarves[0];if(df_supply_structural_item(n,4,d.x,d.y,d.z))return false;}for(int t=0;t<500&&!n->builtKits.count(a);++t){if(df_step(n,1)||df_audit_logistics(n))return false;}return n->builtKits.count(a)&&!n->builtKits.at(a).destroyed;}
static void patch32(std::vector<uint8_t>& b,size_t off,uint32_t v){for(int i=0;i<4;++i)b[off+i]=uint8_t(v>>(8*i));}
static bool reject(std::vector<uint8_t> b,size_t off,uint32_t v){patch32(b,off,v);patch32(b,b.size()-4,checksum(b.data(),b.size()-4));World r(df_load(b.data(),b.size()),df_destroy);return !r;}
static int scenario(bool enabled){
 DFConfig c{32,16,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();auto initial=snap(n);CHECK(df_enable_staircase_support(n)==-2);CHECK(!df_journal_begin(n)&&setup(n)&&!df_enable_built_kit_provenance(n));if(enabled)CHECK(!df_enable_staircase_support(n)&&!df_enable_staircase_support(n));
 int z=n->dwarves[0].z, a=n->index(7,7,z), other=n->index(22,8,z), land=n->neighbors(a)[4], upper=n->neighbors(a)[5];
 CHECK(build(n,a,8,true)&&build(n,other,10,true));CHECK(!df_set_stairs(n,7,7,z+1)&&n->edge(a,upper,5));CHECK(checkpoint(n));auto cp=snap(n);CHECK(cp[4]==(enabled?69:68));if(enabled)CHECK(reject(cp,8,1)&&reject(cp,16,67));
 uint32_t uid=n->items[0].uid,uid2=n->items[1].uid;
 CHECK(!df_fluid_excavate(n,7,7,z-1));CHECK(record(n,other,uid2,1));
 if(enabled){CHECK(record(n,a,uid,2)&&!n->tiles[a].stairs&&!n->edge(a,upper,5)&&n->items[0].tile==a);CHECK(!df_step(n,1)&&!df_audit_logistics(n));CHECK(n->items[0].tile==land&&n->items[0].uid==int(uid));CHECK(n->items.size()==2);CHECK(df_designate_structural_stair(n,7,8,z,0,1)==0); // neighboring supported site
 // Open a nearby supported descent for autonomous hauling, and complete the new staircase.
 CHECK(!df_fluid_excavate(n,6,7,z-1));CHECK(!df_set_stairs(n,6,7,z-1)&&!df_set_stairs(n,6,7,z));
 CHECK(!df_designate_structural_stockpile(n,5,7,z));
 for(int t=0;t<500&&n->items[0].state!=4;++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));
 int reuse=n->index(7,8,z);CHECK(record(n,reuse,uid,1)&&n->items.size()==2);
 CHECK(!df_remove_stairs(n,7,8,z)&&record(n,reuse,uid,2)&&n->items.size()==2);
 }else{CHECK(record(n,a,uid,1)&&n->tiles[a].stairs==2&&n->edge(a,upper,5));
 // Wrapping a valid legacy checkpoint with an unsupported live stair must fail
 // even when both the inner and outer checksums are valid.
 auto legacy=snap(n);Writer forged;forged.u(0x46534644);forged.u(69);forged.u(uint32_t(legacy.size()));forged.b.insert(forged.b.end(),legacy.begin(),legacy.end());forged.u(checksum(forged.b.data(),forged.b.size()));World bad(df_load(forged.b.data(),forged.b.size()),df_destroy);CHECK(!bad);
 }
 CHECK(checkpoint(n)&&replay(n,initial));std::cout<<"staircase collapse mode="<<enabled<<" original UID recovery/reuse, unaffected stair, checkpoint/replay PASS ticks="<<n->s.tick<<'\n';return 0;
}
static int stacked_and_pending(){
 DFConfig c{16,16,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();auto initial=snap(n);CHECK(!df_journal_begin(n)&&setup(n)&&!df_enable_built_kit_provenance(n)&&!df_enable_staircase_support(n));int z=n->dwarves[0].z;
 int a=n->index(7,7,z),b=n->index(7,7,z+1);CHECK(!df_place_wall(n,6,7,z));CHECK(!df_set_stairs(n,5,7,z)&&!df_set_stairs(n,5,7,z+1));
 CHECK(build(n,a,8,true));CHECK(build(n,b,9,true));CHECK(n->edge(a,b,5)&&n->staircase_supported(b)&&checkpoint(n));auto uid0=n->items[0].uid,uid1=n->items[1].uid;
 CHECK(!df_fluid_excavate(n,7,7,z-1));CHECK(record(n,a,uid0,2)&&record(n,b,uid1,2)&&!n->edge(a,b,5));CHECK(!df_step(n,1)&&!df_audit_logistics(n));CHECK(n->items[0].tile==a-256&&n->items[1].tile==a-256&&n->items.size()==2);
 // No support at designation time: reject without changing canonical bytes.
 CHECK(!df_fluid_excavate(n,10,10,z-1));auto before=snap(n);CHECK(df_designate_structural_stair(n,10,10,z,0,1)==-2&&snap(n)==before);
 // Support lost after designation: do not complete or consume a kit.
 int pending=n->index(12,12,z);CHECK(!df_designate_structural_stair(n,12,12,z,0,3));CHECK(!df_fluid_excavate(n,12,12,z-1));CHECK(!df_supply_structural_item(n,4,1,1,z));for(int t=0;t<100;++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));CHECK(!n->builtKits.count(pending)&&!n->tiles[pending].stairs&&n->items.size()==3&&n->items[2].state!=4);
 CHECK(!df_place_wall(n,12,12,z-1));for(int t=0;t<500&&!n->builtKits.count(pending);++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));CHECK(record(n,pending,n->items[2].uid,1)&&n->items.size()==3);
 CHECK(checkpoint(n)&&replay(n,initial));std::cout<<"stacked up/down stairs lost foundation, both original kits fell; unsupported designation rejected, pending construction blocked and resumed after support repair; replay PASS\n";return 0;
}
static int reverse_index(){
 DFConfig c{32,32,8,1,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();CHECK(setup(n)&&!df_enable_built_kit_provenance(n)&&!df_enable_staircase_support(n));int z=n->dwarves[0].z-1;
 std::vector<int> qs;for(int y=0;y<16;++y)qs.push_back(n->index(0,y,z));for(int y=16;y<32;++y)for(int x=16;x<31;++x)qs.push_back(n->index(x,y,z));CHECK(qs.size()==256);for(int q:qs)CHECK(n->graph_grounded(q));CHECK(n->groundCache.size()==256);auto hits=n->groundCacheHits;auto visits=n->groundReverseVisits;
 CHECK(!df_fluid_excavate(n,0,0,z));CHECK(n->groundReverseVisits-visits==16&&n->groundCache.size()==240);for(size_t j=16;j<qs.size();++j)CHECK(n->graph_grounded(qs[j]));CHECK(n->groundCacheHits-hits==240);CHECK(!n->graph_grounded(qs[0]));
 for(int q:qs)CHECK(n->graph_grounded(q)==n->graph_grounded_reference(q));for(auto& e:n->groundCache)for(auto d:e.second.dependencies)CHECK(n->groundDependents.at(d.first).count(e.first));for(auto& e:n->groundDependents)for(int q:e.second){auto it=n->groundCache.find(q);CHECK(it!=n->groundCache.end());CHECK(std::any_of(it->second.dependencies.begin(),it->second.dependencies.end(),[&](auto d){return d.first==e.first;}));}
 CHECK(!df_place_wall(n,0,0,z)&&n->graph_grounded(qs[0]));CHECK(checkpoint(n));std::cout<<"reverse lookup: 16 of 256 certificates visited; 240 unaffected cache hits; reference comparison and bidirectional index audit PASS\n";return 0;
}
int main(){if(scenario(false)||scenario(true)||stacked_and_pending())return 1;return reverse_index();}
