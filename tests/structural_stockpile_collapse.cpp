#define main previous_hauling_main
#include "structural_hauling.cpp"
#undef main
#include <tuple>
static auto geology(DFWorld* w){std::map<std::tuple<int,int,int>,int> r;for(size_t i=0;i<w->tiles.size();++i){const auto& t=w->tiles[i];if(t.material)++r[{t.material,t.hardness,t.ore}];}return r;}
int main(){
 DFConfig c{16,16,8,2,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();auto initial=snap(n);CHECK(df_enable_destructible_stockpiles(n)==-2);CHECK(!df_journal_begin(n));CHECK(!df_enable_populated_structural(n));CHECK(!df_enable_incremental_structural(n));auto d=n->dwarves[0];std::vector<int> sites;for(int y=1;y<15;++y)for(int x=1;x<15;++x){int a=n->index(x,y,d.z);if(n->pass(a)&&n->connected(n->index(d.x,d.y,d.z),a)&&n->pass(a+c.width*c.height))sites.push_back(a);}CHECK(sites.size()>5);auto p=n->pos(sites.front()),q=n->pos(sites.back());int dest=sites.back();CHECK(!df_supply_structural_item(n,7,p[0],p[1],p[2]));CHECK(!df_designate_structural_stockpile(n,q[0],q[1],q[2]));CHECK(!df_enable_structural_hauling(n));CHECK(!df_enable_destructible_stockpiles(n));
 for(int t=0;t<200&&n->items[0].state!=2;++t)CHECK(!df_step(n,1));CHECK(n->items[0].state==2);auto cp=snap(n);CHECK(cp[4]==45);World branch(df_load(cp.data(),cp.size()),df_destroy);CHECK(branch&&snap(branch.get())==cp);
 // Incoming reservation cancellation. Destination is distant from carrier.
 CHECK(n->items[0].tile!=dest);CHECK(!df_place_wall(n,q[0],q[1],q[2]+1));auto before=geology(n);for(int t=0;t<100&&!n->solid(dest);++t)CHECK(!df_step(n,1));CHECK(n->solid(dest)&&geology(n)==before);CHECK(n->structuralStockpiles.count(dest)&&!n->freeStockpiles.count(dest));CHECK(n->items[0].state==0&&n->items[0].worker==0&&n->items[0].destination==-1);CHECK(n->items[0].uid==1);auto buried=snap(n);World copy(df_load(buried.data(),buried.size()),df_destroy);CHECK(copy&&snap(copy.get())==buried&&!copy->freeStockpiles.count(dest));
 CHECK(!df_fluid_excavate(n,q[0],q[1],q[2]));CHECK(!df_fluid_excavate(copy.get(),q[0],q[1],q[2]));CHECK(n->freeStockpiles.count(dest)&&indexes(n)&&snap(n)==snap(copy.get()));
 for(int t=0;t<200&&n->items[0].state!=3;++t){CHECK(!df_step(n,1)&&!df_step(copy.get(),1));CHECK(indexes(n)&&snap(n)==snap(copy.get()));}CHECK(n->items[0].state==3);
 // Occupied destination: finish the independent branch, then bury the delivered item.
 auto b=branch.get();for(int t=0;t<200&&b->items[0].state!=3;++t)CHECK(!df_step(b,1));CHECK(b->items[0].state==3);CHECK(!df_place_wall(b,q[0],q[1],q[2]+1));for(int t=0;t<100&&!b->solid(dest);++t)CHECK(!df_step(b,1));CHECK(b->solid(dest)&&b->items[0].state==3&&!b->materialAvailable[7].count(0));DFItem item{};CHECK(df_copy_items(b,&item,1)==1&&item.id==1&&item.state==10);auto stored=snap(b);World restored(df_load(stored.data(),stored.size()),df_destroy);CHECK(restored&&snap(restored.get())==stored&&!restored->freeStockpiles.count(dest));
 CHECK(!df_fluid_excavate(b,q[0],q[1],q[2]));CHECK(b->materialAvailable[7].count(0)&&!b->freeStockpiles.count(dest)&&indexes(b));CHECK(df_copy_items(b,&item,1)==1&&item.id==1&&item.state==3);
 // Remove designation while buried: no accidental accessibility.
 CHECK(!df_remove_structural_stockpile(restored.get(),q[0],q[1],q[2]));CHECK(restored->items[0].state==0&&!restored->looseItems.count(0));
 std::vector<DFCommand> journal(df_journal_count(n));CHECK(df_journal_copy(n,journal.data(),journal.size())==int(journal.size()));World replay(df_replay(initial.data(),initial.size(),journal.data(),journal.size(),n->s.tick),df_destroy);CHECK(replay&&snap(replay.get())==snap(n));std::cout<<"destination collapse, incoming cancellation, stored burial, excavation, redelivery, checkpoint and replay PASS\n";
}
