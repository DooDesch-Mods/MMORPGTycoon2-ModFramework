#include "native_step_adapter.h"

namespace mt2fw::mt2 {
namespace {void need(bool value,const std::string& cause){if(!value)throw std::runtime_error(cause);}}
MT2FW_MT2_Result NativeStepAdapter::query_membership(const MT2FW_Host* owner,uint32_t version,MT2FW_MT2_StepMembershipDraftV1* out,uint32_t capacity){
    if(!out||capacity<sizeof(*out)||version!=MT2FW_MT2_STEP_MEMBERSHIP_DRAFT_VERSION)return MT2FW_MT2_INVALID;
    if(owner!=host_||!current()||callbacks_retired_||lab_()||!kernel_||!driver_.recovery_local||
        !driver_.membership.pending||!driver_.membership.retain)return MT2FW_MT2_UNAVAILABLE;
    *out={sizeof(*out),version,this,[](void* context,const MT2FW_MT2_RetainMembersRequest* request,MT2FW_MT2_StepReceipt* receipt){
        return context?static_cast<NativeStepAdapter*>(context)->retain_members(request,receipt):MT2FW_MT2_INVALID;}};
    return MT2FW_MT2_OK;
}
MT2FW_MT2_Result NativeStepAdapter::retain_members(const MT2FW_MT2_RetainMembersRequest* input,MT2FW_MT2_StepReceipt* out){
    if(!out||out->size<sizeof(*out)||!kernel_)return MT2FW_MT2_INVALID;
    auto answer=[&](MT2FW_MT2_Result result,const std::string& cause){
        *out=kernel_->snapshot();
        const auto n=std::min(cause.size(),sizeof(out->cause)-1);std::memcpy(out->cause,cause.data(),n);out->cause[n]=0;
        runtime_.log("steps",result==MT2FW_MT2_FAILED?"error":"warn","Member list not changed over: "+cause);
        return result;
    };
    bool changed=false;
    try{
        need(input&&input->size==sizeof(*input)&&!input->reserved&&
            std::all_of(std::begin(input->reserved1),std::end(input->reserved1),[](auto b){return b==0;}),"Member request shape is invalid");
        const auto request=*input;const auto step=kernel_->snapshot();
        if(step.phase==MT2FW_MT2_STEP_FAILED)return answer(MT2FW_MT2_FAILED,step.cause);
        need(current()&&!callbacks_retired_&&!lab_()&&!proof_inflight_&&!snapshot_inflight_&&!save_inflight_&&!boundary_inflight_,
            "Member request is outside its owner's held service");
        need(service_inflight_,"Member request is outside its owner's held service");kernel_->validate_member_service();
        need(request.lease==step.lease&&request.session==step.session&&request.world_epoch==step.world_epoch,"Member request names another lease, session or world");
        need(request.tick==step.completed_tick,"Member request tick "+std::to_string(request.tick)+" differs from completed tick "+std::to_string(step.completed_tick));
        need(request.old_mask==callbacks_.frozen_peer_mask,"Member request old list differs from the current list");
        need(request.new_mask&&request.new_mask!=request.old_mask&&!(request.new_mask&~request.old_mask)&&(request.new_mask&1),
            "Member request new list is not a smaller list with the Host");
        need(recovery_&&recovery_->active(),"Member request requires a bound Recovery observer");
        recovery_->validate_members(request.new_mask,request.survivors);
        if(const auto cause=driver_.membership.pending();!cause.empty())return answer(MT2FW_MT2_BUSY,cause);
        // Every condition holds. From here a failure leaves the lists unknown.
        changed=true;
        driver_.membership.retain(request.new_mask);
        callbacks_.frozen_peer_mask=request.new_mask;recovery_callbacks_.original=request.survivors;
        kernel_->retain_members(request.new_mask);recovery_->retain_members(request.new_mask,request.survivors);
        kernel_->validate_members();driver_.recovery_local(host_,callbacks_,recovery_proof,this);
        *out=kernel_->snapshot();
        runtime_.log("steps","info","Member list changed from "+std::to_string(request.old_mask)+" to "+std::to_string(request.new_mask)+
            " after tick "+std::to_string(request.tick));
        return MT2FW_MT2_OK;
    }catch(const std::exception& error){
        if(changed)kernel_->failed(std::string("Member list change failed: ")+error.what());
        return answer(changed?MT2FW_MT2_FAILED:MT2FW_MT2_INVALID,error.what());
    }catch(...){
        constexpr char cause[]="Member list change raised an unknown exception";
        if(changed)kernel_->failed(cause);
        return answer(changed?MT2FW_MT2_FAILED:MT2FW_MT2_INVALID,cause);
    }
}
}
