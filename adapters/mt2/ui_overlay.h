#pragma once
#include <imgui.h>
#include <nlohmann/json.hpp>
#include <stdexcept>

// Optional ui.begin arguments for a small overlay window, for example a notice next to the mouse.
// An overlay has no title bar, never takes input or focus and sizes itself to its content, so it can
// show over the game UI without changing what the player clicks.
namespace mt2fw::ui_overlay {
struct Request {bool overlay=false;};

// overlay=true requires position="mouse"; a position without overlay is refused, because a normal
// window that follows the mouse would move away from every click.
inline Request parse(const nlohmann::json& arguments){
    const bool has_overlay=arguments.contains("overlay"),has_position=arguments.contains("position");
    if(!has_overlay&&!has_position)return {};
    if(!has_overlay||!arguments.at("overlay").is_boolean())throw std::runtime_error("ui.begin overlay requires a boolean");
    const bool overlay=arguments.at("overlay").get<bool>();
    if(!overlay){
        if(has_position)throw std::runtime_error("ui.begin position requires overlay=true");
        return {};
    }
    if(!has_position||!arguments.at("position").is_string()||arguments.at("position").get<std::string>()!="mouse")
        throw std::runtime_error("ui.begin overlay requires position=\"mouse\"");
    return {true};
}

inline constexpr float mouse_offset=16.0f;

struct Anchor {ImVec2 position;ImVec2 pivot;};

// Places the overlay below and right of the mouse; past the middle of the display it flips to the
// other side, so the text stays on screen next to the cursor.
inline Anchor at_mouse(ImVec2 mouse,ImVec2 display){
    const bool left=mouse.x>display.x*0.5f,up=mouse.y>display.y*0.5f;
    return {{mouse.x+(left?-mouse_offset:mouse_offset),mouse.y+(up?-mouse_offset:mouse_offset)},{left?1.0f:0.0f,up?1.0f:0.0f}};
}

inline constexpr ImGuiWindowFlags flags=ImGuiWindowFlags_NoDecoration|ImGuiWindowFlags_AlwaysAutoResize|
    ImGuiWindowFlags_NoInputs|ImGuiWindowFlags_NoSavedSettings|ImGuiWindowFlags_NoFocusOnAppearing|ImGuiWindowFlags_NoNav;
}
