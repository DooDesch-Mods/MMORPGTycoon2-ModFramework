#include "input_drain.h"
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
void require(bool condition,const char* cause){if(!condition)throw std::runtime_error(cause);}
// A test event: a mouse button edge (button > 0) or another event such as a motion (button 0).
struct Event {std::string name;uint8_t button=0;};
// Polls one drain the way the game does: until poll reports no event. queue is SDL's queue, drained front first.
std::vector<std::string> drain(mt2fw::mt2::InputDrain<Event>& splitter,std::vector<Event>& queue){
    std::vector<std::string> frame;
    for(;;){
        if(splitter.holding()){frame.push_back(splitter.release().name);continue;}
        if(queue.empty()){splitter.end();return frame;}
        const auto event=queue.front();queue.erase(queue.begin());
        if(event.button&&!splitter.admit(event,event.button)){splitter.end();return frame;}
        frame.push_back(event.name);
    }
}
void press_and_release_in_one_drain_split(){
    mt2fw::mt2::InputDrain<Event> splitter;
    std::vector<Event> queue{{"move"},{"down",1},{"up",1},{"move2"}};
    require(drain(splitter,queue)==std::vector<std::string>{"move","down"},"first frame holds the release");
    require(queue.size()==1&&queue.front().name=="move2","later events stay queued in order");
    require(drain(splitter,queue)==std::vector<std::string>{"up","move2"},"second frame starts with the release");
    require(drain(splitter,queue).empty()&&!splitter.holding(),"third frame is empty");
    require(splitter.held_total()==1,"one edge was held");
}
void click_across_frames_passes_unchanged(){
    mt2fw::mt2::InputDrain<Event> splitter;
    std::vector<Event> queue{{"move"},{"down",1}};
    require(drain(splitter,queue)==std::vector<std::string>{"move","down"},"press frame");
    queue={{"up",1}};
    require(drain(splitter,queue)==std::vector<std::string>{"up"},"release lands in the next frame, as before");
    require(splitter.held_total()==0,"nothing held");
}
void different_buttons_share_a_drain(){
    mt2fw::mt2::InputDrain<Event> splitter;
    std::vector<Event> queue{{"left_down",1},{"right_down",3},{"left_up",1},{"right_up",3}};
    require(drain(splitter,queue)==std::vector<std::string>{"left_down","right_down"},"one edge per button");
    require(drain(splitter,queue)==std::vector<std::string>{"left_up","right_up"},"each release one frame later");
}
void double_click_spreads_over_four_frames(){
    mt2fw::mt2::InputDrain<Event> splitter;
    std::vector<Event> queue{{"down",1},{"up",1},{"down2",1},{"up2",1}};
    for(const char* expected:{"down","up","down2","up2"})
        require(drain(splitter,queue)==std::vector<std::string>{expected},"one edge of the button per frame");
    require(splitter.held_total()==3,"three edges were held");
}
}

int main(){
    try{
        press_and_release_in_one_drain_split();
        click_across_frames_passes_unchanged();
        different_buttons_share_a_drain();
        double_click_spreads_over_four_frames();
    }catch(const std::exception& error){std::cerr<<"input drain test failed: "<<error.what()<<"\n";return 1;}
    std::cout<<"input drain tests passed\n";
    return 0;
}
