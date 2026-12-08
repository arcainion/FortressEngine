#define FE_DEPENDENCY_NO_MAIN
#include "structural_dependency_propagation.cpp"
#undef FE_DEPENDENCY_NO_MAIN
static int mixed(bool enabled){
 DFConfig c{32,16,8,2,42};World world(df_create(&c),df_destroy);CHECK(world);auto n=world.get();auto initial=snap(n);
 CHECK(df_enable_component_material_scheduling(n)==-2);
 CHECK(!df_journal_begin(n)&&setup(n)&&!df_enable_built_kit_provenance(n)&&!df_enable_staircase_support(n)&&!df_enable_fair_construction_scheduling(n));
 if(enabled)CHECK(!df_enable_component_material_scheduling(n)&&!df_enable_component_material_scheduling(n));
 int z=n->dwarves[0].z;for(int y=0;y<16;++y)CHECK(!df_place_wall(n,16,y,z));
 int a=n->index(2,2,z),b=n->index(20,2,z),wall=n->index(5,5,z),workshop=n->index(9,7,z);
 CHECK(n->walkable(a)&&n->walkable(b)&&!n->connected(a,b)&&n->connected(a,workshop));
 CHECK(!df_designate_structural_wall(n,5,5,z,1)&&!df_designate_structural_workshop(n,6,9,7,z)&&!df_queue_structural_recipe(n,9,7,z,1));
 for(int type:{4,3,6})for(int j=0;j<96;++j)CHECK(!df_supply_structural_item(n,type,20,2,z));
 CHECK(!df_supply_structural_item(n,4,2,2,z)&&!df_supply_structural_item(n,3,2,2,z)&&!df_supply_structural_item(n,3,2,2,z)&&!df_supply_structural_item(n,6,2,2,z));
 auto cp=snap(n);CHECK(cp[4]==(enabled?71:70)&&checkpoint(n));if(enabled)CHECK(reject(cp,8,1)&&reject(cp,16,69));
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
static int reconnect(){
 DFConfig c{32,16,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();auto initial=snap(n);
 CHECK(!df_journal_begin(n)&&setup(n)&&!df_enable_built_kit_provenance(n)&&!df_enable_staircase_support(n)&&!df_enable_fair_construction_scheduling(n)&&!df_enable_component_material_scheduling(n));int z=n->dwarves[0].z;
 for(int y=0;y<16;++y)CHECK(!df_place_wall(n,16,y,z));int a=n->index(2,2,z),b=n->index(20,2,z),workshop=n->index(9,7,z);
 CHECK(!n->connected(a,b)&&!df_designate_structural_workshop(n,3,9,7,z)&&!df_queue_structural_recipe(n,9,7,z,1)&&!df_supply_structural_item(n,1,20,2,z));
 for(int t=0;t<20;++t)CHECK(!df_step(n,1)&&!df_audit_logistics(n));CHECK(n->items.size()==1&&n->items[0].state==0&&n->structuralWorkshops.at(workshop).orders==1);
 auto cp=snap(n);World restored(df_load(cp.data(),cp.size()),df_destroy);CHECK(restored&&snap(restored.get())==cp);
 CHECK(!df_fluid_excavate(n,16,2,z)&&!df_fluid_excavate(restored.get(),16,2,z)&&n->connected(a,b));
 for(int t=0;t<300&&n->structuralWorkshops.at(workshop).orders;++t)CHECK(!df_step(n,1)&&!df_step(restored.get(),1)&&!df_audit_logistics(n)&&snap(n)==snap(restored.get()));
 CHECK(n->items.size()==2&&n->items[0].state==4&&n->items[0].uid==1&&n->items[1].type==3&&n->items[1].uid==2&&!n->structuralWorkshops.at(workshop).orders&&checkpoint(n)&&replay(n,initial));
 std::cout<<"component merge: initially unreachable UID 1 consumed after excavation, original/restored continuation and journal PASS tick="<<n->s.tick<<'\n';return 0;
}
int main(){return mixed(false)||mixed(true)||reconnect();}
