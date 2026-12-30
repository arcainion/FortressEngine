#pragma once
#include <cstdint>
#include <vector>
namespace fortress::coordinator {
// Ordinary v11 economy payloads, optionally hydrology and populated thermal.
// Structural, coupled item heat and later telemetry wrappers remain excluded.
inline bool material_envelope_bytes(const std::uint8_t* b,std::size_t size,bool extended=true,bool thermal=true) noexcept {
    auto word=[&](std::size_t p){return std::uint32_t(b[p])|(std::uint32_t(b[p+1])<<8)|(std::uint32_t(b[p+2])<<16)|(std::uint32_t(b[p+3])<<24);};
    constexpr std::uint32_t magic=0x46534644;
    if(size<84||word(0)!=magic)return false;
    if(word(4)==11)return true;
    if(!extended)return false;
    if(word(4)==12)return size>=104&&word(8)==1&&word(12)==size-20&&word(16)==magic&&word(20)==11;
    auto v=word(4);
    if(thermal&&v>=21&&v<=23){
        // Thermal header 72 bytes, two u32 rows per cell, then v16 world and CRC.
        if(size<76)return false;
        auto count=word(16);if(!count||count>4194304||count>(size-76)/8)return false;
        std::size_t offset=72+8*std::size_t(count),inner=size-offset-4;
        return inner>=132&&word(8)==inner&&word(offset)==magic&&word(offset+4)==16&&
            material_envelope_bytes(b+offset,inner,true,false);
    }
    if(v<14||v>16||size<132||word(8)>1)return false;
    auto mode=word(36),count=word(40);
    if((v==16?mode!=2:mode!=1)||count>4096)return false;
    std::size_t offset=44+8*std::size_t(count);
    return offset+84+4<=size&&word(12)==size-offset-4&&word(offset)==magic&&word(offset+4)==11;
}
// Exact coupled structural profile; canonical native load validates the complete payload.
inline constexpr std::uint32_t coupled_enthalpy_max=125000;
// Gravity-delivery bridge profile 142 wraps exactly one coupled image.
// Its native loader checks the project/kit/shaft metadata and checksums.
inline unsigned coupled_profile_version(const std::vector<std::uint8_t>& b) noexcept {
    auto word=[&](std::size_t p){return std::uint32_t(b[p])|(std::uint32_t(b[p+1])<<8)|(std::uint32_t(b[p+2])<<16)|(std::uint32_t(b[p+3])<<24);};
    if(b.size()<224||word(0)!=0x46534644)return 0;
    auto v=word(4);
    if(v!=142)return v;
    auto inner=std::size_t(word(8));
    if(inner<224||inner>b.size()-20)return 0;
    auto offset=b.size()-inner-4;
    // v142 metadata has variable bridge and clearance counts; only the
    // exact basalt-provenance dialect is certified, not arbitrary wrappers.
    if(word(offset)!=0x46534644)return 0;
    auto nested=word(offset+4);
    return nested==120||nested==179?nested:0;
}
inline bool bridge_custody_envelope(const std::vector<std::uint8_t>& b) noexcept{
    return b.size()>=224&&b[4]==142&&!b[5]&&!b[6]&&!b[7]&&coupled_profile_version(b)!=0;
}
inline bool basalt_material_envelope(const std::vector<std::uint8_t>& b) noexcept {
    auto v=coupled_profile_version(b);return (v>=118&&v<=123)||(v>=177&&v<=182);
}
inline bool basalt_provenance_envelope(const std::vector<std::uint8_t>& b) noexcept {auto v=coupled_profile_version(b);return (v>=120&&v<=123)||(v>=179&&v<=182);}
inline bool coupled_material_envelope(const std::vector<std::uint8_t>& b) noexcept {
    return basalt_material_envelope(b)||coupled_profile_version(b)==117;
}
inline bool material_envelope(const std::vector<std::uint8_t>& b,bool extended=true) noexcept {return material_envelope_bytes(b.data(),b.size(),extended);}
}
