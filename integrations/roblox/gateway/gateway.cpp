// RBX-001: deliberately loopback-only, bounded, single-threaded HTTP/1.1
// development gateway. The engine is reached exclusively through fortress.h.
#include "fortress.h"
#include <algorithm>
#include <array>
#include <charconv>
#include <chrono>
#include <cctype>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <filesystem>
#include <fstream>
#include <cstring>
#include <cerrno>
#include <limits>
#include <map>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
using Socket = SOCKET;
constexpr Socket invalid = INVALID_SOCKET;
static void close_socket(Socket s) { closesocket(s); }
#else
#include <arpa/inet.h>
#include <csignal>
#include <sys/socket.h>
#include <sys/select.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/file.h>
#include <sys/stat.h>
using Socket = int;
constexpr Socket invalid = -1;
static void close_socket(Socket s) { close(s); }
#endif
namespace {
constexpr size_t max_header = 8192, max_body = 8192, max_sessions = 4;
constexpr int32_t max_cells = 131072, max_workers = 128, max_batch = 64, max_journal = 4096;
constexpr uint32_t max_tick = 1000000, max_step = 32;
struct SocketOwner {
    Socket fd = invalid;
    explicit SocketOwner(Socket s) : fd(s) {}
    SocketOwner(const SocketOwner&) = delete;
    ~SocketOwner() { if (fd != invalid) close_socket(fd); }
};
using Clock = std::chrono::steady_clock;
bool ready(Socket fd, bool write, Clock::time_point deadline) {
    auto us = std::chrono::duration_cast<std::chrono::microseconds>(deadline - Clock::now()).count();
    if (us <= 0) return false;
#ifndef _WIN32
    if (fd >= FD_SETSIZE) return false;
#endif
    timeval tv{static_cast<long>(us / 1000000), static_cast<long>(us % 1000000)};
    fd_set fds; FD_ZERO(&fds); FD_SET(fd, &fds);
#ifdef _WIN32
    return select(0, write ? nullptr : &fds, write ? &fds : nullptr, nullptr, &tv) > 0;
#else
    return select(fd + 1, write ? nullptr : &fds, write ? &fds : nullptr, nullptr, &tv) > 0;
#endif
}
struct Error { int status; const char* message; };
[[noreturn]] void bad(const char* msg) { throw Error{400, msg}; }
template <typename T> T number(std::string_view s) {
    T v{};
    const auto r = std::from_chars(s.data(), s.data() + s.size(), v);
    if (s.empty() || r.ec != std::errc{} || r.ptr != s.data() + s.size()) bad("invalid integer");
    return v;
}
struct Response { int status; std::string body; const char* type = "application/json"; };
Response json(int status, std::string body) { return {status, std::move(body)}; }
Response error(int status, const char* msg) { return json(status, std::string("{\"error\":\"") + msg + "\"}"); }
const char* reason(int s) {
    switch (s) {
    case 200: return "OK"; case 201: return "Created"; case 400: return "Bad Request";
    case 401: return "Unauthorized"; case 404: return "Not Found";
    case 409: return "Conflict"; case 413: return "Payload Too Large";
    case 415: return "Unsupported Media Type"; case 429: return "Too Many Requests";
    case 500: return "Internal Server Error"; default: return "Service Unavailable";
    }
}
void send_response(Socket fd, const Response& r) {
    std::string bytes = "HTTP/1.1 " + std::to_string(r.status) + " " + reason(r.status)
        + "\r\nContent-Type: " + r.type + "\r\nContent-Length: " + std::to_string(r.body.size())
        + "\r\nCache-Control: no-store\r\nConnection: close\r\n\r\n" + r.body;
    const auto deadline = Clock::now() + std::chrono::seconds(5);
    size_t sent = 0;
    while (sent < bytes.size() && ready(fd, true, deadline)) {
        int n = send(fd, bytes.data() + sent,
                     static_cast<int>(std::min<size_t>(16384, bytes.size() - sent)), 0);
        if (n <= 0) return;
        sent += static_cast<size_t>(n);
    }
}
struct Request { std::string method, path, body, owner; };
std::string lower(std::string s) {
    for (auto& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}
std::string trim(std::string_view s) {
    while (!s.empty() && (s.front() == ' ' || s.front() == '\t')) s.remove_prefix(1);
    while (!s.empty() && (s.back() == ' ' || s.back() == '\t')) s.remove_suffix(1);
    return std::string(s);
}
bool authorized(std::string_view a, std::string_view b) {
    if (a.size() != b.size()) return false;
    unsigned diff = 0;
    for (size_t i = 0; i < a.size(); ++i) diff |= static_cast<unsigned char>(a[i] ^ b[i]);
    return diff == 0;
}
Request read_request(Socket fd, const std::string& auth) {
    std::string raw;
    const auto deadline = Clock::now() + std::chrono::seconds(5);
    auto read_more = [&] {
        char buf[2048];
        if (!ready(fd, false, deadline)) bad("request timeout");
        int n = recv(fd, buf, sizeof(buf), 0);
        if (n <= 0) bad("incomplete request");
        raw.append(buf, static_cast<size_t>(n));
    };
    size_t end;
    while ((end = raw.find("\r\n\r\n")) == std::string::npos) {
        if (raw.size() >= max_header) throw Error{413, "headers too large"};
        read_more();
    }
    if (end + 4 > max_header) throw Error{413, "headers too large"};
    std::istringstream lines(raw.substr(0, end + 2));
    std::string line, version, extra;
    Request req;
    if (!std::getline(lines, line) || line.empty() || line.back() != '\r') bad("invalid request line");
    line.pop_back();
    std::istringstream first(line);
    if (!(first >> req.method >> req.path >> version) || (first >> extra) ||
        version != "HTTP/1.1" || (req.method != "GET" && req.method != "POST" && req.method != "DELETE") ||
        req.path.empty() || req.path.size() > 256 || req.path.front() != '/') bad("invalid request line");
    for (unsigned char c : req.path)
        if (!(std::isalnum(c) || c == '/' || c == '-' || c == '_')) bad("invalid path");
    std::map<std::string, std::string> headers;
    while (std::getline(lines, line)) {
        if (line.empty() || line.back() != '\r') bad("invalid header");
        line.pop_back();
        auto p = line.find(':');
        if (p == std::string::npos || p == 0) bad("invalid header");
        for (size_t i = 0; i < p; ++i)
            if (!(std::isalnum(static_cast<unsigned char>(line[i])) || line[i] == '-')) bad("invalid header name");
        for (size_t i = p + 1; i < line.size(); ++i)
            if (static_cast<unsigned char>(line[i]) < 32 && line[i] != '\t') bad("invalid header value");
        if (!headers.emplace(lower(line.substr(0, p)), trim(std::string_view(line).substr(p + 1))).second)
            bad("duplicate header");
    }
    if (headers.count("transfer-encoding") || headers.count("expect")) bad("unsupported framing");
    // Requiring both a loopback peer and a literal loopback Host prevents
    // browser DNS-rebinding requests; token is required even for reads.
    if (!headers.count("host")) bad("missing host");
    auto host = headers["host"];
    if (host != "127.0.0.1" && host.rfind("127.0.0.1:", 0) != 0) bad("non-loopback host");
    if (!headers.count("authorization") || !authorized(headers["authorization"], auth))
        throw Error{401, "unauthorized"};
    size_t len = headers.count("content-length") ? number<size_t>(headers["content-length"]) : 0;
    // Only protocol-v2 checkpoint import accepts binary payloads. Check
    // authorization and the endpoint before admitting the larger body.
    bool importing = req.method=="POST" && req.path.rfind("/v2/worlds/",0)==0 &&
        req.path.size()==std::string("/v2/worlds/").size()+32+std::string("/import").size() &&
        req.path.substr(req.path.size()-7)=="/import";
    if (len > (importing ? 32u*1024u*1024u : max_body)) throw Error{413, "body too large"};
    if (headers.count("x-fortress-owner")) req.owner=headers["x-fortress-owner"];
    if (req.method == "POST") {
        if (!headers.count("content-length") || !len) bad("missing body");
    } else if (len) bad("unexpected body");
    while (raw.size() < end + 4 + len) read_more();
    if (raw.size() != end + 4 + len) bad("unexpected trailing bytes");
    // Consume bounded authenticated body before rejecting media type: Windows
    // can reset the connection on close with unread body bytes.
    if (req.method == "POST" && headers["content-type"] != (importing ? "application/octet-stream" : "application/json"))
        throw Error{415, "unexpected content type"};
    req.body = raw.substr(end + 4, len);
    return req;
}
// Restricted JSON grammar: arrays of nonnegative, canonical decimal integers.
// No arbitrary object/string parsing, floating point, recursion, or coercion.
class Parser {
    std::string_view s;
    size_t p = 0;
    void ws() { while (p < s.size() && (s[p]==' '||s[p]=='\t'||s[p]=='\n'||s[p]=='\r')) ++p; }
public:
    explicit Parser(std::string_view input) : s(input) {}
    bool eat(char c) { ws(); if (p < s.size() && s[p] == c) { ++p; return true; } return false; }
    void expect(char c) { if (!eat(c)) bad("invalid JSON array"); }
    uint32_t integer() {
        ws(); size_t start = p;
        while (p < s.size() && s[p] >= '0' && s[p] <= '9') ++p;
        if (p-start > 1 && s[start]=='0') bad("noncanonical integer");
        return number<uint32_t>(s.substr(start, p-start));
    }
    std::vector<uint32_t> array(size_t n) {
        std::vector<uint32_t> v;
        expect('[');
        for (size_t i=0;i<n;++i) { if(i) expect(','); v.push_back(integer()); }
        expect(']'); return v;
    }
    void finish() { ws(); if (p != s.size()) bad("trailing JSON"); }
};
std::vector<std::string_view> path_parts(std::string_view path) {
    std::vector<std::string_view> v;
    path.remove_prefix(1);
    while (!path.empty()) {
        size_t p=path.find('/');
        auto piece=path.substr(0,p);
        if (piece.empty()) bad("empty path segment");
        v.push_back(piece);
        if (p==std::string_view::npos) return v;
        path.remove_prefix(p+1);
    }
    bad("invalid path");
}
using World = std::unique_ptr<DFWorld, decltype(&df_destroy)>;
void native_ok(bool ok) { if (!ok) throw Error{500,"native query failed"}; }
struct Session {
    World world{nullptr, df_destroy};
    DFConfig config{};
    uint32_t profile=0, sequence=0;
    bool faulted=false;
};
DFStats stats(const Session& s) { DFStats v{}; native_ok(df_get_stats(s.world.get(), &v)==0); return v; }
std::string prefix(const Session& s) {
    return "{\"sequence\":" + std::to_string(s.sequence) + ",\"tick\":" + std::to_string(stats(s).tick)
        + ",\"faulted\":" + (s.faulted ? "true" : "false");
}
std::vector<uint64_t> revisions(const Session& s) {
    const auto& c=s.config;
    std::vector<uint64_t> v(((c.width+15)/16)*((c.height+15)/16)*((c.levels+15)/16));
    native_ok(df_chunk_revisions(s.world.get(),v.data(),static_cast<int32_t>(v.size()))==static_cast<int32_t>(v.size()));
    return v;
}
std::string state(const Session& s) {
    auto v=stats(s); auto& c=s.config;
    std::ostringstream out;
    out << prefix(s) << ",\"config\":["<<c.width<<','<<c.height<<','<<c.levels<<','<<c.dwarves<<','<<c.seed<<','<<s.profile
        <<"],\"stats\":["<<v.food<<','<<v.drink<<','<<v.stone<<','<<v.iron_ore<<','<<v.coal<<','<<v.iron_bar
        <<','<<v.pickaxe<<','<<v.raw_meat<<','<<v.meals<<','<<v.pending<<"],\"revisions\":[";
    bool comma=false;
    for (auto r:revisions(s)) { if(comma)out<<','; comma=true; out<<'"'<<r<<'"'; }
    out<<"],\"entities\":[";
    std::vector<DFDwarf> dwarves(static_cast<size_t>(c.dwarves));
    int count=df_copy_dwarves(s.world.get(),dwarves.data(),c.dwarves);
    native_ok(count>=0 && count<=c.dwarves);
    for(int i=0;i<count;++i) {
        const auto& d=dwarves[i];
        if(i)out<<',';
        out<<'['<<d.id<<','<<d.x<<','<<d.y<<','<<d.z<<','<<d.health<<','<<d.activity<<']';
    }
    out<<"]}";
    return out.str();
}
void check_sequence(Session& s, uint32_t expected) {
    if(s.faulted) throw Error{409,"session faulted"};
    if(expected!=s.sequence) throw Error{409,"stale sequence"};
    if(s.sequence==std::numeric_limits<uint32_t>::max()) throw Error{409,"sequence exhausted"};
}
using Command = std::array<int32_t,4>;
bool coord(const Session& s, uint32_t x,uint32_t y,uint32_t z) {
    return x<static_cast<uint32_t>(s.config.width) && y<static_cast<uint32_t>(s.config.height)
        && z<static_cast<uint32_t>(s.config.levels);
}
Command validated(const Session& s, const std::vector<uint32_t>& v) {
    uint32_t k=v[0],a=v[1],b=v[2],c=v[3];
    if(k==3) { if(a>2 || b<1 || b>1000 || c!=0) bad("invalid recipe"); }
    else if(k==1||k==2||k==5||k==6) { if(!coord(s,a,b,c)) bad("invalid coordinates"); }
    else bad("unsupported command");
    return {static_cast<int32_t>(k),static_cast<int32_t>(a),static_cast<int32_t>(b),static_cast<int32_t>(c)};
}
int32_t apply(Session& s,const Command& c) {
    auto* w=s.world.get();
    switch(c[0]) {
    case 1:return df_designate_mine(w,c[1],c[2],c[3]);
    case 2:return df_set_stairs(w,c[1],c[2],c[3]);
    case 3:return df_queue_production(w,c[1],c[2]);
    case 5:return df_remove_stairs(w,c[1],c[2],c[3]);
    case 6:return df_place_wall(w,c[1],c[2],c[3]);
    default: return -1;
    }
}
#include "persistent.hpp"
class Gateway {
    std::unique_ptr<PersistentGateway> persistent;
    std::map<uint32_t,Session> sessions;
    uint64_t next=1;
public:
    explicit Gateway(const std::string& path) { if(!path.empty()) persistent=std::make_unique<PersistentGateway>(path); }
    Response handle(const Request& req) {
        auto p=path_parts(req.path);
        if(p[0]=="v2") return persistent ? persistent->handle(req,p) : error(404,"persistent mode disabled");
        if(p.size()==2&&p[0]=="v1"&&p[1]=="health"&&req.method=="GET")
            return json(200,"{\"protocol\":1,\"abi\":"+std::to_string(df_abi_version())+
                ",\"feature\":"+std::to_string(df_feature_version())+"}");
        if(p.size()<2||p[0]!="v1"||p[1]!="worlds") return error(404,"unknown route");
        if(p.size()==2&&req.method=="POST") {
            Parser parser(req.body); auto v=parser.array(6); parser.finish();
            if(v[0]<4||v[0]>256||v[1]<4||v[1]>256||v[2]<3||v[2]>64||v[3]>max_workers||
                v[0]*v[1]*v[2]>max_cells||v[5]>1||(v[5]==1&&(v[0]<16||v[1]<16||v[2]<8))) bad("configuration outside gateway limits");
            if(sessions.size()>=max_sessions||next>UINT32_MAX) return error(429,"session capacity exhausted");
            Session s;
            s.config={static_cast<int32_t>(v[0]),static_cast<int32_t>(v[1]),static_cast<int32_t>(v[2]),static_cast<int32_t>(v[3]),v[4]};
            s.profile=v[5]; s.world.reset(df_create_profile(&s.config,s.profile));
            native_ok(s.world!=nullptr && df_journal_begin(s.world.get())==0);
            uint32_t id=static_cast<uint32_t>(next++);
            auto body="{\"id\":"+std::to_string(id)+",\"state\":"+state(s)+"}";
            sessions.emplace(id,std::move(s));
            return json(201,std::move(body));
        }
        if(p.size()<3) return error(404,"unknown route");
        auto id=number<uint32_t>(p[2]);
        auto it=sessions.find(id);
        if(it==sessions.end()) return error(404,"unknown session");
        auto& s=it->second;
        if(p.size()==3&&req.method=="DELETE") { sessions.erase(it); return json(200,"{\"deleted\":true}"); }
        if(p.size()==4&&p[3]=="state"&&req.method=="GET") return json(200,state(s));
        if(p.size()==4&&p[3]=="step"&&req.method=="POST") {
            Parser parser(req.body); auto v=parser.array(2); parser.finish();
            check_sequence(s,v[0]); auto before=stats(s).tick;
            if(!v[1]||v[1]>max_step||v[1]>max_tick-before) bad("step count outside gateway limits");
            ++s.sequence; // Consume before calling native, even if the prefix fails.
            int rc=df_step(s.world.get(),v[1]); if(rc) s.faulted=true;
            return json(200,prefix(s)+",\"native_status\":"+std::to_string(rc)+"}");
        }
        if(p.size()==4&&p[3]=="commands"&&req.method=="POST") {
            Parser parser(req.body); parser.expect('['); auto expected=parser.integer(); parser.expect(',');
            parser.expect('['); std::vector<Command> commands;
            if(!parser.eat(']')) {
                do { if(commands.size()>=max_batch) bad("batch too large"); commands.push_back(validated(s,parser.array(4))); }
                while(parser.eat(','));
                parser.expect(']');
            }
            parser.expect(']'); parser.finish();
            if(commands.empty()) bad("empty batch");
            check_sequence(s,expected);
            int count=df_journal_count(s.world.get()); native_ok(count>=0);
            if(static_cast<size_t>(count)+commands.size()>max_journal) return error(429,"journal capacity exhausted");
            std::array<int32_t,max_batch> results{};
            size_t executed=0; ++s.sequence;
            for(const auto& c:commands) {
                int rc=apply(s,c); results[executed++]=rc;
                // Normal semantic rejection is reported per command. An internal
                // error is not presumed atomic: stop and quarantine the session.
                if(rc!=0 && rc!=-1 && rc!=-2) { s.faulted=true; break; }
            }
            std::ostringstream out; out<<prefix(s)<<",\"executed\":"<<executed<<",\"results\":[";
            for(size_t i=0;i<executed;++i) { if(i)out<<','; out<<results[i]; }
            out<<"]}"; return json(200,out.str());
        }
        if(p.size()==4&&p[3]=="checkpoint"&&req.method=="GET") {
            uint32_t n=0; native_ok(df_save_size(s.world.get(),&n)==0 && n>0 && n<=32u*1024u*1024u);
            std::string bytes(n,'\0'); native_ok(df_save(s.world.get(),reinterpret_cast<uint8_t*>(bytes.data()),n)==0);
            return {200,std::move(bytes),"application/octet-stream"};
        }
        if(p.size()==4&&p[3]=="journal"&&req.method=="GET") {
            int n=df_journal_count(s.world.get()); native_ok(n>=0&&n<=max_journal);
            std::vector<DFCommand> cmds(static_cast<size_t>(n));
            native_ok(df_journal_copy(s.world.get(),cmds.data(),n)==n);
            std::ostringstream out; out<<prefix(s)<<",\"commands\":[";
            for(int i=0;i<n;++i) { if(i) out<<','; auto c=cmds[i]; out<<'['<<c.tick<<','<<c.kind<<','<<c.a<<','<<c.b<<','<<c.c<<']'; }
            out<<"]}"; return json(200,out.str());
        }
        if(p.size()==8&&p[3]=="chunk"&&req.method=="GET") {
            auto x=number<uint32_t>(p[4]),y=number<uint32_t>(p[5]),z=number<uint32_t>(p[6]);
            auto nx=static_cast<uint32_t>((s.config.width+15)/16),ny=static_cast<uint32_t>((s.config.height+15)/16),nz=static_cast<uint32_t>((s.config.levels+15)/16);
            if(x>=nx||y>=ny||z>=nz) bad("invalid chunk");
            auto rev=revisions(s)[(z*ny+y)*nx+x];
            bool unchanged=p[7]!="none" && number<uint64_t>(p[7])==rev;
            std::ostringstream out; out<<prefix(s)<<",\"revision\":\""<<rev<<"\",\"changed\":"<<(unchanged?"false":"true");
            if(!unchanged) {
                std::array<DFTile,4096> tiles{};
                native_ok(df_copy_chunk(s.world.get(),static_cast<int32_t>(x),static_cast<int32_t>(y),static_cast<int32_t>(z),tiles.data(),4096)==4096);
                out<<",\"tiles\":[";
                for(size_t i=0;i<tiles.size();++i) { if(i)out<<','; auto t=tiles[i];
                    out<<'['<<t.material<<','<<t.hardness<<','<<t.water<<','<<t.temperature<<','<<t.ore<<','<<t.designation<<','<<t.stairs<<']';
                }
                out<<']';
            }
            out<<'}'; return json(200,out.str());
        }
        return error(404,"unknown route");
    }
};
} // namespace
int main(int argc,char** argv) {
    try {
        if(argc!=1&&argc!=2&&argc!=4) throw std::runtime_error("usage: FortressRobloxGateway [port [--store directory]]");
        if(argc==4&&std::string_view(argv[2])!="--store") throw std::runtime_error("expected --store directory");
        uint32_t port=argc>=2 ? number<uint32_t>(argv[1]) : 8765;
        if(port<1024||port>65535) throw std::runtime_error("port must be 1024..65535");
#ifdef _WIN32
        char* raw_key=nullptr;
        size_t raw_key_len=0;
        auto env_rc=_dupenv_s(&raw_key,&raw_key_len,"FORTRESS_GATEWAY_TOKEN");
        std::unique_ptr<char,decltype(&std::free)> key(raw_key,std::free);
        if(env_rc) throw std::runtime_error("cannot read gateway token");
        std::string token=key?key.get():"";
#else
        const char* key=std::getenv("FORTRESS_GATEWAY_TOKEN");
        std::string token=key?key:"";
#endif
        if(token.size()<16||token.size()>128||std::any_of(token.begin(),token.end(),[](unsigned char c){return c<33||c>126;}))
            throw std::runtime_error("set FORTRESS_GATEWAY_TOKEN (16..128 non-space ASCII characters)");
#ifdef _WIN32
        WSADATA data{}; if(WSAStartup(MAKEWORD(2,2),&data)) throw std::runtime_error("WSAStartup failed");
        struct Cleanup { ~Cleanup(){WSACleanup();} } cleanup;
#else
        std::signal(SIGPIPE,SIG_IGN);
#endif
        Gateway gateway(argc==4?argv[3]:"");
        SocketOwner listener(socket(AF_INET,SOCK_STREAM,IPPROTO_TCP));
        if(listener.fd==invalid) throw std::runtime_error("socket failed");
        sockaddr_in addr{}; addr.sin_family=AF_INET; addr.sin_port=htons(static_cast<uint16_t>(port));
        addr.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
        if(bind(listener.fd,reinterpret_cast<sockaddr*>(&addr),sizeof(addr))!=0||listen(listener.fd,8)!=0)
            throw std::runtime_error("loopback bind/listen failed");
        std::cout<<"RBX-001 listening on 127.0.0.1:"<<port<<std::endl;
        const std::string auth="Bearer "+token;
        for(;;) {
            SocketOwner client(accept(listener.fd,nullptr,nullptr));
            if(client.fd==invalid) throw std::runtime_error("accept failed");
            // Bound the send syscall too, not just the readiness wait.
#ifdef _WIN32
            DWORD timeout=1000;
            setsockopt(client.fd,SOL_SOCKET,SO_SNDTIMEO,reinterpret_cast<const char*>(&timeout),sizeof(timeout));
#else
            timeval timeout{1,0};
            setsockopt(client.fd,SOL_SOCKET,SO_SNDTIMEO,&timeout,sizeof(timeout));
#endif
            try { send_response(client.fd,gateway.handle(read_request(client.fd,auth))); }
            catch(const Error& e) { send_response(client.fd,error(e.status,e.message)); }
            catch(const std::exception&) { send_response(client.fd,error(500,"gateway failure")); }
        }
    } catch(const Error& e) { std::cerr<<e.message<<'\n'; }
    catch(const std::exception& e) { std::cerr<<e.what()<<'\n'; }
    return 1;
}
