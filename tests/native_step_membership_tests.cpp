#define main adapter_baseline_main
#include "native_step_adapter_tests.cpp"
#undef main
#include <functional>

struct MembershipFixture:Fixture {
    MT2FW_MT2_StepRecoveryDraftV1 recovery{};
    MT2FW_MT2_StepMembershipDraftV1 members{};
    MT2FW_MT2_RecoveryReceipt watching{sizeof(watching)};
    MT2FW_MT2_RecoverySpec watch{};
    MT2FW_MT2_RetainMembersRequest request{};
    MT2FW_MT2_RecoveryCohort online{};
    MT2FW_MT2_StepReceipt reply{sizeof(reply)};
    MT2FW_MT2_Result last=MT2FW_MT2_UNAVAILABLE;
    std::function<void()> step_action,recovery_action;
    std::string busy;bool reject_native=false;
    uint8_t native_mask=0,proof_mask=0;int changes=0;
    MembershipFixture(uint8_t mask,uint32_t slot){
        role=slot==1?MT2FW_MT2_SESSION_HOST:MT2FW_MT2_SESSION_CLIENT;
        spec.frozen_peer_mask=native_mask=proof_mask=mask;
        spec.service=[](void* p,const auto*){auto& f=*static_cast<MembershipFixture*>(static_cast<Fixture*>(p));if(f.step_action)f.step_action();return MT2FW_MT2_OK;};
        NativeStepAdapter::Driver driver;
        driver.inspect=[this](auto*,const auto& s){NativeStepKernel::Proof p;p.exclusive_routes=p.quiescent=p.bootstrap=true;
            p.context=s.frozen_peer_mask==native_mask&&proof_mask==native_mask;p.cause="proof names another member list";
            p.world_epoch=native_epoch;p.witness[0]=42;return p;};
        driver.advance=[this](const auto&,auto& r){++originals;r.original_attempted=r.original_returned=r.timer_calls=r.workers_held=1;};
        driver.recovery_local=[this](auto*,const auto& s,auto proof,void* user){
            MT2FW_MT2_StepProofQuery q{sizeof(q),MT2FW_MT2_STEP_DRAFT_VERSION,s.session,s.session_provider_token,7};
            MT2FW_MT2_StepProofReply r{sizeof(r)};check(proof(user,&q,&r)==MT2FW_MT2_OK,"local proof failed");
            if(s.frozen_peer_mask!=native_mask||proof_mask!=native_mask)throw std::runtime_error("local proof names another member list");};
        driver.recovery={[](const auto&,const auto&,auto){},[](auto&){},[](const auto&,auto,void*){},[](const auto&){return true;},[](const auto&){}};
        driver.membership={[this]{if(reject_native)throw std::runtime_error("quit is running");return busy;},[this](uint8_t value){native_mask=value;++changes;}};
        check(adapter.configure(std::move(driver)),"membership driver configure failed");bind();
        check(adapter.query_recovery(&plugin->host,1,&recovery,sizeof(recovery))==MT2FW_MT2_OK,"recovery query failed");
        check(adapter.query_membership(&plugin->host,1,&members,sizeof(members))==MT2FW_MT2_OK,"membership query failed");
        watch.size=sizeof(watch);watch.local_slot=slot;watch.lease=receipt.lease;watch.session_provider_token=provider_token;watch.user=this;
        for(unsigned i=0;i<4;++i)if(mask&(1u<<i)){watch.original.physical_ids[i]=100+i;watch.original.process_nonces[i]=1000+i;}
        online=watch.original;
        watch.observe=[](void* p,const auto* r,auto* out){auto& f=*static_cast<MembershipFixture*>(p);out->observed=f.online;
            out->disposition=std::memcmp(&f.online,&r->original,sizeof(f.online))?MT2FW_MT2_COHORT_INTERRUPTED:MT2FW_MT2_COHORT_HEALTHY;return MT2FW_MT2_OK;};
        watch.local_proof=[](void*,const auto*,auto*){return MT2FW_MT2_OK;};
        watch.service=[](void* p,const auto*){auto& f=*static_cast<MembershipFixture*>(p);if(f.recovery_action)f.recovery_action();return MT2FW_MT2_OK;};
        watch.witness=[](void*,const auto*,unsigned char*,char*,uint32_t){return MT2FW_MT2_UNAVAILABLE;};
        watch.publication=[](void*,const auto*,const auto*,char*,uint32_t){return MT2FW_MT2_UNAVAILABLE;};
        check(recovery.bind(recovery.context,&watch,&watching)==MT2FW_MT2_OK,"recovery observer bind failed");
        check(activate()==MT2FW_MT2_OK,"activation failed");
    }
    void leave(unsigned slot){online.physical_ids[slot-1]=online.process_nonces[slot-1]=0;}
    void fill(uint8_t mask){const auto step=adapter.snapshot();request={sizeof(request)};request.lease=step.lease;request.session=step.session;
        request.world_epoch=step.world_epoch;request.tick=step.completed_tick;request.old_mask=native_mask;request.new_mask=mask;
        for(unsigned i=0;i<4;++i)if(mask&(1u<<i)){request.survivors.physical_ids[i]=watch.original.physical_ids[i];request.survivors.process_nonces[i]=watch.original.process_nonces[i];}}
    // Calls retain_members once from the held service, with the proof switched as a consumer has to.
    void retain(bool switch_proof=true){
        auto call=[this,switch_proof]{const auto before=proof_mask;if(switch_proof)proof_mask=request.new_mask;
            last=members.retain_members(members.context,&request,&reply);if(last!=MT2FW_MT2_OK&&last!=MT2FW_MT2_FAILED)proof_mask=before;
            step_action={};};
        step_action=call;adapter.boundary();
    }
    void rejected(const char* cause,MT2FW_MT2_Result expected=MT2FW_MT2_INVALID){
        check(last==expected&&std::strstr(reply.cause,cause)&&reply.phase==MT2FW_MT2_STEP_HELD,cause);
        check(!changes&&adapter.snapshot().phase==MT2FW_MT2_STEP_HELD,"a rejected member request changed the lease");
        const auto tick=adapter.snapshot().completed_tick;adapter.boundary();
        check(adapter.snapshot().completed_tick==tick+1,"the old member list does not continue after a rejection");}
};
int main(){try{
    {Fixture f;f.configure();f.bind();MT2FW_MT2_StepMembershipDraftV1 members{};
        check(f.adapter.query_membership(&f.plugin->host,1,&members,sizeof(members))==MT2FW_MT2_UNAVAILABLE,"incomplete driver offered member changes");}
    {MembershipFixture f(3,1);check(f.adapter.query_membership(&f.plugin->host,2,&f.members,sizeof(f.members))==MT2FW_MT2_INVALID,"unknown version accepted");}
    // Announced leave: the Host continues alone in the same frame and keeps the tick count.
    {MembershipFixture f(3,1);f.adapter.boundary();f.fill(1);
        f.step_action=[&]{f.proof_mask=1;f.last=f.members.retain_members(f.members.context,&f.request,&f.reply);f.leave(2);f.step_action={};};
        f.adapter.boundary();check(f.last==MT2FW_MT2_OK&&f.native_mask==1&&f.changes==1,"Host cannot continue alone");
        f.adapter.boundary();check(f.adapter.snapshot().phase==MT2FW_MT2_STEP_HELD&&f.adapter.snapshot().completed_tick==3&&f.originals==3,"session did not continue with the Host alone");
        check(f.recovery.read(f.recovery.context,f.receipt.lease,&f.watching)==MT2FW_MT2_OK&&f.watching.original_mask==1&&
            f.watching.phase==MT2FW_MT2_RECOVERY_WATCHING&&!f.watching.interruption,"the watch still expects the member that left");}
    // The watch keeps working for the remaining members and reports a later loss.
    {MembershipFixture f(7,2);f.adapter.boundary();f.fill(3);f.step_action=[&]{f.proof_mask=3;
            f.last=f.members.retain_members(f.members.context,&f.request,&f.reply);f.leave(3);f.step_action={};};
        f.adapter.boundary();check(f.last==MT2FW_MT2_OK&&f.adapter.snapshot().completed_tick==2,"remaining members did not continue");
        f.leave(1);f.adapter.boundary();check(f.recovery.read(f.recovery.context,f.receipt.lease,&f.watching)==MT2FW_MT2_OK&&
            f.watching.phase==MT2FW_MT2_RECOVERY_INTERRUPTED&&f.watching.original_mask==3&&f.watching.completed_tick==2,"a later loss is not reported");}
    {MembershipFixture f(7,1);f.fill(3);f.request.tick=5;f.retain();f.rejected("differs from completed tick");}
    {MembershipFixture f(7,1);f.fill(7);f.retain();f.rejected("not a smaller list");}
    {MembershipFixture f(7,2);f.fill(6);f.retain();f.rejected("not a smaller list");}
    {MembershipFixture f(7,2);f.fill(1);f.retain();f.rejected("lacks the local process");}
    {MembershipFixture f(7,1);f.fill(3);f.request.old_mask=15;f.retain();f.rejected("old list differs");}
    {MembershipFixture f(7,1);f.fill(3);f.request.survivors.process_nonces[1]=5;f.retain();f.rejected("not an original member");}
    {MembershipFixture f(7,1);f.fill(3);f.request.lease++;f.retain();f.rejected("another lease");}
    {MembershipFixture f(7,1);f.fill(3);f.reject_native=true;f.retain();f.rejected("quit is running");}
    {MembershipFixture f(7,1);f.fill(3);f.busy="An ordered snapshot is not released yet";f.retain();f.rejected("not released yet",MT2FW_MT2_BUSY);
        f.busy.clear();f.fill(3);f.retain();check(f.last==MT2FW_MT2_OK,"a later attempt after BUSY failed");}
    {MembershipFixture f(7,1);f.fill(3);check(f.members.retain_members(f.members.context,&f.request,&f.reply)==MT2FW_MT2_INVALID&&!f.changes,"member list changed outside a service");}
    {MembershipFixture f(7,1);f.leave(3);f.fill(3);f.recovery_action=[&]{f.last=f.members.retain_members(f.members.context,&f.request,&f.reply);};f.adapter.boundary();
        check(f.last==MT2FW_MT2_INVALID&&!f.changes&&f.adapter.snapshot().phase==MT2FW_MT2_STEP_HELD,"member list changed after an interruption");}
    // A proof that still names the old list after the change ends the lease.
    {MembershipFixture f(3,1);f.fill(1);f.retain(false);
        check(f.last==MT2FW_MT2_FAILED&&f.adapter.snapshot().phase==MT2FW_MT2_STEP_FAILED,"an unproven member list continued");
        f.fill(1);check(f.members.retain_members(f.members.context,&f.request,&f.reply)==MT2FW_MT2_FAILED,"a failed lease reported an unchanged hold");}
    std::cout<<"PASS "<<checks<<" member list checks\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
