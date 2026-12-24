// Included inside step_runtime. Orders ties in the native region path search
// by saved Region ID and Path UID (see native_path_order.h). The open set is
// changed only by Insert 0x32e1c0, Erase 0x32df70 and the subtree release
// 0x32ddc0; the search 0x3351e0 compares through operator< 0xdf9de0 and one
// inline lower_bound at 0x335a25. All of them use the one order below.
namespace path_order {
namespace order=mt2fw::mt2::path_order;
using Insert=void(*)(order::Tree*,const order::Entry*);
using Erase=void(*)(order::Tree*,const order::Entry*);
using Less=bool(*)(const order::Entry*,const order::Entry*);
Insert original_insert=nullptr;
Erase original_erase=nullptr;
Less original_less=nullptr;
constexpr uintptr_t region_vtable=0x178dcd0,lookup_patch=0x335a25,lookup_resume=0x335a89,lookup_end=0x335a37;
std::atomic<bool> reported_region{false},reported_path{false},reported_key{false};
void report(std::atomic<bool>& once,const std::string& cause)noexcept{
    if(once.exchange(true))return;
    try{runtime->log("steps","error",cause);}catch(...){}
}
// Reads the identity fields directly: the search dereferences the same objects.
struct Identity {
    order::Key region(uintptr_t object){
        if(object&&*reinterpret_cast<const uintptr_t*>(object)==image+region_vtable)
            return {false,uint64_t(uint32_t(*reinterpret_cast<const int32_t*>(object+0x834)))};
        report(reported_region,"Path order: open-set Region is not a Region; this tie keeps heap order and peers can diverge");
        return {true,object};
    }
    order::Key path(uintptr_t object){
        if(!object)return {false,0};
        if(const auto uid=*reinterpret_cast<const uint64_t*>(object+0x18))return {false,uid};
        report(reported_path,"Path order: open-set Path has no UID; this tie keeps heap order and peers can diverge");
        return {true,object};
    }
    void same_key(uintptr_t,uintptr_t){
        report(reported_key,"Path order: two open-set objects share one Region ID or Path UID; this tie keeps heap order and peers can diverge");
    }
};
struct Native {
    order::Node* allocate(){
        auto* node=reinterpret_cast<order::Node*(*)(size_t)>(image+0xa0d230)(0x50);
        if(!node)throw std::runtime_error("Path order: native node allocation returned null");
        return node;
    }
    void insert_and_rebalance(bool left,order::Node* node,order::Node* parent,order::Node& header){
        reinterpret_cast<void(*)(bool,order::Node*,order::Node*,order::Node&)>(image+0x11ecf70)(left,node,parent,header);
    }
    order::Node* decrement(order::Node* node){return reinterpret_cast<order::Node*(*)(order::Node*)>(image+0x11ebfd0)(node);}
    order::Node* increment(order::Node* node){return reinterpret_cast<order::Node*(*)(order::Node*)>(image+0x11ec030)(node);}
    order::Node* rebalance_for_erase(order::Node* node,order::Node& header){
        return reinterpret_cast<order::Node*(*)(order::Node*,order::Node&)>(image+0x11eca30)(node,header);
    }
    void release(order::Node* node){reinterpret_cast<void(*)(void*,size_t)>(image+0x1270520)(node,0x50);}
    void destroy(order::Node* node){reinterpret_cast<void(*)(order::Node*)>(image+0x32ddc0)(node);}
};
__declspec(noinline) bool less(const order::Entry* a,const order::Entry* b){Identity identity;return order::less(*a,*b,identity);}
__declspec(noinline) void insert(order::Tree* tree,const order::Entry* entry){Identity identity;Native native;order::insert_unique(*tree,*entry,identity,native);}
__declspec(noinline) void erase(order::Tree* tree,const order::Entry* key){Identity identity;Native native;order::erase(*tree,*key,identity,native);}
// Called from the machine-code stub that replaces the inline lower_bound; the
// stub has no unwind data, so nothing may leave this function by exception.
order::Node* lookup(order::Tree* tree,const order::Entry* key)noexcept{Identity identity;return order::lower_bound(*tree,*key,identity);}
void protect_write(uintptr_t address,const void* bytes,size_t size){
    DWORD before=0,ignored=0;
    require(VirtualProtect(reinterpret_cast<void*>(address),size,PAGE_EXECUTE_READWRITE,&before)!=0,"Path order: code protection change failed");
    std::memcpy(reinterpret_cast<void*>(address),bytes,size);
    const bool restored=VirtualProtect(reinterpret_cast<void*>(address),size,before,&ignored)!=0;
    const bool flushed=FlushInstructionCache(GetCurrentProcess(),reinterpret_cast<void*>(address),size)!=0;
    require(restored&&flushed,"Path order: code protection restore or instruction cache flush failed");
}
// The hooks above are enabled and disabled together by the runtime. This patch must share their lifetime: a
// search that looks up by Region ID in a set sorted by address misses entries. install() only prepares it,
// commit() writes it once every hook is enabled, and revert() restores the original bytes with the hooks.
using LookupBytes=std::array<uint8_t,lookup_end-lookup_patch>;
LookupBytes lookup_original{},lookup_jump{};
uint8_t* lookup_stub=nullptr;
bool lookup_written=false;
// Prepares the replacement of the search's inline lower_bound (0x335a25..0x335a37): a jump to
// a stub: rdx = lookup([rsp+0x38] open set, rbx entry), then resume at 0x335a89,
// where the search compares rdx with the header and continues unchanged.
void prepare_lookup(){
    std::vector<uint8_t> stub{
        0x48,0x8B,0x4C,0x24,0x38,          // mov rcx,[rsp+0x38]
        0x48,0x89,0xDA,                    // mov rdx,rbx
        0x48,0x83,0xEC,0x20,               // sub rsp,0x20
        0x48,0xB8,0,0,0,0,0,0,0,0,         // mov rax,lookup
        0xFF,0xD0,                         // call rax
        0x48,0x83,0xC4,0x20,               // add rsp,0x20
        0x48,0x89,0xC2,                    // mov rdx,rax
        0x48,0xB8,0,0,0,0,0,0,0,0,         // mov rax,resume
        0xFF,0xE0};                        // jmp rax
    const auto target=reinterpret_cast<uintptr_t>(&lookup),resume=image+lookup_resume;
    std::memcpy(stub.data()+14,&target,8);std::memcpy(stub.data()+33,&resume,8);
    auto* code=static_cast<uint8_t*>(VirtualAlloc(nullptr,stub.size(),MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE));
    require(code!=nullptr,"Path order: stub allocation failed");
    std::memcpy(code,stub.data(),stub.size());DWORD ignored=0;
    require(VirtualProtect(code,stub.size(),PAGE_EXECUTE_READ,&ignored)!=0&&FlushInstructionCache(GetCurrentProcess(),code,stub.size())!=0,
        "Path order: stub protection or instruction cache flush failed");
    lookup_jump.fill(0xCC);
    const auto address=reinterpret_cast<uintptr_t>(code);
    const std::array<uint8_t,6> indirect{0xFF,0x25,0,0,0,0};          // jmp [rip+0] ; stub
    std::memcpy(lookup_jump.data(),indirect.data(),indirect.size());std::memcpy(lookup_jump.data()+indirect.size(),&address,8);
    std::memcpy(lookup_original.data(),reinterpret_cast<const void*>(image+lookup_patch),lookup_original.size());
    lookup_stub=code;
}
void commit(){
    if(!lookup_stub||lookup_written)return;
    lookup_written=true;
    protect_write(image+lookup_patch,lookup_jump.data(),lookup_jump.size());
    runtime->log("steps","info","Path order active: open-set ties follow Region ID and Path UID");
}
// Restores the game's own lookup. The stub stays allocated, because a thread may still return through it.
void revert(){
    if(!lookup_written)return;
    protect_write(image+lookup_patch,lookup_original.data(),lookup_original.size());
    lookup_written=false;
}
// Drops a prepared patch whose hooks were removed before they were enabled.
void discard(){
    if(lookup_written||!lookup_stub)return;
    if(!VirtualFree(lookup_stub,0,MEM_RELEASE))runtime->log("steps","warn","Path order: unused stub was not released, error "+std::to_string(GetLastError()));
    lookup_stub=nullptr;
}
void install(){
    for(const auto& [offset,size,sha]:std::array<std::tuple<uintptr_t,size_t,const char*>,11>{{
        {0x3351e0,2888,"02166fa1958da0a5b3e5db749f68426f005f03df4c02e2be3a0286d55d29bd25"},
        {0x32e1c0,370,"c375166e7a69f5bca4b5ef29af0af3bc381aaeec07252b21839523bb5b67fe6c"},
        {0x32df70,590,"bd1c75338976440fba51c99c311417984f0b34708fe91be5364b9b6554ecad9e"},
        {0xdf9de0,77,"150e1f16ced012870e495d5bbd72a6d172e7a371074e2ca25626f7cf834b7ed3"},
        {0x32ddc0,432,"c2ef907c21399d64683ba872336fac961ccc258f0d66568f4caa98194d884db4"},
        {0x11ecf70,735,"c53bdcbd780f655d85ba7357e69a2524c2995295720d019416e14e89fe84beec"},
        {0x11ebfd0,96,"49a4f8bd0fd192325b72223d2f4895fb4429ad325cd711828f3e9c0d8d7e920f"},
        {0x11ec030,73,"02657f6e04072c525f7e3cba82b05245b25c61cd8a87540c141b448e63c72b5b"},
        {0x11eca30,1341,"a021b7357381f142f53e81ccdb7874dd249fe9a8f67f97f144efe844e0ecbae9"},
        {0xa0d230,70,"489c3b648f203b32dd1efbfe0117fc949e64815476247fe7f0ce81410ee8fa22"},
        {0x1270520,5,"e9ab90c444349e5519ccd2b45abfa34798b6965f642cb676d8261ec3a872d6fc"}}}){
        std::string body(size,'\0');SIZE_T copied=0;
        require(ReadProcessMemory(GetCurrentProcess(),reinterpret_cast<void*>(image+offset),body.data(),size,&copied)&&copied==size&&digest(body)==sha,
            "Path order: original path search, open-set or tree helper body differs");
    }
    native_routes->catalog("framework.path.open-search",0x3351e0,false);
    native_routes->catalog("framework.path.open-insert",0x32e1c0,true);
    native_routes->catalog("framework.path.open-erase",0x32df70,true);
    native_routes->catalog("framework.path.open-less",0xdf9de0,true);
    for(const char* name:{"framework.path.open-search","framework.path.open-insert","framework.path.open-erase","framework.path.open-less"})
        native_services->reserve(name);
    hook(reinterpret_cast<void*>(image+0x32e1c0),reinterpret_cast<void*>(&insert),reinterpret_cast<void**>(&original_insert));
    hook(reinterpret_cast<void*>(image+0x32df70),reinterpret_cast<void*>(&erase),reinterpret_cast<void**>(&original_erase));
    hook(reinterpret_cast<void*>(image+0xdf9de0),reinterpret_cast<void*>(&less),reinterpret_cast<void**>(&original_less));
    prepare_lookup();
}
}
