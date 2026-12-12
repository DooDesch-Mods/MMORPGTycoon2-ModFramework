// Tick anatomy, shared counter register and trace ring on the game thread.
// Phases come from the Framework hooks: the traced original Go, GameUpdate,
// the task drain, the Game draw and the held step boundary. Default RNG draws
// and seeds come from the Random hooks in determinism_rng_trace.inc.
namespace trace {
namespace tt=mt2::determinism::tick_trace;
using Kind=tt::Kind;
// Layouts named in api/experimental/trace.json.
static_assert(sizeof(MT2FW_MT2_TraceDraftV1)==48&&sizeof(MT2FW_MT2_TraceCounter)==64&&
    sizeof(MT2FW_MT2_TraceState)==48&&sizeof(MT2FW_MT2_TraceDump)==808,"Trace draft layout differs from its machine contract");
static_assert(uint32_t(Phase::Simulation)==MT2FW_MT2_TRACE_SIMULATION&&uint32_t(Phase::Ui)==MT2FW_MT2_TRACE_UI&&uint32_t(Phase::Worker)==MT2FW_MT2_TRACE_WORKER,
    "MT2FW_MT2_TickPhase returns trace phases by their SDK values");
constexpr uintptr_t default_rng_rva=0x1c557a0;
constexpr uintptr_t timer_update_rva=0xa413b0;
// Stack walks per frame for draws whose callee is not known from a hook or
// from an earlier walk of the same phase, caller and helper.
constexpr uint32_t walk_budget=16;
constexpr size_t walk_cache_limit=4096;
// Trace log lines written per frame. Each line opens and appends the log file,
// so a burst of first reports would stall one frame; the rest waits in order.
constexpr size_t log_budget=2,backlog_limit=1024;
// Distinct log lines per world state: running-world errors keep their own
// budget, so title-screen notes cannot use it up.
constexpr size_t report_limit=256;
std::mutex gate;
tt::Tracker tracker;
bool installed=false;
uint32_t default_counter=0;
// Step tick handed from before_step to the original Go it precedes.
uint64_t pending_step=0;
uint32_t walks=0;
uint64_t walks_skipped=0,dumps=0,reports_suppressed=0;
std::atomic<uint64_t> hook_failures=0;
// Entries pushed in the running frame, from any thread; reset at Go entry.
uint64_t frame_entries=0;
// Caller of the outermost recorded Default call on this thread, noted again
// when the call returns.
thread_local uint64_t pending_caller=0;
thread_local bool pending_note=false,pending_main=false;
std::set<std::tuple<uint32_t,uint8_t,uint8_t,uint64_t,bool>> reported;
size_t live_reports=0,quiet_reports=0;
thread_local int draw_depth=0;
struct Owner {const Plugin* plugin=nullptr;bool active=true;};
std::map<const Plugin*,std::unique_ptr<Owner>> owners;
// Game-thread trace time of the running frame, the start of that frame and the
// totals over all frames and over the current running world.
uint64_t frame_trace_ticks=0,frame_start=0,frequency=0;
tt::Cost cost,world_cost;
tt::FrameParts frame_parts;
bool world_state_reported=false;
std::map<std::tuple<uint8_t,uint64_t,uint32_t>,std::pair<tt::Site,int32_t>> walk_cache;
// Game-thread phase and world state for lock-free reads by the RNG routing on
// any thread. live_epoch counts entries into a running world.
std::atomic<uint8_t> published_phase{uint8_t(Phase::Outside)};
std::atomic<bool> published_live{false};
std::atomic<uint64_t> live_epoch{0};
// Routing decisions of the current running world or session.
std::mutex census_gate;
tt::RouteCensus census;
uint64_t censuses=0;

struct Message {const char* level="error";std::string text;};
std::deque<Message> backlog;
uint64_t log_dropped=0;
// The trace reads game memory several times per frame, so it copies under SEH
// instead of one ReadProcessMemory system call per read. A fault returns false.
bool copy_guarded(void* out,const void* source,size_t bytes)noexcept{
    __try{std::memcpy(out,source,bytes);return true;}
    __except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
bool read_bytes(uint64_t address,void* out,size_t bytes){
    return address&&copy_guarded(out,reinterpret_cast<const void*>(address),bytes);
}
template<class T>T read_fast(uintptr_t address){
    T value{};
    require(read_bytes(address,&value,sizeof(value)),"Trace native read failed address="+std::to_string(address));
    return value;
}
uint64_t image_rva(uintptr_t address){return address>=image&&address-image<0x2000000?address-image:0;}
bool on_game_thread(){return engine_thread&&GetCurrentThreadId()==engine_thread;}
std::string hex(uint64_t value){std::ostringstream out;out<<"0x"<<std::hex<<value;return out.str();}
uint64_t ticks(){LARGE_INTEGER value{};QueryPerformanceCounter(&value);return uint64_t(value.QuadPart);}
// Adds the game-thread time of one trace call to the running frame.
struct Timed {
    uint64_t start=0;
    Timed()noexcept{if(on_game_thread())start=ticks();}
    ~Timed(){if(start)frame_trace_ticks+=ticks()-start;}
    Timed(const Timed&)=delete;Timed& operator=(const Timed&)=delete;
};
void log_once_failure(const std::string& cause){
    // A failing hook keeps the game frame running; the first cause is logged.
    if(hook_failures.fetch_add(1)==0&&runtime)runtime->log("trace","error",cause+"; later trace hook failures are counted only");
}
std::string where(Phase phase,tt::Site site,int32_t system){
    std::string text=tt::phase_name(phase);
    if(site!=tt::Site::None)text+=std::string("/")+tt::site_name(site);
    if(system>=0)text+=" system="+std::to_string(system);
    return text;
}
// In a running world a local-phase change is an error; elsewhere it is noted.
const char* level(bool live){return live?"error":"info";}
std::string verdict(bool live){return live?"; local error, peers diverge":"; outside a running world, noted only";}
// One log line per counter, phase, Go callee, caller and world state; repeats
// are counted.
bool first_report(uint32_t counter,Phase phase,tt::Site site,uint64_t caller,bool live){
    auto& used=live?live_reports:quiet_reports;
    if(used>=report_limit){++reports_suppressed;return false;}
    if(!reported.emplace(counter,uint8_t(phase),uint8_t(site),caller,live).second){++reports_suppressed;return false;}
    ++used;return true;
}
void collect(const tt::Sample& sample,std::vector<Message>& messages){
    const auto& items=tracker.counters.items();
    for(const auto id:sample.unreadable)if(items[id].read_failures==1)
        messages.push_back({"error","Trace counter "+items[id].name+" became unreadable at the end of phase "+tt::phase_name(sample.ended)+"; it is skipped while unreadable"});
    for(const auto& found:sample.violations){
        if(found.worker_only){
            if(first_report(found.counter,Phase::Worker,tt::Site::None,found.caller,found.live))
                messages.push_back({"info","Shared counter "+items[found.counter].name+" changed during game-thread phase "+tt::phase_name(found.phase)+
                    " frame="+std::to_string(found.frame)+" by worker-thread calls only, last caller="+hex(found.caller)+"; recorded as worker entries, no local error"});
            continue;
        }
        // The draw or seed hook already reported a Default change with its caller.
        if(found.counter==default_counter&&found.caller_known)continue;
        if(!first_report(found.counter,found.phase,tt::Site::None,found.caller_known?found.caller:0,found.live))continue;
        messages.push_back({level(found.live),"Shared counter "+items[found.counter].name+" changed during local phase "+tt::phase_name(found.phase)+
            " frame="+std::to_string(found.frame)+(found.caller_known?" caller="+hex(found.caller):" caller not observed; the change happened between phase boundaries")+
            verdict(found.live)});
    }
}
// Callers hold gate.
void queue(Message message){
    if(message.text.empty())return;
    if(backlog.size()>=backlog_limit){++log_dropped;return;}
    backlog.push_back(std::move(message));
}
void queue(std::vector<Message>& messages){for(auto& message:messages)queue(std::move(message));}
// Writes up to limit queued lines on the game thread, oldest first.
void drain(size_t limit){
    const auto start=ticks();
    std::vector<Message> lines;uint64_t dropped=0;
    {
        std::lock_guard lock(gate);
        while(!backlog.empty()&&lines.size()<limit){lines.push_back(std::move(backlog.front()));backlog.pop_front();}
        if(backlog.empty())dropped=std::exchange(log_dropped,0);
    }
    for(const auto& line:lines)runtime->log("trace",line.level,line.text);
    if(dropped)runtime->log("trace","warn","Trace log backlog was full; dropped lines="+std::to_string(dropped));
    frame_parts.log+=ticks()-start;
}
Phase phase_now()noexcept{return Phase(published_phase.load(std::memory_order_acquire));}
bool world_live()noexcept{return published_live.load(std::memory_order_acquire);}
// Lock-free; serves MT2FW_MT2_TickPhase on any thread.
Phase thread_phase()noexcept{return tt::thread_phase(on_game_thread(),phase_now());}
void note_route(uint32_t helper,uint64_t caller,Phase phase,bool main,bool shared)noexcept{
    try{std::lock_guard lock(census_gate);census.add(helper,caller,phase,main,shared);}
    catch(...){hook_failures.fetch_add(1);}
}
// Writes the census of the running world that just ended next to the dumps
// and logs its per-phase totals.
void write_census(){
    Json artifact;
    {std::lock_guard lock(census_gate);if(census.empty())return;artifact=census.json();census.clear();}
    try{
        const auto path=root/"diagnostics"/("rng-routes-"+std::to_string(GetCurrentProcessId())+"-"+std::to_string(++censuses)+".json");
        fs::create_directories(path.parent_path());atomic_json(path,artifact);
        artifact.erase("rows");
        runtime->log("trace","info","RNG routing of the running world "+artifact.dump()+" path="+path.string());
    }catch(const std::exception& error){runtime->log("trace","error",std::string("RNG routing census write failed: ")+error.what());}
}

Phase current()noexcept{
    if(!installed)return Phase::Outside;
    std::lock_guard lock(gate);return tracker.phase();
}
void enter(Phase next)noexcept{
    if(!installed||!on_game_thread())return;
    Timed timed;
    try{
        std::vector<Message> messages;
        std::lock_guard lock(gate);collect(tracker.enter(next,read_bytes),messages);queue(messages);
        published_phase.store(uint8_t(next),std::memory_order_release);
    }catch(const std::exception& error){log_once_failure(std::string("Trace phase change failed: ")+error.what());}
    catch(...){log_once_failure("Trace phase change raised an unknown exception");}
}
// System array of the Game: [Game+8] points to the systems, [Game+0x10] counts
// them, byte +8 of a system marks it active, vtable +0x20 is its update.
tt::Systems read_systems(uintptr_t game){
    tt::Systems systems;
    const auto array=read_fast<uintptr_t>(game+8);const auto count=read_fast<int32_t>(game+0x10);
    require(array&&count>=0&&count<=int32_t(tt::Systems::capacity),"Trace Game system array bounds changed count="+std::to_string(count));
    for(int32_t i=0;i<count;++i){
        const auto system=read_fast<uintptr_t>(array+size_t(i)*8);
        systems.add(system&&read_fast<uint8_t>(system+8)?image_rva(read_fast<uintptr_t>(read_fast<uintptr_t>(system)+0x20)):0);
    }
    return systems;
}
// A loaded world whose mode runs: native::in_game() checks the active world
// mode, its world and the quit flag; in-game state 4 at mode +0x2c4 is running.
bool world_running(uintptr_t game){
    try{
        if(!native::in_game())return false;
        return read_fast<int32_t>(read_fast<uintptr_t>(game+0x28)+0x2c4)==4;
    }catch(const std::exception& error){
        if(!world_state_reported){
            world_state_reported=true;
            runtime->log("trace","warn",std::string("Trace world state read failed: ")+error.what()+"; changes report as outside a running world while it fails");
        }
        return false;
    }
}
// Opens one original Go: Systems phase, a new frame, its system array and the
// world state. Closes the cost of the previous frame. The previous phase
// returns when Go returns.
struct GoScope {
    Phase previous=Phase::Outside;bool open=false;
    explicit GoScope(void* game)noexcept{
        if(!installed||!on_game_thread())return;
        Timed timed;
        try{
            tt::Systems systems;
            try{systems=read_systems(reinterpret_cast<uintptr_t>(game));}
            catch(const std::exception& error){log_once_failure(std::string("Trace system array read failed: ")+error.what());}
            const auto world_start=ticks();
            const bool live=world_running(reinterpret_cast<uintptr_t>(game));
            const auto now=ticks();
            frame_parts.world+=now-world_start;
            std::vector<Message> messages;bool ended=false;
            {
                std::lock_guard lock(gate);previous=tracker.phase();
                collect(tracker.begin_go(std::exchange(pending_step,0),systems,read_bytes),messages);
                // The frame that ends here is charged with its own trace time;
                // this Go entry's time so far opens the next frame.
                if(frame_start){
                    cost.add(frame_trace_ticks,now-frame_start,frame_entries,walks,frame_parts);
                    if(tracker.live())world_cost.add(frame_trace_ticks,now-frame_start,frame_entries,walks,frame_parts);
                }
                walks=0;frame_entries=0;frame_parts={};
                if(!tracker.live()&&live){world_cost={};live_epoch.fetch_add(1,std::memory_order_acq_rel);}
                if(tracker.live()&&!live){messages.push_back({"info","Tick trace cost of the running world "+world_cost.json(frequency).dump()});ended=true;}
                tracker.set_live(live);queue(messages);
            }
            published_live.store(live,std::memory_order_release);
            published_phase.store(uint8_t(Phase::Systems),std::memory_order_release);
            frame_start=now;frame_trace_ticks=0;
            open=true;
            if(ended)write_census();
            drain(log_budget);
        }catch(const std::exception& error){log_once_failure(std::string("Trace Go entry failed: ")+error.what());}
        catch(...){log_once_failure("Trace Go entry raised an unknown exception");}
    }
    ~GoScope(){if(open)enter(previous);}
    GoScope(const GoScope&)=delete;GoScope& operator=(const GoScope&)=delete;
};
// The Timer system runs inside the first system pass; its hook names it.
struct SystemScope {
    bool open=false;
    SystemScope()noexcept{
        if(!installed||!on_game_thread())return;
        std::lock_guard lock(gate);
        if(tracker.phase()!=Phase::Systems)return;
        tracker.set_system(tracker.systems().index_of(timer_update_rva));open=true;
    }
    ~SystemScope(){if(!open)return;std::lock_guard lock(gate);if(tracker.phase()==Phase::Systems)tracker.set_system(-1);}
    SystemScope(const SystemScope&)=delete;SystemScope& operator=(const SystemScope&)=delete;
};
// Start of the function that contains address, following chained unwind data
// (x64 UNWIND_INFO: flags in the top 5 bits of byte 0, code count in byte 2).
uintptr_t function_begin(void* address){
    constexpr uint8_t chained=0x4;
    DWORD64 base=0;
    const RUNTIME_FUNCTION* entry=RtlLookupFunctionEntry(reinterpret_cast<DWORD64>(address),&base,nullptr);
    for(int depth=0;entry&&depth<8;++depth){
        const auto* info=reinterpret_cast<const uint8_t*>(base+entry->UnwindInfoAddress);
        if(!((info[0]>>3)&chained))return uintptr_t(base+entry->BeginAddress);
        const size_t codes=(size_t(info[2])+1)&~size_t(1);
        entry=reinterpret_cast<const RUNTIME_FUNCTION*>(info+4+codes*2);
    }
    return 0;
}
// Names the Go callee of a main-thread draw from the stack: the system of the
// first pass when no hook named it, or Mode, Screen or the late pass in Ui.
void attribute(tt::Entry& entry){
    if(!(entry.phase==Phase::Systems&&entry.system<0)&&entry.phase!=Phase::Ui)return;
    const auto key=std::make_tuple(uint8_t(entry.phase),entry.caller,entry.helper);
    if(entry.caller){
        const auto cached=walk_cache.find(key);
        if(cached!=walk_cache.end()){entry.site=cached->second.first;entry.system=cached->second.second;return;}
    }
    if(walks>=walk_budget){++walks_skipped;return;}
    ++walks;
    const auto start=ticks();
    std::array<void*,32> frames{};
    const auto count=CaptureStackBackTrace(1,DWORD(frames.size()),frames.data(),nullptr);
    std::array<uint64_t,32> rvas{};
    for(size_t i=0;i<count;++i)rvas[i]=image_rva(reinterpret_cast<uintptr_t>(frames[i]));
    const auto found=tt::locate(rvas.data(),count);
    entry.site=found.site;
    if(found.site==tt::Site::SystemPass&&found.frame>0)
        entry.system=tracker.systems().index_of(image_rva(function_begin(frames[found.frame-1])));
    // A draw site is reached through one Go callee; later draws reuse the walk.
    if(entry.caller&&walk_cache.size()<walk_cache_limit)walk_cache.emplace(key,std::make_pair(entry.site,entry.system));
    frame_parts.walk+=ticks()-start;
}
Message local_error(const tt::Entry& entry,uintptr_t caller){
    if(!first_report(entry.counter,entry.phase,entry.site,entry.caller,entry.live))return {};
    return {level(entry.live),std::string("Default RNG ")+tt::kind_name(entry.kind)+" during local phase "+where(entry.phase,entry.site,entry.system)+
        " frame="+std::to_string(entry.frame)+" helper="+hex(entry.helper)+" caller="+(entry.caller?"rva "+hex(entry.caller):hex(caller))+verdict(entry.live)};
}
// Records one Default RNG draw or seed before the original function runs.
// Nested Random calls inside a recorded call are part of it.
void begin_draw(uint32_t helper,uintptr_t caller,const void* source,Kind kind=Kind::Draw)noexcept{
    if(draw_depth++||!installed||reinterpret_cast<uintptr_t>(source)!=image+default_rng_rva)return;
    Timed timed;
    try{
        const bool main=on_game_thread();
        std::array<uint64_t,4> state{};int32_t extra=0;
        std::memcpy(state.data(),source,sizeof(state));std::memcpy(&extra,static_cast<const uint8_t*>(source)+0x20,sizeof(extra));
        std::lock_guard lock(gate);
        {
            auto entry=tracker.stamp(main);
            entry.kind=kind;entry.counter=default_counter;entry.helper=helper;entry.caller=image_rva(caller);
            entry.thread=GetCurrentThreadId();entry.state=state;entry.extra=extra;
            if(main)attribute(entry);
            pending_caller=entry.caller?entry.caller:caller;pending_note=true;pending_main=main;
            tracker.counters.begin_call(default_counter,pending_caller,main);
            if(main&&tt::local_only(entry.phase))queue(local_error(entry,caller));
            tracker.push(entry);++frame_entries;
        }
    }catch(const std::exception& error){log_once_failure(std::string("Trace draw record failed: ")+error.what());}
    catch(...){log_once_failure("Trace draw record raised an unknown exception");}
}
// The original wrote the state by now. While it ran, every phase sample kept
// the caller fresh for the window after it, so the write is always attributed.
void end_draw()noexcept{
    if(--draw_depth||!pending_note)return;
    pending_note=false;
    Timed timed;
    try{std::lock_guard lock(gate);tracker.counters.end_call(default_counter,pending_caller,pending_main);}
    catch(const std::exception& error){log_once_failure(std::string("Trace draw completion failed: ")+error.what());}
    catch(...){log_once_failure("Trace draw completion raised an unknown exception");}
}
struct DrawScope {
    DrawScope(uint32_t helper,uintptr_t caller,const void* source,Kind kind=Kind::Draw)noexcept{begin_draw(helper,caller,source,kind);}
    ~DrawScope(){end_draw();}
    DrawScope(const DrawScope&)=delete;DrawScope& operator=(const DrawScope&)=delete;
};

struct DumpResult {fs::path path;uint64_t frame=0,retained=0,overwritten=0;};
DumpResult dump(const std::string& reason){
    Json artifact;DumpResult result;
    {
        std::lock_guard lock(gate);
        artifact=tracker.dump(reason);
        artifact["process_id"]=GetCurrentProcessId();
        artifact["walks_skipped"]=walks_skipped;artifact["reports_suppressed"]=reports_suppressed;artifact["hook_failures"]=hook_failures.load();
        artifact["cost"]=cost.json(frequency);artifact["world_cost"]=world_cost.json(frequency);
        artifact["log_backlog"]=backlog.size();artifact["walk_cache"]=walk_cache.size();
        {std::lock_guard census_lock(census_gate);artifact["routes"]=census.json();}
        result.frame=tracker.frame();result.retained=tracker.ring().size();result.overwritten=tracker.ring().overwritten();
        result.path=root/"diagnostics"/("tick-trace-"+std::to_string(GetCurrentProcessId())+"-"+std::to_string(++dumps)+".json");
    }
    fs::create_directories(result.path.parent_path());
    require(!fs::exists(result.path),"Tick trace dump path already exists; no overwrite");
    atomic_json(result.path,artifact);
    runtime->log("trace","info","Tick trace dumped reason="+reason+" frame="+std::to_string(result.frame)+" entries="+std::to_string(result.retained)+" path="+result.path.string());
    return result;
}

Owner* owner(void* context){
    auto* value=static_cast<Owner*>(context);
    return value&&value->active?value:nullptr;
}
template<size_t N>void copy_text(char (&out)[N],const std::string& text){
    const auto count=std::min(text.size(),N-1);std::memcpy(out,text.data(),count);out[count]=0;
}
MT2FW_MT2_Result MT2FW_CALL register_counter(void* context,const MT2FW_MT2_TraceCounter* spec,uint32_t* id){
    try{
        auto* value=owner(context);
        if(!value)return MT2FW_MT2_UNAVAILABLE;
        if(!spec||!id||spec->size<sizeof(*spec)||!on_game_thread())return MT2FW_MT2_INVALID;
        const auto end=std::find(spec->name,spec->name+MT2FW_MT2_TRACE_NAME_BYTES,'\0');
        if(end==spec->name+MT2FW_MT2_TRACE_NAME_BYTES){runtime->log("trace","warn","Trace counter name is not terminated");return MT2FW_MT2_INVALID;}
        const std::string name(spec->name,end);
        try{std::lock_guard lock(gate);*id=tracker.counters.add(name,spec->address,spec->width,value->plugin,read_bytes);}
        catch(const std::invalid_argument& error){runtime->log("trace","warn",std::string("Trace counter rejected: ")+error.what());return MT2FW_MT2_INVALID;}
        runtime->log("trace","info","Trace counter registered name="+name+" width="+std::to_string(spec->width)+" id="+std::to_string(*id)+" owner="+value->plugin->manifest.id);
        return MT2FW_MT2_OK;
    }catch(const std::exception& error){runtime->log("trace","error",std::string("Trace counter registration failed: ")+error.what());return MT2FW_MT2_FAILED;}
    catch(...){runtime->log("trace","error","Trace counter registration raised an unknown exception");return MT2FW_MT2_FAILED;}
}
MT2FW_MT2_Result MT2FW_CALL observe(void* context,uint32_t id,uint64_t value_before,uint64_t caller){
    try{
        auto* value=owner(context);
        if(!value)return MT2FW_MT2_UNAVAILABLE;
        const bool main=on_game_thread();
        {
            std::lock_guard lock(gate);
            if(!tracker.counters.valid(id,value->plugin))return MT2FW_MT2_INVALID;
            auto entry=tracker.stamp(main);
            entry.kind=Kind::Observe;entry.counter=id;entry.caller=image_rva(uintptr_t(caller));entry.thread=GetCurrentThreadId();entry.state[0]=value_before;
            tracker.counters.note_caller(id,entry.caller?entry.caller:caller,main);
            if(main&&tt::local_only(entry.phase)&&first_report(id,entry.phase,tt::Site::None,entry.caller,entry.live))
                queue({level(entry.live),"Shared counter "+tracker.counters.items()[id].name+" changed during local phase "+tt::phase_name(entry.phase)+
                    " frame="+std::to_string(entry.frame)+" caller="+(entry.caller?"rva "+hex(entry.caller):hex(caller))+verdict(entry.live)});
            tracker.push(entry);++frame_entries;
        }
        return MT2FW_MT2_OK;
    }catch(const std::exception& error){log_once_failure(std::string("Trace observation failed: ")+error.what());return MT2FW_MT2_FAILED;}
    catch(...){log_once_failure("Trace observation raised an unknown exception");return MT2FW_MT2_FAILED;}
}
MT2FW_MT2_Result MT2FW_CALL dump_service(void* context,uint32_t reason,MT2FW_MT2_TraceDump* out){
    if(!out||out->size<sizeof(*out))return MT2FW_MT2_INVALID;
    const uint32_t size=out->size;*out={};out->size=size;out->reason=reason;
    if(!owner(context))return MT2FW_MT2_UNAVAILABLE;
    if(reason!=MT2FW_MT2_TRACE_DUMP_REQUEST&&reason!=MT2FW_MT2_TRACE_DUMP_DIVERGENCE){copy_text(out->cause,"Unknown trace dump reason");return MT2FW_MT2_INVALID;}
    try{
        const auto result=dump(reason==MT2FW_MT2_TRACE_DUMP_DIVERGENCE?"divergence":"request");
        out->frame=result.frame;out->retained=result.retained;out->overwritten=result.overwritten;
        const auto path=result.path.u8string();copy_text(out->path,std::string(reinterpret_cast<const char*>(path.data()),path.size()));
        return MT2FW_MT2_OK;
    }catch(const std::exception& error){
        copy_text(out->cause,error.what());runtime->log("trace","error",std::string("Tick trace dump failed: ")+error.what());return MT2FW_MT2_FAILED;
    }catch(...){
        copy_text(out->cause,"Tick trace dump raised an unknown exception");runtime->log("trace","error",out->cause);return MT2FW_MT2_FAILED;
    }
}
MT2FW_MT2_Result MT2FW_CALL read_state(void* context,MT2FW_MT2_TraceState* out){
    if(!out||out->size<sizeof(*out))return MT2FW_MT2_INVALID;
    if(!owner(context))return MT2FW_MT2_UNAVAILABLE;
    std::lock_guard lock(gate);
    uint64_t errors=0;for(const auto& counter:tracker.counters.items())errors+=counter.local_errors;
    const uint32_t size=out->size;*out={};out->size=size;
    out->phase=uint32_t(tracker.phase());out->frame=tracker.frame();out->step=tracker.step();
    out->retained=tracker.ring().size();out->overwritten=tracker.ring().overwritten();out->local_errors=errors;
    return MT2FW_MT2_OK;
}
MT2FW_MT2_Result query(const MT2FW_Host* host,uint32_t version,MT2FW_MT2_TraceDraftV1* out,uint32_t capacity){
    if(!out||capacity<sizeof(*out)||version!=MT2FW_MT2_TRACE_DRAFT_VERSION)return MT2FW_MT2_INVALID;
    if(!installed)return MT2FW_MT2_UNAVAILABLE;
    auto* plugin=runtime?runtime->native_plugin(host):nullptr;
    if(!plugin||!plugin->active||plugin->staging||plugin->manifest.type!="native")return MT2FW_MT2_UNAVAILABLE;
    std::lock_guard lock(gate);
    auto& stored=owners[plugin];
    if(!stored){stored=std::make_unique<Owner>();stored->plugin=plugin;}
    if(!stored->active)return MT2FW_MT2_UNAVAILABLE;
    *out={sizeof(*out),MT2FW_MT2_TRACE_DRAFT_VERSION,stored.get(),&register_counter,&observe,&dump_service,&read_state};
    return MT2FW_MT2_OK;
}
bool retire(Plugin& plugin){
    size_t removed=0;
    {
        std::lock_guard lock(gate);
        const auto found=owners.find(&plugin);
        if(found!=owners.end())found->second->active=false;
        removed=tracker.counters.retire(&plugin);
    }
    if(removed)runtime->log("trace","info","Trace counters retired owner="+plugin.manifest.id+" count="+std::to_string(removed));
    return true;
}
// The Default RNG is the first registered counter: four state words and the
// int at +0x20. A failed install leaves the step driver running untraced.
void install(){
    if(installed)return;
    try{
        LARGE_INTEGER rate{};
        require(QueryPerformanceFrequency(&rate)&&rate.QuadPart>0,"Trace performance counter frequency is unavailable");
        frequency=uint64_t(rate.QuadPart);
        {std::lock_guard lock(gate);default_counter=tracker.counters.add("game.default_rng",image+default_rng_rva,36,nullptr,read_bytes);}
        installed=true;
        runtime->log("trace","info","Tick trace installed ring="+std::to_string(tracker.ring().capacity())+" counter=game.default_rng");
    }catch(const std::exception& error){runtime->log("trace","error",std::string("Tick trace install failed: ")+error.what()+"; steps run without the trace");}
}
}
