#include "native_path_order.h"
#include <algorithm>
#include <iostream>
#include <map>
#include <memory>
#include <random>
#include <stdexcept>
#include <vector>

namespace order=mt2fw::mt2::path_order;
namespace {
int checks=0;
void need(bool value,const char* cause){++checks;if(!value)throw std::runtime_error(cause);}
// Identity keys by object address, as the native Identity reads them from the objects.
struct Identity {
    std::map<uintptr_t,int32_t> regions;std::map<uintptr_t,uint64_t> paths;int collisions=0;
    order::Key region(uintptr_t object){return {false,uint64_t(uint32_t(regions.at(object)))};}
    order::Key path(uintptr_t object){return object?order::Key{false,paths.at(object)}:order::Key{false,0};}
    void same_key(uintptr_t,uintptr_t){++collisions;}
};
// Unbalanced binary search tree on the libstdc++ header layout; balance does not change order.
struct Native {
    std::vector<std::unique_ptr<unsigned char[]>> nodes;size_t released=0,destroyed=0;
    order::Node* allocate(){nodes.push_back(std::make_unique<unsigned char[]>(0x50));return new(nodes.back().get()) order::Node{};}
    static order::Node* minimum(order::Node* node){while(node->left)node=node->left;return node;}
    static order::Node* maximum(order::Node* node){while(node->right)node=node->right;return node;}
    void insert_and_rebalance(bool left,order::Node* node,order::Node* parent,order::Node& header){
        node->parent=parent;node->left=node->right=nullptr;
        if(parent==&header){header.parent=node;header.left=header.right=node;return;}
        (left?parent->left:parent->right)=node;
        if(left&&parent==header.left)header.left=node;
        if(!left&&parent==header.right)header.right=node;
    }
    order::Node* increment(order::Node* node){
        if(node->right)return minimum(node->right);
        auto* parent=node->parent;while(node==parent->right){node=parent;parent=parent->parent;}
        return node->right!=parent?parent:node;
    }
    order::Node* decrement(order::Node* node){
        if(node->left)return maximum(node->left);
        auto* parent=node->parent;while(node==parent->left){node=parent;parent=parent->parent;}
        return parent;
    }
    void replace(order::Node* old,order::Node* now,order::Node& header){
        if(old->parent==&header)header.parent=now;
        else if(old->parent->left==old)old->parent->left=now;else old->parent->right=now;
        if(now)now->parent=old->parent;
    }
    order::Node* rebalance_for_erase(order::Node* node,order::Node& header){
        if(node->left&&node->right){
            auto* next=minimum(node->right);
            if(next->parent!=node){replace(next,next->right,header);next->right=node->right;next->right->parent=next;}
            replace(node,next,header);next->left=node->left;next->left->parent=next;
        }else replace(node,node->left?node->left:node->right,header);
        header.left=header.parent?minimum(header.parent):&header;header.right=header.parent?maximum(header.parent):&header;
        return node;
    }
    void release(order::Node*){++released;}
    void destroy(order::Node*){++destroyed;}
};
void reset(order::Tree& tree){tree.header.left=tree.header.right=&tree.header;}
std::vector<int32_t> walk(order::Tree& tree,Native& native,Identity& identity){
    std::vector<int32_t> out;
    for(auto* node=tree.header.left;node!=&tree.header;node=native.increment(node))out.push_back(identity.regions.at(order::value(node).region));
    return out;
}
// Inserts the same logical entries with region objects at the given addresses.
std::vector<int32_t> build(const std::vector<uintptr_t>& addresses,const std::vector<int32_t>& costs,uint32_t shuffle){
    Identity identity;Native native;order::Tree tree;reset(tree);std::vector<order::Entry> entries;
    for(size_t i=0;i<addresses.size();++i){identity.regions[addresses[i]]=int32_t(i);entries.push_back({addresses[i],0,0,{},costs[i],0,0});}
    std::shuffle(entries.begin(),entries.end(),std::mt19937(shuffle));
    for(const auto& entry:entries)need(order::insert_unique(tree,entry,identity,native),"a distinct entry was not inserted");
    need(tree.count==addresses.size(),"tree count differs from inserted entries");
    need(!order::insert_unique(tree,entries.front(),identity,native),"an equal entry was inserted twice");
    return walk(tree,native,identity);
}
}

int main()try{
    // Equal costs: heap addresses in reverse order must not change the order.
    const std::vector<int32_t> costs{5,3,5,5,3,9,5};
    std::vector<uintptr_t> rising,falling;
    for(uintptr_t i=0;i<costs.size();++i){rising.push_back(0x1000+i*0x100);falling.push_back(0x9000-i*0x100);}
    const auto expected=build(rising,costs,1);
    need(expected==std::vector<int32_t>({1,4,0,2,3,6,5}),"ties are not ordered by cost then Region ID");
    for(uint32_t seed=2;seed<12;++seed){
        need(build(rising,costs,seed)==expected,"insert order changed the open-set order");
        need(build(falling,costs,seed)==expected,"heap addresses changed the open-set order");
    }
    // Path UID orders entries of one Region; the counters keep the game's rule.
    Identity identity;identity.regions[0x100]=7;identity.paths[0x200]=30;identity.paths[0x300]=20;
    const order::Entry a{0x100,0x200,0,{},4,0,0},b{0x100,0x300,0,{},4,0,0},start{0x100,0,0,{},4,0,0};
    need(order::less(b,a,identity)&&!order::less(a,b,identity),"Path UID does not order one Region");
    need(order::less(start,b,identity),"an entry without Path does not lead its Region");
    order::Entry counted=a;counted.second=1;
    need(!order::less(counted,b,identity),"a larger second counter must not order first");
    identity.regions[0x400]=7;const order::Entry twin{0x400,0,0,{},4,0,0};
    order::less(start,twin,identity);
    need(identity.collisions==1,"a shared Region ID was not reported");
    // Erase removes exactly the equal entry; lower_bound finds it.
    Identity ids;Native native;order::Tree tree;reset(tree);std::vector<order::Entry> entries;
    for(int32_t i=0;i<40;++i){ids.regions[0x5000+uintptr_t(i)*0x40]=40-i;entries.push_back({0x5000+uintptr_t(i)*0x40,0,0,{},i%4,0,0});}
    for(const auto& entry:entries)order::insert_unique(tree,entry,ids,native);
    for(size_t i=0;i<entries.size();i+=3){
        auto* found=order::lower_bound(tree,entries[i],ids);
        need(found!=&tree.header&&order::value(found).region==entries[i].region,"lower_bound missed a present entry");
        need(order::erase(tree,entries[i],ids,native)==1,"erase did not remove one equal entry");
        found=order::lower_bound(tree,entries[i],ids);
        need(found==&tree.header||order::value(found).region!=entries[i].region,"an erased entry is still found");
    }
    need(tree.count==entries.size()-14&&native.released==14,"erase count or release count differs");
    need(walk(tree,native,ids).size()==tree.count,"walk after erase lost entries");
    for(auto* node=tree.header.left;native.increment(node)!=&tree.header;node=native.increment(node))
        need(order::less(order::value(node),order::value(native.increment(node)),ids),"tree after erase is out of order");
    // Erasing the only remaining range clears the tree through the subtree release.
    order::Tree single;reset(single);Native one;order::insert_unique(single,entries[1],ids,one);
    need(order::erase(single,entries[1],ids,one)==1&&one.destroyed==1&&single.count==0&&single.header.left==&single.header,"clearing erase left the header inconsistent");
    std::cout<<"path order: "<<checks<<" checks passed\n";
    return 0;
}catch(const std::exception& error){std::cerr<<"path order test failed: "<<error.what()<<'\n';return 1;}
