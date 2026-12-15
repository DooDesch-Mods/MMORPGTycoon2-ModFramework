#pragma once
#include <cstdint>
#include <set>
#include <string>
#include <vector>

namespace mt2fw::game::dungeon_shard {
// A non-root Shard belongs to a dungeon: type 1 is the dungeon's template Shard, type 2 one of its instances.
// The portable identity is the full UID of the dungeon's exterior Building in the root world, the Shard type and,
// for an instance, its index in the dungeon's instance list. Pointers are local evidence for re-verification only.
struct Scene {
    uint64_t exterior_uid=0;
    int32_t type=0,instance=-1;
    uintptr_t shard=0,region=0,dungeon=0,exterior=0;
    bool operator==(const Scene&)const=default;
};
inline bool fail(std::string& e,const std::string& cause){e=cause;return false;}
// `at(object,offset,value,error)` reads one native field.
template<class Read>
bool read(Read& at,uintptr_t image,uintptr_t root,uintptr_t shard,Scene& out,std::string& e){
    out={};
    const auto addresspoint=[&](uintptr_t object,uintptr_t rva,const char* what){uintptr_t ap=0;
        if(!object)return fail(e,std::string("Dungeon Shard ")+what+" is absent");
        if(!at(object,0,ap,e))return false;
        return ap==image+rva||fail(e,std::string("Dungeon Shard ")+what+" addresspoint differs");};
    int32_t type=-1;
    if(!addresspoint(shard,0x17510c0,"Shard")||!at(shard,0x48,type,e))return false;
    if(shard==root||(type!=1&&type!=2))return fail(e,"Dungeon Shard type differs type="+std::to_string(type));
    Scene result;result.type=type;result.shard=shard;
    uintptr_t instance=0,reverse=0;
    if(type==1){if(!at(shard,0x18,result.dungeon,e))return false;}
    else{
        if(!at(shard,0x20,instance,e)||!addresspoint(instance,0x171f7f0,"Instance"))return false;
        if(!at(instance,0x38,reverse,e)||reverse!=shard||!at(instance,0x30,result.dungeon,e)||!at(instance,0x40,result.region,e)||
           !at(instance,0x18,result.instance,e)||result.instance<0)
            return fail(e,e.empty()?"Dungeon Shard Instance reciprocal Shard, owner or index differs":e);
    }
    if(!addresspoint(result.dungeon,0x16c6900,"Dungeon"))return false;
    uintptr_t template_shard=0,template_region=0;int32_t template_type=-1;
    if(!at(result.dungeon,0x48,template_shard,e)||!at(result.dungeon,0x50,template_region,e)||
       !addresspoint(template_shard,0x17510c0,"template Shard")||!at(template_shard,0x48,template_type,e)||template_type!=1||
       !at(template_shard,0x18,reverse,e)||reverse!=result.dungeon)
        return fail(e,e.empty()?"Dungeon Shard template reciprocal owner differs":e);
    if(type==1){
        if(template_shard!=shard)return fail(e,"Dungeon Shard is not its Dungeon's template Shard");
        result.region=template_region;
    }else{
        uintptr_t data=0;int32_t count=-1,capacity=-1;
        if(!at(result.dungeon,0x4c0,data,e)||!at(result.dungeon,0x4c8,count,e)||!at(result.dungeon,0x4cc,capacity,e))return false;
        if(!data||count<1||count>1000000||capacity<count||size_t(count)>(UINTPTR_MAX-data)/8)
            return fail(e,"Dungeon Shard Instance list bounds differ");
        std::set<uintptr_t> members;std::set<int32_t> indices;unsigned matches=0;
        for(int32_t i=0;i<count;++i){
            uintptr_t member=0,owner=0;int32_t index=-1;
            if(!at(data,size_t(i)*8,member,e)||!addresspoint(member,0x171f7f0,"Instance list member")||!at(member,0x30,owner,e)||!at(member,0x18,index,e))return false;
            if(owner!=result.dungeon||index<0||!members.insert(member).second||!indices.insert(index).second)
                return fail(e,"Dungeon Shard Instance list member is foreign or duplicated");
            if(member==instance)++matches;
        }
        if(matches!=1)return fail(e,"Dungeon Shard Instance is absent from its Dungeon's Instance list");
    }
    if(!addresspoint(result.region,0x178dcd0,"Region")||!at(result.region,0x70,reverse,e)||reverse!=shard)
        return fail(e,e.empty()?"Dungeon Shard Region reciprocal Shard differs":e);
    if(!at(result.dungeon,0x6f8,result.exterior,e)||!addresspoint(result.exterior,0x16df760,"exterior Building")||
       !at(result.exterior,0x18,result.exterior_uid,e))return false;
    if(!result.exterior_uid||!at(result.exterior,0xa38,reverse,e)||reverse!=result.dungeon||!at(result.exterior,0x170,reverse,e)||reverse!=root)
        return fail(e,e.empty()?"Dungeon Shard exterior Building UID, owner or root Shard differs":e);
    out=result;return true;
}
}
