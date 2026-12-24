#pragma once
#include "mt2fw/core.h"
struct ImFont;
namespace mt2fw::document_ui {
// Fonts for text and headings. Without them the UI uses Segoe UI from Windows.
void initialize(ImFont* text=nullptr,ImFont* title=nullptr);
Json request(const std::string& operation,const Json& arguments,const fs::path& profile);
void collect(const Runtime& runtime);
void shutdown();
}
