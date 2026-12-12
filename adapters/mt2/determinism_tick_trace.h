#pragma once
#include <nlohmann/json.hpp>
#include <algorithm>
#include <array>
#include <cstdint>
#include <functional>
#include <map>
#include <tuple>
#include <stdexcept>
#include <string>
#include <vector>

// Tick anatomy, shared counter register and trace ring. Platform neutral, so
// the phase rules, the per-phase counter deltas and the dump format are tested
// without the game. native_tick_trace.inc feeds it from the Framework hooks.
namespace mt2fw::mt2::determinism::tick_trace {
using Json=nlohmann::json;

// Where the main game thread is inside one original coreGame::Go:
// Systems   Go entry until GameUpdate (first system pass, Timer included),
// Simulation original GameUpdate, TaskDrain the Framework task drain after it,
// Framework  Framework work around GameUpdate (Lua frame, desktop, patches),
// Ui        Mode update, screen update and the late system pass,
// Draw      Game draw, Present the rest of Go after the draw,
// Command   the held step boundary where peers apply commands,
// Worker    any thread other than the game thread, Outside everything else.
enum class Phase:uint8_t {Outside,Systems,Simulation,TaskDrain,Framework,Ui,Draw,Present,Command,Worker};
constexpr size_t phase_count=10;
inline const char* phase_name(Phase phase){
    switch(phase){
    case Phase::Outside:return "outside";case Phase::Systems:return "systems";case Phase::Simulation:return "simulation";
    case Phase::TaskDrain:return "task_drain";case Phase::Framework:return "framework";case Phase::Ui:return "ui";
    case Phase::Draw:return "draw";case Phase::Present:return "present";case Phase::Command:return "command";case Phase::Worker:return "worker";
    }
    return "unknown";
}
// UI and rendering run locally on every peer at its own pace. A shared counter
// that changes there makes the peers diverge, so the change is a local error
// while a world is loaded and running. On the title screen, in menus and during
// world creation the same change is only noted.
inline bool local_only(Phase phase){return phase==Phase::Ui||phase==Phase::Draw||phase==Phase::Present;}
// Phase of the calling thread: the game thread reports the phase it published,
// every other thread Worker. The Default RNG routing and the exported
// MT2FW_MT2_TickPhase both read it, so draws and allocations follow one rule.
constexpr Phase thread_phase(bool game_thread,Phase published) noexcept {return game_thread?published:Phase::Worker;}
// Only GameUpdate and the task drain after it run in the same order on every
// peer. A thread phase outside them is local.
constexpr bool shared_phase(Phase phase) noexcept {return phase==Phase::Simulation||phase==Phase::TaskDrain;}

// Callee of coreGame::Go, named by Go's return site on the stack.
enum class Site:uint8_t {None,SystemPass,Mode,Screen,LatePass};
inline const char* site_name(Site site){
    switch(site){
    case Site::None:return "none";case Site::SystemPass:return "system_pass";case Site::Mode:return "mode";
    case Site::Screen:return "screen";case Site::LatePass:return "late_pass";
    }
    return "unknown";
}
// Return site RVAs inside coreGame::Go 0x95f890 of the supported build.
struct GoSites {uint64_t system_pass=0x95f8bf,mode=0x95f92b,screen=0x95f93a,late_pass=0x95f957;};
struct Located {Site site=Site::None;size_t frame=0;};
// Frames are return addresses as image RVAs, innermost first; 0 is a frame
// outside the image. The innermost Go return site names the running callee.
inline Located locate(const uint64_t* frames,size_t count,const GoSites& sites=GoSites{}){
    for(size_t i=0;i<count;++i){
        const auto at=frames[i];
        const Site site=at==sites.system_pass?Site::SystemPass:at==sites.mode?Site::Mode:
            at==sites.screen?Site::Screen:at==sites.late_pass?Site::LatePass:Site::None;
        if(site!=Site::None)return {site,i};
    }
    return {};
}

// Update entry RVAs of the game systems, read at Go entry in array order. The
// index of a system is its position in Game's system array.
struct Systems {
    static constexpr size_t capacity=64;
    std::array<uint64_t,capacity> update{};
    uint32_t count=0;
    bool truncated=false;
    void add(uint64_t entry){if(count==capacity){truncated=true;return;}update[count++]=entry;}
    int32_t index_of(uint64_t entry)const{
        if(!entry)return -1;
        for(uint32_t i=0;i<count;++i)if(update[i]==entry)return int32_t(i);
        return -1;
    }
    Json json()const{Json out=Json::array();for(uint32_t i=0;i<count;++i)out.push_back(update[i]);return out;}
};

// Draw: a Default RNG helper call. Seed: a Random seed function that rewrites
// the whole Default state. Observe: a plugin-reported counter change.
enum class Kind:uint8_t {Draw,Observe,Seed};
inline const char* kind_name(Kind kind){
    switch(kind){case Kind::Draw:return "draw";case Kind::Observe:return "observe";case Kind::Seed:return "seed";}
    return "unknown";
}
// One shared-counter access. A draw or seed carries the Default RNG state
// before it; an observation carries the counter value before it in state[0].
// live marks a world that was loaded and running.
struct Entry {
    uint64_t frame=0,step=0;
    uint32_t sequence=0;
    Phase phase=Phase::Outside;
    Site site=Site::None;
    Kind kind=Kind::Draw;
    bool main=true,live=false;
    int32_t system=-1;
    uint32_t counter=0,thread=0,helper=0;
    uint64_t caller=0;
    std::array<uint64_t,4> state{};
    int32_t extra=0;
};
inline Json entry_json(const Entry& entry){
    return {{"frame",entry.frame},{"step",entry.step},{"sequence",entry.sequence},{"phase",phase_name(entry.phase)},
        {"site",site_name(entry.site)},{"kind",kind_name(entry.kind)},{"main",entry.main},{"live",entry.live},
        {"system",entry.system},{"counter",entry.counter},{"thread",entry.thread},{"helper",entry.helper},
        {"caller_rva",entry.caller},{"state",entry.state},{"extra",entry.extra}};
}

// Game-thread time the trace spends per frame against the whole frame, both
// in performance-counter ticks.
// Entries and stack walks per frame show where that time goes.
// Game-thread trace time of one frame spent in stack walks, log writes and
// the world state check; each is part of the frame's trace time.
struct FrameParts {uint64_t walk=0,log=0,world=0;};
struct Cost {
    uint64_t frames=0,trace=0,frame=0,max=0,entries=0,walks=0;
    FrameParts total,peak;
    void add(uint64_t trace_ticks,uint64_t frame_ticks,uint64_t frame_entries=0,uint64_t frame_walks=0,FrameParts parts={}){
        ++frames;trace+=trace_ticks;frame+=frame_ticks;max=std::max(max,trace_ticks);entries+=frame_entries;walks+=frame_walks;
        total.walk+=parts.walk;total.log+=parts.log;total.world+=parts.world;
        peak.walk=std::max(peak.walk,parts.walk);peak.log=std::max(peak.log,parts.log);peak.world=std::max(peak.world,parts.world);
    }
    Json json(uint64_t frequency)const{
        const auto us=[&](double ticks){return frequency?ticks*1e6/double(frequency):0.0;};
        const auto mean=[&](uint64_t total){return frames?double(total)/double(frames):0.0;};
        return {{"frames",frames},{"trace_mean_us",us(mean(trace))},{"trace_max_us",us(double(max))},
            {"frame_mean_us",us(mean(frame))},{"share",frame?double(trace)/double(frame):0.0},
            {"entries_mean",mean(entries)},{"walks_mean",mean(walks)},
            {"walk_mean_us",us(mean(total.walk))},{"walk_max_us",us(double(peak.walk))},
            {"log_mean_us",us(mean(total.log))},{"log_max_us",us(double(peak.log))},
            {"world_mean_us",us(mean(total.world))},{"world_max_us",us(double(peak.world))}};
    }
};

// Routing decisions for Default RNG draws, per helper, return RVA, phase and
// thread kind. Worker draws carry Phase::Worker.
class RouteCensus {
public:
    static constexpr size_t capacity=1024;
    void add(uint32_t helper,uint64_t caller,Phase phase,bool main,bool shared){
        ++totals_[size_t(phase)][shared?1:0];
        const auto key=std::make_tuple(helper,caller,uint8_t(phase),main,shared);
        const auto found=rows_.find(key);
        if(found!=rows_.end()){++found->second;return;}
        if(rows_.size()>=capacity){++overflow_;return;}
        rows_.emplace(key,1);
    }
    uint64_t total(Phase phase,bool shared)const{return totals_[size_t(phase)][shared?1:0];}
    uint64_t overflow()const{return overflow_;}
    size_t rows()const{return rows_.size();}
    bool empty()const{return rows_.empty()&&!overflow_;}
    void clear(){rows_.clear();overflow_=0;totals_={};}
    // Draw counts per phase and route, without the call sites.
    Json summary()const{
        Json phases=Json::object();
        for(size_t phase=0;phase<phase_count;++phase)
            if(totals_[phase][0]||totals_[phase][1])phases[phase_name(Phase(phase))]={{"shared",totals_[phase][1]},{"local",totals_[phase][0]}};
        return {{"phases",phases},{"sites",rows_.size()},{"overflow",overflow_}};
    }
    Json json()const{
        auto out=summary();Json rows=Json::array();
        for(const auto& [key,count]:rows_){
            const auto& [helper,caller,phase,main,shared]=key;
            rows.push_back({{"helper_rva",helper},{"return_rva",caller},{"phase",phase_name(Phase(phase))},
                {"thread",main?"game":"worker"},{"route",shared?"shared":"local"},{"count",count}});
        }
        out["rows"]=std::move(rows);return out;
    }
private:
    std::map<std::tuple<uint32_t,uint64_t,uint8_t,bool,bool>,uint64_t> rows_;
    std::array<std::array<uint64_t,2>,phase_count> totals_{};
    uint64_t overflow_=0;
};

// Fixed-size ring. The oldest entry is overwritten when it is full.
class Ring {
public:
    explicit Ring(size_t slots):entries_(slots?slots:1){}
    void push(const Entry& entry){
        entries_[next_]=entry;next_=(next_+1)%entries_.size();
        if(size_<entries_.size())++size_;else ++overwritten_;
    }
    size_t size()const{return size_;}
    size_t capacity()const{return entries_.size();}
    uint64_t overwritten()const{return overwritten_;}
    std::vector<Entry> ordered()const{
        std::vector<Entry> out;out.reserve(size_);
        const size_t start=(next_+entries_.size()-size_)%entries_.size();
        for(size_t i=0;i<size_;++i)out.push_back(entries_[(start+i)%entries_.size()]);
        return out;
    }
private:
    std::vector<Entry> entries_;
    size_t next_=0,size_=0;
    uint64_t overwritten_=0;
};

using Reader=std::function<bool(uint64_t address,void* out,size_t bytes)>;
struct Counter {
    std::string name;
    uint64_t address=0;
    uint32_t width=0;
    const void* owner=nullptr;
    bool active=true;
    std::vector<uint8_t> last;
    std::array<uint64_t,phase_count> changes{};
    uint64_t local_errors=0,read_failures=0,caller=0;
    // A draw hook or an observation named the caller since the last sample,
    // and whether one of them ran on the game thread.
    bool caller_fresh=false,main_fresh=false;
    // Hooked calls that started but have not returned; their write can land
    // after the next sample, so that window keeps the caller fresh.
    uint32_t open_main=0,open_worker=0;
};
// worker_only: only worker threads named a caller in that window. Their draws
// run at their own timing, not in the game thread's phase, so the change is
// no local-phase error; the ring keeps them as worker entries.
struct Violation {uint32_t counter=0;Phase phase=Phase::Outside;uint64_t frame=0,caller=0;bool caller_known=false,live=false,worker_only=false;};
struct Sample {Phase ended=Phase::Outside;std::vector<Violation> violations;std::vector<uint32_t> unreadable;};

// Registered shared counters, sampled at every phase boundary. A change is
// charged to the phase that just ended. local_errors counts local-phase
// changes in a running world only.
class Counters {
public:
    static constexpr uint32_t max_width=64,capacity=32;
    static constexpr size_t max_name=47;
    uint32_t add(const std::string& name,uint64_t address,uint32_t width,const void* owner,const Reader& read){
        if(name.empty()||name.size()>max_name||name.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789._-")!=std::string::npos)
            throw std::invalid_argument("Trace counter name must be 1-47 characters of a-z, 0-9, '.', '_' or '-'");
        if(!address)throw std::invalid_argument("Trace counter "+name+" has no address");
        if(!width||width>max_width)throw std::invalid_argument("Trace counter "+name+" width must be 1-64 bytes");
        uint32_t active=0;
        for(const auto& counter:items_){
            if(!counter.active)continue;
            ++active;
            if(counter.name==name)throw std::invalid_argument("Trace counter name is already registered: "+name);
        }
        if(active>=capacity)throw std::invalid_argument("Trace counter register is full");
        Counter counter;counter.name=name;counter.address=address;counter.width=width;counter.owner=owner;
        counter.last.resize(width);
        if(!read(address,counter.last.data(),width))throw std::invalid_argument("Trace counter "+name+" address is not readable");
        items_.push_back(std::move(counter));
        return uint32_t(items_.size()-1);
    }
    bool valid(uint32_t id,const void* owner)const{return id<items_.size()&&items_[id].active&&items_[id].owner==owner;}
    // Hooks call this before and after the write: a sample that runs between
    // the two still finds the caller in the window that sees the change.
    void note_caller(uint32_t id,uint64_t caller,bool main=true){
        if(id>=items_.size())return;
        auto& counter=items_[id];counter.caller=caller;counter.caller_fresh=true;counter.main_fresh=counter.main_fresh||main;
    }
    void begin_call(uint32_t id,uint64_t caller,bool main){
        if(id>=items_.size())return;
        note_caller(id,caller,main);++(main?items_[id].open_main:items_[id].open_worker);
    }
    void end_call(uint32_t id,uint64_t caller,bool main){
        if(id>=items_.size())return;
        note_caller(id,caller,main);auto& open=main?items_[id].open_main:items_[id].open_worker;if(open)--open;
    }
    Sample sample(Phase ended,uint64_t frame,bool live,const Reader& read){
        Sample out;out.ended=ended;
        std::vector<uint8_t> now;
        for(uint32_t i=0;i<items_.size();++i){
            auto& counter=items_[i];
            if(!counter.active)continue;
            now.resize(counter.width);
            if(!read(counter.address,now.data(),counter.width)){++counter.read_failures;out.unreadable.push_back(i);reset_fresh(counter);continue;}
            if(now!=counter.last){
                counter.last=now;++counter.changes[size_t(ended)];
                if(local_only(ended)){
                    const bool worker_only=counter.caller_fresh&&!counter.main_fresh;
                    if(live&&!worker_only)++counter.local_errors;
                    out.violations.push_back({i,ended,frame,counter.caller,counter.caller_fresh,live,worker_only});
                }
            }
            reset_fresh(counter);
        }
        return out;
    }
    // Retired owners keep their rows in the dump but are no longer sampled.
    size_t retire(const void* owner){
        size_t count=0;
        for(auto& counter:items_)if(counter.active&&counter.owner==owner){counter.active=false;++count;}
        return count;
    }
    const std::vector<Counter>& items()const{return items_;}
    Json json()const{
        Json out=Json::array();
        for(uint32_t i=0;i<items_.size();++i){
            const auto& counter=items_[i];Json changes=Json::object();
            for(size_t phase=0;phase<phase_count;++phase)if(counter.changes[phase])changes[phase_name(Phase(phase))]=counter.changes[phase];
            out.push_back({{"id",i},{"name",counter.name},{"width",counter.width},{"active",counter.active},{"changes",changes},
                {"local_errors",counter.local_errors},{"read_failures",counter.read_failures}});
        }
        return out;
    }
private:
    static void reset_fresh(Counter& counter){counter.caller_fresh=counter.open_main+counter.open_worker>0;counter.main_fresh=counter.open_main>0;}
    std::vector<Counter> items_;
};

// The tick anatomy state machine of the game thread plus the ring. The caller
// serializes access; main-thread calls carry the phase, worker entries do not.
class Tracker {
public:
    explicit Tracker(size_t slots=65536):ring_(slots){}
    Counters counters;
    Phase phase()const{return phase_;}
    uint64_t frame()const{return frame_;}
    uint64_t step()const{return step_;}
    bool live()const{return live_;}
    int32_t system()const{return system_;}
    const Systems& systems()const{return systems_;}
    const Ring& ring()const{return ring_;}
    // One original Go starts: the step tick it runs (0 outside the step
    // driver) and its system array.
    Sample begin_go(uint64_t tick,const Systems& game_systems,const Reader& read){
        auto out=enter(Phase::Systems,read);
        ++frame_;step_=tick;systems_=game_systems;main_sequence_=0;worker_sequence_=0;system_=-1;
        return out;
    }
    Sample enter(Phase next,const Reader& read){
        auto out=counters.sample(phase_,frame_,live_,read);
        phase_=next;if(next!=Phase::Systems)system_=-1;
        return out;
    }
    void set_system(int32_t index){system_=index;}
    // Whether a world is loaded and running; read once per frame after begin_go,
    // so the previous frame's last phase is charged with its own state.
    void set_live(bool value){live_=value;}
    Entry stamp(bool main)const{
        Entry entry;entry.frame=frame_;entry.step=step_;entry.main=main;entry.live=live_;
        entry.phase=main?phase_:Phase::Worker;entry.system=main?system_:-1;
        return entry;
    }
    // Main and worker entries count separately, so the main-thread order of a
    // frame does not depend on worker timing.
    void push(Entry entry){entry.sequence=entry.main?main_sequence_++:worker_sequence_++;ring_.push(entry);}
    Json dump(const std::string& reason)const{
        const auto entries=ring_.ordered();
        Json rows=Json::array();for(const auto& entry:entries)rows.push_back(entry_json(entry));
        // A frame is complete when its first entry is still retained.
        uint64_t complete=0;
        if(!entries.empty())complete=ring_.overwritten()?entries.front().frame+1:entries.front().frame;
        return {{"schema","mt2-tick-trace-v1"},{"reason",reason},{"frame",frame_},{"step",step_},{"phase",phase_name(phase_)},{"live",live_},
            {"capacity",ring_.capacity()},{"retained",ring_.size()},{"overwritten",ring_.overwritten()},
            {"complete_from_frame",complete},{"systems",systems_.json()},{"systems_truncated",systems_.truncated},
            {"counters",counters.json()},{"entries",rows}};
    }
private:
    Ring ring_;
    Systems systems_;
    Phase phase_=Phase::Outside;
    uint64_t frame_=0,step_=0;
    uint32_t main_sequence_=0,worker_sequence_=0;
    int32_t system_=-1;
    bool live_=false;
};
}
