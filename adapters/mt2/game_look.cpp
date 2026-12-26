#include "game_look.h"
#include <windows.h>
#include <wincodec.h>
#include <wrl/client.h>
#include <imgui.h>
#include <algorithm>
#include <array>
#include <cstdint>
#include <filesystem>
#include <sstream>
#include <stdexcept>

namespace mt2fw::mt2::look {
namespace {
using Microsoft::WRL::ComPtr;

int value(const std::string& line, const std::string& key) {
    const auto start = line.find(" " + key + "=");
    if (start == std::string::npos) throw std::runtime_error("Font description has no " + key + ": " + line.substr(0, 80));
    return std::stoi(line.substr(start + key.size() + 2));
}
void check(HRESULT result, const char* step) {
    if (FAILED(result)) throw std::runtime_error(std::string("Image: ") + step + " failed with " + std::to_string(result));
}

struct Com {
    HRESULT result = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    Com() { if (result != RPC_E_CHANGED_MODE) check(result, "COM start"); }
    ~Com() { if (SUCCEEDED(result)) CoUninitialize(); }
};
ComPtr<IWICImagingFactory> image_factory() {
    ComPtr<IWICImagingFactory> factory;
    check(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory)), "decoder start");
    return factory;
}
// The first frame in the wanted pixel format. The bytes have to outlive the result.
ComPtr<IWICFormatConverter> decode(IWICImagingFactory* factory, const std::string& bytes, REFWICPixelFormatGUID format) {
    ComPtr<IWICStream> stream; ComPtr<IWICBitmapDecoder> decoder; ComPtr<IWICBitmapFrameDecode> frame; ComPtr<IWICFormatConverter> converter;
    check(factory->CreateStream(&stream), "stream");
    check(stream->InitializeFromMemory(reinterpret_cast<BYTE*>(const_cast<char*>(bytes.data())), DWORD(bytes.size())), "stream data");
    check(factory->CreateDecoderFromStream(stream.Get(), nullptr, WICDecodeMetadataCacheOnDemand, &decoder), "format");
    check(decoder->GetFrame(0, &frame), "frame");
    check(factory->CreateFormatConverter(&converter), "converter");
    check(converter->Initialize(frame.Get(), format, WICBitmapDitherTypeNone, nullptr, 0, WICBitmapPaletteTypeCustom), "conversion");
    return converter;
}

// Opacity of every pixel. The glyphs of the game are white, their shape is in the alpha channel.
std::vector<unsigned char> decode_alpha(const std::string& bytes, int width, int height) {
    const Com com;
    const auto factory = image_factory();
    const auto converter = decode(factory.Get(), bytes, GUID_WICPixelFormat32bppBGRA);
    UINT actual_width = 0, actual_height = 0;
    check(converter->GetSize(&actual_width, &actual_height), "size");
    if (int(actual_width) != width || int(actual_height) != height) throw std::runtime_error("Font image size differs from its description");
    std::vector<unsigned char> pixels(size_t(width) * height * 4), alpha(size_t(width) * height);
    check(converter->CopyPixels(nullptr, UINT(width * 4), UINT(pixels.size()), pixels.data()), "pixels");
    for (size_t i = 0; i < alpha.size(); ++i) alpha[i] = pixels[i * 4 + 3];
    return alpha;
}

// Characters that the game font lacks come from Segoe UI in the same size.
ImFont* base_font(float size) {
    auto* atlas = ImGui::GetIO().Fonts;
    wchar_t windows[MAX_PATH]{};
    const auto length = GetWindowsDirectoryW(windows, MAX_PATH);
    const auto path = std::filesystem::path(windows) / "Fonts/segoeui.ttf";
    if (length && length < MAX_PATH && std::filesystem::is_regular_file(path)) return atlas->AddFontFromFileTTF(path.string().c_str(), size);
    ImFontConfig config;
    config.SizePixels = size;
    return atlas->AddFontDefault(&config);
}
}

BitmapFont parse_font(const std::string& description) {
    BitmapFont font;
    std::istringstream lines(description);
    for (std::string line; std::getline(lines, line);) {
        if (line.starts_with("common ")) {
            font.line = value(line, "lineHeight"); font.width = value(line, "scaleW"); font.height = value(line, "scaleH");
            if (value(line, "pages") != 1) throw std::runtime_error("Font has more than one image");
        } else if (line.starts_with("page ")) {
            const auto start = line.find("file=\""), end = line.rfind('"');
            if (start == std::string::npos || end <= start + 6) throw std::runtime_error("Font names no image");
            font.image = line.substr(start + 6, end - start - 6);
        } else if (line.starts_with("char ")) {
            Glyph glyph{unsigned(value(line, "id")), value(line, "x"), value(line, "y"), value(line, "width"), value(line, "height"),
                value(line, "xoffset"), value(line, "yoffset"), value(line, "xadvance")};
            if (glyph.x < 0 || glyph.y < 0 || glyph.width < 0 || glyph.height < 0 || glyph.x + glyph.width > font.width || glyph.y + glyph.height > font.height)
                throw std::runtime_error("Font character lies outside its image: " + std::to_string(glyph.code));
            font.glyphs.push_back(glyph);
        }
    }
    if (font.line < 4 || font.line > 128 || font.image.empty() || font.glyphs.empty()) throw std::runtime_error("Font description is incomplete");
    return font;
}

Fonts load_fonts(const ReadFile& read) {
    struct Source { BitmapFont font; std::vector<unsigned char> alpha; ImFont* target = nullptr; std::vector<int> rects; };
    std::array<Source, 3> sources;
    const auto file = [&](const std::string& name) {
        auto bytes = read(name);
        if (!bytes) throw std::runtime_error("The game has no file " + name);
        return std::move(*bytes);
    };
    // Everything is read before the atlas changes, so a failure leaves ImGui untouched.
    const std::array names{"Titillium16.fnt", "Titillium18.fnt", "Titillium24.fnt"};
    for (size_t i = 0; i < sources.size(); ++i) {
        sources[i].font = parse_font(file(names[i]));
        sources[i].alpha = decode_alpha(file(sources[i].font.image), sources[i].font.width, sources[i].font.height);
    }
    auto* atlas = ImGui::GetIO().Fonts;
    for (auto& source : sources) {
        source.target = base_font(float(source.font.line));
        // The game places its capitals above the middle of the line, ImGui centres whole lines in buttons.
        const auto capital = std::find_if(source.font.glyphs.begin(), source.font.glyphs.end(), [](const Glyph& glyph) { return glyph.code == 72; });
        const int lower = capital == source.font.glyphs.end() ? 0 :
            std::clamp((source.font.line - capital->height) / 2 - capital->top, 0, source.font.line / 8);
        for (const auto& glyph : source.font.glyphs) {
            const bool visible = glyph.code >= 32 && glyph.code < 0xFFFF && glyph.width > 0 && glyph.height > 0;
            source.rects.push_back(visible ? atlas->AddCustomRectFontGlyph(source.target, ImWchar(glyph.code), glyph.width, glyph.height,
                float(glyph.advance), ImVec2(float(glyph.left), float(glyph.top + lower))) : -1);
        }
    }
    unsigned char* pixels = nullptr;
    int width = 0, height = 0;
    atlas->GetTexDataAsAlpha8(&pixels, &width, &height);
    if (!pixels) throw std::runtime_error("Font atlas could not be built");
    for (const auto& source : sources) {
        for (size_t i = 0; i < source.rects.size(); ++i) {
            if (source.rects[i] < 0) continue;
            const auto* rect = atlas->GetCustomRectByIndex(source.rects[i]);
            const auto& glyph = source.font.glyphs[i];
            for (int row = 0; row < glyph.height; ++row)
                std::copy_n(source.alpha.data() + size_t(glyph.y + row) * source.font.width + glyph.x, glyph.width,
                    pixels + size_t(rect->Y + row) * width + rect->X);
        }
    }
    ImGui::GetIO().FontDefault = sources[0].target;
    return {sources[0].target, sources[1].target, sources[2].target};
}

std::string tooltip_picture(const std::string& icon) {
    // The size of the game's own tooltip pictures. The title covers the lowest 76 rows.
    constexpr int width = 600, height = 360, free_height = height - 76, largest = 176;
    constexpr std::array<int, 3> top{166, 92, 6}, bottom{60, 28, 2}; // blue, green, red
    const Com com;
    const auto factory = image_factory();
    std::vector<BYTE> pixels(size_t(width) * height * 4, 255);
    for (int y = 0; y < height; ++y) for (int x = 0; x < width; ++x) for (int c = 0; c < 3; ++c)
        pixels[(size_t(y) * width + x) * 4 + c] = BYTE(top[c] + (bottom[c] - top[c]) * y / (height - 1));
    if (!icon.empty()) {
        // Premultiplied colours keep the edge of the icon clean while it is scaled.
        const auto source = decode(factory.Get(), icon, GUID_WICPixelFormat32bppPBGRA);
        UINT source_width = 0, source_height = 0;
        check(source->GetSize(&source_width, &source_height), "size");
        if (!source_width || !source_height) throw std::runtime_error("Image: the icon is empty");
        const double scale = double(largest) / std::max(source_width, source_height);
        const int w = std::max(1, int(source_width * scale + .5)), h = std::max(1, int(source_height * scale + .5));
        ComPtr<IWICBitmapScaler> scaler;
        check(factory->CreateBitmapScaler(&scaler), "scaler");
        check(scaler->Initialize(source.Get(), UINT(w), UINT(h), WICBitmapInterpolationModeFant), "scaling");
        std::vector<BYTE> scaled(size_t(w) * h * 4);
        check(scaler->CopyPixels(nullptr, UINT(w * 4), UINT(scaled.size()), scaled.data()), "pixels");
        const int left = (width - w) / 2, up = (free_height - h) / 2;
        for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) {
            const auto* from = &scaled[(size_t(y) * w + x) * 4];
            auto* to = &pixels[(size_t(up + y) * width + left + x) * 4];
            for (int c = 0; c < 3; ++c) to[c] = BYTE(std::min(255, from[c] + to[c] * (255 - from[3]) / 255));
        }
    }
    ComPtr<IStream> stream; ComPtr<IWICBitmapEncoder> encoder; ComPtr<IWICBitmapFrameEncode> frame;
    check(CreateStreamOnHGlobal(nullptr, TRUE, &stream), "output");
    check(factory->CreateEncoder(GUID_ContainerFormatPng, nullptr, &encoder), "encoder");
    check(encoder->Initialize(stream.Get(), WICBitmapEncoderNoCache), "encoder start");
    check(encoder->CreateNewFrame(&frame, nullptr), "new frame");
    check(frame->Initialize(nullptr), "frame start");
    check(frame->SetSize(width, height), "frame size");
    WICPixelFormatGUID format = GUID_WICPixelFormat32bppBGRA;
    check(frame->SetPixelFormat(&format), "frame format");
    if (format != GUID_WICPixelFormat32bppBGRA) throw std::runtime_error("Image: the encoder changed the pixel format");
    check(frame->WritePixels(height, width * 4, UINT(pixels.size()), pixels.data()), "writing");
    check(frame->Commit(), "frame end");
    check(encoder->Commit(), "encoder end");
    HGLOBAL memory = nullptr;
    STATSTG info{};
    check(GetHGlobalFromStream(stream.Get(), &memory), "output memory");
    check(stream->Stat(&info, STATFLAG_NONAME), "output size");
    const auto* start = static_cast<const char*>(GlobalLock(memory));
    if (!start) throw std::runtime_error("Image: output cannot be read");
    std::string result(start, size_t(info.cbSize.QuadPart));
    GlobalUnlock(memory);
    return result;
}

void apply_style() {
    auto& style = ImGui::GetStyle();
    style.WindowPadding = {14, 12}; style.FramePadding = {10, 5}; style.ItemSpacing = {8, 7};
    style.WindowRounding = style.ChildRounding = style.FrameRounding = style.PopupRounding = style.GrabRounding = 0;
    style.WindowBorderSize = 2; style.ScrollbarSize = 12; style.WindowTitleAlign = {.5f, .5f};
    const auto set = [&](ImGuiCol color, float red, float green, float blue, float alpha = 1) { style.Colors[color] = {red, green, blue, alpha}; };
    set(ImGuiCol_Text, .95f, .97f, 1); set(ImGuiCol_TextDisabled, .58f, .69f, .80f);
    set(ImGuiCol_WindowBg, .024f, .24f, .41f, .97f); set(ImGuiCol_PopupBg, .02f, .15f, .26f, .98f); set(ImGuiCol_ChildBg, .004f, .125f, .21f, .85f);
    set(ImGuiCol_Border, .004f, .36f, .64f); set(ImGuiCol_Separator, .10f, .36f, .62f, .7f);
    set(ImGuiCol_TitleBg, .02f, .14f, .24f); set(ImGuiCol_TitleBgActive, .027f, .20f, .345f); set(ImGuiCol_TitleBgCollapsed, .01f, .12f, .24f, .85f);
    set(ImGuiCol_Button, .008f, .38f, .694f); set(ImGuiCol_ButtonHovered, .06f, .50f, .90f); set(ImGuiCol_ButtonActive, 0, .30f, .58f);
    set(ImGuiCol_FrameBg, 0, .06f, .12f, .85f); set(ImGuiCol_FrameBgHovered, .02f, .16f, .30f); set(ImGuiCol_FrameBgActive, .02f, .22f, .42f);
    set(ImGuiCol_Header, 0, .30f, .58f, .75f); set(ImGuiCol_HeaderHovered, .06f, .44f, .80f, .85f); set(ImGuiCol_HeaderActive, .06f, .50f, .90f);
    set(ImGuiCol_CheckMark, 1, 1, 1); set(ImGuiCol_SliderGrab, .16f, .56f, .94f); set(ImGuiCol_SliderGrabActive, .36f, .70f, 1);
    set(ImGuiCol_PlotHistogram, .10f, .52f, .92f); set(ImGuiCol_TableHeaderBg, .01f, .20f, .40f); set(ImGuiCol_TableRowBgAlt, 1, 1, 1, .04f);
    set(ImGuiCol_TableBorderStrong, 0, .02f, .05f); set(ImGuiCol_TableBorderLight, .05f, .22f, .40f);
    set(ImGuiCol_ScrollbarBg, 0, .04f, .09f, .5f); set(ImGuiCol_ScrollbarGrab, .10f, .36f, .62f); set(ImGuiCol_ResizeGrip, .10f, .36f, .62f, .5f);
}
}
