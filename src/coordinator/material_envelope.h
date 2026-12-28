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
inline bool basalt_material_envelope(const std::vector<std::uint8_t>& b) noexcept {
    return b.size()>=224 && b[0]==0x44 && b[1]==0x46 && b[2]==0x53 && b[3]==0x46 && ((b[4]>=118&&b[4]<=123)||(b[4]>=177&&b[4]<=182)) && !b[5]&&!b[6]&&!b[7];
}
inline bool basalt_provenance_envelope(const std::vector<std::uint8_t>& b) noexcept {return basalt_material_envelope(b)&&((b[4]>=120&&b[4]<=123)||(b[4]>=179&&b[4]<=182));}
inline bool coupled_material_envelope(const std::vector<std::uint8_t>& b) noexcept {
    return basalt_material_envelope(b)||(b.size()>=224 && b[0]==0x44 && b[1]==0x46 && b[2]==0x53 && b[3]==0x46 && b[4]==117 && !b[5] && !b[6] && !b[7]);
}
inline bool material_envelope(const std::vector<std::uint8_t>& b,bool extended=true) noexcept {return material_envelope_bytes(b.data(),b.size(),extended);}
}
