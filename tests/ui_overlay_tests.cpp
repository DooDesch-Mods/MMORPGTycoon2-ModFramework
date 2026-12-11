#include "ui_overlay.h"
#include <iostream>
#include <string>

using nlohmann::json;
namespace overlay=mt2fw::ui_overlay;
namespace {
void check(bool value,const char* cause){if(!value)throw std::runtime_error(cause);}
void rejected(const json& arguments,const std::string& reason){
    bool matched=false;
    try{overlay::parse(arguments);}catch(const std::exception& error){matched=std::string(error.what()).find(reason)!=std::string::npos;}
    check(matched,("Expected rejection: "+reason+" for "+arguments.dump()).c_str());
}
bool near(ImVec2 a,ImVec2 b){return a.x==b.x&&a.y==b.y;}
}
int main(){
    try{
        check(!overlay::parse({{"title","Window"}}).overlay,"Plain window became an overlay");
        check(!overlay::parse({{"title","Window"},{"overlay",false}}).overlay,"overlay=false became an overlay");
        check(overlay::parse({{"title","Notice"},{"overlay",true},{"position","mouse"}}).overlay,"Mouse overlay refused");
        rejected({{"overlay",true}},"position=\"mouse\"");
        rejected({{"overlay",true},{"position","center"}},"position=\"mouse\"");
        rejected({{"overlay",true},{"position",json::array({10,20})}},"position=\"mouse\"");
        rejected({{"overlay","yes"},{"position","mouse"}},"overlay requires a boolean");
        rejected({{"position","mouse"}},"overlay requires a boolean");
        rejected({{"overlay",false},{"position","mouse"}},"position requires overlay=true");

        const ImVec2 display{1280,720};
        auto anchor=overlay::at_mouse({100,100},display);
        check(near(anchor.position,{116,116})&&near(anchor.pivot,{0,0}),"Top-left mouse overlay not below and right");
        anchor=overlay::at_mouse({1200,700},display);
        check(near(anchor.position,{1184,684})&&near(anchor.pivot,{1,1}),"Bottom-right mouse overlay not flipped");
        anchor=overlay::at_mouse({1200,100},display);
        check(near(anchor.position,{1184,116})&&near(anchor.pivot,{1,0}),"Top-right mouse overlay not flipped left");
        anchor=overlay::at_mouse({100,700},display);
        check(near(anchor.position,{116,684})&&near(anchor.pivot,{0,1}),"Bottom-left mouse overlay not flipped up");

        check((overlay::flags&ImGuiWindowFlags_NoInputs)&&(overlay::flags&ImGuiWindowFlags_NoTitleBar)&&
              (overlay::flags&ImGuiWindowFlags_NoFocusOnAppearing)&&(overlay::flags&ImGuiWindowFlags_AlwaysAutoResize),
              "Overlay window takes input, focus or a title bar");
        std::cout<<"ui overlay checks passed\n";
        return 0;
    }catch(const std::exception& error){std::cerr<<error.what()<<"\n";return 1;}
}
