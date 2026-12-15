// Passive Subscriber motion for Toons in the fx_root world, a fx_dungeon template and a fx_dungeon fx_instance, over fake native memory.
#include "sdk/subscriber_passive_motion.h"
#include <cstring>
#include <iostream>
#include <map>
#include <stdexcept>

namespace passive=mt2fw::game::subscriber_passive;
constexpr uintptr_t image=0x140000000;
constexpr uintptr_t fx_map=0x10000000,fx_root=fx_map+0x1c0,fx_root_region=0x11000000,fx_root_manager=0x12000000;
constexpr uintptr_t fx_dungeon=0x20000000,fx_template_shard=0x21000000,fx_template_region=0x22000000,fx_template_manager=0x23000000;
constexpr uintptr_t fx_instance=0x24000000,fx_other_instance=0x25000000,fx_instance_shard=0x26000000,fx_instance_region=0x27000000,fx_instance_manager=0x28000000;
constexpr uintptr_t fx_instance_list=0x29000000,fx_exterior=0x2a000000,fx_toon_list=0x2b000000;
constexpr uint64_t fx_exterior_uid=0x123456789abcdefull;

struct Memory {
    std::map<uintptr_t,unsigned char> bytes;
    template<class T>void put(uintptr_t at,T value){unsigned char raw[sizeof(T)];std::memcpy(raw,&value,sizeof(T));for(size_t i=0;i<sizeof(T);++i)bytes[at+i]=raw[i];}
    bool copy(uintptr_t at,void* out,size_t size,std::string& e){auto* target=static_cast<unsigned char*>(out);
        for(size_t i=0;i<size;++i){const auto found=bytes.find(at+i);if(found==bytes.end()){e="fake memory unreadable";return false;}target[i]=found->second;}return true;}
} memory;
auto at=[](uintptr_t object,size_t offset,auto& value,std::string& e){return memory.copy(object+offset,&value,sizeof(value),e);};

unsigned checks=0;
void check(bool value,const std::string& what){++checks;if(!value)throw std::runtime_error("check failed: "+what);}

void shard(uintptr_t s,int32_t type){memory.put(s,image+0x17510c0);memory.put(s+0x48,type);}
void region(uintptr_t r,uintptr_t s,int32_t id,uintptr_t manager,uintptr_t toons){
    memory.put(r,image+0x178dcd0);memory.put(r+0x70,s);memory.put(r+0x834,id);memory.put(r+0x9c0,manager);
    memory.put(manager,image+0x17041d0);memory.put(manager+0xc8,uint8_t(0));memory.put(manager+0x28,toons);memory.put(manager+0x30,int32_t(0));memory.put(manager+0x34,int32_t(4));
}
uintptr_t toon_in(uintptr_t s,uintptr_t r,uintptr_t manager,int slot){
    const uintptr_t subscriber=0x30000000+uintptr_t(slot)*0x10000,toon=0x31000000+uintptr_t(slot)*0x10000,render=0x32000000+uintptr_t(slot)*0x10000;
    memory.put(subscriber+0x80,toon);
    memory.put(toon,image+0x174b230);memory.put(toon+0x940,subscriber);memory.put(toon+0x825,uint8_t(1));
    memory.put(toon+0x170,s);memory.put(toon+0x178,r);memory.put(toon+0x9a8,r);memory.put(toon+0x30,render);memory.put(render+0x38,image+0x3ecdb0);
    const float orientation[4]{0,0,0,1},position[3]{1.5f,2,-3},scale[3]{1,1,1};
    for(int i=0;i<4;++i)memory.put(toon+0x100+i*4,orientation[i]);
    for(int i=0;i<3;++i){memory.put(toon+0x110+i*4,position[i]);memory.put(toon+0x11c+i*4,scale[i]);}
    uintptr_t list=0;std::string e;at(manager,0x28,list,e);int32_t count=0;at(manager,0x30,count,e);
    memory.put(list+size_t(count)*8,toon);memory.put(manager+0x30,count+1);
    return subscriber;
}
void world(){
    memory.bytes.clear();
    memory.put(fx_map,image+0x1748c00);shard(fx_root,0);region(fx_root_region,fx_root,7,fx_root_manager,fx_toon_list);
    shard(fx_template_shard,1);memory.put(fx_template_shard+0x18,fx_dungeon);region(fx_template_region,fx_template_shard,0,fx_template_manager,fx_toon_list+0x100);
    memory.put(fx_dungeon,image+0x16c6900);memory.put(fx_dungeon+0x48,fx_template_shard);memory.put(fx_dungeon+0x50,fx_template_region);
    memory.put(fx_dungeon+0x4c0,fx_instance_list);memory.put(fx_dungeon+0x4c8,int32_t(2));memory.put(fx_dungeon+0x4cc,int32_t(2));
    memory.put(fx_instance_list,fx_other_instance);memory.put(fx_instance_list+8,fx_instance);
    memory.put(fx_other_instance,image+0x171f7f0);memory.put(fx_other_instance+0x30,fx_dungeon);memory.put(fx_other_instance+0x18,int32_t(0));
    memory.put(fx_instance,image+0x171f7f0);memory.put(fx_instance+0x30,fx_dungeon);memory.put(fx_instance+0x18,int32_t(1));
    memory.put(fx_instance+0x38,fx_instance_shard);memory.put(fx_instance+0x40,fx_instance_region);
    shard(fx_instance_shard,2);memory.put(fx_instance_shard+0x20,fx_instance);region(fx_instance_region,fx_instance_shard,0,fx_instance_manager,fx_toon_list+0x200);
    memory.put(fx_dungeon+0x6f8,fx_exterior);memory.put(fx_exterior,image+0x16df760);memory.put(fx_exterior+0x18,fx_exterior_uid);
    memory.put(fx_exterior+0xa38,fx_dungeon);memory.put(fx_exterior+0x170,fx_root);
}
bool sample(uintptr_t subscriber,std::optional<passive::Motion>& pose,std::string& e,passive::MotionOwner* owner=nullptr){
    auto world_reader=[](passive::MotionOwner& o,std::string&){o.map=fx_map;o.root=fx_root;return true;};
    auto region_reader=[](const passive::MotionOwner&,int32_t id,uintptr_t expected,uintptr_t& selected,std::string& error){
        selected=id==7?fx_root_region:0;if(selected!=expected){error="Subscriber current saved Region ID differs";return false;}return true;};
    auto member=[](passive::MotionOwner& o,std::string& error){std::vector<uintptr_t> toons;
        if(!passive::motion_manager(memory,at,image,o.region,o.manager,toons,error))return false;
        if(std::count(toons.begin(),toons.end(),o.toon)!=1){error="Subscriber motion Toon absent from registered Region manager";return false;}return true;};
    return passive::motion(memory,at,image,subscriber,world_reader,region_reader,member,pose,e,owner);
}
void root_toon_keeps_saved_region(){
    world();const auto subscriber=toon_in(fx_root,fx_root_region,fx_root_manager,0);
    std::optional<passive::Motion> pose;std::string e;
    check(sample(subscriber,pose,e)&&pose,"root Toon samples: "+e);
    check(pose->scene_type==0&&pose->region==7&&pose->exterior_uid==0&&pose->instance==-1,"root Toon pose names the saved Region");
}
void instance_toon_names_its_dungeon(){
    world();const auto subscriber=toon_in(fx_instance_shard,fx_instance_region,fx_instance_manager,1);
    std::optional<passive::Motion> pose;std::string e;passive::MotionOwner owner;
    check(sample(subscriber,pose,e,&owner)&&pose,"instance Toon samples: "+e);
    check(pose->scene_type==2&&pose->instance==1&&pose->exterior_uid==fx_exterior_uid,"instance Toon pose names exterior UID and instance index");
    check(pose->position[0]==1.5f&&pose->orientation[3]==1,"instance Toon pose bits");
    check(owner.scene.shard==fx_instance_shard&&owner.scene.region==fx_instance_region,"owner keeps the Shard evidence");
}
void template_toon_names_its_dungeon(){
    world();const auto subscriber=toon_in(fx_template_shard,fx_template_region,fx_template_manager,2);
    std::optional<passive::Motion> pose;std::string e;
    check(sample(subscriber,pose,e)&&pose,"template Toon samples: "+e);
    check(pose->scene_type==1&&pose->instance==-1&&pose->exterior_uid==fx_exterior_uid,"template Toon pose names exterior UID");
}
void rejects(const std::string& part,void(*damage)()){
    world();const auto subscriber=toon_in(fx_instance_shard,fx_instance_region,fx_instance_manager,3);damage();
    std::optional<passive::Motion> pose;std::string e;
    check(!sample(subscriber,pose,e)&&!pose&&e.find(part)!=std::string::npos,"rejects with '"+part+"', got '"+e+"'");
}
int main(){
    try{
        root_toon_keeps_saved_region();
        instance_toon_names_its_dungeon();
        template_toon_names_its_dungeon();
        rejects("Instance reciprocal Shard",[]{memory.put(fx_instance+0x38,fx_template_shard);});
        rejects("absent from its Dungeon's Instance list",[]{memory.put(fx_instance_list+8,fx_other_instance);memory.put(fx_dungeon+0x4c8,int32_t(1));});
        rejects("Instance list member is foreign or duplicated",[]{memory.put(fx_other_instance+0x18,int32_t(1));});
        rejects("exterior Building UID, owner or root Shard differs",[]{memory.put(fx_exterior+0xa38,uintptr_t(0));});
        rejects("dungeon Toon Region is not its Shard's Region",[]{memory.put(fx_instance+0x40,fx_template_region);memory.put(fx_template_region+0x70,fx_instance_shard);});
        rejects("template reciprocal owner differs",[]{memory.put(fx_template_shard+0x18,uintptr_t(0));});
    }catch(const std::exception& error){std::cerr<<"FAIL "<<error.what()<<"\n";return 1;}
    std::cout<<checks<<" Subscriber dungeon motion checks passed\n";
    return 0;
}
