#include "determinism_presentation_rng.h"
#include <array>
#include <iostream>
#include <memory>
#include <set>
#include <vector>
#include <stdexcept>
#include <utility>

namespace p=mt2fw::mt2::determinism::presentation;
namespace {
int checks=0;
void need(bool value,const char* cause){++checks;if(!value)throw std::runtime_error(cause);}
constexpr std::array<std::pair<uintptr_t,uintptr_t>,p::digital_site_count> sites{{
    {0xa06a60,0x171829},{0xa06a60,0x171844},{0xa068a0,0x1700aa}}};
// Visual calls the trace runs saw only in UI and Framework phases; the phase rule covers them.
constexpr std::array<std::pair<uintptr_t,uintptr_t>,14> phase_covered{{
    {0xa068a0,0x16e430},{0xa06920,0x16ead8},{0xa068a0,0x17ab71},{0xa06920,0x17ab59},
    {0xa069b0,0x16f919},{0xa06cb0,0x16f934},{0xa06a60,0x169073},{0xa068a0,0x16db97},
    {0xa06a60,0x16fafe},{0xa06cb0,0x16fb19},{0xa06a60,0x16fb36},{0xa06cb0,0x16fbcf},
    {0xa06a60,0x16fbec},{0xa06a60,0x1715d7}}};
}

int main()try{
    std::set<unsigned> seen;
    for(unsigned i=0;i<sites.size();++i){
        const auto index=p::digital_site(sites[i].first,sites[i].second);
        need(index==i,"listed digital site maps to another index");
        seen.insert(index);
    }
    need(seen.size()==p::digital_site_count,"digital site indexes are not distinct");
    for(const auto& [helper,caller]:phase_covered)need(p::digital_site(helper,caller)==p::digital_site_count,"a phase-covered visual call is still on the exception list");
    // The title transition spin draw on the main thread gets the local source.
    need(p::digital_site(0xa068a0,0x1700aa)==2,"transition spin draw is not a digital site");
    // Nearby return addresses and other helpers at the same address keep the Default source.
    need(p::digital_site(0xa068a0,0x1700a9)==p::digital_site_count,"preceding byte matched transition spin");
    need(p::digital_site(0xa068a0,0x1700ab)==p::digital_site_count,"following byte matched transition spin");
    need(p::digital_site(0xa06920,0x1700aa)==p::digital_site_count,"other helper matched transition spin");
    need(p::digital_site(0xa069b0,0x1700aa)==p::digital_site_count,"float helper matched transition spin");
    // The loading worker's world-name draws stay on the Default source.
    need(p::digital_site(0xa068a0,0x2faf91)==p::digital_site_count,"world name draw became a digital site");
    need(p::digital_site(0xa068a0,0x2fafe5)==p::digital_site_count,"world name suffix draw became a digital site");
    need(p::digital_site(0xa068a0,0x88ac53)==p::digital_site_count,"name list draw became a digital site");
    need(p::digital_site(0,0)==p::digital_site_count,"empty call matched a digital site");

    // Load rule: main-thread Default draws get one local stream per exact pair.
    {
        // Two elements of one array: separate unused locals may share a slot
        // under optimization, which would make the source test meaningless.
        std::array<int,2> sources{};void* const def=&sources[0];void* const other_rng=&sources[1];
        std::vector<std::pair<void*,uint64_t>> seeds;
        auto init=[&](void* target,uint64_t seed){seeds.emplace_back(target,seed);};
        auto rule=std::make_unique<p::LoadRule>();
        need(!rule->active()&&!rule->select(1,0xa068a0,0x1700aa,def,def,init),"inactive load rule moved a draw");
        bool rejected=false;try{rule->begin(0);}catch(const std::exception&){rejected=true;}
        need(rejected&&!rule->active(),"load rule opened without a main thread");
        rule->begin(7);
        rejected=false;try{rule->begin(7);}catch(const std::exception&){rejected=true;}
        need(rejected,"load rule opened twice");
        need(!rule->select(8,0xa068a0,0x1700aa,def,def,init),"loading thread draw left the shared source");
        need(!rule->drained_worker(8,false),"a loading thread before the first drain lost the shared source");
        need(rule->drained_worker(8,true),"a worker draw after the first loading drain kept the shared source");
        need(!rule->drained_worker(7,true),"the main thread left the load rule after the first loading drain");
        need(!rule->select(7,0xa068a0,0x1700aa,other_rng,def,init),"non-Default main-thread source was moved");
        need(seeds.empty()&&rule->used==0,"rejected draws created a stream");
        auto* spin=rule->select(7,0xa068a0,0x1700aa,def,def,init);
        need(spin&&spin==&rule->streams[0]&&seeds.size()==1&&seeds[0].first==&spin->random&&
            seeds[0].second==p::LoadRule::stream_seed(0xa068a0,0x1700aa),"first main-thread draw lacks its seeded pair stream");
        need(rule->select(7,0xa068a0,0x1700aa,def,def,init)==spin&&seeds.size()==1&&spin->count.attempted==2,"same pair did not reuse its stream");
        auto* other=rule->select(7,0xa06a60,0x1700aa,def,def,init);
        need(other&&other!=spin&&seeds.size()==2&&seeds[1].second!=seeds[0].second,"other helper at the same return shared a stream");
        need(p::LoadRule::stream_seed(0xa068a0,0x1700aa)!=p::LoadRule::stream_seed(0xa068a0,0x1700ab),"neighbouring returns share a seed");
        need(!rule->complete(),"attempted draws were reported complete");
        spin->count.completed+=2;++other->count.completed;
        need(rule->complete(),"completed draws were reported incomplete");
        for(uintptr_t caller=0;rule->used<p::LoadRule::capacity;++caller)
            if(auto* stream=rule->select(7,0xa06920,0x200000+caller,def,def,init))++stream->count.completed;
        auto* overflow=rule->select(7,0xa06920,0x300000,def,def,init);
        need(overflow==&rule->overflow&&rule->overflow_draws==1&&seeds.back().second==p::LoadRule::seed,"pair beyond capacity lacks the reported overflow stream");
        need(rule->select(7,0xa06920,0x300001,def,def,init)==&rule->overflow&&rule->overflow_draws==2&&
            rule->overflow.count.initialized==1,"overflow stream was seeded twice");
        rule->end();
        need(!rule->active()&&!rule->select(7,0xa068a0,0x1700aa,def,def,init),"closed load rule moved a draw");
        need(!rule->drained_worker(8,true),"a closed load rule routed a worker");
        rule->begin(9);
        need(rule->used==0&&rule->overflow_draws==0&&rule->overflow.count.attempted==0,"reopened load rule kept old streams");
        const auto before=seeds.size();
        need(rule->select(9,0xa068a0,0x1700aa,def,def,init)==&rule->streams[0]&&seeds.size()==before+1&&
            seeds.back().second==p::LoadRule::stream_seed(0xa068a0,0x1700aa),"reopened load rule did not reseed its stream");
    }
    // Phase rule: shared only inside GameUpdate or the drain on the game thread, or on the admitted worker.
    need(p::shared_draw(true,true,false)&&!p::shared_draw(true,false,false)&&!p::shared_draw(true,false,true),"game-thread phase decides alone");
    need(p::shared_draw(false,false,true)&&!p::shared_draw(false,true,false),"workers share only while running the admitted plan");
    {
        std::vector<std::pair<void*,uint64_t>> seeds;
        auto init=[&](void* target,uint64_t seed){seeds.emplace_back(target,seed);};
        auto streams=std::make_unique<p::PhaseStreams>();
        bool rejected=false;try{streams->select(0,0xa068a0,0x16e430,init);}catch(const std::exception&){rejected=true;}
        need(rejected&&seeds.empty(),"phase stream accepted epoch zero");
        auto& first=streams->select(1,0xa068a0,0x16e430,init);
        need(&first==&streams->streams[0]&&seeds.size()==1&&seeds[0].second==p::PhaseStreams::stream_seed(0xa068a0,0x16e430),"first draw lacks its seeded pair stream");
        need(&streams->select(1,0xa068a0,0x16e430,init)==&first&&seeds.size()==1&&first.count.attempted==2,"same pair did not reuse its stream");
        need(&streams->select(1,0xa06920,0x16e430,init)!=&first&&seeds.size()==2,"other helper shared a stream");
        need(p::PhaseStreams::stream_seed(0xa068a0,0x16e430)!=p::LoadRule::stream_seed(0xa068a0,0x16e430),"phase and load streams share a seed");
        auto& again=streams->select(2,0xa068a0,0x16e430,init);
        need(&again==&streams->streams[0]&&streams->used==1&&seeds.size()==3&&again.count.attempted==1,"a new epoch did not reseed the streams");
        for(uintptr_t caller=0;streams->used<p::PhaseStreams::capacity;++caller)streams->select(2,0xa06920,0x200000+caller,init);
        auto& overflow=streams->select(2,0xa06920,0x300000,init);
        need(&overflow==&streams->overflow&&streams->overflow_draws==1&&seeds.back().second==p::PhaseStreams::seed,"pair beyond capacity lacks the overflow stream");
    }
    std::cout<<checks<<" digital RNG site checks passed\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
