#include "determinism_tick_trace.h"
#include "determinism_presentation_rng.h"
#include "sdk/native_trace_draft.h"
#include <cstring>
#include <iostream>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>

namespace t=mt2fw::mt2::determinism::tick_trace;
namespace {
int checks=0;
void need(bool value,const char* cause){++checks;if(!value)throw std::runtime_error(cause);}
template<class F>bool rejects(F&& call){try{call();}catch(const std::invalid_argument&){return true;}return false;}

// Fake game memory: exact base address to bytes. Unknown addresses fail.
std::map<uint64_t,std::vector<uint8_t>> memory;
bool read(uint64_t address,void* out,size_t bytes){
    const auto found=memory.find(address);
    if(found==memory.end()||found->second.size()<bytes)return false;
    std::memcpy(out,found->second.data(),bytes);return true;
}
void store(uint64_t address,uint32_t value){memory[address].resize(4);std::memcpy(memory[address].data(),&value,4);}
const t::Reader reader=read;

void check_phases(){
    need(std::string(t::phase_name(t::Phase::TaskDrain))=="task_drain","phase name differs");
    unsigned local=0;
    for(size_t i=0;i<t::phase_count;++i)local+=t::local_only(t::Phase(i));
    need(local==3&&t::local_only(t::Phase::Ui)&&t::local_only(t::Phase::Draw)&&t::local_only(t::Phase::Present),"local phases are Ui, Draw and Present");
    need(!t::local_only(t::Phase::Systems)&&!t::local_only(t::Phase::Command)&&!t::local_only(t::Phase::Worker),"simulation phases are not local");
}
// MT2FW_MT2_TickPhase returns thread_phase; the Default RNG routing keeps a draw
// shared exactly where the SDK classification says shared.
void check_tick_phase(){
    const uint32_t sdk[]={MT2FW_MT2_TRACE_OUTSIDE,MT2FW_MT2_TRACE_SYSTEMS,MT2FW_MT2_TRACE_SIMULATION,MT2FW_MT2_TRACE_TASK_DRAIN,MT2FW_MT2_TRACE_FRAMEWORK,
        MT2FW_MT2_TRACE_UI,MT2FW_MT2_TRACE_DRAW,MT2FW_MT2_TRACE_PRESENT,MT2FW_MT2_TRACE_COMMAND,MT2FW_MT2_TRACE_WORKER};
    need(std::size(sdk)==t::phase_count,"SDK names every trace phase");
    unsigned shared=0;
    for(size_t i=0;i<t::phase_count;++i){
        const auto phase=t::Phase(i);
        need(uint32_t(phase)==sdk[i],"SDK phase value differs from the trace phase");
        need(t::thread_phase(true,phase)==phase&&t::thread_phase(false,phase)==t::Phase::Worker,"game thread reports its phase, other threads Worker");
        need(t::shared_phase(phase)==MT2FW_MT2_TICK_PHASE_SHARED(uint32_t(phase)),"SDK shared phases differ from the trace rule");
        shared+=t::shared_phase(phase);
        for(const bool main:{true,false}){
            const auto reported=t::thread_phase(main,phase);
            need(mt2fw::mt2::determinism::presentation::shared_draw(main,t::shared_phase(reported),false)==MT2FW_MT2_TICK_PHASE_SHARED(uint32_t(reported)),
                "Default RNG routing differs from the SDK tick phase classification");
        }
    }
    need(shared==2&&t::shared_phase(t::Phase::Simulation)&&t::shared_phase(t::Phase::TaskDrain),"shared phases are Simulation and TaskDrain");
    need(!t::shared_phase(t::Phase::Ui)&&!t::shared_phase(t::Phase::Framework)&&!t::shared_phase(t::Phase::Command)&&!t::shared_phase(t::Phase::Worker),"UI, Framework, Command and Worker are local");
}
void check_sites(){
    const uint64_t pass[]={0x1000,0,0x95f8bf,0x95f93a};
    const auto first=t::locate(pass,4);
    need(first.site==t::Site::SystemPass&&first.frame==2,"innermost Go return site names the first system pass");
    const uint64_t mode[]={0x5,0x95f92b};
    need(t::locate(mode,2).site==t::Site::Mode&&t::locate(mode,2).frame==1,"Mode return site");
    const uint64_t screen[]={0x95f93a};
    need(t::locate(screen,1).site==t::Site::Screen,"Screen return site");
    const uint64_t late[]={0x95f957,0x95f8bf};
    need(t::locate(late,2).site==t::Site::LatePass,"late pass return site comes first");
    const uint64_t none[]={0x1,0x2};
    need(t::locate(none,2).site==t::Site::None,"stack without a Go site");
    need(t::locate(nullptr,0).site==t::Site::None,"empty stack");
}
t::Systems game_systems(){t::Systems systems;systems.add(0x500000);systems.add(0);systems.add(0xa413b0);systems.add(0x600000);return systems;}
void check_systems(){
    auto systems=game_systems();
    need(systems.index_of(0xa413b0)==2&&systems.index_of(0x600000)==3,"system index is the array position");
    need(systems.index_of(0)==-1&&systems.index_of(0x123)==-1,"inactive and unknown entries have no index");
    t::Systems full;for(uint64_t i=0;i<t::Systems::capacity+1;++i)full.add(i+1);
    need(full.count==t::Systems::capacity&&full.truncated,"system array is bounded");
    // The system index sequence of a tick is the same in every tick.
    memory.clear();t::Tracker tracker(64);
    std::vector<std::vector<int32_t>> ticks;
    for(int tick=0;tick<3;++tick){
        tracker.begin_go(0,game_systems(),reader);
        std::vector<int32_t> sequence;
        sequence.push_back(tracker.stamp(true).system);
        tracker.set_system(tracker.systems().index_of(0xa413b0));sequence.push_back(tracker.stamp(true).system);
        tracker.set_system(-1);sequence.push_back(tracker.stamp(true).system);
        tracker.enter(t::Phase::Simulation,reader);sequence.push_back(tracker.stamp(true).system);
        ticks.push_back(sequence);
        tracker.enter(t::Phase::Outside,reader);
    }
    need(ticks[0]==std::vector<int32_t>{-1,2,-1,-1},"Timer scope names its system in the first pass only");
    need(ticks[1]==ticks[0]&&ticks[2]==ticks[0],"system index sequence is stable per tick");
    tracker.begin_go(0,game_systems(),reader);tracker.set_system(2);tracker.enter(t::Phase::Ui,reader);
    need(tracker.stamp(true).system==-1,"leaving Systems clears the system");
    need(tracker.stamp(false).phase==t::Phase::Worker&&tracker.stamp(false).system==-1,"worker entries carry no game-thread phase");
}
void check_counters(){
    memory.clear();store(0x100,1);store(0x200,7);
    t::Tracker tracker(64);
    const int owner=0;
    const auto ids=tracker.counters.add("test.ids",0x100,4,&owner,reader);
    need(ids==0&&tracker.counters.valid(ids,&owner)&&!tracker.counters.valid(ids,nullptr),"counter belongs to its owner");
    need(rejects([&]{tracker.counters.add("test.ids",0x200,4,&owner,reader);}),"duplicate name rejected");
    need(rejects([&]{tracker.counters.add("Test",0x200,4,&owner,reader);}),"upper-case name rejected");
    need(rejects([&]{tracker.counters.add("",0x200,4,&owner,reader);}),"empty name rejected");
    need(rejects([&]{tracker.counters.add(std::string(48,'a'),0x200,4,&owner,reader);}),"long name rejected");
    need(rejects([&]{tracker.counters.add("test.wide",0x200,65,&owner,reader);}),"width over 64 rejected");
    need(rejects([&]{tracker.counters.add("test.zero",0x200,0,&owner,reader);}),"zero width rejected");
    need(rejects([&]{tracker.counters.add("test.null",0,4,&owner,reader);}),"null address rejected");
    need(rejects([&]{tracker.counters.add("test.gone",0x300,4,&owner,reader);}),"unreadable address rejected");

    tracker.begin_go(9,game_systems(),reader);tracker.set_live(true);
    store(0x100,2);
    auto sample=tracker.enter(t::Phase::Simulation,reader);
    need(sample.ended==t::Phase::Systems&&sample.violations.empty(),"Systems change is not a local error");
    store(0x100,3);tracker.enter(t::Phase::Ui,reader);
    store(0x100,4);
    sample=tracker.enter(t::Phase::Draw,reader);
    need(sample.violations.size()==1&&sample.violations[0].phase==t::Phase::Ui&&!sample.violations[0].caller_known&&sample.violations[0].frame==1,
        "Ui change is a local error without an observed caller");
    tracker.counters.note_caller(ids,0x4321);store(0x100,5);
    sample=tracker.enter(t::Phase::Present,reader);
    need(sample.violations.size()==1&&sample.violations[0].phase==t::Phase::Draw&&sample.violations[0].caller_known&&sample.violations[0].caller==0x4321,
        "Draw change carries the noted caller");
    sample=tracker.enter(t::Phase::Outside,reader);
    need(sample.violations.empty(),"unchanged counter reports nothing");
    tracker.counters.note_caller(ids,0x99);tracker.enter(t::Phase::Ui,reader);store(0x100,6);
    sample=tracker.enter(t::Phase::Outside,reader);
    need(sample.violations.size()==1&&!sample.violations[0].caller_known,"a caller noted in an earlier window does not count");
    const auto& counter=tracker.counters.items()[ids];
    need(counter.changes[size_t(t::Phase::Systems)]==1&&counter.changes[size_t(t::Phase::Simulation)]==1&&
        counter.changes[size_t(t::Phase::Ui)]==2&&counter.changes[size_t(t::Phase::Draw)]==1&&counter.local_errors==3,"per-phase deltas");
    need(sample.violations[0].live,"running-world change is marked live");
    // Title screen, menus and world creation: the change is noted, not counted.
    tracker.set_live(false);tracker.enter(t::Phase::Ui,reader);store(0x100,7);
    sample=tracker.enter(t::Phase::Outside,reader);
    need(sample.violations.size()==1&&!sample.violations[0].live&&tracker.counters.items()[ids].local_errors==3&&
        tracker.counters.items()[ids].changes[size_t(t::Phase::Ui)]==3,"change outside a running world is no local error");
    need(!tracker.stamp(true).live,"entries carry the world state");
    tracker.set_live(true);
    // A worker-thread call during a game-thread Ui window is no local error.
    tracker.enter(t::Phase::Ui,reader);tracker.counters.note_caller(ids,0x77,false);store(0x100,8);
    sample=tracker.enter(t::Phase::Outside,reader);
    need(sample.violations.size()==1&&sample.violations[0].worker_only&&sample.violations[0].caller==0x77&&
        tracker.counters.items()[ids].local_errors==3,"worker-only change is not counted as a local error");
    tracker.enter(t::Phase::Ui,reader);tracker.counters.note_caller(ids,0x77,false);tracker.counters.note_caller(ids,0x88,true);store(0x100,9);
    sample=tracker.enter(t::Phase::Outside,reader);
    need(sample.violations.size()==1&&!sample.violations[0].worker_only&&tracker.counters.items()[ids].local_errors==4,
        "a game-thread call in the same window keeps the local error");
    // A worker call that spans a phase boundary writes after the sample; the next window still knows its caller.
    tracker.enter(t::Phase::Ui,reader);tracker.counters.begin_call(ids,0x55,false);
    sample=tracker.enter(t::Phase::Outside,reader);need(sample.violations.empty(),"no change before the in-flight write");
    tracker.enter(t::Phase::Ui,reader);store(0x100,10);
    sample=tracker.enter(t::Phase::Outside,reader);
    need(sample.violations.size()==1&&sample.violations[0].caller_known&&sample.violations[0].worker_only&&sample.violations[0].caller==0x55&&
        tracker.counters.items()[ids].local_errors==4,"an in-flight call keeps its caller across a phase boundary");
    tracker.counters.end_call(ids,0x55,false);tracker.enter(t::Phase::Ui,reader);
    need(!tracker.counters.items()[ids].caller_fresh&&!tracker.counters.items()[ids].open_worker,"a returned call no longer marks later windows");
    memory.erase(0x100);
    sample=tracker.enter(t::Phase::Systems,reader);
    need(sample.unreadable==std::vector<uint32_t>{ids}&&tracker.counters.items()[ids].read_failures==1,"unreadable counter is reported");
    store(0x100,6);
    need(tracker.counters.retire(&owner)==1&&!tracker.counters.valid(ids,&owner),"retired owner loses its counter");
    store(0x100,99);tracker.enter(t::Phase::Ui,reader);
    need(tracker.enter(t::Phase::Outside,reader).violations.empty(),"retired counter is not sampled");
    need(!rejects([&]{tracker.counters.add("test.ids",0x200,4,&owner,reader);}),"a retired name can be registered again");
    t::Counters full;
    for(uint32_t i=0;i<t::Counters::capacity;++i)full.add("c"+std::to_string(i),0x200,4,nullptr,reader);
    need(rejects([&]{full.add("one.more",0x200,4,nullptr,reader);}),"register is bounded");
}
void check_ring(){
    t::Ring ring(4);
    for(uint64_t i=1;i<=6;++i){t::Entry entry;entry.frame=i;ring.push(entry);}
    const auto ordered=ring.ordered();
    need(ordered.size()==4&&ordered.front().frame==3&&ordered.back().frame==6&&ring.overwritten()==2,"ring keeps the newest entries in order");
    t::Ring one(0);t::Entry entry;one.push(entry);
    need(one.capacity()==1&&one.size()==1,"zero capacity becomes one");
}
void check_dump(){
    memory.clear();store(0x100,1);
    t::Tracker tracker(3);
    tracker.counters.add("game.default_rng",0x100,4,nullptr,reader);
    for(uint64_t frame=1;frame<=2;++frame){
        tracker.begin_go(40+frame,game_systems(),reader);tracker.set_live(true);
        auto entry=tracker.stamp(true);entry.helper=0xa068a0;entry.caller=0x1700aa;entry.state={1,2,3,4};entry.extra=5;tracker.push(entry);
        auto worker=tracker.stamp(false);worker.helper=0xa06600;tracker.push(worker);
        tracker.enter(t::Phase::Ui,reader);store(0x100,uint32_t(frame+1));
        auto seed=tracker.stamp(true);seed.kind=t::Kind::Seed;seed.helper=0xa06770;tracker.push(seed);
        tracker.enter(t::Phase::Outside,reader);
    }
    const auto out=tracker.dump("request");
    need(out.at("schema")=="mt2-tick-trace-v1"&&out.at("reason")=="request"&&out.at("frame")==2&&out.at("step")==42&&out.at("live")==true,"dump header");
    need(out.at("retained")==3&&out.at("overwritten")==3&&out.at("complete_from_frame")==3,"overwritten first frame is not complete");
    const auto& entries=out.at("entries");
    need(entries.size()==3&&entries[0].at("frame")==2&&entries[0].at("phase")=="systems"&&entries[0].at("sequence")==0&&
        entries[0].at("caller_rva")==0x1700aa&&entries[0].at("state")==t::Json::array({1,2,3,4})&&entries[0].at("extra")==5&&
        entries[0].at("kind")=="draw"&&entries[0].at("live")==true,"main draw entry");
    need(entries[1].at("phase")=="worker"&&entries[1].at("main")==false&&entries[1].at("sequence")==0,"worker entries count on their own");
    need(entries[2].at("phase")=="ui"&&entries[2].at("sequence")==1&&entries[2].at("kind")=="seed"&&entries[2].at("helper")==0xa06770,
        "seed entry; main sequence skips worker entries");
    const auto& counter=out.at("counters").at(0);
    need(counter.at("name")=="game.default_rng"&&counter.at("changes").at("ui")==2&&counter.at("local_errors")==2,"counter deltas in dump");
    need(out.at("systems").size()==4&&out.at("systems")[2]==0xa413b0,"dump names the system array");
}
void check_cost(){
    t::Cost cost;
    need(cost.json(1000000).at("share")==0.0&&cost.json(1000000).at("trace_mean_us")==0.0,"empty cost");
    cost.add(10,1000,4,1);cost.add(30,1000,6,3);
    const auto out=cost.json(1000000);
    need(out.at("frames")==2&&out.at("trace_mean_us")==20.0&&out.at("trace_max_us")==30.0&&out.at("frame_mean_us")==1000.0&&out.at("share")==0.02,
        "cost in microseconds and share of the frame");
    need(out.at("entries_mean")==5.0&&out.at("walks_mean")==2.0,"entries and stack walks per frame");
    need(cost.json(0).at("trace_mean_us")==0.0,"unknown counter frequency reports zero time");
    t::Cost parts;parts.add(10,1000,0,0,{4,2,1});parts.add(30,1000,0,0,{8,0,3});
    const auto split=parts.json(1000000);
    need(split.at("walk_mean_us")==6.0&&split.at("walk_max_us")==8.0&&split.at("log_mean_us")==1.0&&split.at("log_max_us")==2.0&&
        split.at("world_mean_us")==2.0&&split.at("world_max_us")==3.0,"walk, log and world parts of the trace time");
    t::RouteCensus census;
    need(census.empty()&&census.summary().at("phases").empty(),"empty census");
    census.add(0xa068a0,0x16e430,t::Phase::Ui,true,false);census.add(0xa068a0,0x16e430,t::Phase::Ui,true,false);
    census.add(0xa06a60,0x3a6277,t::Phase::Simulation,true,true);census.add(0xa06600,0x42ed42,t::Phase::Worker,false,false);
    need(census.total(t::Phase::Ui,false)==2&&census.total(t::Phase::Simulation,true)==1&&census.total(t::Phase::Worker,false)==1&&census.rows()==3,
        "census counts per phase, route and site");
    const auto routes=census.json();
    need(routes.at("phases").at("ui").at("local")==2&&routes.at("phases").at("simulation").at("shared")==1&&routes.at("rows").size()==3,"census summary and rows");
    bool listed=false;
    for(const auto& row:routes.at("rows"))listed=listed||(row.at("return_rva")==0x16e430&&row.at("phase")=="ui"&&row.at("thread")=="game"&&row.at("route")=="local"&&row.at("count")==2);
    need(listed,"census row names site, phase, thread and route");
    for(uint64_t i=0;i<t::RouteCensus::capacity+5;++i)census.add(0xa06920,0x500000+i,t::Phase::Draw,true,false);
    need(census.rows()==t::RouteCensus::capacity&&census.overflow()==8&&census.total(t::Phase::Draw,false)==t::RouteCensus::capacity+5,"census row limit counts the rest");
    census.clear();need(census.empty(),"cleared census");
    need(std::string(t::kind_name(t::Kind::Seed))=="seed"&&std::string(t::kind_name(t::Kind::Observe))=="observe","kind names");
}
}

int main()try{
    check_phases();check_tick_phase();check_sites();check_systems();check_counters();check_ring();check_dump();check_cost();
    std::cout<<checks<<" tick anatomy, counter register and trace ring checks passed\n";return 0;
}catch(const std::exception& error){std::cerr<<error.what()<<"\n";return 1;}
