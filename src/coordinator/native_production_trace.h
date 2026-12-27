#pragma once
// FE-008: independently replayed native construction trace segments.
#include "local_world_adapter.h"
#include <array>
#include <limits>

namespace fortress::coordinator {
class NativeProductionTrace {
public:
    using Bytes=std::vector<std::uint8_t>;
    using Event=DFNativeProductionEvent;
    static constexpr std::size_t max_commands=4096,max_events=65536,max_image=8u*1024u*1024u;
    struct Claim {
        std::int32_t uid{},recipe{},site{},worker{},state{},destination{};
        std::uint64_t epoch{};
        friend bool operator==(const Claim& a,const Claim& b) noexcept {
            return std::tie(a.uid,a.recipe,a.site,a.worker,a.state,a.destination,a.epoch)==
                std::tie(b.uid,b.recipe,b.site,b.worker,b.state,b.destination,b.epoch);
        }
    };
    struct Command {std::int32_t op{},recipe{},x{},y{},z{};std::vector<Event> events;};
private:
    Bytes baseline_,current_;
    std::vector<Command> commands_;
    std::map<int,std::uint64_t> epochs_;
    std::size_t events_{};
#ifdef FE008_TEST_FAULT_INJECTION
    static inline bool fail_publication_=false;
#endif
    static std::uint32_t word(const Bytes& b,std::size_t p) {
        return std::uint32_t(b[p])|(std::uint32_t(b[p+1])<<8)|(std::uint32_t(b[p+2])<<16)|(std::uint32_t(b[p+3])<<24);
    }
    static void put(Bytes& b,std::uint32_t v){for(unsigned i=0;i<4;++i)b.push_back(std::uint8_t(v>>(8*i)));}
    static std::int32_t signed_word(std::uint32_t v) {
        return static_cast<std::int32_t>(v<=INT32_MAX?std::int64_t(v):std::int64_t(v)-INT64_C(4294967296));
    }
    static bool envelope(const Bytes& b) {
        return b.size()>=28&&b.size()<=max_image&&word(b,0)==0x46534644&&
            (word(b,4)==11||(word(b,4)==12&&word(b,8)==1&&word(b,12)==b.size()-20&&word(b,16)==0x46534644&&word(b,20)==11));
    }
    static std::optional<Bytes> save(const DFWorld* w) {
        std::uint32_t n=0;if(!w||df_save_size(w,&n)||n>max_image)return std::nullopt;
        Bytes b(n);if(df_save(w,b.data(),n)||!envelope(b))return std::nullopt;return b;
    }
    static NativeWorld load(const Bytes& b) {
        return envelope(b)?NativeWorld(df_load(b.data(),static_cast<std::uint32_t>(b.size()))):NativeWorld{};
    }
    static std::array<std::uint32_t,15> words(const Event& e) {
        return {e.tick,e.sequence,std::uint32_t(e.kind),std::uint32_t(e.recipe),std::uint32_t(e.site),std::uint32_t(e.uid),
            std::uint32_t(e.before_type),std::uint32_t(e.after_type),std::uint32_t(e.before_state),std::uint32_t(e.after_state),
            std::uint32_t(e.before_worker),std::uint32_t(e.after_worker),std::uint32_t(e.before_destination),
            std::uint32_t(e.after_destination),std::uint32_t(e.secondary_uid)};
    }
    bool append(Command c,const std::vector<Event>* expected=nullptr) {
        if(commands_.size()>=max_commands)return false;
        auto w=load(current_);if(!w)return false;
        c.events.resize(8192);int n=-1;
        int rc=c.op==1?df_step_production_trace(w.get(),c.events.data(),8192,&n):
            df_cancel_production_trace(w.get(),c.recipe,c.x,c.y,c.z,c.events.data(),8192,&n);
        if(rc||n<0||n>8192||std::size_t(n)>max_events-events_)return false;
        c.events.resize(static_cast<std::size_t>(n));
        if(expected){
            if(expected->size()!=c.events.size())return false;
            for(std::size_t i=0;i<expected->size();++i)if(words((*expected)[i])!=words(c.events[i]))return false;
        }
        auto after=save(w.get());if(!after)return false;
        auto next=epochs_;
        for(const auto& row:c.events)++next[row.uid];
        // Everything allocating precedes commit; reserve guarantees push_back
        // cannot throw with the noexcept movable Command and standard allocator.
        if(commands_.size()==commands_.capacity())commands_.reserve(std::min(max_commands,std::max(std::size_t(1),commands_.capacity()*2)));
#ifdef FE008_TEST_FAULT_INJECTION
        if(fail_publication_)throw std::bad_alloc();
#endif
        commands_.push_back(std::move(c));events_+=std::size_t(n);
        current_.swap(*after);epochs_.swap(next);return true;
    }
public:
#ifdef FE008_TEST_FAULT_INJECTION
    static void fail_publication(bool value) noexcept{fail_publication_=value;}
#endif
    static std::optional<NativeProductionTrace> start(const Bytes& b) {
        try{
            auto w=load(b);if(!w||save(w.get())!=b)return std::nullopt;
            NativeProductionTrace t;t.baseline_=b;t.current_=b;return t;
        }catch(...){return std::nullopt;}
    }
    bool step(){try{return append({1,0,0,0,0,{}});}catch(...){return false;}}
    bool cancel(int recipe,int x,int y,int z){try{return append({2,recipe,x,y,z,{}});}catch(...){return false;}}
    const Bytes& baseline() const noexcept{return baseline_;}
    const Bytes& current() const noexcept{return current_;}
    const std::vector<Command>& commands() const noexcept{return commands_;}
    std::uint64_t epoch(int uid) const noexcept{auto i=epochs_.find(uid);return i==epochs_.end()?0:i->second;}
    // Tokens are scoped to a replay segment; an unobserved baseline claim
    // cannot be authorized by this optional trace ledger.
    std::optional<Claim> claim(int uid) const {
        for(auto c=commands_.rbegin();c!=commands_.rend();++c)for(auto e=c->events.rbegin();e!=c->events.rend();++e)
            if(e->uid==uid){
                if(e->after_worker<=0||e->after_state<5||e->after_state>7)return std::nullopt;
                return Claim{uid,e->recipe,e->site,e->after_worker,e->after_state,e->after_destination,epoch(uid)};
            }
        return std::nullopt;
    }
    bool cancel_claim(const Claim& token){
        try {
            auto observed=claim(token.uid);if(!observed||!(*observed==token))return false;
            auto w=load(current_);DFConfig c{};if(!w||df_get_config(w.get(),&c)||token.site<0)return false;
            return cancel(token.recipe,token.site%c.width,(token.site/c.width)%c.height,token.site/(c.width*c.height));
        }catch(...){return false;}
    }
    Bytes snapshot() const {
        Bytes b{'F','E','T','1'};put(b,1);put(b,std::uint32_t(baseline_.size()));put(b,std::uint32_t(current_.size()));
        put(b,std::uint32_t(commands_.size()));put(b,std::uint32_t(events_));
        b.insert(b.end(),baseline_.begin(),baseline_.end());
        for(const auto& c:commands_){
            for(auto v:{c.op,c.recipe,c.x,c.y,c.z})put(b,std::uint32_t(v));
            put(b,std::uint32_t(c.events.size()));
            for(const auto& e:c.events)for(auto v:words(e))put(b,v);
        }
        b.insert(b.end(),current_.begin(),current_.end());put(b,persistence_detail::crc32(b,b.size()));return b;
    }
    static std::optional<NativeProductionTrace> restore(const Bytes& b) {
        try{
            if(b.size()<28||b.size()>28+2*max_image+24*max_commands+60*max_events||
                word(b,0)!=0x31544546||word(b,4)!=1||word(b,b.size()-4)!=persistence_detail::crc32(b,b.size()-4))return std::nullopt;
            const std::size_t base=word(b,8),end=word(b,12),count=word(b,16),events=word(b,20);
            if(base>max_image||end>max_image||count>max_commands||events>max_events||
                b.size()!=28+base+end+24*count+60*events)return std::nullopt;
            std::size_t p=24,limit=b.size()-4-end;
            auto t=start(Bytes(b.begin()+24,b.begin()+static_cast<std::ptrdiff_t>(24+base)));if(!t)return std::nullopt;
            p+=base;std::size_t total=0;
            auto next=[&](){auto v=word(b,p);p+=4;return v;};
            for(std::size_t i=0;i<count;++i){
                if(limit-p<24)return std::nullopt;
                Command c;c.op=signed_word(next());c.recipe=signed_word(next());c.x=signed_word(next());c.y=signed_word(next());c.z=signed_word(next());
                auto n=next();if(n>8192||n>(limit-p)/60||n>events-total||
                    (c.op!=1&&c.op!=2)||(c.op==1&&(c.recipe||c.x||c.y||c.z)))return std::nullopt;
                std::vector<Event> rows;rows.reserve(n);
                for(std::uint32_t j=0;j<n;++j){
                    Event e{};e.tick=next();e.sequence=next();
                    for(auto v:{&e.kind,&e.recipe,&e.site,&e.uid,&e.before_type,&e.after_type,&e.before_state,&e.after_state,
                        &e.before_worker,&e.after_worker,&e.before_destination,&e.after_destination,&e.secondary_uid})*v=signed_word(next());
                    rows.push_back(e);
                }
                if(!t->append(std::move(c),&rows))return std::nullopt;
                total+=n;
            }
            if(p!=limit||total!=events||t->current_!=Bytes(b.begin()+static_cast<std::ptrdiff_t>(limit),b.end()-4))return std::nullopt;
            return t;
        }catch(...){return std::nullopt;}
    }
};
}
