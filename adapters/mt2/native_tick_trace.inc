// Tick anatomy, shared counter register and trace ring on the game thread.
// Phases come from the Framework hooks: the traced original Go, GameUpdate,
// the task drain, the Game draw and the held step boundary. Default RNG draws
// come from the helper hooks in determinism_rng_trace.inc.
namespace trace {
namespace tt=mt2::determinism::tick_trace;
// Layouts named in api/experimental/trace.json.
static_assert(sizeof(MT2FW_MT2_TraceDraftV1)==48&&sizeof(MT2FW_MT2_TraceCounter)==64&&
    sizeof(MT2FW_MT2_TraceState)==48&&sizeof(MT2FW_MT2_TraceDump)==808,"Trace draft layout differs from its machine contract");
constexpr uintptr_t default_rng_rva=0x1c557a0;
constexpr uintptr_t timer_update_rva=0xa413b0;
// Stack walks per frame for draws whose callee is not known from a hook.
constexpr uint32_t walk_budget=64;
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
std::set<std::tuple<uint32_t,uint8_t,uint8_t,uint64_t>> reported;
thread_local int draw_depth=0;
struct Owner {const Plugin* plugin=nullptr;bool active=true;};
std::map<const Plugin*,std::unique_ptr<Owner>> owners;

bool read_bytes(uint64_t address,void* out,size_t bytes){
    SIZE_T copied=0;
    return address&&ReadProcessMemory(GetCurrentProcess(),reinterpret_cast<void*>(address),out,bytes,&copied)&&copied==bytes;
}
uint64_t image_rva(uintptr_t address){return address>=image&&address-image<0x2000000?address-image:0;}
bool on_game_thread(){return engine_thread&&GetCurrentThreadId()==engine_thread;}
std::string hex(uint64_t value){std::ostringstream out;out<<"0x"<<std::hex<<value;return out.str();}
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
// One log line per counter, phase, Go callee and caller; repeats are counted.
bool first_report(uint32_t counter,Phase phase,tt::Site site,uint64_t caller){
    if(reported.size()>=report_limit){++reports_suppressed;return false;}
    if(!reported.emplace(counter,uint8_t(phase),uint8_t(site),caller).second){++reports_suppressed;return false;}
    return true;
}
void collect(const tt::Sample& sample,std::vector<std::string>& messages){
    const auto& items=tracker.counters.items();
    for(const auto id:sample.unreadable)if(items[id].read_failures==1)
        messages.push_back("Trace counter "+items[id].name+" became unreadable at the end of phase "+tt::phase_name(sample.ended)+"; it is skipped while unreadable");
    for(const auto& found:sample.violations){
        // The draw hook already reported a Default draw with its caller.
        if(found.counter==default_counter&&found.caller_known)continue;
        if(!first_report(found.counter,found.phase,tt::Site::None,found.caller_known?found.caller:0))continue;
        messages.push_back("Shared counter "+items[found.counter].name+" changed during local phase "+tt::phase_name(found.phase)+
            " frame="+std::to_string(found.frame)+(found.caller_known?" caller="+hex(found.caller):" caller not observed; the change happened between phase boundaries")+
            "; local error, peers diverge");
    }
}
void flush(const std::vector<std::string>& messages){for(const auto& message:messages)runtime->log("trace","error",message);}

Phase current()noexcept{
    if(!installed)return Phase::Outside;
    std::lock_guard lock(gate);return tracker.phase();
}
void enter(Phase next)noexcept{
    if(!installed||!on_game_thread())return;
    try{
        std::vector<std::string> messages;
        {std::lock_guard lock(gate);collect(tracker.enter(next,read_bytes),messages);}
        flush(messages);
    }catch(const std::exception& error){log_once_failure(std::string("Trace phase change failed: ")+error.what());}
    catch(...){log_once_failure("Trace phase change raised an unknown exception");}
}
// System array of the Game: [Game+8] points to the systems, [Game+0x10] counts
// them, byte +8 of a system marks it active, vtable +0x20 is its update.
tt::Systems read_systems(uintptr_t game){
    tt::Systems systems;
    const auto array=read<uintptr_t>(game+8);const auto count=read<int32_t>(game+0x10);
    require(array&&count>=0&&count<=int32_t(tt::Systems::capacity),"Trace Game system array bounds changed count="+std::to_string(count));
    for(int32_t i=0;i<count;++i){
        const auto system=read<uintptr_t>(array+size_t(i)*8);
        systems.add(system&&read<uint8_t>(system+8)?image_rva(read<uintptr_t>(read<uintptr_t>(system)+0x20)):0);
    }
    return systems;
}
// Opens one original Go: Systems phase, a new frame and its system array.
// The previous phase returns when Go returns.
struct GoScope {
    Phase previous=Phase::Outside;bool open=false;
    explicit GoScope(void* game)noexcept{
        if(!installed||!on_game_thread())return;
        try{
            tt::Systems systems;
            try{systems=read_systems(reinterpret_cast<uintptr_t>(game));}
            catch(const std::exception& error){log_once_failure(std::string("Trace system array read failed: ")+error.what());}
            std::vector<std::string> messages;
            {std::lock_guard lock(gate);previous=tracker.phase();
                collect(tracker.begin_go(std::exchange(pending_step,0),systems,read_bytes),messages);walks=0;}
            open=true;flush(messages);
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
    if(walks>=walk_budget){++walks_skipped;return;}
    ++walks;
    std::array<void*,32> frames{};
    const auto count=CaptureStackBackTrace(1,DWORD(frames.size()),frames.data(),nullptr);
    std::array<uint64_t,32> rvas{};
    for(size_t i=0;i<count;++i)rvas[i]=image_rva(reinterpret_cast<uintptr_t>(frames[i]));
    const auto found=tt::locate(rvas.data(),count);
    entry.site=found.site;
    if(found.site==tt::Site::SystemPass&&found.frame>0)
        entry.system=tracker.systems().index_of(image_rva(function_begin(frames[found.frame-1])));
}
std::string local_error(const tt::Entry& entry,uintptr_t caller){
    if(!first_report(entry.counter,entry.phase,entry.site,entry.caller))return {};
    return "Default RNG draw during local phase "+where(entry.phase,entry.site,entry.system)+" frame="+std::to_string(entry.frame)+
        " helper="+hex(entry.helper)+" caller="+(entry.caller?"rva "+hex(entry.caller):hex(caller))+"; local error, peers diverge";
}
// Records one Default RNG draw before the original helper runs. Nested helper
// calls inside a recorded draw are part of it.
void begin_draw(uint32_t helper,uintptr_t caller,const void* source)noexcept{
    if(draw_depth++||!installed||reinterpret_cast<uintptr_t>(source)!=image+default_rng_rva)return;
    try{
        const bool main=on_game_thread();
        std::array<uint64_t,4> state{};int32_t extra=0;
        std::memcpy(state.data(),source,sizeof(state));std::memcpy(&extra,static_cast<const uint8_t*>(source)+0x20,sizeof(extra));
        std::string message;
        {
            std::lock_guard lock(gate);
            auto entry=tracker.stamp(main);
            entry.kind=tt::Kind::Draw;entry.counter=default_counter;entry.helper=helper;entry.caller=image_rva(caller);
            entry.thread=GetCurrentThreadId();entry.state=state;entry.extra=extra;
            if(main)attribute(entry);
            tracker.counters.note_caller(default_counter,entry.caller?entry.caller:caller);
            if(main&&tt::local_only(entry.phase))message=local_error(entry,caller);
            tracker.push(entry);
        }
        if(!message.empty())runtime->log("trace","error",message);
    }catch(const std::exception& error){log_once_failure(std::string("Trace draw record failed: ")+error.what());}
    catch(...){log_once_failure("Trace draw record raised an unknown exception");}
}
void end_draw()noexcept{--draw_depth;}
struct DrawScope {
    DrawScope(uint32_t helper,uintptr_t caller,const void* source)noexcept{begin_draw(helper,caller,source);}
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
        const bool main=on_game_thread();std::string message;
        {
            std::lock_guard lock(gate);
            if(!tracker.counters.valid(id,value->plugin))return MT2FW_MT2_INVALID;
            auto entry=tracker.stamp(main);
            entry.kind=tt::Kind::Observe;entry.counter=id;entry.caller=image_rva(uintptr_t(caller));entry.thread=GetCurrentThreadId();entry.state[0]=value_before;
            tracker.counters.note_caller(id,entry.caller?entry.caller:caller);
            if(main&&tt::local_only(entry.phase)&&first_report(id,entry.phase,tt::Site::None,entry.caller))
                message="Shared counter "+tracker.counters.items()[id].name+" changed during local phase "+tt::phase_name(entry.phase)+
                    " frame="+std::to_string(entry.frame)+" caller="+(entry.caller?"rva "+hex(entry.caller):hex(caller))+"; local error, peers diverge";
            tracker.push(entry);
        }
        if(!message.empty())runtime->log("trace","error",message);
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
        {std::lock_guard lock(gate);default_counter=tracker.counters.add("game.default_rng",image+default_rng_rva,36,nullptr,read_bytes);}
        installed=true;
        runtime->log("trace","info","Tick trace installed ring="+std::to_string(tracker.ring().capacity())+" counter=game.default_rng");
    }catch(const std::exception& error){runtime->log("trace","error",std::string("Tick trace install failed: ")+error.what()+"; steps run without the trace");}
}
}
