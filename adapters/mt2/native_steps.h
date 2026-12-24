#pragma once
#include "sdk/native_steps_draft.h"
#include <array>
#include <functional>
#include <optional>
#include <string>

namespace mt2fw::mt2 {
// A failed step keeps one class, and the class decides which exit stays open.
// NoEffect: no original ran. DivergedQuiescent: the original returned and the
// workers are held again, but a proof or later check failed. NativeTorn: the
// original raised, the hold is not confirmed or a native mutation is uncertain.
enum class StepFailureClass:uint8_t {None,NoEffect,DivergedQuiescent,NativeTorn};
struct StepFailureEvidence {
    bool failed=false,original_attempted=false,original_returned=false,workers_held=false,native_uncertain=false;
};
StepFailureClass classify_step_failure(const StepFailureEvidence&);
// Several registers can record one failure; the most severe class wins.
constexpr StepFailureClass worst_step_failure(StepFailureClass a,StepFailureClass b){return a>b?a:b;}
// Ordinary: no failure, the healthy Quit rules apply. Title: the original Quit
// returns the quiet held world to the title. ProcessEnd: the process ends.
enum class StepExitRoute:uint8_t {Ordinary,Title,ProcessEnd};
StepExitRoute step_exit_route(StepFailureClass,bool title_ready);
const char* step_failure_name(StepFailureClass);
const char* step_exit_route_name(StepExitRoute);

// A resync record names the session that captured it, one completed Host
// tick and both SHA-256 digests of non-empty save bytes with a canonical nonce.
// A plugin may bind it in the session it refreshed for the reload.
inline bool resync_record(const MT2FW_MT2_ResyncRecord& r){
    auto set=[](const unsigned char* b){for(int i=0;i<32;++i)if(b[i])return true;return false;};
    if(r.size!=sizeof(r)||r.version!=MT2FW_MT2_RESYNC_RECORD_VERSION||!r.session||!r.world_epoch||!r.tick||
       r.tick>=UINT64_MAX-1||!r.save_bytes||!r.meta_bytes||r.reserved||!set(r.save_sha256)||!set(r.meta_sha256))return false;
    for(auto b:r.reserved1)if(b)return false;
    if(r.nonce[36])return false;
    for(int i=0;i<36;++i){const char c=r.nonce[i];
        if((i==8||i==13||i==18||i==23)?c!='-':!((c>='0'&&c<='9')||(c>='a'&&c<='f')))return false;}
    return true;
}
// Framework-owned driver inputs. Plugins cannot supply these through the C API.
class NativeStepKernel {
public:
    struct Proof {
        bool owner=false,provider=false,context=false,exclusive_routes=false;
        bool bootstrap=false,quiescent=false,world_exited=false,lab_gate=false;
        uint32_t role=MT2FW_MT2_SESSION_UNKNOWN;
        uint64_t thread=0,world_epoch=0;
        std::array<unsigned char,32> witness{};
        std::string cause;
    };
    using Inspect=std::function<Proof(const MT2FW_Host*,const MT2FW_MT2_StepSpec&)>;
    // The actual Go/Timer driver writes attempt/return flags before/after native
    // calls, including when a later proof or cleanup raises.
    using Advance=std::function<void(const MT2FW_MT2_StepBoundary&,MT2FW_MT2_StepReceipt&)>;
    using Thread=std::function<uint64_t()>;
    NativeStepKernel(const MT2FW_Host*,Inspect,Advance,Thread);
    MT2FW_MT2_Result query(const MT2FW_Host*,uint32_t,MT2FW_MT2_StepServiceDraftV1*,uint32_t);
    MT2FW_MT2_StepReceipt boundary();
    // Outer-frame maintenance never lends Next. Activation is allowed from its
    // startup service after Framework publishes its retained bootstrap receipt.
    MT2FW_MT2_StepReceipt maintenance();
    const std::string& terminal_error()const{return terminal_error_;}
    void lifecycle(const MT2FW_MT2_StepReceipt&);
    void failed(const std::string& cause){fail(cause);}
    void validate_native_exit_request()const;
    void validate_save_request();
    void native_exit_requested();
    MT2FW_MT2_StepReceipt snapshot()const{return receipt_;}
    // Session tick completed before this world's first Step: 0 for a new session,
    // the Host's captured tick for a resync. Native step counts start at this origin.
    uint64_t tick_origin()const{return origin_;}
    bool held()const{return receipt_.phase!=MT2FW_MT2_STEP_PASSIVE;}
    // Only the native lifecycle driver may clear a retained failed/retired hold.
    bool reset_after_world_exit();
    void recovery_boundary(std::function<bool()> observer){recovery_boundary_=std::move(observer);}
    void validate_recovery_boundary(bool service=false)const;
    void recovery_service(const std::function<void()>&);
    // Member list change from the held Step service.
    void validate_member_service()const;
    void retain_members(uint8_t mask){spec_.frozen_peer_mask=mask;}
    void validate_members(){current(true);}
    MT2FW_MT2_Result read_local(uint64_t lease,MT2FW_MT2_StepReceipt* out){return read(lease,out);}
private:
    std::function<bool()> recovery_boundary_;
    bool recovery_service_=false;
    const MT2FW_Host* owner_;
    Inspect inspect_;
    Advance advance_;
    Thread thread_;
    MT2FW_MT2_StepSpec spec_{};
    // Owned copy of the bind record; spec_.resync points here while it exists.
    std::optional<MT2FW_MT2_ResyncRecord> resync_;
    MT2FW_MT2_StepReceipt receipt_{sizeof(receipt_),MT2FW_MT2_STEP_PASSIVE};
    uint64_t next_lease_=1,next_invocation_=1,invocation_=0,next_tick_=0,origin_=0,bound_thread_=0;
    bool servicing_=false,exiting_=false;
    bool bound_=false,entered_=false,next_attempted_=false,retiring_=false;
    std::string cause_,rejection_,terminal_error_;
    MT2FW_MT2_Result reject(MT2FW_MT2_Result,const std::string&);
    Proof current(bool bootstrap);
    void fail(const std::string&);
    void copy(MT2FW_MT2_StepReceipt*)const;
    template<class F>MT2FW_MT2_Result control(F&&,MT2FW_MT2_StepReceipt*)noexcept;
    MT2FW_MT2_Result bind(const MT2FW_MT2_StepSpec*,MT2FW_MT2_StepReceipt*);
    MT2FW_MT2_Result activate(const MT2FW_MT2_StepActivation*,MT2FW_MT2_StepReceipt*);
    MT2FW_MT2_Result read(uint64_t,MT2FW_MT2_StepReceipt*);
    MT2FW_MT2_Result unbind(uint64_t,MT2FW_MT2_StepReceipt*);
    MT2FW_MT2_Result next(uint64_t,MT2FW_MT2_StepReceipt*);
    static MT2FW_MT2_Result MT2FW_CALL next_call(void*,uint64_t,MT2FW_MT2_StepReceipt*);
};
}
