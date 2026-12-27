#pragma once
#include <cstdint>
#include <vector>
namespace fortress::coordinator {
// Only ordinary v11 economy payloads; no structural or thermal wrappers.
inline bool material_envelope(const std::vector<std::uint8_t>& b,bool extended=true) noexcept {
    auto word=[&](std::size_t p){return std::uint32_t(b[p])|(std::uint32_t(b[p+1])<<8)|(std::uint32_t(b[p+2])<<16)|(std::uint32_t(b[p+3])<<24);};
    constexpr std::uint32_t magic=0x46534644;
    if(b.size()<84||word(0)!=magic)return false;
    if(word(4)==11)return true;
    if(!extended)return false;
    if(word(4)==12)return b.size()>=104&&word(8)==1&&word(12)==b.size()-20&&word(16)==magic&&word(20)==11;
    auto v=word(4);
    if(v<14||v>16||b.size()<132||word(8)>1)return false;
    auto mode=word(36),count=word(40);
    if((v==16?mode!=2:mode!=1)||count>4096)return false;
    std::size_t offset=44+8*std::size_t(count);
    return offset+84+4<=b.size()&&word(12)==b.size()-offset-4&&word(offset)==magic&&word(offset+4)==11;
}
}
