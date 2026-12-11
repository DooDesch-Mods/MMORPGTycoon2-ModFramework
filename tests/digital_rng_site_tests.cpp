#include "determinism_presentation_rng.h"
#include <array>
#include <iostream>
#include <set>
#include <stdexcept>
#include <utility>

namespace p=mt2fw::mt2::determinism::presentation;
namespace {
int checks=0;
void need(bool value,const char* cause){++checks;if(!value)throw std::runtime_error(cause);}
constexpr std::array<std::pair<uintptr_t,uintptr_t>,p::digital_site_count> sites{{
    {0xa068a0,0x16e430},{0xa06920,0x16ead8},{0xa068a0,0x17ab71},{0xa06920,0x17ab59},
    {0xa069b0,0x16f919},{0xa06cb0,0x16f934},{0xa06a60,0x169073},{0xa068a0,0x16db97},
    {0xa06a60,0x16fafe},{0xa06cb0,0x16fb19},{0xa06a60,0x16fb36},{0xa06cb0,0x16fbcf},
    {0xa06a60,0x16fbec},{0xa06a60,0x1715d7},{0xa06a60,0x171829},{0xa06a60,0x171844},
    {0xa068a0,0x1700aa}}};
}

int main()try{
    std::set<unsigned> seen;
    for(unsigned i=0;i<sites.size();++i){
        const auto index=p::digital_site(sites[i].first,sites[i].second);
        need(index==i,"listed digital site maps to another index");
        seen.insert(index);
    }
    need(seen.size()==p::digital_site_count,"digital site indexes are not distinct");
    // The title transition spin draw on the main thread gets the local source.
    need(p::digital_site(0xa068a0,0x1700aa)==16,"transition spin draw is not a digital site");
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
    std::cout<<checks<<" digital RNG site checks passed\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
