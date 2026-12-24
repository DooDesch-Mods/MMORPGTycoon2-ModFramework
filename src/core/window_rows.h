#pragma once
#include "mt2fw/core.h"
#include "data_document.h"

namespace mt2fw {
// One line that a mod adds to a window of the game.
struct WindowRow {
    std::string place, mod, id, type, text;
    std::string pane;  // name of the control in the window file
    bool operator==(const WindowRow&) const = default;
};
// A tab of a game window that takes rows. The window grows by the height of its rows, so the
// controls of the game keep their size and those anchored to the bottom move down.
struct WindowPlace {
    const char* id;
    const char* file;
    const char* window;   // name of the window in the game's window list
    const char* root;     // selector of the window block
    const char* page;     // selector of the tab below root
    int x, y, width;      // first row inside the tab
    uintptr_t object;     // class of the selected object the window shows (vtable RVA)
};

// Rows are declared while mods start and written into the window files once, before the game reads them.
class WindowRows {
public:
    static constexpr size_t rows_per_mod = 3, rows_per_place = 5;
    static constexpr int row_height = 28, row_step = 32;
    static const std::vector<WindowPlace>& places();
    static const WindowPlace& place(const std::string& id);

    // Checks a declaration. Returns the rows, or none when the place has no room left.
    std::vector<WindowRow> declare(const std::string& mod, const Json& args) const;
    void add(const std::vector<WindowRow>& rows);
    // Adds all rows of a place to its window file.
    size_t write(const WindowPlace& place, data::Document& document) const;
    // The game reads its windows with these rows from now on; places without a written file have none.
    void finish(const std::set<std::string>& written);
    bool finished() const { return finished_; }
    std::vector<WindowRow> rows(const std::string& place, const std::string& mod = {}) const;
    // Turns the state a mod passes each frame into the state of its controls.
    Json resolve(const std::string& mod, const Json& args) const;

private:
    std::vector<WindowRow> rows_;
    std::set<std::string> written_;
    bool finished_ = false;
};
}
