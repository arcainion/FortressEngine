#define FE_DEPENDENCY_NO_MAIN
#include "structural_dependency_propagation.cpp"
#undef FE_DEPENDENCY_NO_MAIN
static int mixed(int enabled){
 DFConfig c{32,16,8,2,42};World world(df_create(&c),df_destroy);CHECK(world);auto n=world.get();auto initial=snap(n);
 CHECK(df_enable_component_material_scheduling(n)==-2);
 CHECK(!df_journal_begin(n)&&setup(n)&&!df_enable_built_kit_provenance(n)&&!df_enable_staircase_support(n)&&!df_enable_fair_construction_scheduling(n));
 if(enabled)CHECK(!df_enable_component_material_scheduling(n)&&!df_enable_component_material_scheduling(n));
 if(enabled==2)CHECK(!df_enable_indexed_material_scheduling(n)&&!df_enable_indexed_material_scheduling(n));
 int z=n->dwarves[0].z;for(int y=0;y<16;++y)CHECK(!df_place_wall(n,16,y,z));
 int a=n->index(2,2,z),b=n->index(20,2,z),wall=n->index(5,5,z),workshop=n->index(9,7,z);
 CHECK(n->walkable(a)&&n->walkable(b)&&!n->connected(a,b)&&n->connected(a,workshop));
 CHECK(!df_designate_structural_wall(n,5,5,z,1)&&!df_designate_structural_workshop(n,6,9,7,z)&&!df_queue_structural_recipe(n,9,7,z,1));
 for(int type:{4,3,6})for(int j=0;j<96;++j)CHECK(!df_supply_structural_item(n,type,20,2,z));
 CHECK(!df_supply_structural_item(n,4,2,2,z)&&!df_supply_structural_item(n,3,2,2,z)&&!df_supply_structural_item(n,3,2,2,z)&&!df_supply_structural_item(n,6,2,2,z));
 auto cp=snap(n);CHECK(cp[4]==(enabled==2?72:enabled?71:70)&&checkpoint(n));if(enabled)CHECK(reject(cp,8,1)&&reject(cp,16,69));
 bool activeMulti=false,activeConstruction=false,both=false;int budget=enabled?300:20;bool restoredActive=false;
 for(int t=0;t<budget;++t){CHECK(!df_step(n,1)&&!df_audit_logistics(n));bool multi=!n->smeltHeld.empty();bool construction=n->items[288].state==1||n->items[288].state==2;activeMulti|=multi;activeConstruction|=construction;both|=multi&&construction;
 if(enabled&&multi&&!restoredActive){auto active=snap(n);World restored(df_load(active.data(),active.size()),df_destroy);CHECK(restored&&snap(restored.get())==active&&!df_audit_logistics(restored.get()));for(int k=0;k<5;++k)CHECK(!df_step(n,1)&&!df_step(restored.get(),1)&&!df_audit_logistics(n)&&snap(n)==snap(restored.get()));restoredActive=true;}
 if(n->builtKits.count(wall)&&!n->structuralWorkshops.at(workshop).orders)break;}
 for(int j=0;j<288;++j)CHECK(n->items[j].state==0&&n->items[j].tile==b&&n->items[j].uid==j+1);
 if(enabled){CHECK(activeMulti&&activeConstruction&&both&&restoredActive&&record(n,wall,289,1)&&n->items.size()==293&&!n->structuralWorkshops.at(workshop).orders&&n->smeltHeld.empty());for(int j=288;j<292;++j)CHECK(n->items[j].state==4&&n->items[j].uid==j+1);CHECK(n->items[292].type==4&&n->items[292].uid==293);}
 else CHECK(!activeMulti&&!activeConstruction&&!n->builtKits.count(wall)&&n->items.size()==292&&n->structuralWorkshops.at(workshop).orders==1);
 CHECK(checkpoint(n)&&replay(n,initial));
 std::cout<<"component mode="<<enabled<<" unreachable original items=288 wall="<<n->builtKits.count(wall)<<" industry completed="<<(!n->structuralWorkshops.at(workshop).orders)<<" simultaneous reservations="<<both<<" tick="<<n->s.tick<<" checkpoint/replay PASS\n";return 0;
}
static int reconnect(bool indexed){
 DFConfig c{32,16,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();auto initial=snap(n);
 CHECK(!df_journal_begin(n)&&setup(n)&&!df_enable_built_kit_provenance(n)&&!df_enable_staircase_support(n)&&!df_enable_fair_construction_scheduling(n)&&!df_enable_component_material_scheduling(n));if(indexed)CHECK(!df_enable_indexed_material_scheduling(n));int z=n->dwarves[0].z;
 for(int y=0;y<16;++y)CHECK(!df_place_wall(n,16,y,z));int a=n->index(2,2,z),b=n->index(20,2,z),workshop=n->index(9,7,z);
 CHECK(!n->connected(a,b)&&!df_designate_structural_workshop(n,3,9,7,z)&&!df_queue_structural_recipe(n,9,7,z,1)&&!df_supply_structural_item(n,1,20,2,z));
 for(int t=0;t<20;++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));CHECK(n->items.size()==1&&n->items[0].state==0&&n->structuralWorkshops.at(workshop).orders==1);
 auto cp=snap(n);World restored(df_load(cp.data(),cp.size()),df_destroy);CHECK(restored&&snap(restored.get())==cp);
 CHECK(!df_fluid_excavate(n,16,2,z)&&!df_fluid_excavate(restored.get(),16,2,z)&&n->connected(a,b));
 for(int t=0;t<300&&n->structuralWorkshops.at(workshop).orders;++t)CHECK(!df_step(n,1)&&!df_step(restored.get(),1)&&!df_audit_logistics(n)&&snap(n)==snap(restored.get()));
 CHECK(n->items.size()==2&&n->items[0].state==4&&n->items[0].uid==1&&n->items[1].type==3&&n->items[1].uid==2&&!n->structuralWorkshops.at(workshop).orders&&checkpoint(n)&&replay(n,initial));
 std::cout<<"component merge: initially unreachable UID 1 consumed after excavation, original/restored continuation and journal PASS tick="<<n->s.tick<<'\n';return 0;
}


static int ordinary_haul(bool indexed){
 DFConfig c{32,16,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();auto initial=snap(n);
 CHECK(df_enable_indexed_material_scheduling(n)==-2);
 CHECK(!df_journal_begin(n)&&setup(n)&&!df_enable_built_kit_provenance(n)&&!df_enable_staircase_support(n)&&!df_enable_fair_construction_scheduling(n)&&!df_enable_component_material_scheduling(n));if(indexed)CHECK(!df_enable_indexed_material_scheduling(n));
 int z=n->dwarves[0].z;for(int y=0;y<16;++y)CHECK(!df_place_wall(n,16,y,z));
 int a=n->index(2,2,z),b=n->index(20,2,z),dest=n->index(5,14,z);CHECK(n->walkable(dest)&&!n->connected(a,b)&&n->connected(a,dest));
 for(int y=1;y<=2;++y)for(int x=18;x<30;++x)CHECK(!df_designate_structural_stockpile(n,x,y,z));
 CHECK(!df_designate_structural_stockpile(n,5,14,z));
 for(int j=0;j<96;++j)CHECK(!df_supply_structural_item(n,7,20,3,z));
 CHECK(!df_supply_structural_item(n,7,2,2,z));
 if(indexed){auto before=n->componentIndexVisits;auto& pool=n->indexed_pool(7,a);CHECK(pool.size()==1&&*pool.begin()==96&&n->componentIndexVisits-before==97);before=n->componentIndexVisits;for(int j=0;j<32;++j)CHECK(n->indexed_pool(7,a).size()==1);CHECK(n->componentIndexVisits==before&&n->componentIndexHits>=32);}
 bool active=false;for(int t=0;t<(indexed?200:20);++t){CHECK(!df_step(n,1)&&!df_audit_logistics(n));active|=n->items[96].state==1||n->items[96].state==2;if(n->items[96].state==3)break;}
 for(int j=0;j<96;++j)CHECK(n->items[j].state==0&&n->items[j].uid==j+1&&n->items[j].tile==n->index(20,3,z));
 if(indexed){CHECK(active&&n->items[96].state==3&&n->items[96].uid==97&&n->items[96].tile==dest&&n->componentIndexErases>0);CHECK(reject(snap(n),8,1)&&reject(snap(n),16,70));}else CHECK(!active&&n->items[96].state==0);
 CHECK(checkpoint(n)&&replay(n,initial));
 std::cout<<"ordinary haul indexed="<<indexed<<" state="<<n->items[96].state<<" tick="<<n->s.tick<<" index visits="<<n->componentIndexVisits<<" hits="<<n->componentIndexHits<<" incremental removals="<<n->componentIndexErases<<" checkpoint/replay PASS\n";return 0;
}
static int cache_split_merge(){
 DFConfig c{32,16,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();auto initial=snap(n);CHECK(!df_journal_begin(n)&&setup(n)&&!df_enable_built_kit_provenance(n)&&!df_enable_staircase_support(n)&&!df_enable_fair_construction_scheduling(n)&&!df_enable_component_material_scheduling(n)&&!df_enable_indexed_material_scheduling(n));int z=n->dwarves[0].z,a=n->index(2,2,z),b=n->index(20,2,z);
 CHECK(!df_supply_structural_item(n,3,2,2,z)&&!df_supply_structural_item(n,3,20,2,z));CHECK(n->indexed_pool(3,a).size()==2);for(int y=0;y<16;++y)CHECK(!df_place_wall(n,16,y,z));CHECK(n->indexed_pool(3,a).size()==1&&n->indexed_pool(3,b).size()==1);CHECK(!df_fluid_excavate(n,16,2,z));CHECK(n->indexed_pool(3,a).size()==2);CHECK(!df_supply_structural_item(n,3,2,3,z)&&n->indexed_pool(3,a).size()==3);CHECK(checkpoint(n)&&replay(n,initial));std::cout<<"warm index split/merge and supply invalidation PASS\n";return 0;
}

static int clearance(){
 DFConfig c{32,16,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();auto initial=snap(n);
 CHECK(!df_journal_begin(n)&&setup(n)&&!df_enable_built_kit_provenance(n)&&!df_enable_staircase_support(n)&&!df_enable_fair_construction_scheduling(n)&&!df_enable_component_material_scheduling(n)&&!df_enable_indexed_material_scheduling(n));int z=n->dwarves[0].z;
 for(int y=0;y<16;++y)CHECK(!df_place_wall(n,16,y,z));for(int y=1;y<=2;++y)for(int x=18;x<30;++x)CHECK(!df_designate_structural_stockpile(n,x,y,z));
 CHECK(!df_designate_structural_stockpile(n,5,14,z)&&!df_designate_structural_stockpile(n,7,14,z));
 CHECK(!df_supply_structural_item(n,1,5,5,z)&&!df_supply_structural_item(n,7,5,5,z)&&!df_supply_structural_item(n,4,4,5,z)&&!df_designate_structural_wall(n,5,5,z,1));
 int wall=n->index(5,5,z);for(int t=0;t<300&&!n->builtKits.count(wall);++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));
 CHECK(record(n,wall,3,1)&&n->items.size()==3&&n->items[0].state==3&&n->items[1].state==3&&n->items[0].tile!=n->items[1].tile&&checkpoint(n)&&replay(n,initial));std::cout<<"construction clearance: two original blockers hauled past 24 isolated destinations, original UID 3 embedded, tick="<<n->s.tick<<" PASS\n";return 0;
}

static int populated_mixed(){
 DFConfig c{64,64,8,512,73};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();auto initial=snap(n);
 CHECK(!df_journal_begin(n)&&setup(n)&&!df_enable_built_kit_provenance(n)&&!df_enable_staircase_support(n)&&!df_enable_fair_construction_scheduling(n)&&!df_enable_component_material_scheduling(n)&&!df_enable_indexed_material_scheduling(n));int z=n->dwarves[0].z;
 std::vector<int> targets;for(int y=4;y<36;y+=8)for(int x=4;x<64;x+=8){CHECK(!df_designate_structural_wall(n,x,y,z,1)&&!df_supply_structural_item(n,4,x-1,y,z));targets.push_back(n->index(x,y,z));}
 CHECK(targets.size()==32);for(int y=44;y<=52;y+=8)for(int x=4;x<64;x+=8){CHECK(!df_designate_structural_workshop(n,3,x,y,z)&&!df_queue_structural_recipe(n,x,y,z,1)&&!df_supply_structural_item(n,1,x,y,z));}
 CHECK(n->structuralWorkshops.size()==48&&n->items.size()==48);auto remaining=[&]{size_t count=0;for(auto& e:n->structuralWorkshops)count+=e.second.orders;return count;};bool concurrent=false;
 for(int t=0;t<500&&remaining();++t){CHECK(!df_step(n,1)&&!df_audit_logistics(n));bool construction=false,industry=false;for(int id:n->hauling)if(id>=0){auto it=n->structuralWorkshops.find(n->items[id].destination);if(it!=n->structuralWorkshops.end()){if(n->is_construction(it->second.recipe))construction=true;else industry=true;}}concurrent|=construction&&industry;}
 size_t alive=0,output=0;for(auto& d:n->dwarves)alive+=d.health>0;for(auto& item:n->items)output+=item.type==3&&item.state!=4;std::cout<<"populated mixed workers=512 remaining="<<remaining()<<" output="<<output<<" alive="<<alive<<" concurrent="<<concurrent<<" tick="<<n->s.tick<<" index visits="<<n->componentIndexVisits<<" hits="<<n->componentIndexHits<<" incremental removals="<<n->componentIndexErases<<std::endl;
 CHECK(!remaining()&&alive==512&&output==16&&concurrent&&n->items.size()==64);for(size_t k=0;k<targets.size();++k)CHECK(record(n,targets[k],k+1,1));for(int j=32;j<48;++j)CHECK(n->items[j].state==4&&n->items[j].uid==j+1);CHECK(checkpoint(n)&&replay(n,initial));return 0;
}
int main(){return mixed(2)||reconnect(true)||ordinary_haul(false)||ordinary_haul(true)||cache_split_merge()||clearance()||populated_mixed();}


