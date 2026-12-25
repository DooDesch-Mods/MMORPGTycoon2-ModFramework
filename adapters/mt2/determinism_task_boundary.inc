// Included inside the private lab namespace after timer_step.
namespace task_boundary {
using Finish=void(*)(void*);
using Done=bool(*)(void*);
Finish finish_all=nullptr;
Done all_done=nullptr;
bool enabled=false;
uint64_t checked=0,skipped=0,attempted=0,returned=0;
void require(bool value,const char* cause){if(!value)throw std::runtime_error(cause);}
uint64_t loading_skipped=0,ready_frame=0;
int32_t last_mode_state=-1,last_map_state=-1;
bool load_ready(){
    native::WorldStatus world;std::string cause;
    if(!native::read_world_status(world,cause))throw std::runtime_error("Task boundary load status read failed: "+cause);
    last_mode_state=world.in_game_state;last_map_state=-1;
    if(world.active_mode_index!=3||world.in_game_state<2){
        require(control.phase==mt2::determinism::Gate::Phase::Loading,"Task boundary stepped world lost its loaded Mode");return false;
    }
    require(world.in_game_state<=4,"Task boundary unexpected native load state");
    const auto mode=read<uintptr_t>(owner+0x28);
    require(mode&&mode==read<uintptr_t>(image+0x13eb320)&&read<uintptr_t>(mode)==image+0x16ecad0,"Task boundary Mode singleton/address point changed");
    const auto state=read<uintptr_t>(mode+0x58);
    require(state,"Task boundary GameState is absent after native init");
    const auto world_owner=read<uintptr_t>(state+0x160);
    require(world_owner&&world_owner==read<uintptr_t>(image+0x13eb9c0)&&read<uintptr_t>(world_owner)==image+0x1751290,"Task boundary World singleton/address point changed");
    const auto map=read<uintptr_t>(world_owner+0x158);
    require(map&&map==read<uintptr_t>(image+0x13eb8c0)&&read<uintptr_t>(map)==image+0x1748c00,"Task boundary Map singleton/address point changed");
    last_map_state=read<int32_t>(map+0x3d4);
    const auto ready=read<uint8_t>(map+0x47f);
    require(ready<=1,"Task boundary Map load-ready flag is invalid");
    if(!ready){require(control.phase==mt2::determinism::Gate::Phase::Loading,"Task boundary stepped world lost Map load readiness");return false;}
    // Map.Update queues its MapDataIsReady worker task in state 3 and leaves state 4 only after that task has
    // finished. The flag above can be set while the task still runs; its Default draws (group placement at
    // random building pads) must all happen before the first drain switches worker draws to the phase rule.
    if(control.phase==mt2::determinism::Gate::Phase::Loading&&last_map_state<5)return false;
    // Original Mode.Update tests this flag before enabling its first state4
    // simulation. Earlier map work can synchronously await Main-thread draws.
    ready_frame=timer_step::frame.entered;return true;
}
void require_loaded(){
    if(enabled&&(!ready_frame||ready_frame!=timer_step::frame.entered))
        throw std::runtime_error("Task boundary first state4 frame lacked a prior load-ready boundary before Mode simulation");
}
std::string first_error;
uintptr_t receiver(void* game){
    require(thread==GetCurrentThreadId(),"Task boundary game thread changed");
    require(control.entered&&timer_step::frame.active&&
        (control.phase==mt2::determinism::Gate::Phase::Loading||control.phase==mt2::determinism::Gate::Phase::Stepping),
        "Task boundary lacks an admitted loading or stepping outer frame");
    require(owner==reinterpret_cast<uintptr_t>(game)&&timer_step::frame.game==owner,"Task boundary Game receiver changed");
    timer_step::current_game();
    const auto tasks=read<uintptr_t>(image+0x13eb340);
    require(tasks&&read<uintptr_t>(owner+0x68)==tasks&&read<uintptr_t>(tasks)==image+0x1703e90,"Task boundary Task singleton/address point changed");
    require(!held_tasks&&read<uint8_t>(tasks+0xf8)==0,"Task boundary requires released workers");
    require(read<int32_t>(tasks+0xc0)>=0,"Task boundary finished count is negative");
    return tasks;
}
using SetMapState=void(*)(void*,int32_t);
SetMapState original_set_map_state=nullptr;
uint64_t load_settles=0;
size_t path_searches(uintptr_t tasks){
    loading_dispatch::ordered_run::Guard guard(tasks);size_t count=0;
    for(const size_t queue:{size_t{0x58},size_t{0xa0}})
        for(const auto task:loading_dispatch::ordered_run::entries(tasks,queue))count+=read<uintptr_t>(task)==image+0x171ae60;
    return count;
}
// The map-ready task queues path searches for the loaded Toons, and a Toon only asks whether its search has a
// result. Map.Update enters state 5 and runs its first simulation in the same call, so without this wait the
// Toons whose search happened to be done on one peer walk one step there and stay in place on the other.
void settle_load(uintptr_t map){
    const auto tasks=receiver(reinterpret_cast<void*>(owner));
    require(map&&map==read<uintptr_t>(image+0x13eb8c0)&&read<uintptr_t>(map)==image+0x1748c00,"Task boundary Map changed before its first update");
    const auto searches=path_searches(tasks);
    presentation_rng::begin_loading_drain();
    size_t plans=0;
    {const loading_dispatch::LoadingDrain drain;plans=loading_dispatch::settle(tasks,finish_all);}
    require(receiver(reinterpret_cast<void*>(owner))==tasks&&path_searches(tasks)==0,"Task boundary path searches remain before the first Map update");
    ++load_settles;
    runtime->log("determinism","info","Task boundary finished the queued work before the first Map update; path searches="+std::to_string(searches)+" pending ToonPlans="+std::to_string(plans));
}
__declspec(noinline) void set_map_state(void* map,int32_t state){
    original_set_map_state(map,state);
    if(state!=5||!enabled||!control.active()||control.phase!=mt2::determinism::Gate::Phase::Loading)return;
    try{settle_load(reinterpret_cast<uintptr_t>(map));}
    catch(const std::exception& problem){if(first_error.empty())first_error=problem.what();runtime->log("determinism","error",problem.what());throw;}
}
void after_update(void* game){
    if(!enabled||!control.active())return;
    try{
        const auto tasks=receiver(game);++checked;
        if(!load_ready()){++loading_skipped;return;}
        if(all_done(reinterpret_cast<void*>(tasks))&&read<int32_t>(tasks+0xc0)==0){++skipped;return;}
        ++attempted;
        if(attempted==1)runtime->log("determinism","info","Task boundary entering original FinishAllTasks after GameUpdate at Map state "+std::to_string(last_map_state)+"; native wait has no timeout or GL pump; no replay if it does not return");
        // The original owns the wait, GL pump and completion-list lifetime.
        // Do not replace this with direct Run/Finish calls or repeat it if a
        // completion callback creates new work.
        loading_dispatch::StepDrain drain;
        if(control.phase==mt2::determinism::Gate::Phase::Loading)presentation_rng::begin_loading_drain();
        loading_dispatch::finish_complete_step(reinterpret_cast<void*>(tasks),finish_all);++returned;
        require(receiver(game)==tasks,"Task boundary owner changed during FinishAllTasks");
        require(all_done(reinterpret_cast<void*>(tasks)),"Task boundary FinishAllTasks returned with pending/running work; no repeated drain");
        require(read<int32_t>(tasks+0xc0)==0||loading_dispatch::retained_only(tasks),"Task boundary FinishAllTasks returned with finished callbacks; no repeated drain");
        if(returned==1)runtime->log("determinism","info","Task boundary first original FinishAllTasks returned with no pending/running work and only explicitly deferred loading callbacks");
    }catch(const std::exception& problem){if(first_error.empty())first_error=problem.what();throw;}
    catch(...){if(first_error.empty())first_error="Task boundary original FinishAllTasks raised an unknown exception; no replay";throw;}
}
Json status(){return {{"enabled",enabled},{"loading_skipped",loading_skipped},{"ready_frame",ready_frame},{"last_mode_state",last_mode_state},{"last_map_state",last_map_state},{"checked",checked},{"skipped",skipped},{"attempted",attempted},{"returned",returned},{"load_settles",load_settles},{"first_error",first_error}};}
void install(const Json& config){
    enabled=config.value("task_barrier",false);if(!enabled)return;
    for(const auto& [offset,size,sha]:std::array<std::tuple<uintptr_t,size_t,const char*>,3>{{
        {0x330140,128,"4e8268778d7c6ca1a3b81f4a2b2673cf54d4250763c444242b9a9e406f622169"},
        {0x52d170,480,"f1d69fa40fbf68371e1c5cfccd34e93320ba7316f75ac1e97313b061695e9897"},
        {0x52bed0,112,"f44484b481451f86a7bf86a02a9e4b2ce07b70ce73fbf9ecc751e6ec4d5dd03b"}}}){
        std::string body(size,'\0');SIZE_T copied=0;
        if(!ReadProcessMemory(GetCurrentProcess(),reinterpret_cast<void*>(image+offset),body.data(),size,&copied)||copied!=size||digest(body)!=sha)
            throw std::runtime_error("Exact original Task FinishAllTasks/AllTasksAreDone or Map SetState body differs");
    }
    finish_all=reinterpret_cast<Finish>(image+0x52d170);all_done=reinterpret_cast<Done>(image+0x52bed0);
    native_routes->catalog("framework.step.map-state",0x330140,true);
    native_services->reserve("framework.step.map-state");
    hook(reinterpret_cast<void*>(image+0x330140),reinterpret_cast<void*>(&set_map_state),reinterpret_cast<void**>(&original_set_map_state));
}
}
