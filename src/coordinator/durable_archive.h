#pragma once
// FE-011: content-addressed immutable objects, separate trusted CAS head.
// Directory paths must be provisioned by the caller on trusted local storage.
#include "archived_production_session.h"
#include <filesystem>
#include <fstream>
#include <system_error>
#include <cerrno>
#include <cstdio>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <fcntl.h>
#include <unistd.h>
#include <sys/file.h>
#endif
namespace fortress::coordinator {
class DurableArchive {
public:
    using Bytes=ArchivedProductionSession::Bytes;
    using Seal=ArchivedProductionSession::Seal;
    using Path=std::filesystem::path;
    using Digest=ArchiveDigest;
    struct Head {
        std::uint64_t revision{};
        Digest checkpoint{},tail{};
        bool operator==(const Head& h)const{return revision==h.revision&&checkpoint==h.checkpoint&&tail==h.tail;}
        bool operator!=(const Head& h)const{return !(*this==h);}
    };
    enum class Result {committed,conflict,rejected,indeterminate};
    // An attempt is populated only after all referenced objects are durable,
    // immediately before publication. Persist it independently if the caller
    // must resolve ambiguity across its own process loss.
    struct Attempt {std::optional<Head> expected,candidate;};
    enum class Resolution {confirmed,unchanged,superseded,unavailable};
    // A sink must durably record the exact attempt or throw before the CAS.
    class AttemptSink {
    public:
        virtual ~AttemptSink()=default;
        virtual void persist(const Attempt& attempt)=0;
    };
    // Service contract: read is linearizable; CAS must durably establish
    // exactly revision+1 or return false without modification. Operational
    // ambiguity must throw. The service is independent of the data store.
    class Authority {
    public:
        virtual ~Authority()=default;
        virtual std::optional<Head> read()const=0;
        virtual bool compare_exchange(const std::optional<Head>& expected,const Head& next)=0;
    };
    // Hook models interruption immediately following a durable object publication.
    enum class Stage {checkpoint,proof,tail,before_head,after_head};
    using Hook=void(*)(Stage);
private:
    Path data_,authority_;
    Hook hook_{};
    Authority* external_{};
    static constexpr std::size_t max_object=256u*1024u*1024u;
    static void require(bool ok){if(!ok)throw std::runtime_error("archive storage failure");}
    static std::string hex(const Digest& d){
        static constexpr char chars[]="0123456789abcdef";std::string s;
        for(auto b:d){s+=chars[b>>4];s+=chars[b&15];}return s;
    }
    struct Lock {
#ifdef _WIN32
        HANDLE h=INVALID_HANDLE_VALUE;OVERLAPPED o{};
        explicit Lock(const Path& p){
            h=CreateFileW(p.c_str(),GENERIC_READ|GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,nullptr,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
            if(h==INVALID_HANDLE_VALUE)throw std::runtime_error("lock open");
            if(!LockFileEx(h,LOCKFILE_EXCLUSIVE_LOCK,0,1,0,&o)){CloseHandle(h);throw std::runtime_error("lock acquire");}
        }
        ~Lock(){UnlockFileEx(h,0,1,0,&o);CloseHandle(h);}
#else
        int fd=-1;
        explicit Lock(const Path& p){
            fd=::open(p.c_str(),O_CREAT|O_RDWR,0600);
            if(fd<0)throw std::runtime_error("lock open");
            if(::flock(fd,LOCK_EX)){::close(fd);throw std::runtime_error("lock acquire");}
        }
        ~Lock(){::close(fd);}
#endif
        Lock(const Lock&)=delete;Lock& operator=(const Lock&)=delete;
    };
    static void sync_dir(const Path& p){
#ifndef _WIN32
        int fd=::open(p.c_str(),O_RDONLY|O_DIRECTORY);require(fd>=0);
        int rc=::fsync(fd);::close(fd);require(rc==0);
#else
        // MoveFileExW WRITE_THROUGH is the Windows publication barrier.
        (void)p;
#endif
    }
    static void write_atomic(const Path& p,const Bytes& bytes){
        // Caller holds the authority lock; orphan temporaries are never read.
        Path temp=p;temp+=".pending";
#ifdef _WIN32
        HANDLE h=CreateFileW(temp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
        require(h!=INVALID_HANDLE_VALUE);
        bool ok=true;std::size_t pos=0;
        while(pos<bytes.size()){DWORD n=0,want=DWORD(std::min<std::size_t>(bytes.size()-pos,1u<<20));
            if(!WriteFile(h,bytes.data()+pos,want,&n,nullptr)||!n){ok=false;break;}pos+=n;}
        if(ok)ok=FlushFileBuffers(h)!=0;
        if(!CloseHandle(h))ok=false;require(ok);
        require(MoveFileExW(temp.c_str(),p.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=0);
#else
        int fd=::open(temp.c_str(),O_WRONLY|O_CREAT|O_TRUNC,0600);require(fd>=0);
        bool ok=true;std::size_t pos=0;
        while(pos<bytes.size()){auto n=::write(fd,bytes.data()+pos,std::min<std::size_t>(bytes.size()-pos,1u<<20));
            if(n<0&&errno==EINTR)continue;if(n<=0){ok=false;break;}pos+=std::size_t(n);}
        if(ok)ok=::fsync(fd)==0;
        if(::close(fd))ok=false;require(ok);
        require(::rename(temp.c_str(),p.c_str())==0);sync_dir(p.parent_path());
#endif
    }
    static Bytes read(const Path& p,std::size_t limit=max_object){
        auto n=std::filesystem::file_size(p);require(n<=limit);
        Bytes bytes(static_cast<std::size_t>(n));std::ifstream f(p,std::ios::binary);
        require(bool(f));if(n)require(bool(f.read(reinterpret_cast<char*>(bytes.data()),static_cast<std::streamsize>(n))));
        require(f.peek()==std::char_traits<char>::eof()&&!f.bad());return bytes;
    }
    Path object(const Digest& d)const{return data_/hex(d);}
    Bytes get(const Digest& d)const{auto b=read(object(d));require(archive_sha256(b)==d);return b;}
    Digest store(const Bytes& b){
        require(b.size()<=max_object);auto d=archive_sha256(b);auto p=object(d);
        if(std::filesystem::exists(p)){require(get(d)==b);sync_dir(data_);}
        else write_atomic(p,b);
        return d;
    }
    static Bytes encode(const Head& h){
        Bytes b{'F','P','H','1'};for(unsigned i=0;i<8;++i)b.push_back(std::uint8_t(h.revision>>(8*i)));
        b.insert(b.end(),h.checkpoint.begin(),h.checkpoint.end());b.insert(b.end(),h.tail.begin(),h.tail.end());return b;
    }
    static Head decode_head(const Bytes& b){require(b.size()==76&&b[0]=='F'&&b[1]=='P'&&b[2]=='H'&&b[3]=='1');
        Head h;for(unsigned i=0;i<8;++i)h.revision|=std::uint64_t(b[4+i])<<(8*i);
        require(h.revision>0);std::copy_n(b.begin()+12,32,h.checkpoint.begin());std::copy_n(b.begin()+44,32,h.tail.begin());return h;
    }
    static std::optional<Head> read_head(const Path& p){if(!std::filesystem::exists(p))return std::nullopt;return decode_head(read(p,76));}
    static bool valid_attempt(const Attempt& a){
        return a.candidate&&(!a.expected||(a.expected->revision&&a.expected->revision!=UINT64_MAX))&&
            a.candidate->revision==(a.expected?a.expected->revision+1:1);
    }
    static Bytes encode_attempt(const Attempt& a){
        require(valid_attempt(a));Bytes b{'F','P','R','1',std::uint8_t(bool(a.expected))};
        if(a.expected){auto head=encode(*a.expected);b.insert(b.end(),head.begin(),head.end());}
        auto head=encode(*a.candidate);b.insert(b.end(),head.begin(),head.end());
        auto digest=archive_sha256(b);b.insert(b.end(),digest.begin(),digest.end());return b;
    }
    static Attempt decode_attempt(const Bytes& b){
        require((b.size()==113||b.size()==189)&&b[0]=='F'&&b[1]=='P'&&b[2]=='R'&&b[3]=='1'&&
            b[4]<=1&&b.size()==113+76*std::size_t(b[4]));
        Bytes body(b.begin(),b.end()-32);auto digest=archive_sha256(body);
        require(std::equal(digest.begin(),digest.end(),b.end()-32));
        Attempt a;std::size_t p=5;if(b[4]){a.expected=decode_head(Bytes(b.begin()+5,b.begin()+81));p+=76;}
        a.candidate=decode_head(Bytes(b.begin()+p,b.begin()+p+76));require(valid_attempt(a));return a;
    }

    std::optional<Head> current()const{return external_?external_->read():read_head(authority_/"head");}
    // Both tails are canonical replay images. Compare the complete command
    // and receipt prefix, excluding the mutable final ledger and CRC.
    static bool extends(const Bytes& old,const Bytes& next,std::size_t commands){
        auto word=[](const Bytes& b,std::size_t p){std::size_t at=p;return detail::get(b,at,4);};
        if(old.size()<56||next.size()<56||word(old,8)!=32||word(next,8)!=32||
            !commands||commands>ArchivedProductionSession::connected_action_capacity||std::uint64_t(word(next,16))!=std::uint64_t(word(old,16))+commands||word(old,12)>old.size()-56||word(next,12)>next.size()-56)return false;
        auto end=old.size()-4-word(old,12),new_end=next.size()-4-word(next,12);
        return end<new_end&&std::equal(old.begin()+20,old.begin()+static_cast<std::ptrdiff_t>(end),next.begin()+20);
    }
    void phase(Stage s){if(hook_)hook_(s);}
    bool publish(const std::optional<Head>& expected,const Head& h,Attempt* attempt,AttemptSink* sink){
        Attempt prepared{expected,h};
        if(sink)sink->persist(prepared);
        if(attempt)*attempt=prepared;
        phase(Stage::before_head);
        if(external_){if(!external_->compare_exchange(expected,h))return false;}
        else write_atomic(authority_/"head",encode(h));
        phase(Stage::after_head);return true;
    }
    std::optional<ArchivedProductionSession> restore_head(const Head& h)const{
        return ArchivedProductionSession::restore(get(h.checkpoint),h.checkpoint,get(h.tail));
    }
public:
    // Local independent service adapter. Place this directory on separately
    // protected storage; rolling it back defeats its trust, just as rolling
    // back a remote monotonic service would. No data/local-head fallback.
    class FileAuthority final:public Authority {
        Path root_;
    public:
        explicit FileAuthority(Path root):root_(std::move(root)){}
        std::optional<Head> read()const override{Lock lock(root_/"lock");return read_head(root_/"head");}
        bool compare_exchange(const std::optional<Head>& expected,const Head& next) override{
            Lock lock(root_/"lock");auto h=read_head(root_/"head");
            if(h!=expected)return false;
            if((h&&h->revision==UINT64_MAX)||next.revision!=(h?h->revision+1:1))return false;
            write_atomic(root_/"head",encode(next));return true;
        }
    };
    // One immutable attempt per caller-provisioned directory. Identical
    // retries are idempotent; distinct attempts require distinct directories.
    // Digest detects corrupt bytes, not malicious writes to trusted storage.
    class FileAttempt final:public AttemptSink {
        Path root_;
    public:
        explicit FileAttempt(Path root):root_(std::move(root)){}
        void persist(const Attempt& attempt) override{
            auto bytes=encode_attempt(attempt);Lock lock(root_/"lock");auto p=root_/"attempt";
            if(std::filesystem::exists(p)){require(read(p,189)==bytes);sync_dir(root_);}
            else write_atomic(p,bytes);
        }
        std::optional<Attempt> load()const{
            try{Lock lock(root_/"lock");return decode_attempt(read(root_/"attempt",189));}
            catch(...){return std::nullopt;}
        }
    };
    DurableArchive(Path data,Path authority,Hook hook=nullptr):data_(std::move(data)),authority_(std::move(authority)),hook_(hook){}
    DurableArchive(Path data,Path local_lock,Authority& external,Hook hook=nullptr):
        data_(std::move(data)),authority_(std::move(local_lock)),hook_(hook),external_(&external){}
    // Only a trusted, separately provisioned head directory may establish genesis.
    Result initialize(const Seal& first,Attempt* attempt=nullptr,AttemptSink* sink=nullptr){
        if(attempt)*attempt={};
        try{Lock lock(authority_/"lock");if(current())return Result::conflict;
            if(!ArchivedProductionSession::verify_genesis(first))return Result::rejected;
            auto s=ArchivedProductionSession::open(first.checkpoint,first.head);if(!s)return Result::rejected;
            store(first.checkpoint);phase(Stage::checkpoint);store(first.proof);phase(Stage::proof);
            auto tail=store(s->tail());phase(Stage::tail);return publish(std::nullopt,{1,first.head,tail},attempt,sink)?Result::committed:Result::conflict;
        }catch(...){return Result::indeterminate;}
    }
    std::optional<Head> head()const{try{Lock lock(authority_/"lock");return current();}catch(...){return std::nullopt;}}
    std::optional<ArchivedProductionSession> recover(const Head& expected)const{
        try{Lock lock(authority_/"lock");auto h=current();if(!h||!(*h==expected))return std::nullopt;return restore_head(*h);}catch(...){return std::nullopt;}
    }
    // Resolution is an observation, not a second write. Never retry a command
    // on a later head solely because the original acknowledgement was lost.
    // A superseding revision cannot establish historical attribution.
    // Unchanged means only that the head was unchanged at the linearizable
    // read, not that a delayed remote request is guaranteed never to commit.
    Resolution resolve(const Attempt& attempt)const{
        try{
            if(!valid_attempt(attempt))return Resolution::unavailable;
            Lock lock(authority_/"lock");auto h=current();
            if(h==attempt.candidate)return restore_head(*h)?Resolution::confirmed:Resolution::unavailable;
            if(h==attempt.expected)return !h||restore_head(*h)?Resolution::unchanged:Resolution::unavailable;
            if(!h||h->revision<attempt.candidate->revision||!restore_head(*h))return Resolution::unavailable;
            return Resolution::superseded;
        }catch(...){return Resolution::unavailable;}
    }
    // Mutate exclusively by replaying the current durable tail, applying one
    // caller command, and publishing the authenticated successor. No arbitrary
    // user-supplied tail can rewind confirmed commands.
private:
    template<class Command> Result append_count(Head expected,Command&& command,std::size_t commands,Attempt* attempt,AttemptSink* sink){
        if(attempt)*attempt={};
        try{Lock lock(authority_/"lock");auto h=current();if(!h||!(*h==expected))return Result::conflict;
            if(h->revision==UINT64_MAX)return Result::rejected;
            auto s=restore_head(*h);if(!s)return Result::rejected;
            auto before=s->tail();if(!command(*s))return Result::rejected;
            auto candidate=s->tail();if(!extends(before,candidate,commands)||!ArchivedProductionSession::restore(get(h->checkpoint),h->checkpoint,candidate))return Result::rejected;
            auto tail=store(candidate);phase(Stage::tail);return publish(h,{h->revision+1,h->checkpoint,tail},attempt,sink)?Result::committed:Result::conflict;
        }catch(...){return Result::indeterminate;}
    }
public:
    template<class Command> Result append(Head expected,Command&& command,Attempt* attempt=nullptr,AttemptSink* sink=nullptr){
        return append_count(expected,std::forward<Command>(command),1,attempt,sink);
    }
    Result append_connected_intervention(Head expected,const std::vector<ArchivedProductionSession::ConnectedAction>& actions,Attempt* attempt=nullptr,AttemptSink* sink=nullptr){
        return append_count(expected,[&](ArchivedProductionSession& s){return s.apply_connected_intervention(actions);},actions.size(),attempt,sink);
    }
    // A caller supplies the exact expected head and a durable attempt sink.
    // Retrying that head is a CAS, never an implicit second simulation tick.
    Result append_chronological(Head expected,WorldId world,Attempt* attempt=nullptr,AttemptSink* sink=nullptr){
        return append(expected,[&](ArchivedProductionSession& s){return s.step_chronological(world);},attempt,sink);
    }
    Result append_hub_topology(Head expected,WorldId world,Attempt* attempt=nullptr,AttemptSink* sink=nullptr){
        return append(expected,[&](ArchivedProductionSession& s){return s.step_hub_topology(world);},attempt,sink);
    }
    Result append_geological_hub(Head expected,WorldId world,bool add,TilePosition at,Attempt* attempt=nullptr,AttemptSink* sink=nullptr){
        return append(expected,[&](ArchivedProductionSession& s){return s.edit_geological_hub(world,add,at);},attempt,sink);
    }
    Result append_geological_certificate(Head expected,WorldId world,Attempt* attempt=nullptr,AttemptSink* sink=nullptr){
        return append(expected,[&](ArchivedProductionSession& s){return s.certify_geological_frontier(world);},attempt,sink);
    }
    Result append_bridge_environment_cycle(Head expected,WorldId world,int worker,TilePosition at,Attempt* attempt=nullptr,AttemptSink* sink=nullptr){return append(expected,[&](ArchivedProductionSession& s){return s.bridge_environment_cycle(world,worker,at);},attempt,sink);}
    Result append_bridge_fluid_admission(Head expected,WorldId world,UnifiedProductionSession::Environment action,int worker,TilePosition at,Attempt* attempt=nullptr,AttemptSink* sink=nullptr){return append(expected,[&](ArchivedProductionSession& s){return s.bridge_fluid_admission(world,action,worker,at);},attempt,sink);}
    Result append_bridge_fluid(Head expected,WorldId world,Attempt* attempt=nullptr,AttemptSink* sink=nullptr){return append(expected,[&](ArchivedProductionSession& s){return s.step_bridge_fluid(world);},attempt,sink);}
    Result append_causal_environment(Head expected,WorldId world,UnifiedProductionSession::Environment action,TilePosition at,Attempt* attempt=nullptr,AttemptSink* sink=nullptr){return append(expected,[&](ArchivedProductionSession& s){return s.change_causal_environment(world,action,at);},attempt,sink);}
    Result append_environment_certified(Head expected,WorldId world,UnifiedProductionSession::Environment action,TilePosition at,Attempt* attempt=nullptr,AttemptSink* sink=nullptr){
        return append(expected,[&](ArchivedProductionSession& s){return s.change_environment_certified(world,action,at);},attempt,sink);
    }
    Result append_affected_hub(Head expected,WorldId world,bool add,TilePosition at,Attempt* attempt=nullptr,AttemptSink* sink=nullptr){return append(expected,[&](ArchivedProductionSession& s){return s.edit_affected_hub(world,add,at);},attempt,sink);}
    Result append_departure(Head expected,const PhysicalRequest& r,Attempt* attempt=nullptr,AttemptSink* sink=nullptr){return append(expected,[&](ArchivedProductionSession& s){return s.depart(r);},attempt,sink);}
    Result append_settlement(Head expected,RequestId r,TransferStage stage,Attempt* attempt=nullptr,AttemptSink* sink=nullptr){return append(expected,[&](ArchivedProductionSession& s){return s.settle(r,stage);},attempt,sink);}
    Result append_combined_hub(Head expected,WorldId world,bool add,TilePosition at,Attempt* attempt=nullptr,AttemptSink* sink=nullptr){return append(expected,[&](ArchivedProductionSession& s){return s.edit_combined_hub(world,add,at);},attempt,sink);}
    Result append_promote_hub_lifetimes(Head expected,WorldId world,Attempt* attempt=nullptr,AttemptSink* sink=nullptr){return append(expected,[&](ArchivedProductionSession& s){return s.promote_hub_lifetimes(world);},attempt,sink);}
    Result append_hub_lifetime(Head expected,WorldId world,bool add,TilePosition at,std::uint64_t epoch,Attempt* attempt=nullptr,AttemptSink* sink=nullptr){return append(expected,[&](ArchivedProductionSession& s){return s.edit_hub_lifetime(world,add,at,epoch);},attempt,sink);}
    Result append_promote_ordered_topology(Head expected,WorldId world,Attempt* attempt=nullptr,AttemptSink* sink=nullptr){return append(expected,[&](ArchivedProductionSession& s){return s.promote_ordered_topology(world);},attempt,sink);}
    Result append_promote_connected_authority(Head expected,WorldId world,Attempt* attempt=nullptr,AttemptSink* sink=nullptr){return append(expected,[&](ArchivedProductionSession& s){return s.promote_connected_authority(world);},attempt,sink);}
    Result append_promote_hub_mutation(Head expected,WorldId world,Attempt* attempt=nullptr,AttemptSink* sink=nullptr){return append(expected,[&](ArchivedProductionSession& s){return s.promote_hub_mutation(world);},attempt,sink);}
    Result append_hub_mutation(Head expected,WorldId world,Attempt* attempt=nullptr,AttemptSink* sink=nullptr){return append(expected,[&](ArchivedProductionSession& s){return s.step_hub_mutation(world);},attempt,sink);}
    Result append_promote_hub_topology(Head expected,WorldId world,Attempt* attempt=nullptr,AttemptSink* sink=nullptr){return append(expected,[&](ArchivedProductionSession& s){return s.promote_hub_topology(world);},attempt,sink);}
    Result append_topology_geometry(Head expected,WorldId world,Attempt* attempt=nullptr,AttemptSink* sink=nullptr){return append(expected,[&](ArchivedProductionSession& s){return s.step_topology_geometry(world);},attempt,sink);}
    Result append_promote_access_geometry(Head expected,WorldId world,Attempt* attempt=nullptr,AttemptSink* sink=nullptr){return append(expected,[&](ArchivedProductionSession& s){return s.promote_access_geometry(world);},attempt,sink);}
    Result append_access_geometry(Head expected,WorldId world,Attempt* attempt=nullptr,AttemptSink* sink=nullptr){return append(expected,[&](ArchivedProductionSession& s){return s.step_access_geometry(world);},attempt,sink);}
    Result append_access_path(Head expected,WorldId world,Attempt* attempt=nullptr,AttemptSink* sink=nullptr){return append(expected,[&](ArchivedProductionSession& s){return s.step_access_path(world);},attempt,sink);}
    Result append_access(Head expected,WorldId world,Attempt* attempt=nullptr,AttemptSink* sink=nullptr){return append(expected,[&](ArchivedProductionSession& s){return s.step_access(world);},attempt,sink);}
    Result append_rescue(Head expected,WorldId world,Attempt* attempt=nullptr,AttemptSink* sink=nullptr){
        return append(expected,[&](ArchivedProductionSession& s){return s.step_rescue(world);},attempt,sink);
    }
    Result append_nutrition(Head expected,WorldId world,Attempt* attempt=nullptr,AttemptSink* sink=nullptr){
        return append(expected,[&](ArchivedProductionSession& s){return s.step_nutrition(world);},attempt,sink);
    }
    Result append_consolidation(Head expected,WorldId world,Attempt* attempt=nullptr,AttemptSink* sink=nullptr){
        return append(expected,[&](ArchivedProductionSession& s){return s.step_consolidation(world);},attempt,sink);
    }
    Result append_continuous(Head expected,WorldId world,Attempt* attempt=nullptr,AttemptSink* sink=nullptr){
        return append(expected,[&](ArchivedProductionSession& s){return s.step_continuous(world);},attempt,sink);
    }
    Result seal(Head expected,Attempt* attempt=nullptr,AttemptSink* sink=nullptr){
        if(attempt)*attempt={};
        try{Lock lock(authority_/"lock");auto h=current();if(!h||!(*h==expected))return Result::conflict;
            if(h->revision==UINT64_MAX)return Result::rejected;
            auto s=restore_head(*h);if(!s)return Result::rejected;auto next=s->seal();
            if(!next||!ArchivedProductionSession::verify_link(get(h->checkpoint),h->checkpoint,*next))return Result::rejected;
            auto cold=ArchivedProductionSession::open(next->checkpoint,next->head);if(!cold)return Result::rejected;
            store(next->checkpoint);phase(Stage::checkpoint);store(next->proof);phase(Stage::proof);
            auto tail=store(cold->tail());phase(Stage::tail);return publish(h,{h->revision+1,next->head,tail},attempt,sink)?Result::committed:Result::conflict;
        }catch(...){return Result::indeterminate;}
    }
};
}
