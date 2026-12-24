// Runs real Lua registrations against a controlled host; it does not certify native game effects.
#include "mt2fw/core.h"
#include "data_files.h"
#include <iostream>
#include <chrono>
using namespace mt2fw;
int main(int argc,char** argv) {
    try {
        if(argc!=3)throw std::runtime_error("Expected mod directory and result JSON path");
        fs::path source=fs::u8path(argv[1]);auto manifest=Manifest::parse(read_json(source/"mod.json"));
        auto root=fs::current_path()/"evidence"/("docs-probe-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
        auto folder=root/"mods"/manifest.id;fs::create_directories(folder);fs::copy(source,folder,fs::copy_options::recursive);
        Json calls=Json::array(),accepted=Json::array();int action=0;bool pressed=false;
        Json object={{"handle",{{"epoch",1},{"uid","1"}}},{"x",1},{"y",2},{"z",3}};
        Runtime runtime(root,[&](const std::string& op,const Json& args)->Json {
            calls.push_back({{"operation",op},{"arguments",args}});
            if(op=="world.status")return {{"loaded",true},{"name","Documentation fixture"},{"epoch",1}};
            if(op=="gameplay.operations")return Json::parse(
#include "../adapters/mt2/gameplay/operations.inc"
            );
            if(op=="gameplay.query"){
                const auto operation=args.at("operation").get<std::string>();
                if(operation=="regions.at")return {{"epoch",1},{"id",2}};
                if(operation=="terrain.heights")return {{"width",3},{"height",2},{"origin",{0,0,0}},{"cell_size",4}};
                if(operation=="terrain.samples"){Json result=Json::array();for(const auto& point:args.at("arguments").at("points")){
                    auto row=point;row["index"]=point.at("row").get<int32_t>()*3+point.at("column").get<int32_t>();row["height"]=2.5;result.push_back(row);}return result;}
                if(operation=="management.fees")return {{"purchase",40},{"subscription",12}};
                if(operation=="monsters.zones")return Json::array({{{"handle",{{"epoch",1},{"uid","5"}}},{"name","Fixture zone"}}});
                if(operation=="npcs.list")return Json::array({{{"handle",{{"epoch",1},{"uid","6"}}},{"name","Quest giver"},{"npc_type",0}},{{"handle",{{"epoch",1},{"uid","7"}}},{"name","Guard"},{"npc_type",1}}});
                if(operation=="quests.list")return Json::array({{{"handle",{{"epoch",1},{"owner",{{"epoch",1},{"uid","6"}}},{"slot",0},{"sequence",1}}},{"name","Fixture quest"},{"xp_reward",10},{"gold_reward",5}}});
            }
            if(op=="gameplay.action"){
                const auto operation=args.at("operation").get<std::string>();Json row={{"id","fixture-"+std::to_string(++action)},{"operation",operation},{"status","accepted"}};
                auto done=row;done["status"]="confirmed";done["cause"]="";done["result"]=operation=="monsters.respawn_zone"?Json{{"respawned",3}}:Json::object();accepted.push_back(done);return row;
            }
            if(op=="objects.list")return Json::array({object});
            if(op=="objects.get"||op=="objects.selected"||op=="objects.resolve")return object;
            if(op=="objects.persist")return "fixture-reference";
            if(op=="objects.building") { auto result=object;result.update({{"type","Scenery"},{"variant","Oak"},{"rotation",{0,0,0,1}},{"scale",{1,1,1}},{"in_dungeon",false},{"in_dungeon_instance",false}});return result; }
            if(op=="world.region")return {{"epoch",1},{"x",args.at("x")},{"z",args.at("z")},{"type",0},{"owned",true},{"purchase_price",1000},{"cash",5000}};
            if(op=="world.simulation")return {{"epoch",1},{"cash",5000},{"logged_in_subscribers",42},{"clock",{{"paused",true},{"speed",1},{"day",1},{"seconds",0}}},{"ledger",{{"day",1},{"cash",5000},{"income",200},{"expense",50},{"lines",Json::array()}}}};
            if(op=="world.software")return {{"epoch",1},{"rating",75.5},{"fun",80.5}};
            if(op=="camera.get")return {{"x",1},{"y",2},{"z",3},{"focus_x",1},{"focus_y",2},{"focus_z",3},{"distance",30},{"min",10},{"max",1000},{"editable",true},{"script_weight",1}};
            if(op=="camera.focus")return {{"accepted",true}};
            if(op=="time.get"||op=="time.set")return {{"paused",true},{"speed",1},{"day",1},{"seconds",0}};
            if(op=="content.register")return {{"registered",args.at("definitions").size()}};
            if(op=="actions.status")for(const auto& value:accepted)if(value.at("id")==args.at("id"))return {{"id",args.at("id")},{"status","accepted"}};
            if(op=="actions.status")return {{"id",args.at("id")},{"status","confirmed"},{"cause",""},{"object",object}};
            if(op.starts_with("actions."))return {{"id","fixture-"+std::to_string(++action)},{"status","accepted"}};
            if(op=="ui.button")return pressed;
            if(op=="input.down")return false;
            for(const char* echo:{"ui.number","ui.checkbox","ui.input","ui.choice","ui.color"})if(op==echo)return args.at("value");
            for(const char* passive:{"ui.begin","ui.end","ui.text","ui.heading","ui.separator","ui.same_line","ui.tooltip","ui.progress","ui.table","ui.notify","ui.alert"})if(op==passive)return true;
            if(op=="ui.app")return {{"open_requested",true},{"desktop",{{"requested",false},{"registered",false},{"visible",nullptr},{"visibility_known",false},{"error",""}}}};
            if(op=="ui.native")return {{"ready",true},{"open",args.at("open")},{"visible",true},{"visibility_known",true},{"suspended",false},{"clicked",Json::array()},{"values",Json::object()}};
            if(op=="tools.state")return {{"selected",true},{"x",1},{"y",2},{"z",3}};
            if(op=="ui.rows")return {{"available",true},{"visible",true},{"uid","1"},{"clicked",Json::array({"open"})},{"checked",Json::object()}};
            if(op=="ui.document")return {{"open",true},{"clicked",Json::array()},{"values",Json::object()}};
            throw std::runtime_error("Fixture has no operation: "+op);
        });
        runtime.set_patch_authority([](const std::string&, std::string&) { return true; });
        runtime.data->source=[](const std::string& path)->std::optional<std::string> {
            if(path=="buildings/definitions/Inn.def")return "mmoBuildingDefinition\n{\n\tname \"Inn\";\n\tmaxResidents 1000;\n}\n";
            if(path=="network_node_definitions.def")return "mmoNetworkNodeDefinition\n{\n\tname \"Wan\";\n\tcapacity 20;\n\treach 500.0;\n}\n";
            return std::nullopt;
        };
        runtime.data->source_list=[](const std::string&){return std::vector<std::string>{"buildings/","network_node_definitions.def"};};
        runtime.data->mount=[](const std::vector<fs::path>&){};
        runtime.load();runtime.world_ready("Documentation fixture");runtime.emit("update",{{"dt",0.016},{"epoch",1}});
        runtime.rendering=true;runtime.emit("render");runtime.rendering=false;
        // App examples open through their launcher before taking a bounded update snapshot.
        if(manifest.source.at("api_version")=="1.1.0")runtime.emit("update",{{"dt",1.0},{"epoch",1}});
        runtime.emit("input",{{"owner",manifest.id},{"name","show_message"},{"scancode",66}});
        // Press every shortcut and button once, then finish the world changes they asked for.
        const auto hotkeys=runtime.plugins().empty()?std::map<std::string,KeyBinding>{}:runtime.plugins()[0]->hotkeys;
        for(const auto& [name,binding]:hotkeys)if(name!="show_message")runtime.emit("input",{{"owner",manifest.id},{"name",name},{"scancode",binding.scancode}});
        pressed=true;runtime.rendering=true;runtime.emit("render");runtime.rendering=false;pressed=false;
        for(int step=0;step<3;++step){
            runtime.emit("update",{{"dt",0.016},{"epoch",1}});
            auto finished=std::move(accepted);accepted=Json::array();for(const auto& value:finished)runtime.emit("action_completed",value);
        }
        Json exports=Json::array();
        for(auto& log:runtime.logs())if(log.message.starts_with("@export "))exports.push_back(log.message.substr(8));
        Json result={{"mods",runtime.status().at("mods")},{"exports",exports},{"host_calls",calls},{"patch_targets",runtime.patches.targets()},{"fixture_only",true}};
        atomic_json(fs::u8path(argv[2]),result);
        if(runtime.plugins().size()!=1||!runtime.plugins()[0]->active)throw std::runtime_error("Example did not remain active: "+result.dump());
        std::cout<<"info: real Lua example executed with controlled host; result="<<argv[2]<<"\n";
        return 0;
    }catch(const std::exception& error){std::cerr<<"error: "<<error.what()<<"\n";return 1;}
}
