#pragma once
#include <algorithm>
#include <array>
#include <cstddef>

namespace mt2fw::mt2 {
// The game moves the camera from the keyboard state of SDL, not from key events. While a text field of the Framework
// has the keyboard, the game gets a state without pressed keys. A key that is still down when the field loses the
// keyboard, such as the Enter that closed it, stays hidden until its release.
template<size_t Count> class TypingKeys {
    std::array<bool,Count> visible_{},hidden_{};
public:
    // The result stays valid until the next call. It has as many entries as `keys`, at most Count.
    const bool* filter(const bool* keys,size_t count,bool typing){
        count=(std::min)(count,Count);
        for(size_t i=0;i<count;++i){
            hidden_[i]=keys[i]&&(typing||hidden_[i]);
            visible_[i]=keys[i]&&!hidden_[i];
        }
        return visible_.data();
    }
};
}
