#include "bootstrap.h"
#include "determinism_gate.h"
#include "determinism_work_witness.h"
#include "native_tick_clock_phase.h"
#include "native_step_checkpoint.h"
#include "determinism_building_receipt.h"
#include "determinism_npc_receipt.h"
#include "determinism_presentation_rng.h"
#include "determinism_tick_trace.h"
#include "native_path_order.h"
#include "sdk/native_trace_draft.h"
#include "game/native_engine.h"
#include <array>
#include <cstring>
#include <atomic>
#include <bit>
#include <cctype>
#include <tuple>
#include "game_log.h"
#include "adapter.h"
#include "game_files.h"
#include "game_look.h"
#include "ui_widgets.h"
#include "desktop_ui.h"
#include "bar_tools.h"
#include "problem_reports.h"
#include "world_markers.h"
#include "document_ui.h"
#include "native_services.h"
#include "gameplay/context.h"
#include "native_routes_windows.h"
#include "native_ownership.h"
#include "native_patches.h"
#include "native_step_adapter.h"
#include "native_step_profile.h"
#include "native_poll_delay.h"
#include "native_step_windows.h"
#include "shared_operations.h"
#include "native_extensions.h"
#include "initial_save_path.h"
#include "native_blocking_save_scope.h"
#include "resync_archive.h"
#include "native_client_periodic_state.h"
#include "diagnostic_click.h"
#include "diagnostic_click_readback.h"
#include "input_drain.h"
#include "typing_keys.h"
#include "mt2fw/save_metadata.h"
#include <intrin.h>
#include "crypto.h"
#include <MinHook.h>
#include <SDL3/SDL.h>
#include <imgui.h>
#include <imgui_impl_sdl3.h>
#include <imgui_impl_opengl3.h>
#include <gl/GL.h>
#include "determinism_wait_render.h"
#include <chrono>
#include <fstream>
#include <mutex>
#include <deque>
#include <thread>
#include <condition_variable>
#include <iomanip>
#include <algorithm>
#include <sstream>
#include <new>
#include <optional>

namespace {
using namespace mt2fw;
namespace step_runtime::lab {
void opened(const char*,void*) noexcept;
bool active();bool enabled();bool allowed(const std::string&);
Json request(const std::string&,const Json&);void install();
Json load_status();
void capture_wait_frame(SDL_Window*);
}
namespace step_runtime::trace {
using Phase=mt2::determinism::tick_trace::Phase;
Phase current()noexcept;void enter(Phase)noexcept;Phase thread_phase()noexcept;
MT2FW_MT2_Result query(const MT2FW_Host*,uint32_t,MT2FW_MT2_TraceDraftV1*,uint32_t);bool retire(Plugin&);
// Enters a phase now and another one when the scope ends, also on unwind.
// Without an explicit end phase the previous phase returns.
struct Mark {
    Phase after;
    explicit Mark(Phase now)noexcept:after(current()){enter(now);}
    Mark(Phase now,Phase then)noexcept:after(then){enter(now);}
    ~Mark(){enter(after);}
    Mark(const Mark&)=delete;Mark& operator=(const Mark&)=delete;
};
}
namespace step_runtime::resync {Json request(const std::string&,const Json&);void opened(const char*,void*)noexcept;void cleanup();std::optional<std::string> staged_sha(const std::string&);}
namespace step_runtime {Json rng_diagnostic(const Json&);bool terminal_presenting();void terminal_swap_result(bool);bool native_swap(SDL_Window*);Json presentation_status();void configure();void after_update(void*);void capture(SDL_Window*);void go(void*);void command_call(void*,const void*);void validate_save_mode(void*);void delegate_client_periodic(void*,uintptr_t);void begin_prepared_async(void*,const void*,bool);void returned_prepared_async();int quit_save_route(void*,uint32_t,const std::string&,bool,uintptr_t);}
std::unique_ptr<Runtime> runtime;
std::unique_ptr<mt2fw::mt2::NativeServices> native_services;
std::shared_ptr<mt2fw::mt2::NativeRoutes> native_routes;
std::unique_ptr<mt2fw::mt2::NativeOwnership> native_ownership;
std::unique_ptr<mt2fw::mt2::NativePatches> native_patches;
std::unique_ptr<mt2fw::mt2::NativeStepAdapter> native_steps;
struct ProcessStorage {
    std::unique_ptr<Runtime> runtime;
    std::unique_ptr<mt2::NativeServices> services;
    std::shared_ptr<mt2::NativeRoutes> routes;
    std::unique_ptr<mt2::NativeOwnership> ownership;
    std::unique_ptr<mt2::NativePatches> patches;
    std::unique_ptr<mt2::NativeStepAdapter> steps;
};
alignas(ProcessStorage) unsigned char process_storage[sizeof(ProcessStorage)]{};
ProcessStorage* retained_storage=nullptr;
void retain_process_storage(){
    // A placement-owned holder has no static destructor. Late native entries
    // keep their host/receiver storage through DLL teardown until OS cleanup.
    if(!retained_storage)retained_storage=new(process_storage)ProcessStorage{std::move(runtime),std::move(native_services),std::move(native_routes),std::move(native_ownership),std::move(native_patches),std::move(native_steps)};
}
std::vector<mt2fw::mt2::Hook> framework_hooks;
bool shutdown_requested=false;
std::recursive_mutex gate;
fs::path root;
using Update=void(*)(void*,float);
using Swap=bool(*)(SDL_Window*);
using Poll=bool(*)(SDL_Event*);
using Hide=bool(*)();
using KeyboardState=const bool*(*)(int*);
using Relative=bool(*)(SDL_Window*,bool);
Update original_update=nullptr;Swap original_swap=nullptr;Poll original_poll=nullptr;
KeyboardState original_keyboard_state=nullptr;
Hide original_hide=nullptr;Relative original_relative=nullptr;
bool show_menu=false,ui_ready=false,running=false,developer=false,german=false,restore_relative=false,menu_input_active=false;
bool restore_cursor_visible=false;
SDL_Window* window=nullptr;
int diagnostic_mouse_frames=0;
float diagnostic_mouse_x=0,diagnostic_mouse_y=0;
using BindFramebuffer=void(APIENTRY*)(GLenum,GLuint);
BindFramebuffer bind_framebuffer=nullptr;
// MT2 can leave an offscreen target bound when it presents the window.
struct WindowFramebuffer {
    GLint draw=0,read=0;
    WindowFramebuffer() {
        if(!bind_framebuffer)throw std::runtime_error("Framework framebuffer entrypoint unavailable");
        glGetIntegerv(0x8CA6,&draw);glGetIntegerv(0x8CAA,&read);
        bind_framebuffer(0x8CA9,0);bind_framebuffer(0x8CA8,0);
    }
    ~WindowFramebuffer(){bind_framebuffer(0x8CA9,GLuint(draw));bind_framebuffer(0x8CA8,GLuint(read));}
};
DWORD engine_thread=0;
std::string process_started;
uint64_t frames=0;
mt2::DiagnosticClick diagnostic_click;
std::string reported_click_cause;
Json click_native_samples=Json::array();
uint64_t click_native_samples_dropped=0;
std::string click_native_read_cause;
std::string pending_capture,last_request,last_error,log_filter;
std::optional<Json> pending_diagnostic_response;
std::string diagnostic_response_error;
bool diagnostic_response_terminal=false;
uint64_t diagnostic_response_attempts=0;
std::string details_mod;
char filter[128]{};
char console_input[2048]="mt2.world.status()";
std::deque<std::string> console_lines;
std::deque<double> timings;
std::deque<double> original_timings,total_timings;
std::string benchmark_mode="reference";
thread_local double auxiliary_ms=0;
struct HookCost{std::chrono::steady_clock::time_point begin=std::chrono::steady_clock::now();~HookCost(){auxiliary_ms+=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-begin).count();}};
using OpenFile=void*(*)(const char*);
using CloseFile=int(*)(void*);
using MoveFile=BOOL(WINAPI*)(LPCWSTR,LPCWSTR,DWORD);
MoveFile original_move=nullptr;
using TitleCommand=void(*)(void*,const void*);
TitleCommand original_title_command=nullptr;
TitleCommand original_ingame_command=nullptr;
using SaveCommand=void(*)(void*,const void*,bool);
SaveCommand original_save_command=nullptr,original_blocking_save=nullptr;
using PeriodicSave=void(*)(void*);
PeriodicSave original_periodic_save=nullptr;
OpenFile original_open_read=nullptr,original_open_write=nullptr;
CloseFile original_close=nullptr;
struct SaveJob {fs::path path;Json metadata;};
struct SaveCompletion {Json metadata;std::string hash,error;};
std::mutex save_gate;
std::condition_variable save_wake;
std::map<void*,SaveJob> save_files;
std::map<fs::path,SaveJob> closed_temporary_saves;
std::deque<SaveJob> save_jobs;
std::deque<SaveCompletion> saved_files;
std::jthread save_worker;
uint64_t confirmed_saves=0,confirmed_initial_saves=0;
std::string last_save,last_initial_save;
auto previous_status=std::chrono::steady_clock::time_point{};
auto previous_diagnostic=std::chrono::steady_clock::time_point{};
const char* tr(const char* de,const char* en){return german?de:en;}
void menu_state(bool visible);
void finish_shutdown();
void report(const std::string& error) {
    if(last_error!=error){last_error=error;if(runtime)runtime->log("framework","error",error);else OutputDebugStringA(error.c_str());}
}
bool save_name(const char* name) {
    if(!name)return false;std::string path(name);
    return path.ends_with(".vrz")&&!path.ends_with(".meta.vrz")&&path.find("save/")!=std::string::npos;
}
bool temporary_save_name(const char* name) {
    if(!name)return false;std::string value(name);auto marker=value.rfind(".vrz.");
    return marker!=std::string::npos&&save_name(value.substr(0,marker+4).c_str())&&value.find("tmp/")!=std::string::npos;
}
fs::path physical_save(const char* name,bool writing) {
    auto module=GetModuleHandleW(L"libphysfs.dll");
    auto directory=reinterpret_cast<const char*(*)()>(GetProcAddress(module,"PHYSFS_getWriteDir"));
    auto real=reinterpret_cast<const char*(*)(const char*)>(GetProcAddress(module,"PHYSFS_getRealDir"));
    auto point=reinterpret_cast<const char*(*)(const char*)>(GetProcAddress(module,"PHYSFS_getMountPoint"));
    const char* base=writing?(directory?directory():nullptr):(real?real(name):nullptr);
    if(!base)return {};
    std::string relative(name);while(relative.starts_with('/'))relative.erase(0,1);
    if(!writing&&point){auto mount=point(base);if(mount&&relative.starts_with(mount))relative.erase(0,std::strlen(mount));}
    return confined(fs::u8path(base),fs::u8path(relative));
}
// Which files the game opens, when, on which thread and from which archive. Runs only while diagnostics/trace-files exists.
namespace file_trace {
std::mutex lock;std::ofstream stream;std::atomic<bool> on=false;
void write(const char* phase,const char* name,uint32_t thread,uint64_t milliseconds,const char* source){
    std::lock_guard guard(lock);stream<<phase<<'\t'<<milliseconds<<'\t'<<thread<<'\t'<<name<<'\t'<<source<<'\n';stream.flush();
}
void opened(const char* name,void* handle){
    if(!on||!name)return;
    const auto real=reinterpret_cast<const char*(*)(const char*)>(GetProcAddress(GetModuleHandleW(L"libphysfs.dll"),"PHYSFS_getRealDir"));
    const char* source=handle&&real?real(name):nullptr;
    write("open",name,GetCurrentThreadId(),GetTickCount64(),source?source:"-");
}
}
// The game keeps the text of some files it reads, so a change that arrives later has no effect.
void take_early_files(const fs::path& game){
    using Take=void(*)(void(*)(void*,const char*,uint32_t,uint64_t),void*);
    const auto loader=GetModuleHandleW((game/L"WSOCK32.dll").c_str());
    const auto take=loader?reinterpret_cast<Take>(GetProcAddress(loader,"MT2FW_TakeEarlyFiles")):nullptr;
    if(!take){runtime->log("framework","warn","The loader does not tell which files the game opened before mods loaded");return;}
    if(fs::exists(root/"diagnostics/trace-files")){
        file_trace::stream.open(root/"diagnostics/files.txt",std::ios::trunc);file_trace::on=bool(file_trace::stream);
        if(!file_trace::on)runtime->log("framework","warn","diagnostics/files.txt cannot be written");
    }
    std::set<std::string> changed,early;
    const auto report=runtime->data->report();
    for(const auto& row:report.at("files"))changed.insert(row.at("path").get<std::string>());
    struct Context{std::set<std::string>* changed;std::set<std::string>* early;}context{&changed,&early};
    take([](void* user,const char* path,uint32_t thread,uint64_t milliseconds){
        auto& context=*static_cast<Context*>(user);
        if(context.changed->contains(path))context.early->insert(path);
        if(file_trace::on)file_trace::write("early",path,thread,milliseconds,"-");
    },&context);
    if(file_trace::on)file_trace::write("mods-loaded","-",GetCurrentThreadId(),GetTickCount64(),"-");
    for(const auto& path:early)runtime->log("framework","warn","The game opened "+path+" before mods loaded. It can keep using its own version until the next start");
}
void* open_read(const char* name) {
    auto result=original_open_read(name);file_trace::opened(name,result);step_runtime::lab::opened(name,result);step_runtime::resync::opened(name,result);return result;
}
void title_command(void* title,const void* command) {
    if(!running){original_title_command(title,command);return;}
    {std::lock_guard lock(gate);if(runtime&&running&&mt2::desktop::command(title,command))return;}
    try {
        struct NativeString{const char* data;size_t size;};auto& text=*static_cast<const NativeString*>(command);
        if(text.data&&text.size<=4096){std::string value(text.data,text.size);
            if(value.starts_with("Load ")){
                std::istringstream input(value);std::string verb,stem,folder;input>>verb>>std::quoted(stem)>>std::quoted(folder);
                if(!input||stem.find_first_of("/\\:")!=std::string::npos||folder.find_first_of("/\\:")!=std::string::npos)throw std::runtime_error("Invalid native save selection");
                auto name="user/save/"+folder+"/"+stem+".vrz";
                // Staged resync bytes live in a memory archive with no file behind getRealDir.
                auto hash=step_runtime::resync::staged_sha(name);
                if(!hash){auto path=physical_save(name.c_str(),false);
                    if(path.empty()||!fs::is_regular_file(path))throw std::runtime_error("Selected save cannot be resolved in the isolated profile: "+name);
                    hash=file_digest(path);}
                std::lock_guard lock(gate);runtime->check_save(*hash);
            }
        }
    }catch(const std::exception& error){std::lock_guard lock(gate);report(std::string("Save load blocked: ")+error.what());menu_state(true);return;}
    original_title_command(title,command);
}
DWORD command_view(const void* command,const char*& bytes,size_t& length){
    struct String {const char* data;size_t length;};
    __try{if(!command)return ERROR_INVALID_PARAMETER;auto& value=*static_cast<const String*>(command);bytes=value.data;length=value.length;if(length>4096||(!bytes&&length))return ERROR_INVALID_PARAMETER;return 0;}
    __except(EXCEPTION_EXECUTE_HANDLER){return GetExceptionCode();}
}
DWORD command_copy(const char* input,char* output,size_t length){__try{if(length)std::memcpy(output,input,length);return 0;}__except(EXCEPTION_EXECUTE_HANDLER){return GetExceptionCode();}}
__declspec(noinline) void ingame_command(void* mode,const void* command) {
    const auto native_return=reinterpret_cast<uintptr_t>(_ReturnAddress());
    {std::lock_guard lock(gate);if(runtime&&running&&native_ownership){
        const char* input=nullptr;size_t length=0;auto code=command_view(command,input,length);std::string text;
        try{if(!code){text.resize(length);code=command_copy(input,text.data(),length);}}
        catch(const std::exception& error){code=ERROR_NOT_ENOUGH_MEMORY;report(std::string("Mode command observation failed: ")+error.what());}
        MT2FW_MT2_CommandCall observed{sizeof(observed),code?0u:1u,code,0,0,GetCurrentThreadId(),mode,code?nullptr:text.c_str(),code?0:length};
        try{native_ownership->observe_command(observed);}
        catch(const std::exception& error){report(std::string("Mode command observation failed: ")+error.what());}
        MT2FW_MT2_ReleaseCall release{sizeof(release),code?0u:1u,code,0,0,0,GetCurrentThreadId(),mode,command,native_return,code?nullptr:text.c_str(),code?0:length};
        try{if(native_ownership->release_command(release)!=MT2FW_MT2_RELEASE_FORWARD)return;}
        catch(const std::exception& error){report(std::string("Release LevelUp dispatch failed; original not replayed: ")+error.what());return;}
        catch(...){report("Release LevelUp dispatch failed; original not replayed: unknown native exception");return;}
    }if(runtime&&running&&mt2::desktop::command(mode,command))return;}
    step_runtime::command_call(mode,command);
}
bool prepare_save() {
    const char* stage = "world observation";
    try {
        std::lock_guard lock(gate);
        if (!runtime || !engine_thread || engine_thread != GetCurrentThreadId())
            throw std::runtime_error("Save submission is outside the bound game thread");
        mt2::observe_world(*runtime);
        stage = "persistent object mapping";
        mt2::refresh_saved_bindings();
        return true;
    } catch(const std::exception& error) {
        std::lock_guard lock(gate); report(std::string("Save blocked: ") + stage + " failed: " + error.what());
        menu_state(true); return false;
    }
}
struct InitialSaveScope;
thread_local InitialSaveScope* initial_save_scope=nullptr;
struct InitialSaveScope {
    InitialSaveScope* previous=initial_save_scope;
    std::string folder,cause;
    Json metadata;
    bool consumed=false;
    InitialSaveScope(){initial_save_scope=this;}
    ~InitialSaveScope(){initial_save_scope=previous;}
    InitialSaveScope(const InitialSaveScope&)=delete;
    InitialSaveScope& operator=(const InitialSaveScope&)=delete;
};
bool defer_ordered_save(void* mode,const void* filename,bool option,uint32_t kind,uintptr_t caller){
    std::lock_guard lock(gate);
    if(!native_steps||!native_steps->retained()||mt2::PreparedSaveScope::current)return false;
    const char* bytes=nullptr;size_t length=0;auto code=command_view(filename,bytes,length);std::string copied;
    if(!code){copied.resize(length);code=command_copy(bytes,copied.data(),length);}
    if(code){const auto cause="Native Save request string copy failed exception="+std::to_string(code);native_steps->failed(cause);throw std::runtime_error(cause);}
    try{
        const auto route=step_runtime::quit_save_route(mode,kind,copied,option,caller);
        if(route)return route==1;
        step_runtime::validate_save_mode(mode);
    }
    catch(const std::exception& error){native_steps->failed(error.what());throw;}
    catch(...){native_steps->failed("Native Save request Mode validation raised unknown exception");throw;}
    const auto image=reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
    if(caller<image||caller-image>=0x2000000){const std::string cause="Native Save request caller is outside its pinned executable";
        native_steps->failed(cause);throw std::runtime_error(cause);}
    return native_steps->save_request(mode,kind,copied.data(),uint32_t(copied.size()),option,caller-image);
}
__declspec(noinline) void periodic_save(void* mode){
    const auto caller=reinterpret_cast<uintptr_t>(_ReturnAddress());
    if(!running){original_periodic_save(mode);return;}
    try{
        std::lock_guard lock(gate);
        if(native_steps&&native_steps->retained()&&!mt2::PreparedSaveScope::current){
            step_runtime::validate_save_mode(mode);
            const auto image=reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
            if(caller<image||caller-image>=0x2000000)throw std::runtime_error("Periodic Save caller is outside its pinned executable");
            if(!native_steps->save_request(mode,MT2FW_MT2_SAVE_PERIODIC,"periodic",8,false,caller-image))
                throw std::runtime_error("Periodic Save request did not retain its owner");
            if(native_steps->snapshot().actual_role==MT2FW_MT2_SESSION_CLIENT)step_runtime::delegate_client_periodic(mode,caller);
            return;
        }
    }catch(const std::exception& error){if(native_steps)native_steps->failed(error.what());
        report(std::string("Ordered periodic Save failed before original rotation: ")+error.what());return;}
    catch(...){if(native_steps)native_steps->failed("Periodic Save request raised unknown exception");
        report("Periodic Save request raised unknown exception before original rotation");return;}
    original_periodic_save(mode);
}
__declspec(noinline) void save_command(void* mode,const void* filename,bool absolute) {
    const auto caller=reinterpret_cast<uintptr_t>(_ReturnAddress());
    if(!running){original_save_command(mode,filename,absolute);return;}
    try{if(defer_ordered_save(mode,filename,absolute,MT2FW_MT2_SAVE_ASYNC,caller))return;}
    catch(const std::exception& e){report(std::string("Ordered async Save request failed before original: ")+e.what());return;}
    catch(...){if(native_steps)native_steps->failed("Ordered async Save request raised unknown exception before original");
        report("Ordered async Save request raised unknown exception before original");return;}
    if(!prepare_save())return;
    if(mt2::PreparedSaveScope::current){
        step_runtime::begin_prepared_async(mode,filename,absolute);
        mt2::BlockingSaveScope scope(reinterpret_cast<uintptr_t>(mode),GetCurrentThreadId());
        original_save_command(mode,filename,absolute);step_runtime::returned_prepared_async();return;
    }
    original_save_command(mode,filename,absolute);
}
namespace step_runtime::snapshot_prepare {void settle_cache();}
namespace step_runtime::clock_pause {Json status();}
namespace step_runtime::polling_delay {Json status();}
void forward_blocking_save(void* mode,const void* filename,bool hide_logo){
    mt2::BlockingSaveScope scope(reinterpret_cast<uintptr_t>(mode),GetCurrentThreadId());
    original_blocking_save(mode,filename,hide_logo);
    step_runtime::snapshot_prepare::settle_cache();
}
__declspec(noinline) void save_blocking(void* mode,const void* filename,bool absolute) {
    const auto caller=reinterpret_cast<uintptr_t>(_ReturnAddress());
    if(!running){forward_blocking_save(mode,filename,absolute);return;}
    const auto expected=reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr))+0x4a812a;
    if(caller!=expected){
        try{if(defer_ordered_save(mode,filename,absolute,MT2FW_MT2_SAVE_BLOCKING,caller))return;}
        catch(const std::exception& e){report(std::string("Ordered blocking Save request failed before original: ")+e.what());return;}
        catch(...){if(native_steps)native_steps->failed("Ordered blocking Save request raised unknown exception before original");
            report("Ordered blocking Save request raised unknown exception before original");return;}
        if(prepare_save())forward_blocking_save(mode,filename,absolute);return;
    }
    InitialSaveScope scope;
    try {
        std::lock_guard lock(gate);
        if(scope.previous || !runtime || !engine_thread || engine_thread!=GetCurrentThreadId())
            throw std::runtime_error("Initial save submission requires the bound game thread without a nested save");
        const char* bytes=nullptr;size_t length=0;
        auto code=command_view(filename,bytes,length);std::string stem;
        if(!code){stem.resize(length);code=command_copy(bytes,stem.data(),length);}
        if(code || absolute || stem!="initial_state")
            throw std::runtime_error("Initial save requires original relative initial_state submission; exception="+std::to_string(code));
        std::string error;
        if(!mt2fw::game::native::read_initial_save_world(mode,scope.folder,error))throw std::runtime_error(error);
        scope.metadata=runtime->capture_initial_save(scope.folder);
    } catch(const std::exception& error) {
        scope.cause=error.what();std::lock_guard lock(gate);
        report("Initial save metadata capture failed: "+scope.cause);
    }
    // Native saving keeps its original failure behavior if metadata cannot be represented.
    forward_blocking_save(mode,filename,absolute);
}
Json capture_save_metadata(const char* name,const fs::path& path) {
    if(!initial_save_scope)return runtime->capture_save(path_text(path.parent_path().filename()));
    auto& initial=*initial_save_scope;
    if(!initial.cause.empty())throw std::runtime_error("Initial save metadata unavailable: "+initial.cause);
    if(initial.consumed || !mt2fw::mt2::initial_save_path(name,initial.folder))
        throw std::runtime_error("Initial save metadata path or one-write ownership differs");
    initial.consumed=true;return initial.metadata;
}
void* open_write(const char* name) {
    auto file=original_open_write(name);if(!file||(!save_name(name)&&!temporary_save_name(name)))return file;
    try {
        auto path=physical_save(name,true);if(path.empty())throw std::runtime_error("PHYSFS write directory unavailable");
        Json metadata;{std::lock_guard lock(gate);if(!runtime)throw std::runtime_error("Framework save metadata runtime unavailable");metadata=capture_save_metadata(name,path);}
        std::lock_guard lock(save_gate);save_files[file]={path,metadata};
    }catch(const std::exception& error){std::lock_guard lock(gate);report(std::string("Save metadata capture failed: ")+error.what());}
    return file;
}
int close_file(void* file) {
    int result=original_close(file);std::lock_guard lock(save_gate);auto found=save_files.find(file);
    if(found!=save_files.end()) {
        if(result){
            if(temporary_save_name(path_text(found->second.path).c_str()))closed_temporary_saves[found->second.path.lexically_normal()]=std::move(found->second);
            else {save_jobs.push_back(std::move(found->second));save_wake.notify_one();}
        }
        else saved_files.push_back({{}, {}, "Original PHYSFS_close failed; save is not confirmed"});
        save_files.erase(found);
    }
    return result;
}
BOOL WINAPI move_file(LPCWSTR source,LPCWSTR destination,DWORD flags) {
    BOOL result=original_move(source,destination,flags);DWORD last=GetLastError();
    try {
        if(result&&source&&destination){std::lock_guard lock(save_gate);auto found=closed_temporary_saves.find(fs::path(source).lexically_normal());
            if(found!=closed_temporary_saves.end()){
                auto target=fs::path(destination).lexically_normal();auto relative=target.lexically_relative(root/"game-data");
                if(relative.empty()||relative.is_absolute()||*relative.begin()==".."||!save_name(path_text(target).c_str()))throw std::runtime_error("Confirmed save rename destination is outside private save storage");
                auto job=std::move(found->second);closed_temporary_saves.erase(found);job.path=target;save_jobs.push_back(std::move(job));save_wake.notify_one();
            }
        }
    }catch(const std::exception& error){OutputDebugStringA((std::string("error: save rename confirmation failed: ")+error.what()).c_str());}
    SetLastError(last);return result;
}
void start_save_worker() {
    save_worker=std::jthread([](std::stop_token stop){
        for(;;) {
            SaveJob job;
            {std::unique_lock lock(save_gate);save_wake.wait(lock,[&]{return stop.stop_requested()||!save_jobs.empty();});if(save_jobs.empty()&&stop.stop_requested())break;job=std::move(save_jobs.front());save_jobs.pop_front();}
            SaveCompletion result{job.metadata,{},{}};
            try {
                auto before=fs::last_write_time(job.path);auto size=fs::file_size(job.path);result.hash=file_digest(job.path);
                if(fs::last_write_time(job.path)!=before||fs::file_size(job.path)!=size)throw std::runtime_error("Save changed during confirmation hash; no metadata committed");
                store_save_metadata(root,job.metadata,result.hash);
            }catch(const std::exception& error){result.error=error.what();OutputDebugStringA((std::string("error: save confirmation failed: ")+result.error).c_str());}
            std::lock_guard lock(save_gate);saved_files.push_back(std::move(result));
        }
    });
}
void drain_saves() {
    std::deque<SaveCompletion> completed;{std::lock_guard lock(save_gate);completed.swap(saved_files);}
    for(auto& result:completed) {
        if(!result.error.empty()){report("Save confirmation failed: "+result.error);continue;}
        if(native_initial_metadata(result.metadata)) {
            ++confirmed_initial_saves;last_initial_save=result.hash;
        }else {runtime->save_acknowledged(result.metadata,result.hash);++confirmed_saves;last_save=result.hash;}
    }
}
void click_failure() {
    if(!diagnostic_click.cause.empty()&&diagnostic_click.cause!=reported_click_cause){
        reported_click_cause=diagnostic_click.cause;report(diagnostic_click.cause);
    }
}
bool copy_click_native(uintptr_t address,void* output,size_t bytes,std::string& error){
    SIZE_T copied=0;const bool ok=ReadProcessMemory(GetCurrentProcess(),reinterpret_cast<const void*>(address),output,bytes,&copied)!=0;
    const auto code=ok?0:GetLastError();
    if(!ok||copied!=bytes){error="ReadProcessMemory code="+std::to_string(code)+" copied="+std::to_string(copied)+" required="+std::to_string(bytes);return false;}
    return true;
}
void sample_click_native(const char* boundary) {
    if(!diagnostic_click.pending())return;
    if(click_native_samples.size()>=24){++click_native_samples_dropped;return;}
    Json row={{"boundary",boundary},{"frame",frames},{"phase",diagnostic_click.name()},
        {"elapsed_ms",GetTickCount64()-diagnostic_click.started},{"cause",""}};
    if(diagnostic_click.owner!=reinterpret_cast<uintptr_t>(window)||!window||
       diagnostic_click.window_id!=SDL_GetWindowID(window)||diagnostic_click.thread!=GetCurrentThreadId()){
        row["cause"]="Click native sample owned window/thread differs";
    }else{
        const auto value=mt2::read_click_native(reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr)),
            copy_click_native);
        row["cause"]=value.cause;
        row["input_read"]=value.input_read;row["cursor_read"]=value.cursor_read;row["screen_read"]=value.screen_read;
        row["input_normalized_xy"]=value.input_read?Json(value.input_xy):Json(nullptr);
        row["mouse_on_screen_124"]=value.input_read?Json(value.mouse_on_screen):Json(nullptr);
        row["left_pressed_released"]=value.input_read?Json(value.input_edges):Json(nullptr);
        row["native_screen_size"]=value.screen_read?Json(value.screen_size):Json(nullptr);
        if(value.cursor_read){
            row["cursor_ui_xy"]=value.cursor_ui;row["cursor_world_screen_xy"]=value.cursor_world_screen;
            row["cursor_world_pick"]=value.cursor_world_pick;row["cursor_ui_restrictions"]=value.restrictions;
            row["cursor_down_drag"]=value.cursor_down_drag;row["cursor_enabled_257"]=value.cursor_enabled;
            row["cursor_input_gate_256"]=value.input_gate;row["cursor_trap_gate_1e0"]=value.trap_gate;
            row["cursor_trap_present"]=value.trap;row["pressed_window_present"]=value.pressed_window;
            row["focus_window_present"]=value.focus_window;row["capture_window_present"]=value.capture_window;
            row["pressed_window_class_rva"]=value.pressed_window_class;row["focus_window_class_rva"]=value.focus_window_class;
            row["capture_window_class_rva"]=value.capture_window_class;
        }
        int width=0,height=0,pixel_width=0,pixel_height=0;
        if(SDL_GetWindowSize(window,&width,&height)&&SDL_GetWindowSizeInPixels(window,&pixel_width,&pixel_height)){
            row["sdl_window_size"]={width,height};row["sdl_pixel_size"]={pixel_width,pixel_height};
        }else row["sdl_dimensions_cause"]=SDL_GetError();
    }
    const auto cause=row.at("cause").get<std::string>();
    if(!cause.empty()&&cause!=click_native_read_cause){click_native_read_cause=cause;runtime->log("diagnostics","error",cause);}
    click_native_samples.push_back(std::move(row));
}
void push_click(mt2::DiagnosticClick::Edge edge) {
    static_assert(uint8_t(mt2::DiagnosticClick::Button::left)==SDL_BUTTON_LEFT&&uint8_t(mt2::DiagnosticClick::Button::right)==SDL_BUTTON_RIGHT);
    SDL_Event event{};
    if(edge==mt2::DiagnosticClick::Edge::enter){
        event.type=SDL_EVENT_WINDOW_MOUSE_ENTER;event.window.timestamp=diagnostic_click.stamp;
        event.window.windowID=diagnostic_click.window_id;
    }else if(edge==mt2::DiagnosticClick::Edge::motion){
        event.type=SDL_EVENT_MOUSE_MOTION;event.motion.timestamp=diagnostic_click.stamp;
        event.motion.windowID=diagnostic_click.window_id;event.motion.x=diagnostic_click.x;event.motion.y=diagnostic_click.y;
    }else{
        event.type=edge==mt2::DiagnosticClick::Edge::down?SDL_EVENT_MOUSE_BUTTON_DOWN:SDL_EVENT_MOUSE_BUTTON_UP;
        event.button.timestamp=diagnostic_click.stamp;event.button.windowID=diagnostic_click.window_id;
        event.button.button=uint8_t(diagnostic_click.button);event.button.down=edge==mt2::DiagnosticClick::Edge::down;
        event.button.clicks=1;event.button.x=diagnostic_click.x;event.button.y=diagnostic_click.y;
    }
    if(!SDL_PushEvent(&event))throw std::runtime_error(std::string("SDL click event enqueue failed: ")+SDL_GetError());
    // Preserve the timestamp actually retained by SDL, including filter updates.
    diagnostic_click.stamp=event.common.timestamp;
}
void observe_click(const SDL_Event& event,bool forwarded) {
    if(!diagnostic_click.pending())return;
    if(event.type==SDL_EVENT_WINDOW_MOUSE_ENTER||event.type==SDL_EVENT_WINDOW_MOUSE_LEAVE){
        diagnostic_click.presence(event.type==SDL_EVENT_WINDOW_MOUSE_ENTER,event.window.windowID,event.window.timestamp,forwarded,frames);
        if(forwarded&&event.window.windowID==diagnostic_click.window_id&&event.window.timestamp==diagnostic_click.stamp)
            sample_click_native(event.type==SDL_EVENT_WINDOW_MOUSE_ENTER?"mouse_enter_forwarded_before_consume":"mouse_leave_forwarded_before_consume");
    }
    if(event.type==SDL_EVENT_WINDOW_FOCUS_LOST&&event.window.windowID==diagnostic_click.window_id)
        diagnostic_click.fail("Diagnostic click lost owned window focus; no replay");
    if((event.type==SDL_EVENT_MOUSE_BUTTON_DOWN||event.type==SDL_EVENT_MOUSE_BUTTON_UP)&&event.button.button==uint8_t(diagnostic_click.button)){
        diagnostic_click.observe_button(event.type==SDL_EVENT_MOUSE_BUTTON_DOWN?mt2::DiagnosticClick::Edge::down:mt2::DiagnosticClick::Edge::up,
            event.button.button,event.button.windowID,event.button.timestamp,event.button.x,event.button.y,forwarded,frames);
        if(forwarded&&diagnostic_click.matches(event.button.windowID,event.button.timestamp,event.button.x,event.button.y))
            sample_click_native(event.type==SDL_EVENT_MOUSE_BUTTON_DOWN?"down_forwarded_before_consume":"up_forwarded_before_consume");
    }else if(event.type==SDL_EVENT_MOUSE_MOTION){
        diagnostic_click.observe(mt2::DiagnosticClick::Edge::motion,event.motion.windowID,event.motion.timestamp,
            event.motion.x,event.motion.y,forwarded,frames);
    }
    click_failure();
}
Json status() {
    auto value=runtime->status();value["pid"]=GetCurrentProcessId();value["frames"]=frames;value["running"]=running;value["ui_ready"]=ui_ready;value["menu_open"]=show_menu||mt2::desktop::visible();
    value["patches"]=runtime->patch_status();if(native_patches)value["patches"]["session_authority"]=native_patches->status();
    value["desktop_app"]=mt2::desktop::status();value["bar_tools"]=mt2::bar_tools::status();
    value["determinism_lab"]=step_runtime::lab::load_status();
    if(native_steps)value["step_service"]=native_steps->status();
    value["step_presentation"]=step_runtime::presentation_status();
    value["step_clock_pause"]=step_runtime::clock_pause::status();
    value["step_polling_delay"]=step_runtime::polling_delay::status();
    value["error"]=last_error;value["process_start_time"]=process_started;value["confirmed_saves"]=confirmed_saves;value["last_save"]=last_save;value["confirmed_initial_saves"]=confirmed_initial_saves;value["last_initial_save"]=last_initial_save;
    value["menu_input_active"]=menu_input_active;
    value["diagnostic_response"]={{"pending_id",pending_diagnostic_response?pending_diagnostic_response->at("id"):Json(nullptr)},
        {"terminal",diagnostic_response_terminal},{"publication_attempts",diagnostic_response_attempts},{"error",diagnostic_response_error}};
    value["diagnostic_click_native_readback"]={{"samples",click_native_samples},{"dropped",click_native_samples_dropped},
        {"motion_x_offset",offsetof(SDL_MouseMotionEvent,x)},{"motion_y_offset",offsetof(SDL_MouseMotionEvent,y)},
        {"motion_which_offset",offsetof(SDL_MouseMotionEvent,which)},{"sdl_version",SDL_VERSION}};
    value["diagnostic_click"]={{"id",diagnostic_click.id},{"phase",diagnostic_click.name()},{"button",diagnostic_click.button_name()},
        {"pending",diagnostic_click.pending()},{"unresolved",diagnostic_click.unresolved()},
        {"input_complete",diagnostic_click.phase==mt2::DiagnosticClick::Phase::complete},
        {"window_id",diagnostic_click.window_id},{"attempted_mask",diagnostic_click.attempted},
        {"borrowed_mouse_presence",diagnostic_click.borrowed_mouse},{"mouse_enter_attempted",diagnostic_click.enter_attempted},
        {"mouse_enter_queued",diagnostic_click.enter_queued},{"mouse_enter_forwarded",diagnostic_click.enter_forwarded},
        {"mouse_leave_attempted",diagnostic_click.leave_attempted},{"mouse_leave_forwarded",diagnostic_click.leave_forwarded},
        {"restore_skipped_physical_mouse_focus",diagnostic_click.restore_skipped_physical_focus},
        {"position_attempted",diagnostic_click.position_attempted},{"position_forwarded",diagnostic_click.position_forwarded},
        {"last_logical_x",diagnostic_click.last_position_x},{"last_logical_y",diagnostic_click.last_position_y},
        {"queued_mask",diagnostic_click.queued},{"forwarded_mask",diagnostic_click.forwarded},
        {"cause",diagnostic_click.cause}};
    if(window){value["relative_mouse"]=SDL_GetWindowRelativeMouseMode(window);value["text_input_active"]=SDL_TextInputActive(window);value["cursor_visible"]=SDL_CursorVisible();}
    if(!timings.empty()){std::vector<double> sorted(timings.begin(),timings.end());std::sort(sorted.begin(),sorted.end());value["core_ms_p95"]=sorted[size_t((sorted.size()-1)*0.95)];value["core_ms_samples"]=sorted.size();}
    value["measurement_mode"]=benchmark_mode;
    for(auto pair:{std::pair{"original_update_ms_p95",&original_timings},std::pair{"total_update_ms_p95",&total_timings}})if(!pair.second->empty()){std::vector<double> sorted(pair.second->begin(),pair.second->end());std::sort(sorted.begin(),sorted.end());value[pair.first]=sorted[size_t((sorted.size()-1)*0.95)];}
    Json logs=Json::array();for(auto& item:runtime->logs())logs.push_back({{"mod",item.mod},{"level",item.level},{"message",item.message}});value["logs"]=logs;return value;
}
void menu_input(bool visible) {
    if(!window||menu_input_active==visible)return;
    menu_input_active=visible;
    if(visible){
        restore_relative=SDL_GetWindowRelativeMouseMode(window);
        restore_cursor_visible=SDL_CursorVisible();
        if(!original_relative(window,false))report(std::string("Disable relative mouse failed: ")+SDL_GetError());
        if(!SDL_ShowCursor())report(std::string("Show cursor failed: ")+SDL_GetError());
        if(!SDL_StartTextInput(window))report(std::string("Start text input failed: ")+SDL_GetError());
    }else{
        if(!SDL_StopTextInput(window))report(std::string("Stop text input failed: ")+SDL_GetError());
        if(restore_relative&&!original_relative(window,true))report(std::string("Restore relative mouse failed: ")+SDL_GetError());
        if(!(restore_cursor_visible?SDL_ShowCursor():original_hide()))report(std::string("Restore cursor visibility failed: ")+SDL_GetError());
    }
}
void menu_state(bool visible) {
    show_menu=visible;menu_input(visible);
}
bool key_down(const Json& key) {
    const auto binding=KeyBinding::parse(key);
    if(!window||show_menu||mt2::desktop::visible()||(ui_ready&&ImGui::GetIO().WantTextInput)||SDL_GetKeyboardFocus()!=window)return false;
    int count=0;const bool* keys=original_keyboard_state(&count);const auto mods=SDL_GetModState();
    return binding.scancode<count&&keys[binding.scancode]&&(!(binding.modifiers&KeyBinding::ctrl)||mods&SDL_KMOD_CTRL)&&
        (!(binding.modifiers&KeyBinding::shift)||mods&SDL_KMOD_SHIFT)&&(!(binding.modifiers&KeyBinding::alt)||mods&SDL_KMOD_ALT);
}
Json ui_request(const std::string& op,const Json& args) {
    if(op=="ui.world_marker"||op=="ui.world_project")return mt2::world_markers::request(op,args);
    if(op=="ui.app")return mt2::desktop::app(args);
    if(op=="ui.new_world")return mt2::desktop::new_world(args);
    if(op=="ui.native")return mt2::desktop::native_window(args);
    if(op=="ui.alert")return mt2::desktop::alert(args);
    if(op=="ui.rows")return mt2::desktop::window_rows(args);
    if(op=="ui.notify")return mt2::widgets::notify(args);
    if(!ui_ready||!ImGui::GetCurrentContext())throw std::runtime_error("UI context unavailable");
    if(op=="ui.document"||op=="ui.image.load")return mt2fw::document_ui::request(op,args,root);
    auto id=args.at("mod_id").get<std::string>();
    if(op=="ui.begin") {
        size_t index=0;for(auto& plugin:runtime->plugins()){if(plugin->manifest.id==id)break;if(plugin->manifest.capabilities.contains("ui"))++index;}
        return mt2::widgets::begin(id,args,index,show_menu||mt2::desktop::visible());
    }
    if(op=="ui.end"){ImGui::End();return true;}
    return mt2::widgets::draw(id,op,args);
}
void render_menu() {
    if(!show_menu)return;
    ImGui::SetNextWindowSize(ImVec2(850,590),ImGuiCond_FirstUseEver);
    bool opened=show_menu;
    std::string title=details_mod.empty()?"MT2 Mod Framework - Developer tools":"Mod settings - "+details_mod;
    if(ImGui::Begin(title.c_str(),&opened)) {
        ImGui::TextUnformatted(tr("Mods und Einstellungen","Mods and settings"));ImGui::SameLine();
        if(ImGui::Button(german?"English":"Deutsch"))german=!german;
        ImGui::SameLine();ImGui::Checkbox(tr("Entwicklerfenster","Developer tools"),&developer);
        ImGui::Separator();
        if(!last_error.empty()){ImGui::TextWrapped("%s",last_error.c_str());if(ImGui::SmallButton(tr("Meldung schließen","Dismiss message")))last_error.clear();ImGui::Separator();}
        for(auto& p:runtime->plugins()) {
            if(!details_mod.empty()&&p->manifest.id!=details_mod)continue;
            ImGui::PushID(p->manifest.id.c_str());
            bool active=runtime->enabled(p->manifest.id);
            if(ImGui::Checkbox(p->manifest.name.c_str(),&active))runtime->set_enabled(p->manifest.id,active);
            ImGui::SameLine();ImGui::TextDisabled("%s | %s",p->manifest.version.c_str(),p->manifest.type.c_str());
            if(!p->manifest.needs_restart()){ImGui::SameLine();if(ImGui::SmallButton(tr("Neu laden","Reload")))runtime->request_reload(p->manifest.id);}
            else {ImGui::SameLine();ImGui::TextDisabled("%s",tr("Neustart erforderlich","Restart required"));}
            if(!p->error.empty())ImGui::TextWrapped("%s",p->error.c_str());
            if(!p->manifest.dependencies.empty()&&ImGui::TreeNode(tr("Abhängigkeiten","Dependencies"))){for(auto& [name,range]:p->manifest.dependencies)ImGui::Text("%s %s",name.c_str(),range.c_str());ImGui::TreePop();}
            for(const auto& key:p->config_order) {
                auto schema=p->config_schema.at(key);auto label=schema.value("label",key);bool changed=false;Json value=p->config.at(key);
                if(schema.contains("options"))changed=mt2::widgets::choice(label,value,schema["options"]);
                else if(schema["type"]=="boolean"){bool v=value;changed=ImGui::Checkbox(label.c_str(),&v);value=v;}
                else if(schema["type"]=="integer"){int v=value;changed=ImGui::SliderInt(label.c_str(),&v,schema.value("min",0),schema.value("max",100));value=v;}
                else if(schema["type"]=="number"){float v=value;changed=ImGui::SliderFloat(label.c_str(),&v,schema.value("min",0.f),schema.value("max",100.f));value=v;}
                else if(schema["type"]=="string"){std::array<char,1024> buffer{};auto s=value.get<std::string>();std::memcpy(buffer.data(),s.c_str(),std::min(s.size(),buffer.size()-1));changed=ImGui::InputText(label.c_str(),buffer.data(),buffer.size());value=buffer.data();}
                if(schema.contains("description")&&ImGui::IsItemHovered())ImGui::SetTooltip("%s",schema["description"].get_ref<const std::string&>().c_str());
                if(changed)runtime->request(*p,"config.set",{{"key",key},{"value",value}});
            }
            if(developer)ImGui::Text("%s: %.3f ms | %llu %s",tr("Letzter Aufruf","Last call"),p->last_ms,p->calls,tr("Aufrufe","calls"));
            ImGui::Separator();ImGui::PopID();
        }
        if(runtime->plugins().empty())ImGui::TextWrapped("%s",tr("Noch keine Mods. Erstelle eine Mod im MT2FW-Helfer oder installiere ein Mod-ZIP.","No mods installed. Create a mod in the MT2FW helper or install a mod ZIP."));
        if(developer) {
            if(ImGui::CollapsingHeader(tr("Patch-Callbacks","Patch callbacks"))) {
                auto snapshot=runtime->patches.status();
                ImGui::Text("%s: %s",tr("Generation","Generation"),snapshot.at("generation").get_ref<const std::string&>().c_str());
                if(native_patches) {
                    auto authority=native_patches->status();
                    ImGui::TextWrapped("%s: %s",tr("Schreibfreigabe","Write authority"),authority.at("role").get_ref<const std::string&>().c_str());
                    ImGui::TextWrapped("%s",authority.at("reason").get_ref<const std::string&>().c_str());
                }
                ImGui::BeginChild("patch-order",ImVec2(0,180),true);
                if(snapshot.at("patches").empty())ImGui::TextUnformatted(tr("Keine Patches registriert","No patches registered"));
                for(auto& patch:snapshot.at("patches")) {
                    ImGui::TextWrapped("%s | %s | %s",patch.at("key").get_ref<const std::string&>().c_str(),patch.at("target").get_ref<const std::string&>().c_str(),patch.at("mode").get_ref<const std::string&>().c_str());
                    ImGui::Text("%s: %llu | %s: %d",tr("Reihenfolge","Order"),patch.at("order").get<unsigned long long>(),tr("Priorität","Priority"),patch.at("priority").get<int>());
                    for(auto& reference:patch.at("unresolved"))ImGui::TextWrapped("%s: %s",tr("Referenz fehlt","Missing reference"),reference.get_ref<const std::string&>().c_str());
                    if(!patch.at("last_error").get_ref<const std::string&>().empty())ImGui::TextWrapped("%s",patch.at("last_error").get_ref<const std::string&>().c_str());
                    ImGui::Separator();
                }
                ImGui::EndChild();
            }
            if(ImGui::CollapsingHeader(tr("Lua-Konsole","Lua console"),ImGuiTreeNodeFlags_DefaultOpen)) {
                ImGui::TextWrapped("%s",tr("Lua-Code oder ein Befehl wie /help. Das Ergebnis steht im Log.","Lua code, or a command such as /help. The result appears in the log."));
                ImGui::SetNextItemWidth(-120);
                const bool entered=ImGui::InputText("##console",console_input,sizeof(console_input),ImGuiInputTextFlags_EnterReturnsTrue);
                if(entered)ImGui::SetKeyboardFocusHere(-1);
                ImGui::SameLine();
                if((ImGui::Button(tr("Ausführen","Run"))||entered)&&console_input[0])console_lines.push_back(console_input);
            }
            if(ImGui::CollapsingHeader(tr("Objektinspektor","Object inspector"))) {
                static Json inspected=Json::array();
                if(mt2::in_world()) {
                    try {if(ImGui::Button(tr("Objekte lesen","Read objects")))inspected=mt2::request("objects.list",{{"limit",32}});for(auto& row:inspected)ImGui::TextUnformatted(row.dump().c_str());}
                    catch(const std::exception& error){ImGui::TextWrapped("%s",error.what());}
                }else ImGui::TextUnformatted(tr("Keine Welt geladen","No world loaded"));
            }
            ImGui::InputText(tr("Log-Filter","Log filter"),filter,sizeof(filter));
            ImGui::BeginChild("logs",ImVec2(0,160),true);
            for(auto& line:runtime->logs())if(!filter[0]||line.mod.find(filter)!=std::string::npos||line.message.find(filter)!=std::string::npos)ImGui::TextWrapped("[%s] %s: %s",line.mod.c_str(),line.level.c_str(),line.message.c_str());
            ImGui::EndChild();
        }
    }
    ImGui::End();if(!opened)menu_state(false);
}
void capture() {
    if(pending_capture.empty())return;
    int width=0,height=0;SDL_GetWindowSizeInPixels(window,&width,&height);
    if(width<=0||height<=0||uint64_t(width)*height>16000000)throw std::runtime_error("Screenshot dimensions invalid");
    std::vector<unsigned char> pixels(size_t(width)*height*4);GLint pack=0;glGetIntegerv(GL_PACK_ALIGNMENT,&pack);glPixelStorei(GL_PACK_ALIGNMENT,1);glReadPixels(0,0,width,height,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());glPixelStorei(GL_PACK_ALIGNMENT,pack);
    if(auto error=glGetError();error!=GL_NO_ERROR)throw std::runtime_error("Screenshot glReadPixels failed: "+std::to_string(error));
    for(size_t i=0;i<pixels.size();i+=4)std::swap(pixels[i],pixels[i+2]);
    BITMAPFILEHEADER file{};file.bfType=0x4d42;file.bfOffBits=sizeof(file)+sizeof(BITMAPINFOHEADER);file.bfSize=file.bfOffBits+DWORD(pixels.size());
    BITMAPINFOHEADER info{};info.biSize=sizeof(info);info.biWidth=width;info.biHeight=height;info.biPlanes=1;info.biBitCount=32;info.biCompression=BI_RGB;
    auto path=confined(root/"diagnostics",pending_capture+".bmp");std::ofstream stream(path,std::ios::binary);stream.write(reinterpret_cast<char*>(&file),sizeof(file));stream.write(reinterpret_cast<char*>(&info),sizeof(info));stream.write(reinterpret_cast<char*>(pixels.data()),pixels.size());stream.close();if(!stream)throw std::runtime_error("Screenshot file write failed");
    atomic_json(root/"diagnostics"/"capture.json",{{"id",pending_capture},{"path",path_text(path)},{"width",width},{"height",height},{"sha256",file_digest(path)}});pending_capture.clear();
}
bool publish_diagnostic_response(){
    if(!pending_diagnostic_response)return true;
    if(diagnostic_response_terminal)return false;
    ++diagnostic_response_attempts;
    try{atomic_json(root/"diagnostics"/"response.json",*pending_diagnostic_response);}
    catch(const std::exception& problem){
        const std::string cause=problem.what();
        diagnostic_response_terminal=cause!="Atomic JSON replacement failed Win32=32";
        const auto message="Diagnostic response publication failed id="+pending_diagnostic_response->at("id").get<std::string>()+
            " target="+path_text(root/"diagnostics"/"response.json")+" cause="+cause+
            (diagnostic_response_terminal?"; terminal, completed response retained; operation will not replay":"; completed response retained for publication retry; operation will not replay");
        if(diagnostic_response_error!=message){
            diagnostic_response_error=message;
            if(diagnostic_response_terminal)report(message);
            else runtime->log("diagnostics","warn",message);
        }
        return false;
    }
    const auto id=pending_diagnostic_response->at("id").get<std::string>();
    pending_diagnostic_response.reset();
    const bool recovered=!diagnostic_response_error.empty();
    if(last_error==diagnostic_response_error)last_error.clear();
    diagnostic_response_error.clear();
    if(recovered)runtime->log("diagnostics","info","Diagnostic response publication recovered id="+id+" attempts="+std::to_string(diagnostic_response_attempts)+"; operation was not replayed");
    return true;
}

void diagnostics(bool terminal=false) {
    auto now=std::chrono::steady_clock::now();if(now-previous_diagnostic<std::chrono::milliseconds(100))return;previous_diagnostic=now;
    if(pending_diagnostic_response){publish_diagnostic_response();return;}
    auto path=root/"diagnostics"/"request.json";if(!fs::exists(path))return;
    auto request=read_json(path);auto id=request.at("id").get<std::string>();if(id==last_request)return;
    last_request=id;
    if(request.value("pid",uint32_t(0))!=GetCurrentProcessId()||request.value("process_start_time",std::string())!=process_started) {
        runtime->log("diagnostics","info","Skipped retained request from another process: "+id);return;
    }
    Json response={{"id",id},{"pid",GetCurrentProcessId()},{"process_start_time",process_started}};
    try {
        if(id.empty()||id.size()>64||id.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-_")!=std::string::npos)throw std::runtime_error("Invalid diagnostic request ID");
        auto op=request.at("operation").get<std::string>();auto args=request.value("arguments",Json::object());Json result;
        if(terminal&&op!="status"&&op!="desktop_status"&&op!="desktop_activate"&&op!="capture"&&op!="step_rng_trace")
            throw std::runtime_error("Terminal session permits only local status, capture and owned panel requests");
        if(!step_runtime::lab::allowed(op))throw std::runtime_error("Operation rejected while private deterministic gate owns the world");
        if(op.starts_with("determinism_")||(step_runtime::lab::active()&&op=="load"))result=step_runtime::lab::request(op,args);
        else if(op=="status")result=status();
        else if(op=="step_rng_trace")result=step_runtime::rng_diagnostic(args);
        else if(op=="benchmark_reset"){timings.clear();original_timings.clear();total_timings.clear();result={{"reset",true},{"mode",benchmark_mode}};}
        else if(op=="reload"){runtime->request_reload(args.at("id"));result={{"accepted",true}};}
        else if(op=="menu"){details_mod.clear();menu_state(args.value("visible",true));developer=args.value("developer",true);result={{"visible",show_menu}};}
        else if(op=="desktop_status")result=terminal?mt2::desktop::terminal_status():mt2::desktop::status();
        else if(op=="desktop_activate")result=terminal?mt2::desktop::terminal_activate(args):mt2::desktop::activate(args);
        else if(op=="capture"){if(!pending_capture.empty())throw std::runtime_error("Screenshot already pending");pending_capture=id;result={{"accepted",true},{"id",id}};}
        else if(op=="key") {
            if(!window)throw std::runtime_error("Diagnostic input requires the game window");
            auto code=args.at("scancode").get<int>();if(code<=0||code>=SDL_SCANCODE_COUNT)throw std::runtime_error("Invalid diagnostic scancode");
            SDL_Event down{};down.type=SDL_EVENT_KEY_DOWN;down.key.windowID=SDL_GetWindowID(window);down.key.scancode=SDL_Scancode(code);down.key.key=SDL_GetKeyFromScancode(down.key.scancode,SDL_KMOD_NONE,false);down.key.down=true;
            SDL_Event up=down;up.type=SDL_EVENT_KEY_UP;up.key.down=false;
            if(!SDL_PushEvent(&down)||!SDL_PushEvent(&up))throw std::runtime_error(std::string("SDL key event enqueue failed: ")+SDL_GetError());result={{"accepted",true}};
        }
        else if(op=="click") {
            const auto button=mt2::DiagnosticClick::parse_button(args.value("button",std::string("left")));
            float x=args.at("x"),y=args.at("y");int width=0,height=0;if(!window||!SDL_GetWindowSize(window,&width,&height)||x<0||y<0||x>=width||y>=height)throw std::runtime_error("Diagnostic click is outside the owned game client");
            const auto initial_mouse=mt2::read_click_native(reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr)),copy_click_native,true);
            if(!initial_mouse.input_read)throw std::runtime_error(initial_mouse.cause);
            diagnostic_click.begin(id,reinterpret_cast<uintptr_t>(window),SDL_GetWindowID(window),GetCurrentThreadId(),
                x,y,SDL_GetTicksNS(),GetTickCount64(),push_click,initial_mouse.mouse_on_screen==0,button);
            reported_click_cause.clear();click_native_samples=Json::array();click_native_samples_dropped=0;click_native_read_cause.clear();
            diagnostic_mouse_x=x;diagnostic_mouse_y=y;diagnostic_mouse_frames=3;result={{"accepted",true}};
        }
        else if(op=="text"){
            if(!ui_ready||!ImGui::GetIO().WantTextInput)throw std::runtime_error("Diagnostic text requires a focused framework text field");
            auto text=args.at("text").get<std::string>();if(text.size()>256||text.find('\0')!=std::string::npos)throw std::runtime_error("Diagnostic text exceeds its input budget");
            ImGui::GetIO().AddInputCharactersUTF8(text.c_str());result={{"accepted",true}};
        }
        else if(op=="console")result={{"result",runtime->console(args.at("line").get<std::string>())}};
        else if(op=="plugin_request") {
            auto plugin_id=args.at("id").get<std::string>();
            auto found=std::find_if(runtime->plugins().begin(),runtime->plugins().end(),[&](auto& p){return p->manifest.id==plugin_id&&p->active;});
            if(found==runtime->plugins().end())throw std::runtime_error("Active diagnostic plugin not found");
            result=runtime->request(**found,args.at("operation"),args.value("arguments",Json::object()));
        }else if(op.starts_with("resync."))result=step_runtime::resync::request(op,args);
        else result=mt2::diagnostic(op,args);
        if(op=="engine_status")result["determinism_lab"]=step_runtime::lab::load_status();
        response["ok"]=true;response["result"]=result;
    }catch(const std::exception& error){response["ok"]=false;response["error"]=error.what();}
    pending_diagnostic_response=std::move(response);diagnostic_response_error.clear();diagnostic_response_terminal=false;diagnostic_response_attempts=0;
    if(!pending_diagnostic_response->at("ok").get<bool>())runtime->log("diagnostics","error",pending_diagnostic_response->at("error").get<std::string>());
    publish_diagnostic_response();
}
void update(void* game,float dt) {
    // Framework work wraps GameUpdate; Mode, Screen and the late pass follow it.
    using step_runtime::trace::Phase;
    step_runtime::trace::Mark update_phase(Phase::Framework,Phase::Ui);
    {std::lock_guard lock(gate);sample_click_native("game_update_entry_after_input");}
    auto native_begin=std::chrono::steady_clock::now();double auxiliary=auxiliary_ms;auxiliary_ms=0;
    bool paired=false;
    {std::lock_guard lock(gate);if(running&&native_services){
        if(!engine_thread)engine_thread=GetCurrentThreadId();
        if(engine_thread!=GetCurrentThreadId()){report("Native frame update changed thread identity");}
        else {if(native_routes)native_routes->set_game_thread(engine_thread);if(native_ownership)native_ownership->set_game_thread(engine_thread);if(native_patches)native_patches->set_game_thread(engine_thread);native_services->set_game_thread(engine_thread);try{step_runtime::configure();native_services->begin_frame(game,dt);paired=true;}catch(const std::exception& error){report(std::string("Native frame begin failed: ")+error.what());}}
    }}
    std::optional<PatchRegistry::Run> patch_run;
    {std::lock_guard lock(gate);if(running&&runtime&&runtime->patches.has_subscribers("game.update")){
        try{patch_run.emplace(runtime->patches.begin("game.update",{{"epoch",std::to_string(runtime->patch_epoch())},{"thread",std::to_string(GetCurrentThreadId())},{"dt",dt},{"lua_allowed",engine_thread==GetCurrentThreadId()}},nullptr,false));}
        catch(const std::exception& error){report(std::string("Native Update patch begin failed: ")+error.what());}
        catch(...){report("Native Update patch begin failed: unknown native exception");}
    }}
    auto end_patches=[&](bool returned) noexcept {
        if(!patch_run)return;
        try{runtime->patches.end(*patch_run,{{"original_returned",returned}});}
        catch(const std::exception& error){report(std::string("Native Update patch end failed: ")+error.what());}
        catch(...){report("Native Update patch end failed: unknown native exception");}
    };
    {
        std::lock_guard lock(gate);
        diagnostic_click.check(reinterpret_cast<uintptr_t>(window),window?SDL_GetWindowID(window):0,GetCurrentThreadId(),GetTickCount64());
        click_failure();
    }
    auto original_begin=std::chrono::steady_clock::now();
    step_runtime::trace::enter(Phase::Simulation);
    try{original_update(game,dt);}
    catch(...){std::lock_guard lock(gate);diagnostic_click.fail("Diagnostic click original GameUpdate raised; no replay");click_failure();end_patches(false);if(paired)native_services->end_frame(false);if(shutdown_requested&&!native_services->in_frame())finish_shutdown();throw;}
    auto original_end=std::chrono::steady_clock::now();
    // Original GameUpdate has returned. Keep its successful lifecycle result
    // even if the opt-in task boundary fails before Framework post callbacks.
    step_runtime::trace::enter(Phase::TaskDrain);
    try{step_runtime::after_update(game);}
    catch(...){std::lock_guard lock(gate);diagnostic_click.fail("Deterministic task boundary failed after original GameUpdate; no replay");click_failure();end_patches(true);if(paired)native_services->end_frame(true);if(shutdown_requested&&!native_services->in_frame())finish_shutdown();throw;}
    step_runtime::trace::enter(Phase::Framework);
    std::lock_guard lock(gate);
    sample_click_native("original_game_update_return");
    end_patches(true);
    if(paired)native_services->end_frame(true);
    if(native_routes)for(auto& [owner,cause]:native_routes->drain_errors())runtime->log(owner->manifest.id,"error",cause);
    if(native_ownership)for(auto& [owner,cause]:native_ownership->drain_errors())runtime->log(owner->manifest.id,"error",cause);
    if(shutdown_requested){if(!native_services->in_frame())finish_shutdown();return;}
    double original_ms=std::chrono::duration<double,std::milli>(original_end-original_begin).count()-auxiliary_ms;
    double paired_ms=std::chrono::duration<double,std::milli>(original_begin-native_begin).count()+std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-original_end).count();
    if(!running)return;
    auto begin=std::chrono::steady_clock::now();
    try {
        if(!engine_thread)engine_thread=GetCurrentThreadId();
        if(engine_thread!=GetCurrentThreadId())throw std::runtime_error("Game update changed thread identity");
        if(step_runtime::lab::active()||benchmark_mode=="baseline")mt2::measurement_frame();else {
            mt2::frame(*runtime,dt);mt2::world_markers::frame();drain_saves();runtime->end_frame();mt2::desktop::end_frame();
            try{mt2::desktop::frame(german);}catch(const std::exception& error){report(std::string("Mods desktop failed: ")+error.what());}
            try{mt2::bar_tools::frame();}catch(const std::exception& error){report(std::string("Build bar tools failed: ")+error.what());}
        }++frames;
        auto lines=std::move(console_lines);console_lines.clear();
        for(auto& line:lines){
            runtime->log("console","info","> "+line);
            try{auto result=runtime->console(line);runtime->log("console","info",result.empty()?"(no result)":result);}
            catch(const std::exception& error){runtime->log("console","error",error.what());}
        }
        diagnostics();
        auto finish=std::chrono::steady_clock::now();if(finish-previous_status>std::chrono::seconds(1)){previous_status=finish;
            // The next write follows in one second.
            try{atomic_json(root/"status.json",status());}catch(const std::exception& error){runtime->log("framework","warn",std::string("status.json is not up to date: ")+error.what());}}
        double core_ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-begin).count()+auxiliary+auxiliary_ms+paired_ms;auxiliary_ms=0;
        timings.push_back(core_ms);original_timings.push_back(original_ms);total_timings.push_back(original_ms+core_ms);
        if(timings.size()>2048){timings.pop_front();original_timings.pop_front();total_timings.pop_front();}
    }catch(const std::exception& error){report(std::string("Game update failed: ")+error.what());}
    sample_click_native("framework_update_exit_before_screen");
}
bool swap(SDL_Window* target) {
    if(step_runtime::terminal_presenting()){
        // Present may retain an offscreen read target. Capture the same window
        // framebuffer used by the normal render path, then restore native state.
        {WindowFramebuffer framebuffer;capture();}
        const bool result=original_swap(target);step_runtime::terminal_swap_result(result);return result;
    }
    step_runtime::lab::capture_wait_frame(target);step_runtime::capture(target);
    if(step_runtime::lab::enabled())window=target;
    auto begin=std::chrono::steady_clock::now();
    std::lock_guard lock(gate);
    if(runtime&&running&&target==window){
        sample_click_native("present_entry_after_screen");
        try{
            // CoreGo presents after Mode/Screen updates, later than GameUpdate's return.
            diagnostic_click.present(reinterpret_cast<uintptr_t>(target),SDL_GetWindowID(target),GetCurrentThreadId(),
                frames,GetTickCount64(),push_click,SDL_GetMouseFocus()==window);
        }catch(const std::exception&){
            // The helper retains the enqueue cause; report it without aborting presentation.
            click_failure();
        }
        click_failure();
    }
    if(runtime&&running&&!show_menu&&runtime->plugins().empty()&&pending_capture.empty())return step_runtime::native_swap(target);
    try {
        if(runtime&&running) {
            if(!ui_ready) {
                window=target;ImGui::CreateContext();ImGui::GetIO().IniFilename=nullptr;ImGui::StyleColorsDark();mt2::look::apply_style();
                // Native game UI owns the cursor. The ImGui management menu sets visibility explicitly.
                ImGui::GetIO().ConfigFlags|=ImGuiConfigFlags_NoMouseCursorChange;
                mt2::look::Fonts fonts;
                try { fonts=mt2::look::load_fonts(mt2::read_game_file); }
                catch(const std::exception& error) { runtime->log("framework","warn",std::string("Mod windows use a Windows font, the font of the game is unavailable: ")+error.what()); }
                document_ui::initialize(fonts.body,fonts.heading);
                if(!ImGui_ImplSDL3_InitForOpenGL(window,SDL_GL_GetCurrentContext())||!ImGui_ImplOpenGL3_Init("#version 150"))throw std::runtime_error("Framework UI backend initialization failed");
                bind_framebuffer=reinterpret_cast<BindFramebuffer>(SDL_GL_GetProcAddress("glBindFramebuffer"));
                if(!bind_framebuffer)throw std::runtime_error("Framework framebuffer entrypoint unavailable");
                ui_ready=true;
                menu_input(show_menu);
            }
            WindowFramebuffer framebuffer;
            document_ui::collect(*runtime);
            ImGui_ImplOpenGL3_NewFrame();ImGui_ImplSDL3_NewFrame();
            // Keep synthetic hit testing independent of the user's physical mouse position.
            if(diagnostic_mouse_frames>0){ImGui::GetIO().AddMousePosEvent(diagnostic_mouse_x,diagnostic_mouse_y);--diagnostic_mouse_frames;}
            ImGui::NewFrame();
            // Keep render callbacks running while management owns the visible UI and input.
            bool management=show_menu||mt2::desktop::visible();
            if(management)ImGui::PushStyleVar(ImGuiStyleVar_Alpha,0.f);
            runtime->rendering=true;runtime->emit("render");runtime->rendering=false;
            if(management)ImGui::PopStyleVar();
            render_menu();mt2::widgets::draw_notices();ImGui::Render();ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());capture();
        }
    }catch(const std::exception& error){if(runtime)runtime->rendering=false;report(std::string("Framework render failed: ")+error.what());}
    auxiliary_ms+=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-begin).count();return step_runtime::native_swap(target);
}
mt2::InputDrain<SDL_Event> input_drain;
// The game reads this event in the current frame: the observers see it as forwarded.
void deliver_polled(const SDL_Event& event){
    observe_click(event,true);
    if(native_ownership){static_assert(sizeof(SDL_Event)<=MT2FW_MT2_EVENT_COPY_BYTES);MT2FW_MT2_PolledEvent observed{sizeof(observed),sizeof(SDL_Event),SDL_VERSION,0,0,GetCurrentThreadId(),&event};native_ownership->observe_input(observed);}
}
bool poll_drain(SDL_Event* event);
bool overlay_shown(){return show_menu||(!mt2::desktop::visible()&&!runtime->plugins().empty())||!pending_capture.empty();}
// A frame's drain ends when poll reports no event. A second edge of a mouse button in one drain ends it early and
// opens the next drain, so a press and its release always reach the game in different frames.
bool poll(SDL_Event* event) {
    {
        std::lock_guard lock(gate);
        if(input_drain.holding()){
            if(!event)return true;
            *event=input_drain.release();
            if(runtime&&running)deliver_polled(*event);
            return true;
        }
    }
    const bool received=poll_drain(event);
    if(!received&&event){std::lock_guard lock(gate);input_drain.end();}
    return received;
}
bool poll_drain(SDL_Event* event) {
    {
        std::lock_guard lock(gate);
        if(diagnostic_click.finish_position_poll(GetCurrentThreadId())){
            sample_click_native("poll_drain_end_after_final_motion");return false;
        }
    }
    for(;;) {
        bool restoring_mouse=false;
        {
            std::lock_guard lock(gate);
            if(event&&runtime&&running&&diagnostic_click.restore_mouse(reinterpret_cast<uintptr_t>(window),
                    window?SDL_GetWindowID(window):0,GetCurrentThreadId(),GetTickCount64())){
                // Restore before pumping genuine events, so a new physical enter wins normally.
                *event={};event->type=SDL_EVENT_WINDOW_MOUSE_LEAVE;
                event->window.windowID=diagnostic_click.window_id;event->window.timestamp=diagnostic_click.stamp;
                restoring_mouse=true;
            }
            click_failure();
        }
        const bool received=restoring_mouse||original_poll(event);
        HookCost cost;
        if(!event)return received;
        std::lock_guard lock(gate);
        if(!runtime||!running)return received;
        bool final_position=false;
        if(!received){
            final_position=diagnostic_click.drain_position(reinterpret_cast<uintptr_t>(window),
                window?SDL_GetWindowID(window):0,GetCurrentThreadId(),frames,GetTickCount64());
            click_failure();
            if(!final_position)return false;
            // Native vsInput retains the last motion of this drain, not button x/y.
            *event={};event->type=SDL_EVENT_MOUSE_MOTION;event->motion.timestamp=diagnostic_click.stamp;
            event->motion.windowID=diagnostic_click.window_id;
            event->motion.x=diagnostic_click.x;event->motion.y=diagnostic_click.y;
        }
        if(event->type==SDL_EVENT_KEY_DOWN&&event->key.scancode==SDL_SCANCODE_F10&&!event->key.repeat){
            if(show_menu)menu_state(false);else mt2::desktop::request_toggle();continue;
        }
        if(event->type==SDL_EVENT_KEY_UP&&event->key.scancode==SDL_SCANCODE_F10)continue;
        const bool overlay_visible=overlay_shown();
        if(ui_ready&&overlay_visible)ImGui_ImplSDL3_ProcessEvent(event);
        if(mt2::desktop::input(*event,window?SDL_GetWindowID(window):0,
            show_menu||mt2::desktop::visible()||(ui_ready&&overlay_visible&&ImGui::GetIO().WantCaptureKeyboard)))continue;
        if(event->type==SDL_EVENT_KEY_DOWN&&!event->key.repeat&&!show_menu&&!mt2::desktop::visible()) {
            std::vector<Json> owned;
            bool typing=ui_ready&&ImGui::GetIO().WantTextInput;
            const KeyBinding pressed{int(event->key.scancode),(event->key.mod&SDL_KMOD_CTRL?KeyBinding::ctrl:0)|(event->key.mod&SDL_KMOD_SHIFT?KeyBinding::shift:0)|(event->key.mod&SDL_KMOD_ALT?KeyBinding::alt:0)};
            const bool function_key=event->key.scancode>=SDL_SCANCODE_F1&&event->key.scancode<=SDL_SCANCODE_F12;
            for(auto& p:runtime->plugins())if(p->active&&(!typing||function_key))for(auto& [name,binding]:p->hotkeys)if(binding==pressed)
                owned.push_back({{"name",name},{"owner",p->manifest.id},{"scancode",binding.scancode}});
            // A failing callback may clear its owner's bindings, so dispatch after taking the snapshot.
            for(auto& value:owned)runtime->emit("input",value);
        }
        if(ui_ready&&overlay_visible) {
            const auto& io=ImGui::GetIO();bool mouse=event->type>=SDL_EVENT_MOUSE_MOTION&&event->type<=SDL_EVENT_MOUSE_WHEEL;
            bool keyboard=event->type==SDL_EVENT_KEY_DOWN||event->type==SDL_EVENT_KEY_UP||event->type==SDL_EVENT_TEXT_INPUT||event->type==SDL_EVENT_TEXT_EDITING;
            if((mouse&&io.WantCaptureMouse)||(keyboard&&io.WantCaptureKeyboard)){
                if(final_position){diagnostic_click.position_delivered(false);click_failure();diagnostic_click.finish_position_poll(GetCurrentThreadId());return false;}
                observe_click(*event,false);continue;
            }
        }
        if((event->type==SDL_EVENT_MOUSE_BUTTON_DOWN||event->type==SDL_EVENT_MOUSE_BUTTON_UP)&&!input_drain.admit(*event,event->button.button)){
            const auto held=input_drain.held_total();
            if(held==1||held%64==0)runtime->log("input","info","Mouse button "+std::to_string(event->button.button)+
                (event->type==SDL_EVENT_MOUSE_BUTTON_UP?" release":" press")+" held for the next frame; the button already changed in this frame. held_total="+std::to_string(held));
            return false;
        }
        if(final_position)diagnostic_click.position_delivered(true);
        deliver_polled(*event);
        return true;
    }
}
mt2::TypingKeys<SDL_SCANCODE_COUNT> typing_keys;
const bool* keyboard_state(int* count){
    int available=0;const bool* keys=original_keyboard_state(&available);
    if(count)*count=available;
    std::lock_guard lock(gate);
    if(!keys||!runtime||!running)return keys;
    return typing_keys.filter(keys,size_t((std::max)(available,0)),ui_ready&&overlay_shown()&&ImGui::GetIO().WantTextInput);
}
bool hide_cursor(){
    if(!menu_input_active)return original_hide();
    restore_cursor_visible=false;
    return SDL_ShowCursor();
}
bool relative_mouse(SDL_Window* target,bool active){if(show_menu){restore_relative=active;return original_relative(target,false);}return original_relative(target,active);}
// Plugins find a hooked game function only through its catalog name, so every
// Framework hook inside MT2.exe needs one; hooks in other modules have none.
void require_catalogued(void* target){
    const auto image=reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
    const auto* dos=reinterpret_cast<const IMAGE_DOS_HEADER*>(image);
    const auto* nt=reinterpret_cast<const IMAGE_NT_HEADERS*>(image+dos->e_lfanew);
    const auto address=reinterpret_cast<uintptr_t>(target);
    if(address<image||address>=image+nt->OptionalHeader.SizeOfImage)return;
    std::ostringstream rva;rva<<"0x"<<std::hex<<(address-image);
    if(!native_routes||!native_routes->catalogued(address-image))
        throw std::runtime_error("Framework hook target has no catalog name rva="+rva.str());
}
void hook(void* target,void* replacement,void** original) {
    if(!target)throw std::runtime_error("Native hook target absent");
    require_catalogued(target);auto result=MH_CreateHook(target,replacement,original);if(result!=MH_OK)throw std::runtime_error(std::string("Create hook failed: ")+MH_StatusToString(result));
    framework_hooks.push_back({target,replacement,original});
}
#include "native_step_runtime.inc"
void finish_shutdown(){
    if(retained_storage){shutdown_requested=false;return;}
    diagnostic_click.fail("Diagnostic click interrupted by Framework shutdown; no replay");click_failure();
    running=false;shutdown_requested=false;
    if(save_worker.joinable()){save_worker.request_stop();save_wake.notify_all();save_worker.join();}
    mt2::problem_reports::stop();
    try{if(runtime){runtime->world_leave();runtime->stop_plugins();
        bool markers_retired=mt2::world_markers::shutdown();
        mt2::configure_shared_operations({});
        bool patch_runtime_detached=!native_routes||native_routes->detach_patch_runtime();
        if(native_routes)for(auto& [owner,cause]:native_routes->drain_errors())runtime->log(owner->manifest.id,"error",cause);
        if(native_ownership)for(auto& [owner,cause]:native_ownership->drain_errors())runtime->log(owner->manifest.id,"error",cause);
        bool retirement_failed=false;for(auto& plugin:runtime->plugins())retirement_failed|=plugin->native_retirement_failed;
        if(!markers_retired||!patch_runtime_detached||retirement_failed||native_services->has_hooks()||(native_routes&&native_routes->retirement_blocked())||(native_ownership&&native_ownership->retirement_blocked())||(native_patches&&native_patches->busy())||(native_steps&&native_steps->retained())){report("Framework shutdown retained native runtime: an owned route or world marker has not retired");retain_process_storage();return;}
        bool retained=false;for(auto& plugin:runtime->plugins())retained|=plugin->native_retained;
        if(retained){try{step_runtime::path_order::revert();}catch(const std::exception& problem){report(std::string("Path order rollback failed: ")+problem.what());}auto disabled=MH_DisableHook(MH_ALL_HOOKS);if(disabled!=MH_OK&&disabled!=MH_ERROR_NOT_INITIALIZED){report(std::string("Retained native shutdown disable failed: ")+MH_StatusToString(disabled));retain_process_storage();return;}
            runtime->log("framework","info","Native originals and owner state retained until process exit");retain_process_storage();return;}
        // Runtime destruction retires plugin-owned native work through these services.
        runtime->set_patch_authority({});runtime.reset();native_steps.reset();native_patches.reset();
        native_services.reset();native_routes.reset();native_ownership.reset();}}
    catch(const std::exception& error){report(std::string("Framework shutdown failed: ")+error.what());return;}
    try{step_runtime::path_order::revert();}catch(const std::exception& problem){report(std::string("Path order rollback failed: ")+problem.what());}
    auto result=MH_DisableHook(MH_ALL_HOOKS);if(result!=MH_OK&&result!=MH_ERROR_NOT_INITIALIZED)OutputDebugStringA(MH_StatusToString(result));
}
}
extern "C" __declspec(dllexport) MT2FW_MT2_Result MT2FW_CALL MT2FW_MT2_QueryService(const MT2FW_Host* owner,uint32_t version,MT2FW_MT2_ServiceV1* output,uint32_t capacity){
    try{std::lock_guard lock(gate);if(!running||!native_services)return MT2FW_MT2_UNAVAILABLE;return native_services->query(owner,version,output,capacity);}
    catch(const std::exception& error){report(std::string("Native service discovery failed: ")+error.what());return MT2FW_MT2_FAILED;}
    catch(...){report("Native service discovery failed: unknown native exception");return MT2FW_MT2_FAILED;}
}
extern "C" __declspec(dllexport) MT2FW_MT2_Result MT2FW_CALL MT2FW_MT2_QueryRoutes(const MT2FW_Host* owner,uint32_t version,MT2FW_MT2_RoutesV1* output,uint32_t capacity){
    try{std::lock_guard lock(gate);if(!running||!native_routes)return MT2FW_MT2_UNAVAILABLE;return native_routes->query(owner,version,output,capacity);}
    catch(const std::exception& error){report(std::string("Native route discovery failed: ")+error.what());return MT2FW_MT2_FAILED;}
    catch(...){report("Native route discovery failed: unknown native exception");return MT2FW_MT2_FAILED;}
}
extern "C" __declspec(dllexport) MT2FW_MT2_Result MT2FW_CALL MT2FW_MT2_QueryOwnership(const MT2FW_Host* owner,uint32_t version,MT2FW_MT2_OwnershipV1* output,uint32_t capacity){
    try{std::lock_guard lock(gate);if(!running||!native_ownership)return MT2FW_MT2_UNAVAILABLE;return native_ownership->query(owner,version,output,capacity);}
    catch(const std::exception& error){report(std::string("Native ownership discovery failed: ")+error.what());return MT2FW_MT2_FAILED;}
    catch(...){report("Native ownership discovery failed: unknown native exception");return MT2FW_MT2_FAILED;}
}
extern "C" __declspec(dllexport) MT2FW_MT2_Result MT2FW_CALL MT2FW_MT2_QueryRelease(const MT2FW_Host* owner,uint32_t version,MT2FW_MT2_ReleaseV1* output,uint32_t capacity){
    try{std::lock_guard lock(gate);if(!running||!native_ownership)return MT2FW_MT2_UNAVAILABLE;return native_ownership->query_release(owner,version,output,capacity);}
    catch(const std::exception& error){report(std::string("Native release discovery failed: ")+error.what());return MT2FW_MT2_FAILED;}
    catch(...){report("Native release discovery failed: unknown native exception");return MT2FW_MT2_FAILED;}
}
extern "C" __declspec(dllexport) MT2FW_MT2_Result MT2FW_CALL MT2FW_MT2_QueryPatches(const MT2FW_Host* owner,uint32_t version,MT2FW_MT2_PatchesV1* output,uint32_t capacity){
    try{std::lock_guard lock(gate);if(!running||!native_patches)return MT2FW_MT2_UNAVAILABLE;return native_patches->query(owner,version,output,capacity);}
    catch(const std::exception& error){report(std::string("Native patch discovery failed: ")+error.what());return MT2FW_MT2_FAILED;}
    catch(...){report("Native patch discovery failed: unknown native exception");return MT2FW_MT2_FAILED;}
}
extern "C" __declspec(dllexport) MT2FW_MT2_Result MT2FW_CALL MT2FW_MT2_QueryStepServiceDraft(const MT2FW_Host* owner,uint32_t version,MT2FW_MT2_StepServiceDraftV1* output,uint32_t capacity){
    try{std::lock_guard lock(gate);if(!running||!native_steps)return MT2FW_MT2_UNAVAILABLE;
        const auto result=native_steps->query(owner,version,output,capacity);
        if(result==MT2FW_MT2_OK&&!mt2::step_profile::state.attempted){
            try{
                MT2FW_MT2_ServiceV1 service{};
                const auto profile_result=native_services?native_services->query(owner,MT2FW_MT2_SERVICE_VERSION,&service,sizeof(service)):MT2FW_MT2_UNAVAILABLE;
                if(profile_result!=MT2FW_MT2_OK){mt2::step_profile::state.attempted=true;
                    std::snprintf(mt2::step_profile::state.availability_cause,sizeof(mt2::step_profile::state.availability_cause),"Native trace query returned status %u",unsigned(profile_result));
                    runtime->log("steps","warn",mt2::step_profile::state.availability_cause);
                }else if(!mt2::step_profile::configure(service))runtime->log("steps","warn",mt2::step_profile::state.availability_cause);
            }catch(const std::exception& error){mt2::step_profile::state.attempted=true;mt2::step_profile::state.configured=false;
                std::snprintf(mt2::step_profile::state.availability_cause,sizeof(mt2::step_profile::state.availability_cause),"Optional Step profiling failed: %s",error.what());}
            catch(...){mt2::step_profile::state.attempted=true;mt2::step_profile::state.configured=false;
                std::snprintf(mt2::step_profile::state.availability_cause,sizeof(mt2::step_profile::state.availability_cause),"Optional Step profiling raised an unknown exception");}
        }
        return result;}
    catch(const std::exception& error){report(std::string("Native step discovery failed: ")+error.what());return MT2FW_MT2_FAILED;}
    catch(...){report("Native step discovery failed: unknown native exception");return MT2FW_MT2_FAILED;}
}
extern "C" __declspec(dllexport) MT2FW_MT2_Result MT2FW_CALL MT2FW_MT2_QueryStepMembershipDraft(const MT2FW_Host* owner,uint32_t version,MT2FW_MT2_StepMembershipDraftV1* output,uint32_t capacity){
    try{std::lock_guard lock(gate);if(!running||!native_steps)return MT2FW_MT2_UNAVAILABLE;return native_steps->query_membership(owner,version,output,capacity);}
    catch(const std::exception& error){report(std::string("Native membership discovery failed: ")+error.what());return MT2FW_MT2_FAILED;}
    catch(...){report("Native membership discovery failed: unknown native exception");return MT2FW_MT2_FAILED;}
}
extern "C" __declspec(dllexport) MT2FW_MT2_Result MT2FW_CALL MT2FW_MT2_QueryStepRecoveryDraft(const MT2FW_Host* owner,uint32_t version,MT2FW_MT2_StepRecoveryDraftV1* output,uint32_t capacity){
    try{std::lock_guard lock(gate);if(!running||!native_steps)return MT2FW_MT2_UNAVAILABLE;return native_steps->query_recovery(owner,version,output,capacity);}
    catch(const std::exception& error){report(std::string("Native recovery discovery failed: ")+error.what());return MT2FW_MT2_FAILED;}
    catch(...){report("Native recovery discovery failed: unknown native exception");return MT2FW_MT2_FAILED;}
}
extern "C" __declspec(dllexport) MT2FW_MT2_Result MT2FW_CALL MT2FW_MT2_QueryTraceDraft(const MT2FW_Host* owner,uint32_t version,MT2FW_MT2_TraceDraftV1* output,uint32_t capacity){
    try{std::lock_guard lock(gate);if(!running)return MT2FW_MT2_UNAVAILABLE;return step_runtime::trace::query(owner,version,output,capacity);}
    catch(const std::exception& error){report(std::string("Native trace discovery failed: ")+error.what());return MT2FW_MT2_FAILED;}
    catch(...){report("Native trace discovery failed: unknown native exception");return MT2FW_MT2_FAILED;}
}
// No lock and no plugin owner: callers read it on every allocation.
extern "C" __declspec(dllexport) uint32_t MT2FW_CALL MT2FW_MT2_TickPhase(void){return uint32_t(step_runtime::trace::thread_phase());}
extern "C" __declspec(dllexport) bool MT2FW_InitInstalled(const MT2FW_Bootstrap* receipt) {
    if(runtime||retained_storage){report("Framework runtime is already initialized or retained; restart required");return false;}
    try {
        if(!receipt||receipt->size!=sizeof(*receipt)||receipt->version!=1||receipt->isolation_flags!=3||receipt->process_id!=GetCurrentProcessId()||!receipt->profile||!receipt->game)throw std::runtime_error("Framework bootstrap receipt invalid");
        root=receipt->profile;fs::create_directories(root/"diagnostics");mt2::initialize(receipt->game,root);
        FILETIME created{},exited{},kernel{},user{};if(!GetProcessTimes(GetCurrentProcess(),&created,&exited,&kernel,&user))throw std::runtime_error("Process creation time unavailable");
        process_started=std::to_string((uint64_t(created.dwHighDateTime)<<32)|created.dwLowDateTime);
        runtime=std::make_unique<Runtime>(root,[](const std::string& op,const Json& args)->Json{if(op.starts_with("ui."))return ui_request(op,args);if(op=="input.down")return key_down(args.at("key"));if(op=="tools.state")return mt2::bar_tools::state(args);return mt2::request(op,args);});
        mt2::connect_game_files(*runtime->data);
        runtime->build_tools->tooltip_picture=[](const std::string& icon)->std::string{
            try{return mt2::look::tooltip_picture(icon);}
            catch(const std::exception& error){report(std::string("A tool of a mod has no picture in its tooltip: ")+error.what());return {};}
        };
        auto notice=[](const std::string& message){
            std::string error;
            if(!mt2::game_log("[MT2 Mod Framework] "+message,error)){
                OutputDebugStringA(("warn: "+error+"\n").c_str());
                runtime->log("framework","warn",error);
            }
        };
        notice("MT2 Mod Framework "+runtime->status().at("version").get<std::string>()+" loaded. External mod code is enabled; this session is modded.");
        runtime->mod_notice=[notice](const Manifest& mod,const char* state){
            notice(std::string(state)+" mod "+mod.id+" "+mod.version+" ("+mod.type+")");
        };
        native_services=std::make_unique<mt2::NativeServices>(receipt->game,root,[](const MT2FW_Host* host){return runtime?runtime->native_plugin(host):nullptr;});
        runtime->set_callback_trace(native_services.get());
        native_routes=std::make_shared<mt2::NativeRoutes>([](const MT2FW_Host* host){return runtime?runtime->native_plugin(host):nullptr;});
        native_routes->set_patch_runtime(runtime.get());
        native_patches=std::make_unique<mt2::NativePatches>(*runtime,[]{return uint64_t(GetCurrentThreadId());},[](uint64_t& epoch,std::string& cause){
            namespace native=mt2fw::game::native;
            native::WorldStatus world;std::string folder;
            if(!runtime||!native::read_world_status(world,cause))return false;
            if(world.active_mode_index!=3||world.in_game_state!=4||!world.world_present||world.quitting||!native::in_game()){cause="native active world mode/state is not ready";return false;}
            if(!native::read_active_world_folder(folder,cause))return false;
            auto acknowledged=mt2::request("world.status",Json::object());
            if(!acknowledged.value("loaded",false)||acknowledged.value("name",std::string())!=folder||acknowledged.value("epoch",uint64_t(0))!=runtime->epoch||!runtime->epoch){cause="native world identity differs from Framework world epoch";return false;}
            epoch=runtime->epoch;cause="native world mode 3/state 4, identity and epoch acknowledged";return true;
        });
        native_steps=std::make_unique<mt2::NativeStepAdapter>(*runtime,*native_patches,[]{return uint64_t(GetCurrentThreadId());},[]{return uint64_t(engine_thread);},[]{return step_runtime::lab::enabled();});
        runtime->set_patch_authority([](const std::string& operation,std::string& cause){if(!native_patches){cause="Native session authority is unavailable";return false;}return native_patches->authorize(operation,cause);});
        native_routes->configure(reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr)),mt2::windows_route_backend(fs::path(receipt->game)/"MT2.exe"));
        mt2::gameplay::configure_code_verifier([](uint64_t rva,size_t bytes,const std::string& sha,std::string& cause){
            if(!native_routes){cause="Native route service unavailable";return false;}
            return native_routes->verify_body(rva,bytes,sha,cause);
        });
        mt2::load_multiplayer_catalog(*native_routes);
        native_routes->catalog("save.blocking",0x4a7030,true);
        native_routes->catalog("save.periodic",0x4a5a70,true);
        native_routes->catalog("ui.world_marker.draw",0x9d2c30,true);
        mt2::world_markers::configure(*runtime);
        native_ownership=std::make_unique<mt2::NativeOwnership>(reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr)),*native_routes,[](const MT2FW_Host* host){return runtime?runtime->native_plugin(host):nullptr;},mt2::windows_free_backend(reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr)),fs::path(receipt->game)/"MT2.exe"),reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr))+0x500f1a);
        runtime->native_retire=[](Plugin& owner){auto markers_ok=mt2::world_markers::retire(owner);auto patches_ok=native_patches->retire(owner);auto ownership_ok=native_ownership->retire(owner);auto routes_ok=native_routes->retire(owner);auto services_ok=native_services->retire(owner);auto steps_ok=!native_steps||native_steps->retire(owner);auto trace_ok=step_runtime::trace::retire(owner);return markers_ok&&patches_ok&&services_ok&&routes_ok&&ownership_ok&&steps_ok&&trace_ok;};
        native_services->reserve("ui.world_marker.draw");
        for(const char* name:{"game.update","title.command","ingame.command","save.command","save.blocking","save.periodic","desktop.launch","desktop.destroy","startmenu.elements","startmenu.select","objects.create","objects.move","objects.remove","sdl.swap","sdl.poll","sdl.hide_cursor","sdl.relative_mouse","physfs.open_read","physfs.open_write","physfs.close","win32.move_file"})native_services->reserve(name);
        mt2::desktop::configure(*runtime,root,[](const std::string& id,bool tools){details_mod=id;developer=tools;menu_state(true);},[]{german=!german;},
            [](uint64_t rva,size_t bytes,const std::string& sha,std::string& cause){
                if(!native_routes){cause="Framework native route owner is unavailable";return false;}
                return native_routes->verify_body(rva,bytes,sha,cause);
            },[]{return native_patches&&native_patches->shared_world();});
        if(fs::exists(root/"benchmark.json"))benchmark_mode=read_json(root/"benchmark.json").at("mode");
        if(benchmark_mode!="reference"&&benchmark_mode!="empty"&&benchmark_mode!="baseline")throw std::runtime_error("Unknown measurement mode");
        if(benchmark_mode=="reference"){
            try{mt2::problem_reports::prepare(*runtime,root,receipt->game);}
            catch(const std::exception& error){report(std::string("Problem reports are not available: ")+error.what());}
            runtime->load();try{mt2::bar_tools::install(*runtime);}catch(const std::exception& error){report(std::string("Tools of mods do not work in the build bar: ")+error.what());}take_early_files(receipt->game);}auto result=MH_Initialize();if(result!=MH_OK)throw std::runtime_error(std::string("MinHook initialization failed: ")+MH_StatusToString(result));
        native_services->backend([](void* target,void* detour,void** original,std::string& error){
            auto created=MH_CreateHook(target,detour,original);if(created!=MH_OK){error=MH_StatusToString(created);return false;}
            auto enabled=MH_EnableHook(target);if(enabled==MH_OK)return true;
            error=MH_StatusToString(enabled);return false;
        },[](void* target,std::string& error){
            auto disabled=MH_DisableHook(target);if(disabled==MH_ERROR_NOT_CREATED)return true;
            if(disabled!=MH_OK&&disabled!=MH_ERROR_DISABLED){error=MH_StatusToString(disabled);return false;}
            auto removed=MH_RemoveHook(target);if(removed!=MH_OK){error=MH_StatusToString(removed);return false;}return true;
        });
        auto sdl=GetModuleHandleW(L"SDL3.dll");
        framework_hooks.reserve(32);hook(mt2::game_update(),reinterpret_cast<void*>(update),reinterpret_cast<void**>(&original_update));
        if(benchmark_mode=="baseline"){result=MH_EnableHook(MH_ALL_HOOKS);if(result!=MH_OK)throw std::runtime_error(MH_StatusToString(result));running=true;return true;}
        for(auto& item:mt2::observation_hooks())hook(item.target,item.replacement,item.original);
        for(auto& item:mt2::desktop::hooks())hook(item.target,item.replacement,item.original);
        for(auto& item:mt2::bar_tools::hooks())hook(item.target,item.replacement,item.original);
        for(auto& item:mt2::world_markers::hooks())hook(item.target,item.replacement,item.original);
        auto command=reinterpret_cast<unsigned char*>(GetModuleHandleW(nullptr))+0x4bf820;
        constexpr unsigned char command_guard[]={0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x55,0x57,0x56,0x53,0x48,0x81,0xec,0xd8,0x03,0x00,0x00};
        if(std::memcmp(command,command_guard,sizeof(command_guard)))throw std::runtime_error("Native title command prolog differs");
        hook(command,reinterpret_cast<void*>(title_command),reinterpret_cast<void**>(&original_title_command));
        auto ingame=reinterpret_cast<unsigned char*>(GetModuleHandleW(nullptr))+0x4a8480;
        constexpr unsigned char ingame_guard[]={0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x55,0x57,0x56,0x53};
        if(std::memcmp(ingame,ingame_guard,sizeof(ingame_guard)))throw std::runtime_error("Native in-game command prolog differs");
        hook(ingame,reinterpret_cast<void*>(ingame_command),reinterpret_cast<void**>(&original_ingame_command));
        auto save=reinterpret_cast<unsigned char*>(GetModuleHandleW(nullptr))+0x4a5980;
        constexpr unsigned char save_guard[]={0x55,0x57,0x56,0x53,0x48,0x83,0xec,0x28,0x48,0x89,0xce,0x48,0x89,0xd7};
        if(std::memcmp(save,save_guard,sizeof(save_guard)))throw std::runtime_error("Native save command prolog differs");
        hook(save,reinterpret_cast<void*>(save_command),reinterpret_cast<void**>(&original_save_command));
        auto blocking=reinterpret_cast<unsigned char*>(GetModuleHandleW(nullptr))+0x4a7030;
        constexpr unsigned char blocking_guard[]={0x57,0x56,0x53,0x48,0x83,0xec,0x20,0x48,0x89,0xcb,0x48,0x89,0xd6};
        if(std::memcmp(blocking,blocking_guard,sizeof(blocking_guard)))throw std::runtime_error("Native blocking save command prolog differs");
        hook(blocking,reinterpret_cast<void*>(save_blocking),reinterpret_cast<void**>(&original_blocking_save));
        auto periodic=reinterpret_cast<unsigned char*>(GetModuleHandleW(nullptr))+0x4a5a70;
        constexpr unsigned char periodic_guard[]={ 0x41,0x54,0x55,0x57,0x56,0x53,0x48,0x83,0xc4,0x80,0x48,0x8d,0x15,0x97,0x3a,0x01,0x01,0x48,0xb8,0x70,0x65,0x72,0x69,0x6f,0x64,0x69,0x63,0x48,0x8d,0x74,0x24,0x20,0x48,0x8d,0x7c,0x24,0x40,0x48,0x89,0xcb,0x48,0x89,0x44,0x24,0x30,0x4c,0x8d,0x64,0x24,0x30,0x49,0x89,0xf0,0x48,0x89,0xf9,0xc6,0x44,0x24,0x38,0x00,0x4c,0x89,0x64,0x24,0x20,0x48,0xc7,0x44,0x24,0x28,0x08,0x00,0x00,0x00,0xe8,0x90,0xb8,0x62,0x00,0x48,0x8d,0x6c,0x24,0x60,0x49,0x89,0xf0,0x48,0x8d,0x15,0x4e,0x3a,0x01,0x01,0x48,0x89,0xe9,0xe8,0x79,0xb8,0x62,0x00,0x48,0x89,0xfa,0x48,0x89,0xd9,0xe8,0xae,0xea,0xff,0xff,0x49,0x89,0xf8,0x48,0x89,0xea,0x48,0x89,0xd9,0xe8,0xb0,0xe6,0xff,0xff,0x49,0x89,0xe8,0x48,0x89,0xf2,0x48,0x89,0xd9,0xe8,0xa2,0xe6,0xff,0xff,0x45,0x31,0xc0,0x48,0x89,0xf2,0x48,0x89,0xd9,0xe8,0x74,0xfe,0xff,0xff,0xc7,0x83,0xc8,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x48,0x89,0xe9,0xe8,0x62,0x30,0xd2,0x00,0x48,0x89,0xf9,0xe8,0x5a,0x30,0xd2,0x00,0x48,0x8b,0x4c,0x24,0x20,0x4c,0x39,0xe1,0x74,0x0f,0x48,0x8b,0x44,0x24,0x30,0x48,0x8d,0x50,0x01,0xe8,0xe2,0xa9,0xdc,0x00,0x90,0x48,0x83,0xec,0x80,0x5b,0x5e,0x5f,0x5d,0x41,0x5c,0xc3,0x48,0x89,0xc3,0xeb,0x13,0x48,0x89,0xe9,0x48,0x89,0xc3,0xe8,0x26,0x30,0xd2,0x00,0x48,0x89,0xf9,0xe8,0x1e,0x30,0xd2,0x00,0x48,0x89,0xf1,0xe8,0x16,0x30,0xd2,0x00,0x48,0x89,0xd9,0xe8,0x6e,0x66,0x5e,0x00,0x48,0x89,0xc3,0xeb,0xe3,0x90,0x0f,0x1f,0x84,0x00,0x00,0x00,0x00,0x00 };
        if(std::memcmp(periodic,periodic_guard,sizeof(periodic_guard)))throw std::runtime_error("Native PeriodicAutosave body differs");
        hook(periodic,reinterpret_cast<void*>(periodic_save),reinterpret_cast<void**>(&original_periodic_save));
        hook(reinterpret_cast<void*>(GetProcAddress(sdl,"SDL_GL_SwapWindow")),reinterpret_cast<void*>(swap),reinterpret_cast<void**>(&original_swap));
        hook(reinterpret_cast<void*>(GetProcAddress(sdl,"SDL_PollEvent")),reinterpret_cast<void*>(poll),reinterpret_cast<void**>(&original_poll));
        hook(reinterpret_cast<void*>(GetProcAddress(sdl,"SDL_GetKeyboardState")),reinterpret_cast<void*>(keyboard_state),reinterpret_cast<void**>(&original_keyboard_state));
        hook(reinterpret_cast<void*>(GetProcAddress(sdl,"SDL_HideCursor")),reinterpret_cast<void*>(hide_cursor),reinterpret_cast<void**>(&original_hide));
        hook(reinterpret_cast<void*>(GetProcAddress(sdl,"SDL_SetWindowRelativeMouseMode")),reinterpret_cast<void*>(relative_mouse),reinterpret_cast<void**>(&original_relative));
        auto physfs=GetModuleHandleW(L"libphysfs.dll");
        hook(reinterpret_cast<void*>(GetProcAddress(physfs,"PHYSFS_openRead")),reinterpret_cast<void*>(open_read),reinterpret_cast<void**>(&original_open_read));
        hook(reinterpret_cast<void*>(GetProcAddress(physfs,"PHYSFS_openWrite")),reinterpret_cast<void*>(open_write),reinterpret_cast<void**>(&original_open_write));
        hook(reinterpret_cast<void*>(GetProcAddress(physfs,"PHYSFS_close")),reinterpret_cast<void*>(close_file),reinterpret_cast<void**>(&original_close));
        hook(reinterpret_cast<void*>(GetProcAddress(GetModuleHandleW(L"kernel32.dll"),"MoveFileExW")),reinterpret_cast<void*>(move_file),reinterpret_cast<void**>(&original_move));
        step_runtime::lab::install();
        try{step_runtime::resync::cleanup();}
        catch(const std::exception& error){runtime->log("resync","error",std::string("Resync leftover cleanup failed: ")+error.what());}
        {
            // Step serves the Multiplayer plugin only. When its game code differs, Step stays off and the rest of the Framework runs.
            const auto mark=framework_hooks.size();
            try{step_runtime::install(receipt->game);}
            catch(const std::exception& error){
                for(auto i=framework_hooks.size();i>mark;--i){
                    auto removed=MH_RemoveHook(framework_hooks[i-1].target);
                    if(removed!=MH_OK)throw std::runtime_error(std::string("Step hook rollback failed: ")+MH_StatusToString(removed));
                }
                framework_hooks.erase(framework_hooks.begin()+mark,framework_hooks.end());
                step_runtime::path_order::discard();
                step_runtime::rng_trace::installed=false;step_runtime::rng_trace::seeds_installed=false;step_runtime::presentation_rng::installed=false;step_runtime::loading_dispatch::enabled=false;
                runtime->log("framework","error",std::string("Step runtime disabled: ")+error.what());
            }
        }
        start_save_worker();
        result=MH_EnableHook(MH_ALL_HOOKS);if(result!=MH_OK)throw std::runtime_error(std::string("Enable hooks failed: ")+MH_StatusToString(result));
        step_runtime::path_order::commit();
        // A route's 32-byte window may hold the jump of a hook just above it
        // (task lock and unlock are 16 bytes apart). Publishing from the highest
        // address down acknowledges that neighbour before the lower route checks it.
        std::vector<const mt2::Hook*> publication;for(const auto& item:framework_hooks)publication.push_back(&item);
        std::sort(publication.begin(),publication.end(),[](const mt2::Hook* a,const mt2::Hook* b){return reinterpret_cast<uintptr_t>(a->target)>reinterpret_cast<uintptr_t>(b->target);});
        for(const auto* item:publication){std::string cause;if(!native_routes->publish_framework_hook(item->target,item->replacement,*item->original,cause))throw std::runtime_error("Framework route publication failed: "+cause);}
        native_services->character_preview_backend(reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr)),[](std::string& cause){
            if(step_runtime::lab::enabled()||!step_runtime::rng_trace::installed){cause="Character preview requires the Framework Step RNG owner";return false;}
            return native_routes->prove_framework_hook("framework.character.preview-get-int.9fc370",reinterpret_cast<void*>(&step_runtime::rng_trace::get_int),
                reinterpret_cast<void*>(step_runtime::rng_trace::original_int),cause);
        });
        mt2::configure_shared_operations(native_routes);running=true;return true;
    }catch(const std::exception& error){report(error.what());try{step_runtime::path_order::revert();}catch(const std::exception& problem){report(std::string("Path order rollback failed: ")+problem.what());}auto disabled=MH_DisableHook(MH_ALL_HOOKS);if(disabled!=MH_OK&&disabled!=MH_ERROR_NOT_INITIALIZED)report(std::string("Initialization rollback failed: ")+MH_StatusToString(disabled));return false;}
}
extern "C" __declspec(dllexport) void MT2FW_Shutdown() {
    std::lock_guard lock(gate);running=false;
    if(native_services&&native_services->in_frame()){shutdown_requested=true;return;}
    finish_shutdown();
}
BOOL APIENTRY DllMain(HMODULE module,DWORD reason,LPVOID){if(reason==DLL_PROCESS_ATTACH&&!DisableThreadLibraryCalls(module))OutputDebugStringA("warn: framework thread notifications remain enabled\n");return TRUE;}
