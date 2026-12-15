#pragma once
// A resync save is served to the game from memory: PHYSFS_mountMemory mounts a
// stored (uncompressed) ZIP in front of the world's save folder, so exists,
// stat, enumerate and openRead all see the host's bytes under the world's own
// save name while nothing is written into the player's save folder.
#include <array>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace mt2fw::mt2::resync_archive {
struct Entry {std::string name;std::string_view bytes;};

inline uint32_t crc32(const uint8_t* data,size_t size){
    static const auto table=[]{
        std::array<uint32_t,256> t{};
        for(uint32_t i=0;i<256;++i){uint32_t c=i;for(int k=0;k<8;++k)c=(c&1)?0xEDB88320u^(c>>1):c>>1;t[i]=c;}
        return t;
    }();
    uint32_t c=0xFFFFFFFFu;
    for(size_t i=0;i<size;++i)c=table[(c^data[i])&0xFF]^(c>>8);
    return c^0xFFFFFFFFu;
}

// Save names are one path element: the game writes "<stem>.vrz" and
// "<stem>.meta.vrz" directly inside the world folder.
inline bool entry_name(const std::string& name){
    if(name.empty()||name.size()>255||name=="."||name=="..")return false;
    for(const unsigned char c:name)if(c<0x20||c>=0x7f||c=='/'||c=='\\'||c==':'||c=='"')return false;
    return true;
}

inline std::vector<uint8_t> stored_zip(const std::vector<Entry>& entries){
    if(entries.empty()||entries.size()>8)throw std::runtime_error("Resync archive needs one to eight entries");
    std::vector<uint8_t> out,central;
    auto put16=[](std::vector<uint8_t>& v,uint32_t x){v.push_back(uint8_t(x));v.push_back(uint8_t(x>>8));};
    auto put32=[&](std::vector<uint8_t>& v,uint32_t x){put16(v,x&0xFFFF);put16(v,x>>16);};
    for(const auto& entry:entries){
        if(!entry_name(entry.name))throw std::runtime_error("Resync archive entry name invalid");
        for(const auto& other:entries)if(&other!=&entry&&other.name==entry.name)throw std::runtime_error("Resync archive entry name repeated");
        const auto size=entry.bytes.size();
        if(size>0x7FFFFFFFull||out.size()+size+entry.name.size()+30>0x7FFFFFFFull)throw std::runtime_error("Resync archive exceeds ZIP32 limits");
        const auto crc=crc32(reinterpret_cast<const uint8_t*>(entry.bytes.data()),size);const auto offset=uint32_t(out.size());
        // Local header: version 1.0, no flags, method 0 (stored), DOS time 0.
        put32(out,0x04034b50);put16(out,10);put16(out,0);put16(out,0);put16(out,0);put16(out,0x21);
        put32(out,crc);put32(out,uint32_t(size));put32(out,uint32_t(size));put16(out,uint32_t(entry.name.size()));put16(out,0);
        out.insert(out.end(),entry.name.begin(),entry.name.end());
        out.insert(out.end(),entry.bytes.begin(),entry.bytes.end());
        put32(central,0x02014b50);put16(central,10);put16(central,10);put16(central,0);put16(central,0);put16(central,0);put16(central,0x21);
        put32(central,crc);put32(central,uint32_t(size));put32(central,uint32_t(size));put16(central,uint32_t(entry.name.size()));
        put16(central,0);put16(central,0);put16(central,0);put16(central,0);put32(central,0);put32(central,offset);
        central.insert(central.end(),entry.name.begin(),entry.name.end());
    }
    const auto central_offset=uint32_t(out.size());
    out.insert(out.end(),central.begin(),central.end());
    put32(out,0x06054b50);put16(out,0);put16(out,0);put16(out,uint32_t(entries.size()));put16(out,uint32_t(entries.size()));
    put32(out,uint32_t(central.size()));put32(out,central_offset);put16(out,0);
    return out;
}
}
