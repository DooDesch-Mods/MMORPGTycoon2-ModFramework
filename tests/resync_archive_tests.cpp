#include "resync_archive.h"
#include <cassert>
#include <cstring>
#include <iostream>
using namespace mt2fw::mt2::resync_archive;

static uint32_t u16(const std::vector<uint8_t>& v,size_t at){return uint32_t(v.at(at))|uint32_t(v.at(at+1))<<8;}
static uint32_t u32(const std::vector<uint8_t>& v,size_t at){return u16(v,at)|u16(v,at+2)<<16;}
static bool rejects(const std::vector<Entry>& entries){try{stored_zip(entries);}catch(const std::exception&){return true;}return false;}
static uint32_t crc(const std::string& s){return crc32(reinterpret_cast<const uint8_t*>(s.data()),s.size());}

int main(){
    assert(crc("123456789")==0xCBF43926u);
    assert(crc32(nullptr,0)==0);

    const std::string save("\x01\x02\x03\x00\x05",5),meta("\x09\x08\x07",3);
    const auto zip=stored_zip({{"autosave.vrz",save},{"autosave.meta.vrz",meta}});
    // End of central directory sits in the last 22 bytes; both entries listed.
    const auto eocd=zip.size()-22;
    assert(u32(zip,eocd)==0x06054b50&&u16(zip,eocd+8)==2&&u16(zip,eocd+10)==2);
    const auto central=u32(zip,eocd+16),central_size=u32(zip,eocd+12);
    assert(central+central_size==eocd);
    size_t at=central;
    for(const auto& [name,bytes]:std::vector<std::pair<std::string,std::string>>{{"autosave.vrz",save},{"autosave.meta.vrz",meta}}){
        assert(u32(zip,at)==0x02014b50&&u16(zip,at+10)==0);
        const auto sum=u32(zip,at+16),size=u32(zip,at+20),name_size=u16(zip,at+28),local=u32(zip,at+42);
        assert(sum==crc(bytes)&&size==bytes.size()&&u32(zip,at+24)==size);
        assert(std::string(zip.begin()+at+46,zip.begin()+at+46+name_size)==name);
        // The local header repeats name and sizes, and the stored bytes follow it unchanged.
        assert(u32(zip,local)==0x04034b50&&u32(zip,local+14)==sum&&u16(zip,local+26)==name_size);
        const auto data=local+30+name_size;
        assert(std::memcmp(zip.data()+data,bytes.data(),bytes.size())==0);
        at+=46+name_size;
    }
    assert(at==eocd);

    const auto blank=stored_zip({{"x.vrz",std::string_view{}}});
    assert(u32(blank,blank.size()-22)==0x06054b50);

    const auto dated=write_zip({{"folder/new.def",save},{"folder/other.def",meta}},0x5D98,0x8000);
    assert(u32(dated,10)==0x5D988000u&&u16(dated,6)==0x800&&u16(dated,dated.size()-12)==2);

    assert(rejects({}));
    assert(rejects({{"",save}}));
    assert(rejects({{"..",save}}));
    assert(rejects({{"a/b.vrz",save}}));
    assert(rejects({{"a\\b.vrz",save}}));
    assert(rejects({{"a\"b.vrz",save}}));
    assert(rejects({{"x.vrz",save},{"x.vrz",meta}}));
    assert(entry_name("MP Test autosave.vrz"));

    std::cout<<"resync archive: PASS\n";
}
