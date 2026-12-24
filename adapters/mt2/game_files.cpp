#include "game_files.h"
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
}
std::optional<std::string> read_game_file(const std::string& path) {
    Stat info{};
    if (!stat(path, info) || info.kind == directory_kind) return std::nullopt;
    const auto close = physfs<int(*)(void*)>("PHYSFS_close");
    const auto length = physfs<int64_t(*)(void*)>("PHYSFS_fileLength");
    const auto read_bytes = physfs<int64_t(*)(void*, void*, uint64_t)>("PHYSFS_readBytes");
    void* file = physfs<void*(*)(const char*)>("PHYSFS_openRead")(path.c_str());
    if (!file) throw std::runtime_error("Game data file cannot be opened: " + path);
    const auto size = length(file);
    if (size < 0 || size > 8 * 1024 * 1024) { close(file); throw std::runtime_error("Game data file has no usable size: " + path); }
    std::string bytes(size_t(size), '\0');
    const auto count = read_bytes(file, bytes.data(), uint64_t(size));
    close(file);
    if (count != size) throw std::runtime_error("Game data file read is incomplete: " + path);
    return bytes;
}
void connect_game_files(data::Files& files) {
    files.source = read_game_file;
    files.source_list = list;
    files.mount = mount;
}
}
