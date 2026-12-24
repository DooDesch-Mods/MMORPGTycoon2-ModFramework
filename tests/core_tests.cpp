#include "mt2fw/core.h"
#include <fstream>
#include <algorithm>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <thread>
#define CHECK(expression) do { if(!(expression))throw std::runtime_error("Check failed: " #expression); } while(false)
using namespace mt2fw;
static int checks=0;
template<class F> void rejects(F fn){bool rejected=false;try{fn();}catch(const std::exception&){rejected=true;}CHECK(rejected);++checks;}
static void write(const fs::path& file,const std::string& text){fs::create_directories(file.parent_path());std::ofstream stream(file);stream<<text;CHECK(bool(stream));}
static std::string text(const fs::path& file){std::ifstream stream(file);return {std::istreambuf_iterator<char>(stream),{}};}
static Json manifest(const std::string& id){return {{"id",id},{"name",id},{"version","1.0.0"},{"api_version","1.0.0"},{"type","lua"},{"entry","main.lua"},{"capabilities",Json::array({"ui","world.read"})},{"multiplayer","local"}};}
static void mod(const fs::path& root,const std::string& id,const std::string& script,Json m=Json()) {atomic_json(root/"mods"/id/"mod.json",m.is_null()?manifest(id):m);write(root/"mods"/id/"main.lua",script);}
struct RecordingTrace final : CallbackTrace {
    std::vector<std::string> lines;uint64_t next=0,open=0;bool active=true;
    bool tracing() const noexcept override{return active;}
    Scope enter(const std::string& mod,const char* kind,const std::string& name) noexcept override{lines.push_back(mod+" "+kind+":"+name);++open;return {1,1,++next};}
    void leave(const Scope&) noexcept override{--open;}
    bool saw(const std::string& line) const{return std::find(lines.begin(),lines.end(),line)!=lines.end();}
};
int main(){
    auto root=fs::current_path()/"evidence"/("mt2fw-core-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    try {
        CHECK(version_matches("1.2.0","^1.0.0"));CHECK(!version_matches("2.0.0","^1.0.0"));CHECK(!version_matches("0.2.0","^0.1.0"));checks+=3;
        CHECK(version_matches("1.0.0-beta.11+test",">=1.0.0-beta.2"));CHECK(version_matches("1.0.0+build","1.0.0+other"));
        CHECK(!version_matches("1.0.0-rc.1",">=1.0.0"));checks+=3;
        rejects([&]{version_matches("1.0.0-01","1.0.0");});
        rejects([&]{Manifest::parse(manifest("invalid"));});
        auto unsafe=manifest("test.unsafe");unsafe["capabilities"].push_back("objects.write");rejects([&]{Manifest::parse(unsafe);});
        unsafe=manifest("test.unsafe");unsafe["entry"]="../escape.lua";rejects([&]{Manifest::parse(unsafe);});
        rejects([&]{confined(root,"../outside");});
#ifdef _WIN32
        {
            // An open stream blocks the replacement of its file.
            const auto busy=root/"busy.json";atomic_json(busy,{{"value",1}});
            std::ifstream reader(busy);CHECK(bool(reader));
            rejects([&]{atomic_json(busy,{{"value",2}});});
            CHECK(read_json(busy).at("value")==1);++checks;
            std::thread release([&]{std::this_thread::sleep_for(std::chrono::milliseconds(10));reader.close();});
            std::string problem;try{atomic_json(busy,{{"value",3}});}catch(const std::exception& error){problem=error.what();}
            release.join();if(!problem.empty())throw std::runtime_error("Busy file is not replaced: "+problem);
            CHECK(read_json(busy).at("value")==3);++checks;
        }
#endif
        mod(root,"test.first","local count=0; mt2.events.on('update',function() count=count+1; mt2.log.info('first:'..count) end)");
        auto second=manifest("test.second");second["dependencies"]={{"test.first","^1.0.0"}};
        mod(root,"test.second","mt2.events.on('update',function() mt2.log.info('second') end)",second);
        Runtime runtime(root);
        std::vector<std::string> notices;
        runtime.mod_notice=[&](const Manifest& value,const char* state){notices.push_back(std::string(state)+" "+value.id+" "+value.version);};
        runtime.load();
        CHECK((notices==std::vector<std::string>{"Loading test.first 1.0.0","Active test.first 1.0.0","Loading test.second 1.0.0","Active test.second 1.0.0"}));++checks;
        runtime.emit("update");CHECK(runtime.plugins().size()==2);CHECK(runtime.plugins()[0]->active&&runtime.plugins()[1]->active);checks+=2;
        write(root/"mods/test.first/main.lua","this is invalid Lua!");CHECK(!runtime.reload("test.first"));runtime.emit("update");CHECK(runtime.plugins()[0]->active);checks+=2;
        write(root/"mods/test.first/main.lua","mt2.events.on('update',function() mt2.log.info('replacement') end)");CHECK(runtime.reload("test.first"));runtime.emit("update");CHECK(runtime.plugins()[1]->active);checks+=2;
        runtime.world_ready("reload-world");
        write(root/"mods/test.first/main.lua","mt2.events.on('world_ready',function() error('replacement world initialization failed') end)");
        CHECK(!runtime.reload("test.first"));CHECK(runtime.plugins()[0]->active&&runtime.plugins()[1]->active);checks+=2;
        write(root/"mods/test.first/main.lua","mt2.events.on('update',function() error('retained original cause') end)");CHECK(runtime.reload("test.first"));runtime.emit("update");CHECK(!runtime.plugins()[0]->active);CHECK(!runtime.plugins()[1]->active);CHECK(runtime.plugins()[0]->error.find("retained original cause")!=std::string::npos);checks+=4;
        auto isolated=root/"isolated";
        mod(isolated,"test.loop","mt2.events.on('update',function() while true do end end)");
        mod(isolated,"test.healthy","mt2.events.on('update',function() mt2.log.info('healthy') end)");
        Runtime isolated_runtime(isolated);isolated_runtime.load();isolated_runtime.emit("update");
        CHECK(isolated_runtime.plugins()[0]->active);CHECK(!isolated_runtime.plugins()[1]->active);CHECK(isolated_runtime.plugins()[1]->error.find("instruction budget")!=std::string::npos);checks+=3;
        auto restricted=root/"restricted";
        mod(restricted,"test.sandbox","assert(io==nil and os==nil and package==nil and debug==nil and load==nil); mt2.events.on('start',function() mt2.config.define('enabled',{type='boolean',default=true}); mt2.storage.set('counter',42) end)");
        Runtime sandbox(restricted);sandbox.load();CHECK(sandbox.plugins()[0]->active);CHECK(read_json(restricted/"data/test.sandbox/profile.json")["counter"]==42);checks+=2;
        auto cycle=root/"cycle";
        auto a=manifest("test.a"),b=manifest("test.b");a["dependencies"]={{"test.b","1.0.0"}};b["dependencies"]={{"test.a","1.0.0"}};
        mod(cycle,"test.a","",a);mod(cycle,"test.b","",b);Runtime cyclic(cycle);cyclic.load();CHECK(!cyclic.plugins()[0]->active&&!cyclic.plugins()[1]->active);++checks;
        sandbox.world_ready("one");CHECK(sandbox.epoch==1);
        sandbox.object_bindings={{"reference",{{"owner","test.sandbox"},{"epoch",1},{"uid","123"},{"location",{{"region",2},{"child",0}}}}}};
        sandbox.request(*sandbox.plugins()[0],"storage.set",{{"key","value"},{"value",1},{"scope","world"}});
        sandbox.saved("save-a");
        sandbox.request(*sandbox.plugins()[0],"storage.set",{{"key","value"},{"value",2},{"scope","world"}});
        sandbox.saved("save-b");sandbox.world_leave();CHECK(sandbox.epoch==2);checks+=2;
        sandbox.check_save("save-a");sandbox.world_ready("one");
        CHECK(sandbox.plugins()[0]->world_data["value"]==1);++checks;
        CHECK(sandbox.object_bindings["reference"]["epoch"]==0);++checks;
        sandbox.world_leave();sandbox.check_save("save-b");sandbox.world_ready("one");
        CHECK(sandbox.plugins()[0]->world_data["value"]==2);++checks;
        CHECK(sandbox.multiplayer_conflicts(Json::array()).empty());++checks;
        // World data survives saves while its mod is disabled, removed, broken or not allowed in co-op.
        auto keep=root/"keep";
        const std::string counter="mt2.events.on('world_ready',function() mt2.storage.set('count',mt2.storage.get('count',0,'world')+1,'world') end)";
        for(const char* id:{"test.crash","test.gone","test.off","test.solo","test.stays"})mod(keep,id,counter);
        auto solo=manifest("test.solo");solo["multiplayer"]="singleplayer";mod(keep,"test.solo",counter,solo);
        {Runtime first(keep);first.load();first.world_ready("kept");first.saved("keep-1");first.set_enabled("test.off",false);
            CHECK(!first.reload("test.missing"));++checks;}
        fs::remove_all(keep/"mods/test.gone");
        write(keep/"mods/test.crash/main.lua","error('broken at startup')");
        const auto count=[&](Runtime& value,const std::string& id){return value.capture_save("kept").at("mods").at(id).at("count").get<int>();};
        {Runtime second(keep);second.multiplayer=true;second.load();second.check_save("keep-1");second.world_ready("kept");
            for(const char* id:{"test.crash","test.gone","test.off","test.solo"}){CHECK(count(second,id)==1);++checks;}
            CHECK(count(second,"test.stays")==2);CHECK(second.shared_manifest().dump().find("test.off")==std::string::npos);checks+=2;
            second.saved("keep-2");second.saved("keep-3");
            write(keep/"mods/test.stays/main.lua","mt2.events.on('update',function() error('stops during the session') end)");
            CHECK(second.reload("test.stays"));second.emit("update");CHECK(!second.plugins().back()->active);CHECK(count(second,"test.stays")==2);checks+=3;
            second.world_leave();CHECK(count(second,"test.gone")==1);++checks;
            second.world_ready("other");CHECK(!second.capture_save("other").at("mods").contains("test.gone"));++checks;}
        write(keep/"mods/test.crash/main.lua",counter);mod(keep,"test.gone",counter);
        {Runtime third(keep);third.load();third.set_enabled("test.off",true);}
        {Runtime fourth(keep);fourth.load();fourth.check_save("keep-3");fourth.world_ready("kept");
            for(const char* id:{"test.crash","test.gone","test.off","test.solo"}){CHECK(count(fourth,id)==2);++checks;}}
        auto exhausted=root/"memory";mod(exhausted,"test.memory","mt2.events.on('update',function() local rows={} for i=1,100 do rows[i]=string.rep('x',8*1024*1024)..i end end)");
        mod(exhausted,"test.survivor","mt2.events.on('update',function() mt2.log.info('survived allocation failure') end)");
        Runtime memory(exhausted);memory.load();memory.emit("update");CHECK(!memory.plugins()[0]->active);CHECK(memory.plugins()[1]->active);checks+=2;
        auto protected_loop=root/"protected-loop";mod(protected_loop,"test.loop","mt2.events.on('update',function() while true do pcall(function() while true do end end) end end)");
        Runtime protected_runtime(protected_loop);protected_runtime.load();protected_runtime.emit("update");CHECK(!protected_runtime.plugins()[0]->active);++checks;
        int executions=0;Runtime abi(root/"abi",[&](const std::string&,const Json&){++executions;return Json(true);});Plugin client(&abi);
        client.manifest=Manifest::parse(manifest("test.abi"));client.active=true;client.staging=false;
        auto capacity=client.host.request(client.host.context,"world.status","{}",nullptr,0);CHECK(capacity>0&&executions==0);
        std::vector<char> buffer(capacity);client.host.request(client.host.context,"world.status","{}",buffer.data(),0);CHECK(executions==0);
        client.host.request(client.host.context,"world.status","{}",buffer.data(),capacity);CHECK(executions==1&&Json::parse(buffer.data())["ok"]==true);checks+=3;
        char small[8]{'x'};const auto needed=client.host.request(client.host.context,"world.status","{}",small,sizeof(small));
        CHECK(executions==2&&needed>sizeof(small)&&small[0]==0);
        CHECK(client.last_failed_request.find("needs "+std::to_string(needed)+" bytes, the buffer has 8")!=std::string::npos);
        std::vector<char> exact(needed);CHECK(client.host.request(client.host.context,"world.status","{}",exact.data(),needed)==needed);
        CHECK(executions==2&&Json::parse(exact.data())["ok"]==true);
        client.host.request(client.host.context,"world.status","{}",small,sizeof(small));
        client.host.request(client.host.context,"unknown.operation","{}",buffer.data(),capacity);CHECK(Json::parse(buffer.data())["ok"]==false);
        CHECK(client.last_failed_request.starts_with("unknown.operation: "));
        client.host.request(client.host.context,"world.status","{}",buffer.data(),capacity);CHECK(executions==4);checks+=8;
        auto content_root=root/"scripted-content";auto content_manifest=manifest("test.content");content_manifest["multiplayer"]="singleplayer";content_manifest["capabilities"]=Json::array({"content"});
        mod(content_root,"test.content","mt2.content.register({{id='test.content:pyramid',variant='test',model='assets/model.vmb',material='assets/model.mat'}})",content_manifest);
        write(content_root/"mods/test.content/assets/model.vmb","fixture");write(content_root/"mods/test.content/assets/model.mat","fixture");
        int registrations=0;Runtime scripted_content(content_root,[&](const std::string& op,const Json&){CHECK(op=="content.register");++registrations;return Json(true);});
        scripted_content.load();CHECK(registrations==1&&scripted_content.plugins()[0]->active&&scripted_content.plugins()[0]->content_registered);CHECK(!scripted_content.reload("test.content"));checks+=2;
        auto traced_root=root/"callback-trace";RecordingTrace trace;
        mod(traced_root,"test.traced","\nmt2.events.on('update',function()\n mt2.config.define('a',{type='boolean',default=true}) end)\nmt2.ui.window('w',function() end)\nmt2.patches.add({id='watch',target='game.update'},{before=function() end})");
        {Runtime traced(traced_root);traced.set_callback_trace(&trace);traced.load();traced.emit("update");
            auto run=traced.patches.begin("game.update",Json::object());traced.patches.end(run);traced.emit("render");
            CHECK(trace.saw("test.traced event:update main.lua:2"));CHECK(trace.saw("test.traced api:config.define"));
            CHECK(trace.saw("test.traced event:render main.lua:4"));CHECK(trace.saw("test.traced patch:game.update watch"));CHECK(trace.open==0);
            trace.active=false;const auto count=trace.lines.size();traced.emit("update");CHECK(trace.lines.size()==count);checks+=6;}
        auto inputs=root/"input-owners";mod(inputs,"test.a","mt2.events.on('input',function() mt2.log.info('a input') end)");mod(inputs,"test.b","mt2.events.on('input',function() mt2.log.info('b input') end)");
        Runtime input_runtime(inputs);input_runtime.load();input_runtime.emit("input",{{"owner","test.a"},{"name","example"}});
        CHECK(input_runtime.plugins()[0]->calls==1&&input_runtime.plugins()[1]->calls==0);++checks;
        auto unicode_root=root/fs::u8path("Grüße");mod(unicode_root,"test.unicode","mt2.events.on('update',function() mt2.log.info('Grüße') end)");
        Runtime unicode(unicode_root);unicode.load();write(unicode_root/"mods/test.unicode/main.lua","this is invalid Lua!");
        CHECK(!unicode.reload("test.unicode"));CHECK(unicode.plugins()[0]->active);++checks;
        std::string forwarded_owner;
        Runtime marker_runtime(root/"markers",[&](const std::string& operation,const Json& args){CHECK(operation=="ui.world_marker"||operation=="ui.world_project");forwarded_owner=args.at("mod_id");return Json(true);});
        Plugin marker_owner(&marker_runtime);auto marker_manifest=manifest("test.markers");marker_manifest["type"]="native";marker_manifest["entry"]="plugin.dll";
        marker_owner.manifest=Manifest::parse(marker_manifest);marker_owner.active=true;marker_owner.staging=false;marker_owner.native_loaded=true;
        marker_runtime.request(marker_owner,"ui.world_marker",{{"mod_id","spoof.other"}});CHECK(forwarded_owner=="test.markers");++checks;
        marker_runtime.request(marker_owner,"ui.world_project",Json::object());++checks;
        rejects([&]{marker_runtime.request(marker_owner,"ui.text",{{"text","not a render callback"}});});
        marker_owner.manifest.capabilities.erase("world.read");rejects([&]{marker_runtime.request(marker_owner,"ui.world_marker",Json::object());});
        marker_owner.manifest.capabilities.insert("world.read");marker_owner.manifest.capabilities.erase("ui");rejects([&]{marker_runtime.request(marker_owner,"ui.world_marker",Json::object());});
        marker_owner.manifest.capabilities.insert("ui");marker_owner.native_loaded=false;rejects([&]{marker_runtime.request(marker_owner,"ui.world_marker",Json::object());});
        marker_owner.native_loaded=true;marker_owner.active=false;rejects([&]{marker_runtime.request(marker_owner,"ui.world_marker",Json::object());});
        marker_runtime.request(marker_owner,"log",{{"level","warn"},{"message","not a cause"}});CHECK(marker_owner.last_logged_error.empty());++checks;
        marker_runtime.request(marker_owner,"log",{{"level","error"},{"message","load: needs Framework 9.9.9"}});
        CHECK(marker_owner.last_logged_error=="load: needs Framework 9.9.9");++checks;
        const auto log_root=root/"log-handle";const auto log_file=log_root/"logs/framework.jsonl";
        {
            Runtime logger(log_root);
            logger.log("test","info","first line");
            CHECK(text(log_file).find("first line")!=std::string::npos);++checks; // on disk while the handle is open
            logger.log("test","error","second line");const auto both=text(log_file);
            CHECK(both.find("second line")!=std::string::npos&&std::count(both.begin(),both.end(),'\n')==2);++checks;
            const std::string long_line(8192,'x');for(int i=0;i<1100;++i)logger.log("test","info",long_line);
            CHECK(fs::exists(log_root/"logs/framework.previous.jsonl"));CHECK(fs::file_size(log_file)<1024*1024);++checks;
            logger.log("test","info","after rotation");CHECK(text(log_file).find("after rotation")!=std::string::npos);++checks;
        }
        // The runtime closed its handle, so Windows lets the file move.
        fs::rename(log_file,log_root/"logs/moved.jsonl");CHECK(text(log_root/"logs/moved.jsonl").find("after rotation")!=std::string::npos);++checks;
        std::cout<<"info: "<<checks<<" core assertions passed; evidence="<<root.string()<<"\n";
        return 0;
    }catch(const std::exception& error){std::cerr<<"error: "<<error.what()<<" evidence="<<root.string()<<"\n";return 1;}
}
