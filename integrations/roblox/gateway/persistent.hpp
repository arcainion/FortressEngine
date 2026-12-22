// Included inside gateway.cpp's anonymous namespace after the v1 helpers.
// RBX-002: per-world atomic record (checkpoint, baseline, journal, receipts,
// ownership and projected chunk versions). No dependencies or native changes.
namespace fs = std::filesystem;
constexpr uint32_t v2_max_receipts=512, v2_max_chunks=8, unknown_revision=UINT32_MAX;
constexpr size_t checkpoint_limit=32u*1024u*1024u, record_limit=72u*1024u*1024u;
bool hex_id(std::string_view s,size_t n) {
    return s.size()==n && std::all_of(s.begin(),s.end(),[](char c){return (c>='0'&&c<='9')||(c>='a'&&c<='f');});
}
std::string checkpoint(DFWorld* world) {
    uint32_t n=0;
    native_ok(df_save_size(world,&n)==0&&n>0&&n<=checkpoint_limit);
    std::string b(n,'\0');
    native_ok(df_save(world,reinterpret_cast<uint8_t*>(b.data()),n)==0);
    return b;
}
bool bounded_config(const DFConfig& c,uint32_t profile) {
    return c.width>=4&&c.width<=256&&c.height>=4&&c.height<=256&&c.levels>=3&&c.levels<=64&&
        c.dwarves>=0&&c.dwarves<=max_workers&&c.width*c.height*c.levels<=max_cells&&profile<=1&&
        (!profile||(c.width>=16&&c.height>=16&&c.levels>=8));
}
Session from_checkpoint(const std::string& b) {
    Session s;
    if(b.empty()||b.size()>checkpoint_limit) bad("checkpoint outside gateway limits");
    s.world.reset(df_load(reinterpret_cast<const uint8_t*>(b.data()),static_cast<uint32_t>(b.size())));
    if(!s.world) bad("invalid native checkpoint");
    native_ok(df_get_config(s.world.get(),&s.config)==0&&df_get_generation_profile(s.world.get(),&s.profile)==0);
    if(!bounded_config(s.config,s.profile)||stats(s).tick>max_tick) bad("imported world outside gateway limits");
    return s;
}
size_t chunk_count(const Session& s) {
    const auto& c=s.config;
    return static_cast<size_t>((c.width+15)/16)*static_cast<size_t>((c.height+15)/16)*static_cast<size_t>((c.levels+15)/16);
}
using Tiles=std::array<DFTile,4096>;
void read_chunk(const Session& s,uint32_t idx,Tiles& t) {
    auto nx=static_cast<uint32_t>((s.config.width+15)/16),ny=static_cast<uint32_t>((s.config.height+15)/16);
    native_ok(idx<chunk_count(s)&&df_copy_chunk(s.world.get(),static_cast<int32_t>(idx%nx),
        static_cast<int32_t>((idx/nx)%ny),static_cast<int32_t>(idx/(nx*ny)),t.data(),4096)==4096);
}
bool same_tiles(const Tiles& a,const Tiles& b) {
    // Compare public fields explicitly, not struct padding or derived caches.
    for(size_t i=0;i<a.size();++i) {
        const auto& x=a[i]; const auto& y=b[i];
        if(x.material!=y.material||x.hardness!=y.hardness||x.water!=y.water||x.temperature!=y.temperature||
           x.ore!=y.ore||x.designation!=y.designation||x.stairs!=y.stairs) return false;
    }
    return true;
}
struct Receipt { uint32_t kind; std::string request,response; };
struct Durable {
    std::string id,owner,creation,base,current;
    uint32_t origin=0; // 0 create, 1 checkpoint import
    Session live;
    std::vector<uint32_t> versions;
    std::vector<DFCommand> journal;
    std::vector<Receipt> receipts; // entry i = successful durable request at expected sequence i
};
struct Pack {
    std::string b;
    void u32(uint32_t n) { for(unsigned i=0;i<4;++i)b.push_back(static_cast<char>((n>>(i*8))&255u)); }
    void u64(uint64_t n) { for(unsigned i=0;i<8;++i)b.push_back(static_cast<char>((n>>(i*8))&255u)); }
    void str(std::string_view v) { u32(static_cast<uint32_t>(v.size())); b.append(v); }
};
uint64_t checksum(std::string_view b) {
    // FNV-1a accidental-corruption check; not a cryptographic MAC.
    uint64_t n=14695981039346656037ull;
    for(unsigned char c:b) { n^=c; n*=1099511628211ull; }
    return n;
}
struct Unpack {
    std::string_view b; size_t p=0;
    uint32_t u32() {
        if(b.size()-p<4) throw std::runtime_error("truncated record");
        uint32_t n=0; for(unsigned i=0;i<4;++i)n|=static_cast<uint32_t>(static_cast<unsigned char>(b[p++]))<<(i*8); return n;
    }
    std::string str(size_t limit) {
        size_t len=u32(); if(len>limit||len>b.size()-p) throw std::runtime_error("invalid record length");
        std::string s(b.substr(p,len)); p+=len; return s;
    }
};
std::string encode(const Durable& d) {
    Pack p; p.b="FE-RBX2\n";
    p.u32(1); p.u32(df_abi_version()); p.u32(df_feature_version()); p.str(d.id); p.str(d.owner); p.u32(d.origin); p.str(d.creation);
    p.str(d.base); p.str(d.current);
    p.u32(d.live.sequence); p.u32(static_cast<uint32_t>(d.versions.size()));
    for(auto v:d.versions)p.u32(v);
    p.u32(static_cast<uint32_t>(d.journal.size()));
    for(const auto& c:d.journal) {p.u32(c.tick);p.u32(static_cast<uint32_t>(c.kind));p.u32(static_cast<uint32_t>(c.a));p.u32(static_cast<uint32_t>(c.b));p.u32(static_cast<uint32_t>(c.c));}
    p.u32(static_cast<uint32_t>(d.receipts.size()));
    for(const auto& r:d.receipts) {p.u32(r.kind);p.str(r.request);p.str(r.response);}
    p.u64(checksum(p.b));
    if(p.b.size()>record_limit) throw Error{429,"persistent record capacity exhausted"};
    return std::move(p.b);
}
std::unique_ptr<Durable> decode(std::string_view bytes,const std::string& filename) {
    if(bytes.size()<20||bytes.size()>record_limit||bytes.substr(0,8)!="FE-RBX2\n")throw std::runtime_error("invalid persistent record");
    uint64_t stored=0; for(unsigned i=0;i<8;++i)stored|=static_cast<uint64_t>(static_cast<unsigned char>(bytes[bytes.size()-8+i]))<<(8*i);
    if(stored!=checksum(bytes.substr(0,bytes.size()-8)))throw std::runtime_error("persistent record checksum mismatch");
    Unpack r{bytes.substr(8,bytes.size()-16)};
    if(r.u32()!=1)throw std::runtime_error("unsupported record version");
    if(r.u32()!=df_abi_version()||r.u32()!=df_feature_version())throw std::runtime_error("persistent record requires compatible engine ABI and feature");
    auto d=std::make_unique<Durable>();
    d->id=r.str(32); d->owner=r.str(64); d->origin=r.u32(); d->creation=r.str(max_body);
    if(!hex_id(d->id,32)||d->id!=filename||!hex_id(d->owner,64)||d->origin>1||
       (d->origin==1&&!d->creation.empty())||(d->origin==0&&d->creation.empty()))
        throw std::runtime_error("invalid record ownership/origin");
    d->base=r.str(checkpoint_limit); d->current=r.str(checkpoint_limit);
    d->live=from_checkpoint(d->current);
    auto base=from_checkpoint(d->base);
    if(checkpoint(d->live.world.get())!=d->current||checkpoint(base.world.get())!=d->base)throw std::runtime_error("persistent checkpoint is not canonical for this engine");
    auto& a=d->live.config; auto& b=base.config;
    if(a.width!=b.width||a.height!=b.height||a.levels!=b.levels||a.dwarves!=b.dwarves||a.seed!=b.seed||d->live.profile!=base.profile)
        throw std::runtime_error("persistent configuration mismatch");
    const uint32_t initial_tick=stats(base).tick, end_tick=stats(d->live).tick;
    if(end_tick<initial_tick)throw std::runtime_error("invalid checkpoint tick");
    d->live.sequence=r.u32();
    auto n=r.u32(); if(n!=chunk_count(d->live)||d->live.sequence>v2_max_receipts)throw std::runtime_error("invalid record sequence/chunks");
    while(n--) {auto version=r.u32(); if(version>d->live.sequence)throw std::runtime_error("invalid chunk version"); d->versions.push_back(version);}
    n=r.u32(); if(n>max_journal)throw std::runtime_error("invalid journal length");
    uint32_t tick=initial_tick;
    while(n--) {
        DFCommand c{}; c.tick=r.u32(); auto k=r.u32(),a0=r.u32(),b0=r.u32(),c0=r.u32();
        auto v=validated(d->live,{k,a0,b0,c0}); c.kind=v[0];c.a=v[1];c.b=v[2];c.c=v[3];
        if(c.tick<tick||c.tick>end_tick)throw std::runtime_error("invalid journal tick");
        tick=c.tick;d->journal.push_back(c);
    }
    n=r.u32();if(n!=d->live.sequence)throw std::runtime_error("invalid receipt count");
    while(n--) {auto kind=r.u32();auto req=r.str(max_body);auto reply=r.str(8192);
        if((kind!=1&&kind!=2)||req.empty()||reply.empty())throw std::runtime_error("invalid receipt");
        d->receipts.push_back({kind,std::move(req),std::move(reply)});
    }
    if(r.p!=r.b.size())throw std::runtime_error("trailing persistent data");
    return d;
}
std::string read_record(const fs::path& p) {
    if(fs::symlink_status(p).type()!=fs::file_type::regular)throw std::runtime_error("non-regular persistent record");
    auto n=fs::file_size(p);if(n>record_limit||n==0)throw std::runtime_error("invalid persistent file size");
    std::ifstream in(p,std::ios::binary);std::string b(static_cast<size_t>(n),'\0');
    if(!in.read(b.data(),static_cast<std::streamsize>(n))||in.peek()!=std::char_traits<char>::eof())throw std::runtime_error("cannot read complete persistent record");
    return b;
}
class Store {
    fs::path dir;
#ifdef _WIN32
    HANDLE lock=INVALID_HANDLE_VALUE;
#else
    int lock=-1,dirfd=-1;
#endif
    void release() noexcept {
#ifdef _WIN32
        if(lock!=INVALID_HANDLE_VALUE){CloseHandle(lock);lock=INVALID_HANDLE_VALUE;}
#else
        if(lock>=0){close(lock);lock=-1;}
        if(dirfd>=0){close(dirfd);dirfd=-1;}
#endif
    }
    static void crash_point(const char* point,bool mutation) {
#ifdef FORTRESS_RBX002_TEST_FAULTS
        if(mutation) {
#ifdef _WIN32
            char* raw=nullptr;size_t len=0;
            if(_dupenv_s(&raw,&len,"FORTRESS_RBX002_TEST_CRASH")==0) {
                std::unique_ptr<char,decltype(&std::free)> v(raw,std::free);
                if(v&&std::string_view(v.get())==point)std::_Exit(73);
            }
#else
            const char* v=std::getenv("FORTRESS_RBX002_TEST_CRASH");
            if(v&&std::string_view(v)==point)std::_Exit(73);
#endif
        }
#else
        (void)point;(void)mutation;
#endif
    }
public:
    explicit Store(const std::string& path):dir(fs::absolute(fs::u8path(path))) {
        // An existing, operator-provisioned private directory is required.
        if(fs::symlink_status(dir).type()!=fs::file_type::directory)throw std::runtime_error("store must be an existing private directory");
        try {
            auto lockpath=dir/".rbx2.lock";
#ifdef _WIN32
            lock=CreateFileW(lockpath.c_str(),GENERIC_READ|GENERIC_WRITE,0,nullptr,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL|FILE_FLAG_OPEN_REPARSE_POINT,nullptr);
            if(lock==INVALID_HANDLE_VALUE)throw std::runtime_error("persistent store locked/unavailable");
            BY_HANDLE_FILE_INFORMATION info{};
            if(!GetFileInformationByHandle(lock,&info)||(info.dwFileAttributes&(FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_DIRECTORY)))throw std::runtime_error("invalid store lock");
#else
            dirfd=open(dir.c_str(),O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_CLOEXEC);
            if(dirfd<0)throw std::runtime_error("cannot open store directory");
            struct stat st{};
            if(fstat(dirfd,&st)!=0||(st.st_mode&0077)!=0||st.st_uid!=geteuid())throw std::runtime_error("store must be owned by current user with mode 0700");
            lock=openat(dirfd,".rbx2.lock",O_CREAT|O_RDWR|O_NOFOLLOW|O_CLOEXEC,0600);
            if(lock<0||flock(lock,LOCK_EX|LOCK_NB)!=0)throw std::runtime_error("persistent store locked/unavailable");
            if(fstat(lock,&st)!=0||!S_ISREG(st.st_mode))throw std::runtime_error("invalid store lock");
#endif
        } catch(...) {release();throw;}
    }
    Store(const Store&)=delete;
    ~Store(){release();}
    std::map<std::string,std::unique_ptr<Durable>> load() {
        std::map<std::string,std::unique_ptr<Durable>> worlds;
        for(const auto& entry:fs::directory_iterator(dir)) {
            auto name=entry.path().filename().u8string();
            if(name.size()==36&&name.substr(32)==".tmp"&&hex_id(name.substr(0,32),32)) {
                if(entry.symlink_status().type()!=fs::file_type::regular)throw std::runtime_error("invalid persistent temp file");
                fs::remove(entry.path());continue;
            }
            if(name.size()!=37||name.substr(32)!=".rbx2"||!hex_id(name.substr(0,32),32)) {
                if(entry.path().extension()==".rbx2")throw std::runtime_error("invalid persistent record name");
                continue;
            }
            if(worlds.size()>=max_sessions)throw std::runtime_error("persistent world capacity exceeded");
            auto id=name.substr(0,32);
            worlds.emplace(id,decode(read_record(entry.path()),id));
        }
        return worlds;
    }
    void commit(const Durable& d,bool mutation) {
        auto bytes=encode(d);
        auto temp=dir/(d.id+".tmp"),final=dir/(d.id+".rbx2");
        // No acknowledgement occurs until the replacement and required flushes
        // succeed. A failure after replacement is ambiguous: terminate rather
        // than continue with a memory/disk split.
#ifdef _WIN32
        HANDLE f=CreateFileW(temp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
        if(f==INVALID_HANDLE_VALUE)throw std::runtime_error("cannot create persistent temp record");
        size_t offset=0;bool ok=true;
        while(offset<bytes.size()) {
            DWORD n=0,want=static_cast<DWORD>(std::min<size_t>(1u<<20,bytes.size()-offset));
            if(!WriteFile(f,bytes.data()+offset,want,&n,nullptr)||!n){ok=false;break;}offset+=n;
        }
        if(ok)ok=FlushFileBuffers(f)!=0;
        if(!CloseHandle(f))ok=false;
        if(!ok){DeleteFileW(temp.c_str());throw std::runtime_error("persistent write failed");}
        crash_point("before_replace",mutation);
        if(!MoveFileExW(temp.c_str(),final.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)) {
            // Conservatively require restart rather than trusting an ambiguous
            // filesystem replacement failure.
            std::cerr<<"persistent replacement failed; restart required\n";std::_Exit(74);
        }
#else
        auto tn=temp.filename().string(),fn=final.filename().string();
        int f=openat(dirfd,tn.c_str(),O_WRONLY|O_CREAT|O_EXCL|O_NOFOLLOW|O_CLOEXEC,0600);
        if(f<0)throw std::runtime_error("cannot create persistent temp record");
        size_t offset=0;bool ok=true;
        while(offset<bytes.size()) {
            auto n=write(f,bytes.data()+offset,std::min<size_t>(1u<<20,bytes.size()-offset));
            if(n<0&&errno==EINTR)continue;
            if(n<=0){ok=false;break;}offset+=static_cast<size_t>(n);
        }
        if(ok)ok=fsync(f)==0;
        if(close(f)!=0)ok=false;
        if(!ok){unlinkat(dirfd,tn.c_str(),0);throw std::runtime_error("persistent write failed");}
        crash_point("before_replace",mutation);
        if(renameat(dirfd,tn.c_str(),dirfd,fn.c_str())!=0){unlinkat(dirfd,tn.c_str(),0);throw std::runtime_error("persistent replacement failed");}
        if(fsync(dirfd)!=0){std::cerr<<"persistent directory flush failed; restart required\n";std::_Exit(74);}
#endif
        crash_point("after_replace",mutation);
    }
};
std::string creation_reply(const Durable& d) {
    return "{\"id\":\""+d.id+"\",\"sequence\":0,\"protocol\":2}";
}
void write_state_v2(std::ostringstream& out,const Durable& d) {
    const auto& s=d.live;auto v=stats(s);
    auto& c=s.config;
    out<<prefix(s)<<",\"id\":\""<<d.id<<"\",\"config\":["<<c.width<<','<<c.height<<','<<c.levels<<','<<c.dwarves<<','<<c.seed<<','<<s.profile
       <<"],\"stats\":["<<v.food<<','<<v.drink<<','<<v.stone<<','<<v.iron_ore<<','<<v.coal<<','<<v.iron_bar<<','<<v.pickaxe<<','<<v.raw_meat<<','<<v.meals<<','<<v.pending
       <<"],\"versions\":[";
    for(size_t i=0;i<d.versions.size();++i){if(i)out<<',';out<<d.versions[i];}
    out<<"],\"entities\":[";
    std::vector<DFDwarf> entities(static_cast<size_t>(c.dwarves));
    int n=df_copy_dwarves(s.world.get(),entities.data(),c.dwarves);native_ok(n>=0&&n<=c.dwarves);
    for(int i=0;i<n;++i){if(i)out<<',';const auto& e=entities[static_cast<size_t>(i)];out<<'['<<e.id<<','<<e.x<<','<<e.y<<','<<e.z<<','<<e.health<<','<<e.activity<<']';}
    out<<']';
}
Response coherent(const Request& req,const Durable& d) {
    Parser p(req.body);p.expect('[');
    std::vector<std::array<uint32_t,2>> wanted;
    if(!p.eat(']')) {
        do {if(wanted.size()>=v2_max_chunks)bad("snapshot chunk limit");auto v=p.array(2);
            if(v[0]>=d.versions.size()||std::any_of(wanted.begin(),wanted.end(),[&](const auto& a){return a[0]==v[0];}))bad("invalid or duplicate chunk");
            if(v[1]!=unknown_revision&&v[1]>d.live.sequence)bad("future chunk version");
            wanted.push_back({v[0],v[1]});
        }while(p.eat(','));
        p.expect(']');
    }
    p.finish();
    std::ostringstream out;write_state_v2(out,d);out<<",\"chunks\":[";
    bool comma=false;Tiles tiles{};
    for(auto w:wanted) {
        if(comma)out<<',';
        comma=true; auto rev=d.versions[w[0]];bool changed=rev!=w[1];
        out<<"{\"index\":"<<w[0]<<",\"version\":"<<rev<<",\"changed\":"<<(changed?"true":"false");
        if(changed){
            read_chunk(d.live,w[0],tiles);out<<",\"tiles\":[";
            for(size_t i=0;i<tiles.size();++i){if(i)out<<',';const auto& t=tiles[i];out<<'['<<t.material<<','<<t.hardness<<','<<t.water<<','<<t.temperature<<','<<t.ore<<','<<t.designation<<','<<t.stairs<<']';}
            out<<']';
        }
        out<<'}';
    }
    out<<"]}";return json(200,out.str());
}
class PersistentGateway {
    Store store;
    std::map<std::string,std::unique_ptr<Durable>> worlds;
    Response mutate(const Request& req,std::unique_ptr<Durable>& live,uint32_t kind) {
        const Durable& old=*live;
        Parser parser(req.body);parser.expect('[');auto expected=parser.integer();parser.expect(',');
        // Recover exact committed response before native execution, including
        // a retry after server restart and after later committed sequences.
        if(expected<old.live.sequence){
            const auto& rec=old.receipts[expected];
            if(rec.kind!=kind||rec.request!=req.body)return error(409,"request receipt conflict");
            return json(200,rec.response);
        }
        if(expected!=old.live.sequence)return error(409,"stale sequence");
        if(expected==v2_max_receipts)return error(429,"persistent receipt capacity exhausted");
        uint32_t ticks=0;std::vector<Command> commands;
        if(kind==1){
            ticks=parser.integer();parser.expect(']');parser.finish();
            if(!ticks||ticks>max_step||ticks>max_tick-stats(old.live).tick)bad("step count outside gateway limits");
        }else{
            parser.expect('[');if(!parser.eat(']')){
                do {if(commands.size()>=max_batch)bad("batch too large");commands.push_back(validated(old.live,parser.array(4)));}while(parser.eat(','));
                parser.expect(']');
            }
            parser.expect(']');parser.finish();if(commands.empty())bad("empty batch");
            if(old.journal.size()+commands.size()>max_journal)return error(429,"journal capacity exhausted");
        }
        // Isolate all native changes in a private checkpoint-derived candidate.
        // Internal failure cannot leak partial native state into committed world.
        auto next=std::make_unique<Durable>();
        next->id=old.id;next->owner=old.owner;next->origin=old.origin;next->creation=old.creation;next->base=old.base;
        next->versions=old.versions;next->journal=old.journal;next->receipts=old.receipts;
        next->live=from_checkpoint(old.current);next->live.sequence=expected+1;
        native_ok(df_journal_begin(next->live.world.get())==0);
        std::vector<int32_t> statuses;
        if(kind==1){if(df_step(next->live.world.get(),ticks)!=0)throw Error{500,"native step rolled back"};}
        else {
            for(const auto& c:commands){int rc=apply(next->live,c);if(rc!=0&&rc!=-1&&rc!=-2)throw Error{500,"native batch rolled back"};statuses.push_back(rc);}
        }
        int32_t n=df_journal_count(next->live.world.get());
        native_ok(n>=0 && static_cast<size_t>(n)+next->journal.size()<=max_journal);
        std::vector<DFCommand> segment(static_cast<size_t>(n));
        native_ok(df_journal_copy(next->live.world.get(),segment.data(),n)==n);
        next->journal.insert(next->journal.end(),segment.begin(),segment.end());
        Tiles a{},b{};
        for(uint32_t i=0;i<next->versions.size();++i){read_chunk(old.live,i,a);read_chunk(next->live,i,b);if(!same_tiles(a,b))next->versions[i]=expected+1;}
        next->current=checkpoint(next->live.world.get());
        std::ostringstream reply;reply<<prefix(next->live);
        if(kind==1)reply<<",\"native_status\":0";
        else {reply<<",\"executed\":"<<statuses.size()<<",\"results\":[";for(size_t i=0;i<statuses.size();++i){if(i)reply<<',';reply<<statuses[i];}reply<<']';}
        reply<<'}';
        Response response=json(200,reply.str());
        next->receipts.push_back({kind,req.body,response.body});
        store.commit(*next,true);
        live.swap(next); // no allocation or throw after durable publication
        return response;
    }
public:
    explicit PersistentGateway(const std::string& path):store(path),worlds(store.load()){}
    Response handle(const Request& req,const std::vector<std::string_view>& p) {
        if(p.size()==2&&p[1]=="health"&&req.method=="GET")return json(200,"{\"protocol\":2,\"persistent\":true}");
        if(p.size()<3||p[1]!="worlds"||!hex_id(p[2],32))return error(404,"unknown persistent route");
        if(!hex_id(req.owner,64))return error(401,"owner capability required");
        const std::string id(p[2]);auto it=worlds.find(id);
        bool creating=req.method=="POST"&&p.size()==3, importing=req.method=="POST"&&p.size()==4&&p[3]=="import";
        if(it!=worlds.end()&&!authorized(req.owner,it->second->owner))return error(404,"unknown persistent world");
        if(creating||importing) {
            if(it!=worlds.end()){
                auto& d=*it->second;bool same=importing?d.origin==1&&d.base==req.body:d.origin==0&&d.creation==req.body;
                return same?json(201,creation_reply(d)):error(409,"persistent creation conflict");
            }
            if(worlds.size()>=max_sessions)return error(429,"persistent world capacity exhausted");
            auto d=std::make_unique<Durable>();d->id=id;d->owner=req.owner;d->origin=importing?1u:0u;
            if(importing){
                d->live=from_checkpoint(req.body);
                if(checkpoint(d->live.world.get())!=req.body)bad("checkpoint is not canonical for this engine");
            } else {
                Parser parser(req.body);auto v=parser.array(6);parser.finish();
                if(v[0]>256||v[1]>256||v[2]>64||v[3]>max_workers||v[5]>1)bad("configuration outside gateway limits");
                d->live.config={static_cast<int32_t>(v[0]),static_cast<int32_t>(v[1]),static_cast<int32_t>(v[2]),static_cast<int32_t>(v[3]),v[4]};
                d->live.profile=v[5];if(!bounded_config(d->live.config,v[5]))bad("configuration outside gateway limits");
                d->live.world.reset(df_create_profile(&d->live.config,v[5]));native_ok(d->live.world!=nullptr);d->creation=req.body;
            }
            d->base=checkpoint(d->live.world.get());d->current=d->base;d->versions.resize(chunk_count(d->live));
            Response reply=json(201,creation_reply(*d));
            // Allocate the map node before durable publication; remove on
            // pre-publication failure. This gateway processes one request at a time.
            auto slot=worlds.emplace(id,std::move(d)).first;
            try {store.commit(*slot->second,false);}catch(...){worlds.erase(slot);throw;}
            return reply;
        }
        if(it==worlds.end())return error(404,"unknown persistent world");
        const auto& d=*it->second;
        if(p.size()==4&&p[3]=="step"&&req.method=="POST")return mutate(req,it->second,1);
        if(p.size()==4&&p[3]=="commands"&&req.method=="POST")return mutate(req,it->second,2);
        if(p.size()==4&&p[3]=="snapshot"&&req.method=="POST")return coherent(req,d);
        if(p.size()==4&&p[3]=="state"&&req.method=="GET"){std::ostringstream out;write_state_v2(out,d);out<<'}';return json(200,out.str());}
        if(p.size()==4&&p[3]=="checkpoint"&&req.method=="GET")return {200,d.current,"application/octet-stream"};
        if(p.size()==4&&p[3]=="baseline"&&req.method=="GET")return {200,d.base,"application/octet-stream"};
        if(p.size()==4&&p[3]=="journal"&&req.method=="GET"){
            std::ostringstream out;out<<prefix(d.live)<<",\"commands\":[";
            for(size_t i=0;i<d.journal.size();++i){if(i)out<<',';const auto& c=d.journal[i];out<<'['<<c.tick<<','<<c.kind<<','<<c.a<<','<<c.b<<','<<c.c<<']';}
            out<<"]}";return json(200,out.str());
        }
        return error(404,"unknown persistent route");
    }
};
