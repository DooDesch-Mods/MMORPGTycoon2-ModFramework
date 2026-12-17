#include <nlohmann/json.hpp>
#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <intrin.h>
#include <iostream>
#include <map>
#include <set>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>
using Json=nlohmann::json;
using DWORD=unsigned long;
DWORD current_thread=7;
DWORD GetCurrentThreadId(){return current_thread;}
uintptr_t image=0x140000000;
DWORD thread=7;
bool enabled=true;
constexpr uintptr_t Plan=0x1709b90;
std::unordered_map<uintptr_t,uint64_t> memory;
template<class T>T read(uintptr_t a){auto i=memory.find(a);if(i==memory.end())throw std::runtime_error("fake missing address");return T(i->second);}
template<class T>void write(uintptr_t a,T value){memory[a]=uint64_t(value);}
void require(bool value,const std::string& cause){if(!value)throw std::runtime_error(cause);}
struct Log{std::vector<std::string> lines;void log(const char*,const char* level,const std::string& message){lines.push_back(std::string(level)+": "+message);}} log_instance;
Log* runtime=&log_instance;
using Unlock=void(*)(void*);
unsigned locks=0,unlocks=0,posts=0;
void native_lock(void*){++locks;}
void native_unlock(void*){++unlocks;}
void native_post(void*){++posts;}
Unlock original_unlock=native_unlock;
constexpr uintptr_t fake_tasks=0x2000,pending_data=0x3000,running_data=0x4000,finished_data=0x5000;
uintptr_t manager(){return fake_tasks;}
bool plan(uintptr_t task){return read<uintptr_t>(task)==image+Plan;}
namespace ordered_finish {std::map<int32_t,uintptr_t> owners;std::map<int32_t,uintptr_t> subscribers(){return owners;}}
namespace presentation_rng {std::atomic<DWORD> admitted_thread{0};}
#include "ordered-run-body.inc"
namespace o=ordered_run;

unsigned checks=0;
void check(bool value,const char* what){++checks;if(!value)throw std::runtime_error(std::string("check failed: ")+what);}
template<class F>void rejects(F f,const std::string& part){
    bool caught=false;
    try{f();}catch(const std::exception& error){caught=true;check(std::string(error.what()).find(part)!=std::string::npos,part.c_str());}
    check(caught,("expected rejection: "+part).c_str());
}
void* mutex(){return reinterpret_cast<void*>(fake_tasks+0xf0);}
std::vector<uintptr_t> queue(size_t offset){
    std::vector<uintptr_t> out;const auto data=read<uintptr_t>(fake_tasks+offset);
    for(int32_t i=0;i<read<int32_t>(fake_tasks+offset+8);++i)out.push_back(read<uintptr_t>(data+size_t(i)*8));
    return out;
}
void set_queue(size_t offset,const std::vector<uintptr_t>& values){
    const auto data=read<uintptr_t>(fake_tasks+offset);
    for(size_t i=0;i<values.size();++i)memory[data+i*8]=values[i];
    memory[fake_tasks+offset+8]=values.size();
}
uintptr_t plan_task(int32_t id){
    const auto task=uintptr_t(0x10000+id*0x100),subscriber=uintptr_t(0x30000+id*0x100),toon=uintptr_t(0x40000+id*0x100),brain=uintptr_t(0x50000+id*0x100);
    memory[task]=image+Plan;memory[task+8]=2;memory[task+0xc]=0;memory[task+0xe]=0;memory[task+0x10]=toon;memory[task+0x20]=subscriber;
    memory[subscriber]=image+0x16ed990;memory[subscriber+0x20]=uint64_t(id);memory[subscriber+0x80]=toon;memory[subscriber+0x88]=brain;
    memory[toon]=image+0x174b230;memory[toon+0x940]=subscriber;
    memory[brain]=image+0x1704100;memory[brain+0x18]=toon;memory[brain+0x20]=task;memory[brain+0x28]=subscriber;
    ordered_finish::owners[id]=subscriber;
    return task;
}
uintptr_t other_task(int32_t n){const auto task=uintptr_t(0x80000+n*0x100);memory[task]=image+0x171ae60;memory[task+8]=2;memory[task+0xc]=0;memory[task+0xe]=0;return task;}
int32_t id_of(uintptr_t task){return plan(task)?read<int32_t>(read<uintptr_t>(task+0x20)+0x20):-1;}
void reset(){
    memory.clear();ordered_finish::owners.clear();log_instance.lines.clear();locks=unlocks=posts=0;current_thread=thread;
    o::bound.store(0);o::open=o::masked=o::transfer_uncertain=o::settling=false;o::running=o::view_data=0;o::exposed=0;
    o::retained.clear();o::eligible.clear();o::batch.clear();o::cursor=0;o::failure.clear();
    o::batches=o::admitted=o::completed=o::blocked=o::waves=o::arrivals=o::max_waves=o::settles=0;
    o::original_lock=native_lock;o::post=native_post;
    memory[fake_tasks]=image+0x1703e90;
    for(auto [offset,data]:{std::pair{size_t(0x58),pending_data},std::pair{size_t(0xa0),running_data},std::pair{size_t(0xb8),finished_data}}){
        memory[fake_tasks+offset]=data;memory[fake_tasks+offset+8]=0;memory[fake_tasks+offset+12]=64;
    }
    memory[fake_tasks+0xf8]=1;o::arm(fake_tasks);memory[fake_tasks+0xf8]=0;
}
// One native Retrieve: lock, take the first visible pending entry, shift the visible prefix, append to running, unlock.
uintptr_t retrieve(){
    o::lock_call(mutex(),image+o::RetrieveLock);
    const auto count=read<int32_t>(fake_tasks+0x60);uintptr_t taken=0;
    if(count>0){
        const auto data=read<uintptr_t>(fake_tasks+0x58);taken=read<uintptr_t>(data);
        for(int32_t i=0;i+1<count;++i)memory[data+size_t(i)*8]=read<uintptr_t>(data+size_t(i+1)*8);
        memory[fake_tasks+0x60]=count-1;
        auto running=queue(0xa0);running.push_back(taken);set_queue(0xa0,running);
    }
    o::before_unlock(mutex(),image+o::RetrieveUnlock);native_unlock(mutex());
    return taken;
}
void complete(uintptr_t task){
    native_lock(mutex());
    auto running=queue(0xa0);running.erase(std::find(running.begin(),running.end(),task));set_queue(0xa0,running);
    auto finished=queue(0xb8);finished.push_back(task);set_queue(0xb8,finished);
    o::before_unlock(mutex(),image+o::CompleteUnlock);native_unlock(mutex());
}
// Workers until the visible queue is empty; returns the ToonPlan IDs in run order.
std::vector<int32_t> run_workers(){
    std::vector<int32_t> order;
    for(int guard=0;guard<100;++guard){
        const auto task=retrieve();if(!task)break;
        if(plan(task))order.push_back(id_of(task));
        complete(task);
    }
    return order;
}
// Native AddTask (0x52bcd0) from a worker: a Toon brain update queues its new current ToonPlan.
void add_task(uintptr_t task){
    o::lock_call(mutex(),image+0x52bd09);
    auto pending=queue(0x58);pending.push_back(task);set_queue(0x58,pending);
    o::before_unlock(mutex(),image+0x52bdc9);native_unlock(mutex());
}
// The Dispatch after the wait: its callbacks append new work to the pending queue.
void dispatch(const std::vector<uintptr_t>& created){
    o::lock_call(mutex(),image+0x52cf52);
    auto pending=queue(0x58);pending.insert(pending.end(),created.begin(),created.end());set_queue(0x58,pending);
    native_unlock(mutex());
}
// One check of the original FinishAllTasks wait; returns the pending ToonPlan count it sees.
int32_t wait_check(){
    o::lock_call(mutex(),image+o::WaitLocks[1]);
    const auto seen=read<int32_t>(fake_tasks+0x60);
    o::before_unlock(mutex(),image+o::WaitUnlocks[1]);native_unlock(mutex());
    return seen;
}
void waves_follow_subscriber_order(const std::vector<int32_t>& created_ids){
    reset();
    const auto other=other_task(1);
    set_queue(0x58,{plan_task(5),other,plan_task(2),plan_task(9)});
    o::begin(fake_tasks);
    check(retrieve()==other,"other work stays visible");complete(other);
    const auto worker_plan=plan_task(8);
    add_task(worker_plan);
    check(wait_check()==3,"the wait does not count a ToonPlan added during the drain");
    check(read<int32_t>(fake_tasks+0x60)==4&&!o::masked,"the wait view is restored at its unlock");
    check(run_workers()==std::vector<int32_t>{2,5,9},"the first wave runs in Subscriber ID order without the added ToonPlan");
    check(wait_check()==0,"the wait returns while the added ToonPlan waits");
    std::vector<uintptr_t> created;for(const auto id:created_ids)created.push_back(plan_task(id));
    created.push_back(other_task(2));
    dispatch(created);
    check(run_workers().empty(),"a Dispatch-created ToonPlan waits for the next wave");
    check(o::failure.empty(),"holding added ToonPlans is not a failure");
    const auto next=o::end(fake_tasks);
    check(next==created_ids.size()+1,"end reports every ToonPlan added during the wave");
    check(o::another_wave(1,next),"another wave follows");
    o::begin(fake_tasks);
    auto expected=created_ids;expected.push_back(8);std::sort(expected.begin(),expected.end());
    check(run_workers()==expected,"the next wave runs in Subscriber ID order");
    check(o::end(fake_tasks)==0&&!o::another_wave(2,0),"the drain ends after a wave without new ToonPlans");
    check(o::max_waves==2&&o::waves==1&&o::arrivals==created_ids.size()+1,"wave counters");
}
// Two peers reach the loading drain with a different share of the ToonPlans already queued. The settling pass
// runs the other work and holds every ToonPlan, so the first wave is the same on both.
std::vector<int32_t> settled_first_wave(bool late){
    reset();
    const auto other=other_task(1);
    std::vector<uintptr_t> queued{other,plan_task(6),plan_task(4)};
    if(!late)queued.push_back(plan_task(2));
    set_queue(0x58,queued);
    o::begin(fake_tasks,false);
    check(o::batch.empty()&&o::settling,"the settling pass admits no ToonPlan");
    check(retrieve()==other,"other work runs while ToonPlans wait");
    if(late)add_task(plan_task(2));
    complete(other);
    check(run_workers().empty(),"no ToonPlan runs in the settling pass");
    check(wait_check()==0,"the wait returns once the other work is done");
    dispatch({plan_task(3)});
    const auto pending=o::end(fake_tasks);
    check(pending==4&&!o::settling&&o::settles==1&&o::arrivals==0,"the settling pass counts no arrivals");
    o::begin(fake_tasks);
    auto order=run_workers();
    check(o::end(fake_tasks)==0,"the first wave holds every ToonPlan");
    return order;
}
void settling_pass_makes_the_first_wave_canonical(){
    const auto early=settled_first_wave(false),late=settled_first_wave(true);
    check(early==std::vector<int32_t>{2,3,4,6}&&late==early,"the first wave is the same whatever was queued before the drain");
}
void failure_stops_without_throwing(){
    reset();
    const auto broken=plan_task(3);
    set_queue(0x58,{broken,plan_task(1)});
    o::begin(fake_tasks);
    write(broken+0xe,1);
    const auto unlocks_before=unlocks;
    bool threw=false;uintptr_t first=0;
    try{first=retrieve();}catch(...){threw=true;}
    check(!threw,"the worker hook does not throw into the native caller");
    check(unlocks==unlocks_before+1,"the native caller keeps and releases its own lock");
    check(o::failure.find("pending ToonPlan layout differs")!=std::string::npos,"the cause is recorded");
    check(std::any_of(log_instance.lines.begin(),log_instance.lines.end(),[](const std::string& line){return line.find("stopped ordering")!=std::string::npos;}),"the stop is logged");
    check(first==broken,"after the stop Retrieve sees the native order");
    complete(first);run_workers();
    check(wait_check()==0,"after the stop the wait sees the native queue");
    rejects([]{o::end(fake_tasks);},"stopped admission");
    rejects([]{o::begin(fake_tasks);},"after a stopped admission");
}
void wave_limit_ends_the_drain(){
    reset();
    check(!o::another_wave(3,0),"no new ToonPlans ends the drain");
    rejects([]{o::another_wave(o::WaveLimit,1);},"waves; each wave adds new ToonPlans");
}
int main(){
    try{
        waves_follow_subscriber_order({7,3});
        waves_follow_subscriber_order({3,7});
        settling_pass_makes_the_first_wave_canonical();
        failure_stops_without_throwing();
        wave_limit_ends_the_drain();
    }catch(const std::exception& error){std::cerr<<"FAIL "<<error.what()<<"\n";return 1;}
    std::cout<<checks<<" Ordered Run wave checks passed\n";
    return 0;
}
