#pragma once
#include <cstdint>
#include <optional>

namespace mt2fw::mt2 {
// One input drain is the run of SDL_PollEvent calls the game makes in one frame, ended by a call that returns no
// event. The game keeps one state per mouse button per frame, so a press and its release delivered in the same drain
// cancel out and the click is lost. An ordered co-op session runs one frame per tick and pumps SDL between ticks, so
// a fast physical click inside one tick reaches the game as such a pair.
//
// The splitter lets each mouse button change at most once per drain: a second edge of the same button ends the drain
// and is the first event of the next one, so the game sees the press in one frame and the release in the next. Events
// behind it stay queued in SDL in their order. A click that spans frames passes unchanged.
template<class Event> class InputDrain {
    uint32_t edges_=0,held_mask_=0;
    std::optional<Event> held_;
    uint64_t held_total_=0;
    static uint32_t bit(uint8_t button){return button<32?uint32_t(1)<<button:0;}
public:
    bool holding()const{return held_.has_value();}
    uint64_t held_total()const{return held_total_;}
    // Starts a drain with the held edge; its button counts as changed in this drain.
    Event release(){
        Event event=*held_;held_.reset();edges_|=held_mask_;held_mask_=0;return event;
    }
    // A mouse button edge that the game may read in this drain; false holds it and the caller ends the drain.
    bool admit(const Event& event,uint8_t button){
        const auto mask=bit(button);
        if(!(edges_&mask)){edges_|=mask;return true;}
        held_=event;held_mask_=mask;++held_total_;return false;
    }
    // The game polled an empty queue (or the edge above ended the drain); the next poll starts a new frame.
    void end(){edges_=0;}
};
}
