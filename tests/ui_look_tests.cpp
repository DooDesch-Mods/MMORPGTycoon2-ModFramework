#include "game_look.h"
#include "ui_widgets.h"
#include <imgui.h>
#include <imgui_internal.h>
#include <windows.h>
#include <wincodec.h>
#include <wrl/client.h>
#include <iostream>

using namespace mt2fw;
using namespace mt2fw::mt2;
namespace {
void check(bool value, const char* cause) { if (!value) throw std::runtime_error(cause); }
template<class Action> void rejected(Action action, const std::string& reason) {
    std::string problem;
    try { action(); } catch (const std::exception& error) { problem = error.what(); }
    check(problem.find(reason) != std::string::npos, ("Expected rejection: " + reason + ", got: " + problem).c_str());
}
const std::string description =
    "info face=\"Test\" size=16\n"
    "common lineHeight=20 base=12 scaleW=8 scaleH=4 pages=1 packed=0\n"
    "page id=0 file=\"test.png\"\n"
    "chars count=2\n"
    "char id=32      x=0    y=0    width=0    height=0    xoffset=0    yoffset=0    xadvance=5    page=0    chnl=0\n"
    "char id=72      x=2    y=1    width=3    height=2    xoffset=1    yoffset=6    xadvance=9    page=0    chnl=0\n";

// An 8 x 4 image whose opacity is 10 * row + column + 1.
std::string image() {
    using Microsoft::WRL::ComPtr;
    const auto ok = [](HRESULT result) { check(SUCCEEDED(result), "Test image could not be written"); };
    ComPtr<IWICImagingFactory> factory; ComPtr<IStream> stream; ComPtr<IWICBitmapEncoder> encoder; ComPtr<IWICBitmapFrameEncode> frame;
    ok(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory)));
    ok(CreateStreamOnHGlobal(nullptr, TRUE, &stream));
    ok(factory->CreateEncoder(GUID_ContainerFormatPng, nullptr, &encoder));
    ok(encoder->Initialize(stream.Get(), WICBitmapEncoderNoCache));
    ok(encoder->CreateNewFrame(&frame, nullptr)); ok(frame->Initialize(nullptr)); ok(frame->SetSize(8, 4));
    WICPixelFormatGUID format = GUID_WICPixelFormat32bppBGRA;
    ok(frame->SetPixelFormat(&format)); check(format == GUID_WICPixelFormat32bppBGRA, "Test image format differs");
    std::vector<BYTE> pixels(8 * 4 * 4, 255);
    for (int row = 0; row < 4; ++row) for (int column = 0; column < 8; ++column) pixels[(row * 8 + column) * 4 + 3] = BYTE(10 * row + column + 1);
    ok(frame->WritePixels(4, 32, UINT(pixels.size()), pixels.data())); ok(frame->Commit()); ok(encoder->Commit());
    HGLOBAL memory = nullptr; ok(GetHGlobalFromStream(stream.Get(), &memory));
    STATSTG info{}; ok(stream->Stat(&info, STATFLAG_NONAME));
    std::string bytes(static_cast<const char*>(GlobalLock(memory)), size_t(info.cbSize.QuadPart));
    GlobalUnlock(memory);
    return bytes;
}

void fonts() {
    const auto font = look::parse_font(description);
    check(font.line == 20 && font.image == "test.png" && font.glyphs.size() == 2 && font.glyphs[1].advance == 9, "Font description was read wrongly");
    auto outside = description; outside.replace(outside.find("x=2 "), 4, "x=6 ");
    rejected([&] { look::parse_font(outside); }, "outside its image");
    rejected([&] { look::parse_font("info face=\"Test\"\n"); }, "incomplete");

    auto* atlas = ImGui::GetIO().Fonts;
    rejected([&] { look::load_fonts([](const std::string&) { return std::nullopt; }); }, "no file");
    check(atlas->Fonts.empty(), "A failed load changed the font atlas");
    const auto png = image();
    const auto loaded = look::load_fonts([&](const std::string& name) { return std::optional(name.ends_with(".fnt") ? description : png); });
    check(ImGui::GetIO().FontDefault == loaded.text && loaded.body && loaded.heading, "Fonts are not in use");
    const auto* glyph = loaded.text->FindGlyphNoFallback(72);
    check(glyph && glyph->AdvanceX == 9 && glyph->X0 == 1 && glyph->Y0 == 8 && glyph->X1 == 4 && glyph->Y1 == 10, "Character of the game font has a wrong shape");
    const auto x = int(glyph->U0 * atlas->TexWidth + .5f), y = int(glyph->V0 * atlas->TexHeight + .5f);
    for (int row = 0; row < 2; ++row) for (int column = 0; column < 3; ++column)
        check(atlas->TexPixelsAlpha8[(y + row) * atlas->TexWidth + x + column] == 10 * (row + 1) + column + 3, "Character of the game font has wrong pixels");
    check(loaded.text->FindGlyphNoFallback(66) != nullptr, "Characters without a game glyph are missing");
}

void tooltip() {
    const auto size = [](const std::string& png) {
        const auto number = [&](size_t at) { return int(BYTE(png[at])) << 24 | int(BYTE(png[at + 1])) << 16 | int(BYTE(png[at + 2])) << 8 | int(BYTE(png[at + 3])); };
        return png.starts_with("\x89PNG") ? std::pair(number(16), number(20)) : std::pair(0, 0);
    };
    const auto plain = look::tooltip_picture(""), with_icon = look::tooltip_picture(image());
    check(size(plain) == std::pair(600, 360) && size(with_icon) == std::pair(600, 360), "The tooltip picture has another size than the pictures of the game");
    check(plain != with_icon, "The tooltip picture does not show the icon");
    rejected([] { look::tooltip_picture("no picture"); }, "Image: ");
}

void frame() {
    ImGui::NewFrame(); widgets::draw_notices(); ImGui::Render();
}
std::vector<ImGuiWindow*> shown() {
    std::vector<ImGuiWindow*> result;
    for (auto* window : ImGui::GetCurrentContext()->Windows)
        if (window->WasActive && std::string(window->Name).starts_with("##mt2fw-notice-")) result.push_back(window);
    return result;
}
void notices() {
    widgets::notify({{"text", "First"}, {"seconds", 1}});
    Sleep(300);
    widgets::notify({{"text", std::string(300, 'w') + " second message"}, {"seconds", 5}});
    Sleep(300);
    for (int i = 0; i < 3; ++i) frame();
    auto windows = shown();
    check(windows.size() == 2, "Two messages need two windows");
    const auto* first = windows[0]; const auto* second = windows[1];
    if (first->Pos.y > second->Pos.y) std::swap(first, second);
    check(first->Pos.y + first->Size.y <= second->Pos.y, "Messages overlap");
    check(second->Pos.y + second->Size.y <= 768 - 170, "A message covers the tool bars of the game");
    Sleep(500);
    for (int i = 0; i < 3; ++i) frame();
    check(shown().size() == 1, "An old message did not disappear");
}
}
int main() {
    try {
        check(SUCCEEDED(CoInitializeEx(nullptr, COINIT_MULTITHREADED)), "COM is unavailable");
        ImGui::CreateContext();
        auto& io = ImGui::GetIO(); io.DisplaySize = {1280, 768}; io.DeltaTime = 1.f / 60; io.IniFilename = nullptr;
        look::apply_style();
        fonts(); tooltip(); notices();
        std::cout << "PASS game font, colours, tooltip picture and messages\n";
        return 0;
    } catch (const std::exception& error) { std::cerr << "FAIL " << error.what() << "\n"; return 1; }
}
