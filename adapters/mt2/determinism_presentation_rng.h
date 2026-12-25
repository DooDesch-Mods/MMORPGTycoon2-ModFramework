#pragma once
#include <array>
#include <atomic>
#include <cstdint>
#include <stdexcept>

namespace mt2fw::mt2::determinism::presentation {
enum class Site : unsigned { Other, Window, Meter };
inline Site site(uintptr_t return_rva) noexcept {
    if(return_rva==0x8239ff)return Site::Window;
    if(return_rva==0x8497bb)return Site::Meter;
    return Site::Other;
}
struct RandomState { std::array<uint64_t,4> s{};int32_t p=0; };
static_assert(sizeof(RandomState)==40 && alignof(RandomState)==8);
struct Local { RandomState random;uint64_t generation=0; };
struct Counters {
    std::atomic<uint64_t> matched{0},nondefault{0},initialized{0},attempted{0},completed{0};
};
struct Selection { void* source;Counters* count=nullptr; };
struct BuildingWidgetQuery {
    bool active=false;
    bool matches(uintptr_t helper,uintptr_t caller)const noexcept {
        return active&&helper==0xa078e0&&caller==0xdb722;
    }
};
template<class Initialize>
Selection select_building_widget(bool armed,uint64_t generation,const BuildingWidgetQuery& query,
    uintptr_t helper,uintptr_t caller,void* source,void* expected,Local& local,
    Counters& count,Initialize&& initialize){
    if(!armed||!query.matches(helper,caller))return {source};
    ++count.matched;
    if(source!=expected){++count.nondefault;return {source};}
    if(!generation)throw std::runtime_error("Building widget RNG generation is zero");
    if(local.generation!=generation){
        initialize(&local.random,uint64_t{0x4d543242574944});
        local.generation=generation;++count.initialized;
    }
    ++count.attempted;return {&local.random,&count};
}

// Scenery preview patterns become explicit captured stroke transforms. Their
// Perlin coefficients belong to that local cursor, not the gameplay RNG.
struct SceneryPattern {
    bool active=false;
    static bool constructor(uintptr_t caller) noexcept {
        return caller==0x5d9e67||caller==0x5da795||caller==0x5da67d;
    }
    bool matches(uintptr_t helper,uintptr_t caller) const noexcept {
        return active&&helper==0xa06920&&
            (caller==0xa04c2a||caller==0xa04c3f||caller==0xa04c55);
    }
};
template<class Initialize>
Selection select_scenery_pattern(bool armed,uint64_t generation,const SceneryPattern& query,
    uintptr_t helper,uintptr_t caller,void* source,void* expected,Local& local,
    Counters& count,Initialize&& initialize){
    if(!armed||!query.matches(helper,caller))return {source};
    ++count.matched;
    if(source!=expected){++count.nondefault;return {source};}
    if(!generation)throw std::runtime_error("Scenery pattern RNG generation is zero");
    if(local.generation!=generation){
        initialize(&local.random,uint64_t{0x4d543253435054});
        local.generation=generation;++count.initialized;
    }
    ++count.attempted;return {&local.random,&count};
}

// The Blueprint owns this preview Puppet. Its base constructor randomizes
// only the new Puppet, without advancing the gameplay source.
struct BlueprintPuppet {
    bool active=false;
    bool matches(uintptr_t helper,uintptr_t caller) const noexcept {
        return active&&helper==0xa06a60&&caller==0x3b8cea;
    }
};
template<class Initialize>
Selection select_blueprint_puppet(bool armed,uint64_t generation,const BlueprintPuppet& query,
    uintptr_t helper,uintptr_t caller,void* source,void* expected,Local& local,
    Counters& count,Initialize&& initialize){
    if(!armed||!query.matches(helper,caller))return {source};
    ++count.matched;
    if(source!=expected){++count.nondefault;return {source};}
    if(!generation)throw std::runtime_error("Blueprint Puppet RNG generation is zero");
    if(local.generation!=generation){
        initialize(&local.random,uint64_t{0x4d543242505550});
        local.generation=generation;++count.initialized;
    }
    ++count.attempted;return {&local.random,&count};
}

// Running characters choose a visible jump animation and its next delay.
// These two exact calls do not select movement or gameplay outcomes.
inline bool character_jump_site(uintptr_t helper,uintptr_t caller) noexcept {
    return (helper==0xa068a0&&caller==0x3a6257)||(helper==0xa06a60&&caller==0x3a6277);
}
template<class Initialize>
Selection select_character_jump(bool armed,uint64_t generation,uintptr_t helper,uintptr_t caller,
    void* source,void* expected,Local& local,Counters& count,Initialize&& initialize){
    if(!armed||!character_jump_site(helper,caller))return {source};
    ++count.matched;
    if(source!=expected){++count.nondefault;return {source};}
    if(!generation)throw std::runtime_error("Character jump RNG generation is zero");
    if(local.generation!=generation){
        initialize(&local.random,uint64_t{0x4d543243484a50});
        local.generation=generation;++count.initialized;
    }
    ++count.attempted;return {&local.random,&count};
}

// A Pathfinder task runs on whichever worker takes it, while other workers draw too: during the load window
// next to the map's MapDataIsReady task, and in steps next to the admitted ToonPlan. Its Default draws
// (random points on building pads for depot nodes) come from one stream per Run, seeded from the request the
// task carries, so their values depend neither on the worker nor on the draws of other threads, and the
// shared source does not see them.
struct PathfinderScope {bool active=false;uint64_t key=0,run=0;};
// Words of the native task that are equal on every peer: the request block +0x10..+0x58, the start/goal
// block +0x68..+0x80 and the low word at +0x88. The shard (+0x58, +0x60) and the requester (+0x80) are heap
// pointers; the high word at +0x8c is never written.
inline uint64_t pathfinder_key(const uint8_t* task) noexcept {
    uint64_t hash=1469598103934665603ull;
    const auto mix=[&](size_t begin,size_t end){for(size_t i=begin;i<end;++i){hash^=task[i];hash*=1099511628211ull;}};
    mix(0x10,0x58);mix(0x68,0x80);mix(0x88,0x8c);
    return hash;
}
template<class Initialize>
Selection select_pathfinder(bool armed,uint64_t generation,const PathfinderScope& scope,void* source,void* expected,
    Local& local,Counters& count,Initialize&& initialize){
    if(!armed||!scope.active)return {source};
    ++count.matched;
    if(source!=expected){++count.nondefault;return {source};}
    if(!generation)throw std::runtime_error("Pathfinder RNG generation is zero");
    // Each Run carries a new per-thread token, so the first Default draw of a Run seeds its stream.
    if(local.generation!=scope.run){
        initialize(&local.random,uint64_t{0x4d543250415448}^scope.key^(generation*0x9e3779b97f4a7c15ull));
        local.generation=scope.run;++count.initialized;
    }
    ++count.attempted;return {&local.random,&count};
}

// Exception list of the phase rule: exact visual calls that no trace run has
// shown in a running world, so the rule is not proven to cover them. Each
// return address is paired with its exact helper; nearby or unknown calls
// retain their receiver. The title transition picks its spin direction
// (+/- pi/2) on the main thread while the loading worker draws world content
// from the same Default source. The line, dot, block and camera-target calls
// of the visual helpers ran only in UI and Framework phases in the trace runs,
// where the phase rule gives them local streams.
constexpr unsigned digital_site_count=3;
inline unsigned digital_site(uintptr_t helper,uintptr_t caller) noexcept {
    if(helper==0xa06a60&&caller==0x171829)return 0;
    if(helper==0xa06a60&&caller==0x171844)return 1;
    if(helper==0xa068a0&&caller==0x1700aa)return 2;
    return digital_site_count;
}
// During world load the loading thread keeps the shared Default source, and
// main-thread draws from Default move to local streams. Each exact
// helper/return pair gets its own stream seeded from its RVAs, so a caller
// whose draw count depends on frame timing cannot shift another caller's
// values. Exact digital sites and scoped families keep their own sources.
struct LoadStream {
    uintptr_t helper=0,caller=0;
    RandomState random;
    Counters count;
};
struct LoadRule {
    static constexpr size_t capacity=64;
    static constexpr uint64_t seed=0x4d54324c4f4144;
    std::array<LoadStream,capacity> streams{};
    // Pairs beyond the capacity share this stream and are reported.
    LoadStream overflow;
    size_t used=0;
    uint64_t overflow_draws=0;
    std::atomic<uint64_t> main_thread{0};
    bool active() const noexcept {return main_thread.load(std::memory_order_acquire)!=0;}
    static uint64_t stream_seed(uintptr_t helper,uintptr_t caller) noexcept {return seed^(uint64_t(helper)<<32)^uint64_t(caller);}
    void begin(uint64_t thread){
        if(!thread)throw std::runtime_error("Load RNG rule requires the main thread");
        if(active())throw std::runtime_error("Load RNG rule is already active");
        for(size_t i=0;i<used;++i)reset(streams[i]);
        reset(overflow);used=0;overflow_draws=0;
        main_thread.store(thread,std::memory_order_release);
    }
    void end() noexcept {main_thread.store(0,std::memory_order_release);}
    // From the first task drain of the load window, ToonPlans run one at a time
    // in Subscriber order while other worker tasks still run, and between drains
    // worker tasks run until the bootstrap hold pauses them at its own timing.
    // There a worker draw follows the phase rule (see shared_draw) instead of
    // keeping the shared source, so only the admitted plan draws from it.
    bool drained_worker(uint64_t current_thread,bool drained) const noexcept {
        const auto main=main_thread.load(std::memory_order_acquire);
        return drained&&main&&current_thread!=main;
    }
    // Returns the local stream for a main-thread Default draw, else null.
    // Only the main thread passes the thread check, so the table has one writer.
    template<class Initialize>
    LoadStream* select(uint64_t current_thread,uintptr_t helper,uintptr_t caller,const void* source,const void* expected,Initialize&& initialize){
        const auto main=main_thread.load(std::memory_order_acquire);
        if(!main||current_thread!=main||source!=expected)return nullptr;
        LoadStream* stream=nullptr;
        for(size_t i=0;i<used&&!stream;++i)if(streams[i].helper==helper&&streams[i].caller==caller)stream=&streams[i];
        if(!stream&&used<capacity){stream=&streams[used++];stream->helper=helper;stream->caller=caller;}
        if(!stream){stream=&overflow;++overflow_draws;}
        if(!stream->count.initialized.load()){
            initialize(&stream->random,stream==&overflow?seed:stream_seed(helper,caller));++stream->count.initialized;
        }
        ++stream->count.matched;++stream->count.attempted;return stream;
    }
    bool complete() const noexcept {
        for(size_t i=0;i<used;++i)if(streams[i].count.attempted.load()!=streams[i].count.completed.load())return false;
        return overflow.count.attempted.load()==overflow.count.completed.load();
    }
private:
    static void reset(LoadStream& stream) noexcept {
        stream.helper=stream.caller=0;stream.random={};
        for(auto* value:{&stream.count.matched,&stream.count.nondefault,&stream.count.initialized,&stream.count.attempted,&stream.count.completed})value->store(0);
    }
};
// Outside the load window, in a running world or an armed session, a Default
// draw stays on the shared source only on the game thread inside GameUpdate or
// the task drain, or on the worker running the one admitted ToonPlan. Every
// other draw (Ui, Draw, Present, the system pass, workers at their own timing)
// uses a local stream.
inline bool shared_draw(bool game_thread,bool simulation_or_drain,bool admitted_worker) noexcept {
    return game_thread?simulation_or_drain:admitted_worker;
}
// One local stream per exact helper/return pair on each thread, seeded from
// the pair, so peers that make the same calls draw the same values and one
// caller's draw count cannot shift another caller. A new epoch (session arm,
// or a new running world outside a session) reseeds every stream.
struct PhaseStreams {
    static constexpr size_t capacity=64;
    static constexpr uint64_t seed=0x4d543250484153;
    std::array<LoadStream,capacity> streams{};
    LoadStream overflow;
    size_t used=0;
    uint64_t epoch=0,overflow_draws=0;
    static uint64_t stream_seed(uintptr_t helper,uintptr_t caller) noexcept {return seed^(uint64_t(helper)<<32)^uint64_t(caller);}
    template<class Initialize>
    LoadStream& select(uint64_t current_epoch,uintptr_t helper,uintptr_t caller,Initialize&& initialize){
        if(!current_epoch)throw std::runtime_error("Phase RNG epoch is zero");
        if(epoch!=current_epoch){
            for(size_t i=0;i<used;++i)reset(streams[i]);
            reset(overflow);used=0;overflow_draws=0;epoch=current_epoch;
        }
        LoadStream* stream=nullptr;
        for(size_t i=0;i<used&&!stream;++i)if(streams[i].helper==helper&&streams[i].caller==caller)stream=&streams[i];
        if(!stream&&used<capacity){stream=&streams[used++];stream->helper=helper;stream->caller=caller;}
        if(!stream){stream=&overflow;++overflow_draws;}
        if(!stream->count.initialized.load()){
            initialize(&stream->random,stream==&overflow?seed:stream_seed(helper,caller));++stream->count.initialized;
        }
        ++stream->count.matched;++stream->count.attempted;return *stream;
    }
private:
    static void reset(LoadStream& stream) noexcept {
        stream.helper=stream.caller=0;stream.random={};
        for(auto* value:{&stream.count.matched,&stream.count.nondefault,&stream.count.initialized,&stream.count.attempted,&stream.count.completed})value->store(0);
    }
};
// The original algorithm receives a separate object only at the two shader calls.
// A failed invocation is never repeated on the gameplay source.
template<class Initialize,class Original>
float dispatch(bool enabled,uint64_t generation,Site caller,void* source,void* expected,
               float limit,Local& local,Counters& count,Initialize&& initialize,Original&& original) {
    if(!enabled||caller==Site::Other)return original(source,limit);
    ++count.matched;
    if(source!=expected){++count.nondefault;return original(source,limit);}
    if(!generation)throw std::runtime_error("Presentation RNG generation is zero");
    if(local.generation!=generation){
        initialize(&local.random,uint64_t{0x4d543250524553});
        local.generation=generation;++count.initialized;
    }
    ++count.attempted;
    const float result=original(&local.random,limit);
    ++count.completed;
    return result;
}
}
