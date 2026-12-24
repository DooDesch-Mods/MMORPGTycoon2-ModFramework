#include "game_files.h"
#include "resync_archive.h"
#include <algorithm>
#include <windows.h>

namespace mt2fw::mt2 {
namespace {
template<class Function> Function physfs(const char* name) {
    const auto module = GetModuleHandleW(L"libphysfs.dll");
    const auto address = module ? GetProcAddress(module, name) : nullptr;
    if (!address) throw std::runtime_error(std::string("Game file system has no ") + name);
    return reinterpret_cast<Function>(address);
}
struct Stat { int64_t size, modified, created, accessed; int kind, read_only; };
constexpr int directory_kind = 1;
bool stat(const std::string& path, Stat& result) { return physfs<int(*)(const char*, Stat*)>("PHYSFS_stat")(path.c_str(), &result) != 0; }

std::vector<std::string> list(const std::string& folder) {
    std::vector<std::string> result;
    char** names = physfs<char**(*)(const char*)>("PHYSFS_enumerateFiles")(folder.c_str());
    if (!names) throw std::runtime_error("Game data folder cannot be listed: " + folder);
    for (char** name = names; *name; ++name) {
        Stat info{};
        const auto path = folder.empty() ? std::string(*name) : folder + "/" + *name;
        result.push_back(stat(path, info) && info.kind == directory_kind ? std::string(*name) + "/" : *name);
    }
    physfs<void(*)(void*)>("PHYSFS_freeList")(names);
    return result;
}

void mount(const std::vector<fs::path>& folders) {
    const auto prepend = physfs<int(*)(const char*, const char*, int)>("PHYSFS_mount");
    for (const auto& folder : folders)
        if (!prepend(path_text(folder).c_str(), nullptr, 0)) throw std::runtime_error("Changed game data cannot be mounted: " + path_text(folder));
}

void serve(const std::map<std::string, std::string_view>& texts) {
    std::vector<resync_archive::Entry> entries;
    for (const auto& [path, text] : texts) entries.push_back({path, text});
    // The time of this start, so that the game sees the files as newer than anything it made from old ones.
    SYSTEMTIME now{};
    GetLocalTime(&now);
    const auto date = uint16_t((now.wYear - 1980) << 9 | now.wMonth << 5 | now.wDay);
    const auto time = uint16_t(now.wHour << 11 | now.wMinute << 5 | now.wSecond / 2);
    // The game reads from this memory until it ends.
    static std::vector<uint8_t> archive;
    archive = resync_archive::write_zip(entries, date, time);
    const auto mount_memory = physfs<int(*)(const void*, uint64_t, void(*)(void*), const char*, const char*, int)>("PHYSFS_mountMemory");
    if (!mount_memory(archive.data(), archive.size(), nullptr, "mt2fw-data.zip", nullptr, 0)) throw std::runtime_error("PHYSFS_mountMemory failed");
}

bool hold(const fs::path& path) {
    static std::map<fs::path, HANDLE> held;
    if (held.contains(path)) return true;
    // A program that wants the file for itself alone is refused while this handle is open. Reading, replacing and deleting stay possible.
    const auto file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file != INVALID_HANDLE_VALUE) { held[path] = file; return true; }
    const auto cause = GetLastError();
    if (cause == ERROR_SHARING_VIOLATION) return false;
    throw std::runtime_error("the file of the mod cannot be opened, Win32=" + std::to_string(cause));
}

std::optional<data::Part> peek(const std::string& path, size_t limit) {
    Stat info{};
    if (!stat(path, info) || info.kind == directory_kind) return std::nullopt;
    const auto close = physfs<int(*)(void*)>("PHYSFS_close");
    const auto length = physfs<int64_t(*)(void*)>("PHYSFS_fileLength");
    const auto read_bytes = physfs<int64_t(*)(void*, void*, uint64_t)>("PHYSFS_readBytes");
    void* file = physfs<void*(*)(const char*)>("PHYSFS_openRead")(path.c_str());
    if (!file) throw std::runtime_error("Game data file cannot be opened: " + path);
    const auto size = length(file);
    if (size < 0) { close(file); throw std::runtime_error("Game data file has no usable size: " + path); }
    data::Part result{uint64_t(size), std::string((std::min)(size_t(size), limit), '\0')};
    const auto count = read_bytes(file, result.start.data(), result.start.size());
    close(file);
    if (count != int64_t(result.start.size())) throw std::runtime_error("Game data file read is incomplete: " + path);
    return result;
}
}
std::optional<std::string> read_game_file(const std::string& path) {
    constexpr size_t limit = 8 * 1024 * 1024;
    auto part = peek(path, limit);
    if (!part) return std::nullopt;
    if (part->size > limit) throw std::runtime_error("Game data file has no usable size: " + path);
    return std::move(part->start);
}
void connect_game_files(data::Files& files) {
    files.source = read_game_file;
    files.source_list = list;
    files.mount = mount;
    files.serve = serve;
    files.hold = hold;
    files.peek = peek;
}
}
