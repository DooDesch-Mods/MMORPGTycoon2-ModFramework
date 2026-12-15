#pragma once
#include <array>
#include <cmath>
#include <cstdint>
#include <string>
namespace mt2fw::game::subscriber_motion {
// Portable pose fields, not native transform cache or object addresses.
struct Pose {
    int32_t region=-1;
    std::array<float,4> orientation{};
    std::array<float,3> position{},scale{};
    // Shard of the pose: 0 the root world; 1 a dungeon template or 2 a dungeon instance, named by the full UID of
    // the dungeon's exterior Building and, for an instance, its index.
    int32_t scene_type=0,instance=-1;
    uint64_t exterior_uid=0;
    bool operator==(const Pose&)const=default;
};
inline bool valid(const Pose& pose,std::string& error){
    auto fail=[&](const char* cause){error=cause;return false;};
    // A root-world Region is named by its saved ID; a dungeon Region by its Shard's dungeon identity.
    if(pose.scene_type==0&&pose.region<0)return fail("Subscriber motion saved Region ID invalid");
    if(pose.scene_type!=0&&(!pose.exterior_uid||(pose.scene_type==2)!=(pose.instance>=0)))return fail("Subscriber motion dungeon identity invalid");
    for(auto value:pose.orientation)if(!std::isfinite(value))return fail("Subscriber motion quaternion not finite");
    for(auto value:pose.position)if(!std::isfinite(value))return fail("Subscriber motion position not finite");
    for(auto value:pose.scale)if(!std::isfinite(value)||value<=0)return fail("Subscriber motion scale invalid");
    // Native vsQuaternion::NormaliseIfNeeded and Slerp retain this float norm range.
    const auto& q=pose.orientation;
    const float xz=q[0]*q[0]+q[2]*q[2],yw=q[1]*q[1]+q[3]*q[3];
    const float norm=yw+xz;
    if(norm<0.99f||norm>1.01f)return fail("Subscriber motion quaternion is not normalized");
    error.clear();return true;
}
}
