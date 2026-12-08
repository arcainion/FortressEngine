#define main previous_hauling_main
#include "structural_hauling.cpp"
#undef main
#include <tuple>
static auto geology(DFWorld* w){std::map<std::tuple<int,int,int>,int> r;for(size_t i=0;i<w->tiles.size();++i){const auto& t=w->tiles[i];if(t.material)++r[{t.material,t.hardness,t.ore}];}return r;}
static void put(std::vector<uint8_t>& b,size_t p,uint32_t x){for(int i=0;i<4;++i)b[p+i]=uint8_t(x>>(8*i));}
int main(){
 DFConfig c{8,8,8,5,42};World w(df_create(&c),df_destroy);CHECK(w);auto n=w.get();auto initial=snap(n);CHECK(!df_journal_begin(n));CHECK(!df_enable_populated_structural(n));CHECK(!df_enable_incremental_structural(n));CHECK(!df_enable_localized_structural(n));CHECK(!df_enable_structural_cooldown(n));CHECK(!df_enable_burial(n));CHECK(!df_enable_burial_survival(n));
 auto d=n->dwarves[0];std::vector<int> sites;for(int y=1;y<7;++y)for(int x=1;x<7;++x){int a=n->index(x,y,d.z);if(n->pass(a)&&n->connected(n->index(d.x,d.y,d.z),a))sites.push_back(a);}CHECK(sites.size()>5);auto p=n->pos(sites.front()),q=n->pos(sites.back());CHECK(!df_supply_structural_item(n,7,p[0],p[1],p[2]));CHECK(!df_designate_structural_stockpile(n,q[0],q[1],q[2]));CHECK(!df_enable_structural_hauling(n));
 for(int t=0;t<100&&n->items[0].state!=2;++t){CHECK(!df_step(n,1));CHECK(indexes(n));}CHECK(n->items[0].state==2);int carrier=n->items[0].worker,at=n->items[0].tile;auto v=n->pos(at);CHECK(v[2]+1<c.levels);auto cp=snap(n);CHECK(cp.size()>32&&cp[4]==44);auto bad=cp;put(bad,20,0);put(bad,bad.size()-4,checksum(bad.data(),bad.size()-4));CHECK(!df_load(bad.data(),bad.size()));
 CHECK(!df_place_wall(n,v[0],v[1],v[2]+1));auto before=geology(n);CHECK(!df_step(n,1));CHECK(geology(n)==before);CHECK(n->burial->buried(carrier));CHECK(n->solid(at));CHECK(n->items[0].state==0&&n->items[0].worker==0&&n->items[0].tile==at);CHECK(n->hauling[carrier-1]==-1&&indexes(n)&&!n->looseItems.count(0));DFItem item{};CHECK(df_copy_items(n,&item,1)==1&&item.id==1&&item.state==10&&item.quantity==1);
 auto buried=snap(n);World copy(df_load(buried.data(),buried.size()),df_destroy);CHECK(copy&&snap(copy.get())==buried&&indexes(copy.get()));
 for(auto a:{n,copy.get()}){CHECK(!df_enable_rescue(a));CHECK(!df_enable_rescue_pathfinding(a));CHECK(!df_enable_concurrent_rescue(a));CHECK(!df_enable_persistent_rescue(a));CHECK(!df_enable_adaptive_rescue(a));}
 auto removed=n->tiles[at];auto expected=before;auto key=std::make_tuple(removed.material,removed.hardness,removed.ore);CHECK(expected.count(key));if(!--expected[key])expected.erase(key);
 bool recovered=false;for(int t=0;t<180&&n->items[0].state!=3;++t){CHECK(!df_step(n,1)&&!df_step(copy.get(),1));CHECK(indexes(n)&&indexes(copy.get()));CHECK(snap(n)==snap(copy.get()));if(!n->burial->buried(carrier))recovered=true;}
 CHECK(recovered&&n->dwarves[carrier-1].health>0&&n->items[0].state==3);CHECK(geology(n)==expected);CHECK(df_copy_items(n,&item,1)==1&&item.id==1&&item.quantity==1&&item.state==3);
 std::vector<DFCommand> journal(df_journal_count(n));CHECK(df_journal_copy(n,journal.data(),journal.size())==int(journal.size()));World replay(df_replay(initial.data(),initial.size(),journal.data(),journal.size(),n->s.tick),df_destroy);CHECK(replay&&snap(replay.get())==snap(n));std::cout<<"actual collapse, carrier burial, rescue, redelivery, conservation, malformed owner, checkpoint/replay PASS ticks="<<n->s.tick<<"\n";
}
