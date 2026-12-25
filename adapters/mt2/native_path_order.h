#pragma once
#include <cstddef>
#include <cstdint>
#include <utility>

// The native region path search (MMO_PathManager) keeps its open set in a
// std::set ordered by cost, two counters, then the Region and Path pointers.
// Pointers order equal-cost entries by heap address, which differs between
// processes, so peers expand regions in different orders and draw the shared
// Default RNG for different connections. This orders those ties by the saved
// Region ID and the Path UID instead and keeps the cost order of the game.
namespace mt2fw::mt2::path_order {
// One open-set entry, 0x30 bytes.
struct Entry {
    uintptr_t region=0,path=0,link=0;
    float position[3]{};
    int32_t cost=0,second=0,third=0;
};
static_assert(sizeof(Entry)==0x30&&offsetof(Entry,cost)==0x24&&offsetof(Entry,third)==0x2c);
// libstdc++ _Rb_tree_node_base; the entry follows at +0x20.
struct Node {
    int32_t color=0;
    Node* parent=nullptr;Node* left=nullptr;Node* right=nullptr;
};
static_assert(sizeof(Node)==0x20);
// std::set object: comparator slot, embedded header node, element count.
struct Tree {
    uintptr_t compare=0;
    Node header;
    size_t count=0;
};
static_assert(offsetof(Tree,header)==8&&offsetof(Tree,count)==0x28);
inline Entry& value(Node* node){return *reinterpret_cast<Entry*>(reinterpret_cast<char*>(node)+sizeof(Node));}
// Identity key of a Region or Path. A stable key is the saved Region ID or the
// Path UID; an unstable key is the raw pointer and only stands in when the
// object has no readable identity, which the Identity reports.
struct Key {
    bool unstable=false;uint64_t value=0;
    bool operator==(const Key&)const=default;
    bool operator<(const Key& other)const{return unstable!=other.unstable?other.unstable:value<other.value;}
};
// Identity: Key region(uintptr_t), Key path(uintptr_t) and
// void same_key(uintptr_t,uintptr_t) for two objects that share one key.
template<class Identity>
bool ordered(uintptr_t left,uintptr_t right,Key a,Key b,Identity& identity){
    if(a==b&&left!=right)identity.same_key(left,right);
    return a==b?left<right:a<b;
}
// The game's operator< with the pointer comparisons replaced by identity keys.
template<class Identity>
bool less(const Entry& a,const Entry& b,Identity& identity){
    if(a.cost!=b.cost)return a.cost<b.cost;
    if(a.second>b.second||a.third>b.third)return false;
    if(a.region!=b.region)return ordered(a.region,b.region,identity.region(a.region),identity.region(b.region),identity);
    if(a.path==b.path)return false;
    return ordered(a.path,b.path,identity.path(a.path),identity.path(b.path),identity);
}
template<class Identity>
Node* lower_bound(Tree& tree,const Entry& key,Identity& identity){
    Node* result=&tree.header;
    for(Node* node=tree.header.parent;node;){
        if(!less(value(node),key,identity)){result=node;node=node->left;}
        else node=node->right;
    }
    return result;
}
template<class Identity>
std::pair<Node*,Node*> equal_range(Tree& tree,const Entry& key,Identity& identity){
    Node* node=tree.header.parent;Node* bound=&tree.header;
    while(node){
        if(less(value(node),key,identity))node=node->right;
        else if(less(key,value(node),identity)){bound=node;node=node->left;}
        else {
            Node* upper=node->right;Node* upper_bound=bound;
            bound=node;node=node->left;
            while(node){if(!less(value(node),key,identity)){bound=node;node=node->left;}else node=node->right;}
            while(upper){if(less(key,value(upper),identity)){upper_bound=upper;upper=upper->left;}else upper=upper->right;}
            return {bound,upper_bound};
        }
    }
    return {bound,bound};
}
// Native: Node* allocate(), void insert_and_rebalance(bool,Node*,Node*,Node&),
// Node* decrement(Node*). Inserts a copy of `entry` unless an equal entry exists.
template<class Identity,class Native>
bool insert_unique(Tree& tree,const Entry& entry,Identity& identity,Native& native){
    Node* node=tree.header.parent;Node* parent=&tree.header;bool before=true;
    while(node){parent=node;before=less(entry,value(node),identity);node=before?node->left:node->right;}
    Node* previous=parent;
    if(before){
        if(previous==tree.header.left)previous=nullptr;
        else previous=native.decrement(previous);
    }
    if(previous&&!less(value(previous),entry,identity))return false;
    const bool left=parent==&tree.header||less(entry,value(parent),identity);
    Node* created=native.allocate();value(created)=entry;
    native.insert_and_rebalance(left,created,parent,tree.header);++tree.count;
    return true;
}
// Native: Node* increment(Node*), Node* rebalance_for_erase(Node*,Node&),
// void release(Node*), void destroy(Node*). Erases every entry equal to `key`.
template<class Identity,class Native>
size_t erase(Tree& tree,const Entry& key,Identity& identity,Native& native){
    auto [first,last]=equal_range(tree,key,identity);
    const size_t before=tree.count;
    if(first==tree.header.left&&last==&tree.header){
        if(tree.header.parent)native.destroy(tree.header.parent);
        tree.header.parent=nullptr;tree.header.left=&tree.header;tree.header.right=&tree.header;tree.count=0;
        return before;
    }
    while(first!=last){
        Node* erased=first;first=native.increment(first);
        native.release(native.rebalance_for_erase(erased,tree.header));--tree.count;
    }
    return before-tree.count;
}
}
