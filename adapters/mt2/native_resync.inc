// Resync save bytes outside the player's save folders.
// The original async Save writes "user/mt2fw-resync/<nonce>", physically
// <PHYSFS write dir>/mt2fw-resync; collect() reads both files into memory and
// deletes them. stage() mounts the bytes as a stored ZIP in front of
// user/save/<folder>, so the next load reads them under the world's own save
// name and the game's save name and folder stay those of the world.
namespace resync {
using MountMemory=int(*)(const void*,uint64_t,void(*)(void*),const char*,const char*,int);
using Unmount=int(*)(const char*);
using Text=const char*(*)();
using RealDir=const char*(*)(const char*);
using LastError=int(*)();
using ErrorText=const char*(*)(int);
constexpr uintptr_t ObjectCounter=0x13d9fa0;
constexpr const char* Folder="mt2fw-resync";

struct Record {
    std::string nonce;
    uint64_t object_id_counter=0;
    std::array<uint64_t,4> default_rng{};int32_t default_rng_extra=0;
    uint64_t session=0,world_epoch=0,tick=0;  // zero outside a session
};
struct Bytes {Record record;std::string save,meta,save_sha,meta_sha;};
struct Stage {
    std::vector<uint8_t> archive;std::string name,point,target,save_sha;
    bool mounted=false;uint32_t reads=0;std::string real;
    std::optional<uint64_t> object_id_counter;
    std::optional<MT2FW_MT2_ResyncRecord> record;  // set when staged through the Step service
};
std::optional<Record> pending;   // captured state of a save that has not been collected yet
std::optional<Bytes> held;       // collected bytes of this process
std::optional<Stage> staged;     // mounted bytes for one load
std::optional<MT2FW_MT2_ResyncRecord> bound;  // record of the current resync bind

template<class T>T physfs(const char* name){
    const auto value=reinterpret_cast<T>(GetProcAddress(GetModuleHandleW(L"libphysfs.dll"),name));
    require(value!=nullptr,std::string("Resync PHYSFS export missing: ")+name);return value;
}
std::string physfs_error(){
    const auto code=physfs<LastError>("PHYSFS_getLastErrorCode")();
    const char* text=physfs<ErrorText>("PHYSFS_getErrorByCode")(code);
    return "physfs_error="+std::to_string(code)+" "+(text?text:"");
}
fs::path folder(){
    const char* base=physfs<Text>("PHYSFS_getWriteDir")();
    require(base&&*base,"Resync needs the PHYSFS write directory");return fs::u8path(base)/Folder;
}
bool nonce_text(const std::string& value){
    if(value.size()!=36)return false;
    for(size_t i=0;i<36;++i){const char c=value[i];
        if((i==8||i==13||i==18||i==23)?c!='-':!((c>='0'&&c<='9')||(c>='a'&&c<='f')))return false;}
    return true;
}
std::string read_file(const fs::path& path){
    std::ifstream stream(path,std::ios::binary);require(stream.good(),"Resync save file unreadable: "+path_text(path));
    std::string bytes((std::istreambuf_iterator<char>(stream)),std::istreambuf_iterator<char>());
    require(!stream.bad(),"Resync save file read failed: "+path_text(path));return bytes;
}
uintptr_t default_rng(){const auto value=read<uintptr_t>(image+0x1650830);require(value==image+0x1c557a0,"Resync Default RNG receiver changed");return value;}
Record observe(const std::string& nonce){
    Record record{nonce,read<uint64_t>(image+ObjectCounter)};
    const auto rng=default_rng();record.default_rng=read<std::array<uint64_t,4>>(rng);record.default_rng_extra=read<int32_t>(rng+0x20);
    return record;
}
Json record_json(const Record& record){
    return {{"nonce",record.nonce},{"object_id_counter",record.object_id_counter},{"default_rng",record.default_rng},{"default_rng_extra",record.default_rng_extra}};
}

// Removes what a crash left between capture and collect: finished files and
// the native Save's temporary files, in every user folder of this profile.
void cleanup(){
    size_t removed=0,failed=0;
    std::error_code error;
    for(fs::directory_iterator users(root/"game-data",error),end;!error&&users!=end;users.increment(error)){
        for(const auto& place:{users->path()/Folder,users->path()/"tmp"/Folder}){
            if(!fs::is_directory(place,error))continue;
            for(fs::directory_iterator entry(place,error);!error&&entry!=fs::directory_iterator();entry.increment(error)){
                std::error_code gone;fs::remove_all(entry->path(),gone);
                if(gone){++failed;runtime->log("resync","warn","Resync leftover not removed path="+path_text(entry->path())+" cause="+gone.message());}
                else ++removed;
            }
        }
    }
    if(error)runtime->log("resync","warn","Resync leftover scan stopped: "+error.message());
    runtime->log("resync","info","Resync leftovers at start removed="+std::to_string(removed)+" failed="+std::to_string(failed));
}

// Starts the original async Save of the active world into the resync folder.
// The caller owns the boundary: the ordered snapshot capture or, outside a
// session, the diagnostic request.
void capture(const std::string& nonce,uint64_t session=0,uint64_t world_epoch=0,uint64_t tick=0){
    require(nonce_text(nonce),"Resync nonce is not a canonical lowercase UUID");
    require(!pending&&!held,"Resync bytes of an earlier capture are still held");
    const auto place=folder();std::error_code error;fs::create_directories(place,error);
    require(!error&&fs::is_directory(place),"Resync folder unavailable: "+path_text(place)+" "+error.message());
    for(const auto* suffix:{".vrz",".meta.vrz"})require(!fs::exists(place/(nonce+suffix)),"Resync target already exists; no overwrite");
    pending=observe(nonce);pending->session=session;pending->world_epoch=world_epoch;pending->tick=tick;
    std::string cause;
    if(!native::capture_snapshot(std::string("user/")+Folder+"/"+nonce+".vrz",cause)){pending.reset();throw std::runtime_error("Resync Save dispatch failed: "+cause);}
    runtime->log("resync","info","Resync Save dispatched nonce="+nonce+" object_id_counter="+std::to_string(pending->object_id_counter));
}

// Reads the finished save into memory and deletes its files. A save that is
// still running is reported as not ready and stays on disk.
bool collect(){
    require(pending.has_value(),"Resync collect has no dispatched Save");
    native::WorldStatus world;std::string cause;
    require(native::read_world_status(world,cause),"Resync collect world status unreadable: "+cause);
    const auto place=folder();const auto save_path=place/(pending->nonce+".vrz"),meta_path=place/(pending->nonce+".meta.vrz");
    if(world.saves_in_progress||!fs::exists(save_path)||!fs::exists(meta_path))return false;
    Bytes bytes{*pending,read_file(save_path),read_file(meta_path)};
    require(!bytes.save.empty()&&!bytes.meta.empty(),"Resync save files are empty");
    bytes.save_sha=digest(bytes.save);bytes.meta_sha=digest(bytes.meta);
    std::error_code error;fs::remove(save_path,error);
    std::error_code meta_error;fs::remove(meta_path,meta_error);
    require(!error&&!meta_error,"Resync save files not deleted: "+error.message()+" "+meta_error.message());
    runtime->log("resync","info","Resync Save collected nonce="+bytes.record.nonce+" save_bytes="+std::to_string(bytes.save.size())+
        " meta_bytes="+std::to_string(bytes.meta.size())+" save_sha256="+bytes.save_sha);
    held=std::move(bytes);pending.reset();return true;
}

std::optional<std::string> staged_sha(const std::string& name){
    if(!staged||name!=staged->target)return std::nullopt;
    return staged->save_sha;
}
void unstage(const char* reason){
    if(!staged)return;
    if(staged->mounted&&!physfs<Unmount>("PHYSFS_unmount")(staged->name.c_str())){
        runtime->log("resync","error","Resync unmount failed name="+staged->name+" "+physfs_error());
        throw std::runtime_error("Resync unmount failed; the staged bytes stay mounted");
    }
    runtime->log("resync","info",std::string("Resync bytes unmounted reason=")+reason+" target="+staged->target+" reads="+std::to_string(staged->reads));
    staged.reset();
}

// Mounts the bytes for the next title load of user/save/<folder>/<stem>.vrz.
// Only from the native title, before the load request.
void stage(const std::string& world_folder,const std::string& stem,const Bytes& bytes,std::optional<uint64_t> object_id_counter){
    native::WorldStatus world;std::string cause;
    require(native::read_world_status(world,cause)&&world.active_mode_index==2,"Resync stage requires the native title: "+cause);
    require(!staged,"Resync bytes are already staged");
    require(mt2::resync_archive::entry_name(world_folder)&&world_folder.back()!=' '&&world_folder.back()!='.',"Resync world folder is invalid");
    require(mt2::resync_archive::entry_name(stem+".meta.vrz"),"Resync save name is invalid");
    require(digest(bytes.save)==bytes.save_sha&&digest(bytes.meta)==bytes.meta_sha,"Resync bytes differ from their SHA-256");
    Stage value;
    value.archive=mt2::resync_archive::stored_zip({{stem+".vrz",bytes.save},{stem+".meta.vrz",bytes.meta}});
    value.name=std::string(Folder)+"-"+bytes.save_sha.substr(0,16)+".zip";
    value.point="user/save/"+world_folder;value.target=value.point+"/"+stem+".vrz";value.save_sha=bytes.save_sha;
    value.object_id_counter=object_id_counter;
    staged=std::move(value);
    if(!physfs<MountMemory>("PHYSFS_mountMemory")(staged->archive.data(),staged->archive.size(),nullptr,staged->name.c_str(),staged->point.c_str(),0)){
        const auto problem=physfs_error();staged.reset();throw std::runtime_error("Resync mount failed: "+problem);
    }
    staged->mounted=true;
    runtime->log("resync","info","Resync bytes mounted target="+staged->target+" archive_bytes="+std::to_string(staged->archive.size())+" save_sha256="+staged->save_sha);
}

// The open_read hook reports every original open; the staged target must be
// served by the mounted archive. The object ID counter is aligned right
// before the game reads the save, so every peer's load hands out the same IDs.
void opened(const char* name,void* handle)noexcept{
    if(!staged||!name||staged->target!=name)return;
    try{
        const char* real=physfs<RealDir>("PHYSFS_getRealDir")(name);
        staged->real=real?real:"";++staged->reads;
        if(!handle||staged->real!=staged->name){
            runtime->log("resync","error","Resync load opened the target outside the staged bytes real="+staged->real+" handle="+std::to_string(handle!=nullptr));return;}
        if(staged->object_id_counter&&staged->reads==1){
            const auto before=read<uint64_t>(image+ObjectCounter);write<uint64_t>(image+ObjectCounter,*staged->object_id_counter);
            runtime->log("resync","info","Resync object ID counter aligned before="+std::to_string(before)+" after="+std::to_string(*staged->object_id_counter));
        }
        runtime->log("resync","info","Resync load reads the staged bytes target="+staged->target+" reads="+std::to_string(staged->reads));
    }catch(const std::exception& problem){runtime->log("resync","error",std::string("Resync open observation failed: ")+problem.what());}
}

void restore_default_rng(const std::array<uint64_t,4>& words,int32_t extra,const std::string& nonce){
    const auto rng=default_rng();
    write<std::array<uint64_t,4>>(rng,words);write<int32_t>(rng+0x20,extra);
    runtime->log("resync","info","Resync Default RNG restored nonce="+nonce);
}
void restore_default_rng(const Record& record){restore_default_rng(record.default_rng,record.default_rng_extra,record.nonce);}

std::string hex(const unsigned char* bytes){
    std::string text;for(int i=0;i<32;++i){text+="0123456789abcdef"[bytes[i]>>4];text+="0123456789abcdef"[bytes[i]&15];}return text;
}
void unhex(const std::string& text,unsigned char* out){
    require(text.size()==64,"Resync SHA-256 text differs");
    for(size_t i=0;i<32;++i)out[i]=uint8_t(std::stoul(text.substr(i*2,2),nullptr,16));
}

// Step service entry points. The adapter has already checked owner, lease,
// role and the held completed-tick boundary.
namespace session {
void capture(const MT2FW_MT2_SnapshotRequest& request){
    require(std::memchr(request.nonce,0,sizeof(request.nonce))!=nullptr,"Resync capture nonce is not terminated");
    resync::capture(request.nonce,request.session,request.world_epoch,request.tick);
}
bool collect(MT2FW_MT2_ResyncRecord& out){
    if(!held&&!resync::collect())return false;
    const auto& r=held->record;
    require(r.session&&r.world_epoch&&r.tick,"Resync collect holds bytes from outside a session");
    MT2FW_MT2_ResyncRecord value{};value.size=sizeof(value);value.version=MT2FW_MT2_RESYNC_RECORD_VERSION;
    value.session=r.session;value.world_epoch=r.world_epoch;value.tick=r.tick;value.object_id_counter=r.object_id_counter;
    std::copy(r.default_rng.begin(),r.default_rng.end(),value.default_rng);value.default_rng_extra=r.default_rng_extra;
    value.save_bytes=held->save.size();value.meta_bytes=held->meta.size();
    unhex(held->save_sha,value.save_sha256);unhex(held->meta_sha,value.meta_sha256);
    require(r.nonce.size()==36,"Resync collect nonce differs");std::memcpy(value.nonce,r.nonce.data(),36);
    out=value;return true;
}
uint64_t read(uint32_t part,uint64_t offset,void* buffer,uint64_t capacity){
    require(held.has_value(),"Resync read has no held bytes");
    require(part==MT2FW_MT2_RESYNC_PART_SAVE||part==MT2FW_MT2_RESYNC_PART_META,"Resync read part is unknown");
    const auto& bytes=part==MT2FW_MT2_RESYNC_PART_SAVE?held->save:held->meta;
    require(offset<=bytes.size(),"Resync read offset is past the end");
    const auto count=std::min<uint64_t>(capacity,bytes.size()-offset);
    if(count)std::memcpy(buffer,bytes.data()+offset,size_t(count));
    return count;
}
// Save bytes above this bound are refused before they are copied.
constexpr uint64_t MaxPart=256ull*1024*1024;
void stage(const MT2FW_MT2_ResyncStage& request){
    require(request.record&&request.world_folder&&request.save_name&&request.save&&request.meta,"Resync stage request lacks a field");
    const auto& record=*request.record;
    require(mt2::resync_record(record),"Resync stage record shape is invalid");
    require(record.save_bytes<=MaxPart&&record.meta_bytes<=MaxPart,"Resync stage bytes exceed their bound");
    Bytes bytes;bytes.record.nonce=std::string(record.nonce,36);
    bytes.save.assign(static_cast<const char*>(request.save),size_t(record.save_bytes));
    bytes.meta.assign(static_cast<const char*>(request.meta),size_t(record.meta_bytes));
    bytes.save_sha=hex(record.save_sha256);bytes.meta_sha=hex(record.meta_sha256);
    resync::stage(request.world_folder,request.save_name,bytes,record.object_id_counter);
    staged->record=record;
}
// With a retained lease only the held bytes go: the staged bytes stay mounted
// until the certificate of the load that reads them.
void release(bool retained){
    require(!pending,"Resync release while the native Save still writes its files");
    if(retained)require(!staged,"Resync release while the staged bytes still wait for their certificate");
    unstage("release");held.reset();
    runtime->log("resync","info",std::string("Resync bytes released retained_lease=")+(retained?"true":"false"));
}
// A record binds only the bytes it describes; a join binds nothing staged.
void bind(const MT2FW_MT2_ResyncRecord* record){
    if(!record){require(!staged,"Resync bytes are staged but the bind carries no record");bound.reset();return;}
    require(staged&&staged->record&&std::memcmp(&*staged->record,record,sizeof(*record))==0,"Resync bind record differs from the staged bytes");
    bound=*record;
    runtime->log("resync","info","Resync bind nonce="+std::string(record->nonce,36)+" tick="+std::to_string(record->tick));
}
void unbind(){
    bound.reset();
    if(staged)unstage("unbind");
}
}

// Step certificate hooks. Before the hash: the Host's Default RNG at T. After
// it: the mount is no longer needed.
void before_certificate(){
    if(!bound)return;
    restore_default_rng(std::array<uint64_t,4>{bound->default_rng[0],bound->default_rng[1],bound->default_rng[2],bound->default_rng[3]},
        bound->default_rng_extra,std::string(bound->nonce,36));
}
Json certificate_fields(){
    return {{"tick",bound->tick},{"object_id_counter",bound->object_id_counter},{"save_sha256",hex(bound->save_sha256)},{"nonce",std::string(bound->nonce,36)}};
}
void after_certificate(){
    if(bound&&staged)unstage("certificate");
}
void world_exit(){
    bound.reset();
    if(staged)unstage("world exit");
}

// Diagnostic requests for an owned process outside a session. The ordered
// session path drives the same functions from the Step service.
Json request(const std::string& op,const Json& args){
    if(op=="resync.capture"){capture(args.at("nonce").get<std::string>());return {{"accepted",true},{"record",record_json(*pending)}};}
    if(op=="resync.collect"){
        if(!collect())return {{"ready",false}};
        return {{"ready",true},{"record",record_json(held->record)},{"save_bytes",held->save.size()},{"meta_bytes",held->meta.size()},
            {"save_sha256",held->save_sha},{"meta_sha256",held->meta_sha}};
    }
    if(op=="resync.stage"){
        require(held.has_value(),"Resync stage has no collected bytes");
        std::optional<uint64_t> counter;if(args.value("align_object_ids",true))counter=held->record.object_id_counter;
        stage(args.at("folder").get<std::string>(),args.at("stem").get<std::string>(),*held,counter);
        return {{"accepted",true},{"target",staged->target}};
    }
    if(op=="resync.restore_rng"){
        require(held.has_value(),"Resync restore has no collected bytes");
        native::WorldStatus world;std::string cause;
        require(native::read_world_status(world,cause)&&world.active_mode_index==3&&world.world_present,"Resync restore requires a loaded world: "+cause);
        restore_default_rng(held->record);return {{"restored",true},{"record",record_json(held->record)}};
    }
    if(op=="resync.unstage"){
        const auto reads=staged?staged->reads:0u;const auto real=staged?staged->real:std::string();
        unstage("request");return {{"reads",reads},{"real",real}};
    }
    if(op=="resync.release"){unstage("release");held.reset();pending.reset();return {{"released",true}};}
    if(op=="resync.status"){
        Json out={{"pending",pending?record_json(*pending):Json(nullptr)},{"held",held?Json{{"save_sha256",held->save_sha},{"save_bytes",held->save.size()}}:Json(nullptr)},
            {"staged",staged?Json{{"target",staged->target},{"reads",staged->reads},{"real",staged->real}}:Json(nullptr)},
            {"object_id_counter",read<uint64_t>(image+ObjectCounter)}};
        const auto rng=default_rng();out["default_rng"]=read<std::array<uint64_t,4>>(rng);out["default_rng_extra"]=read<int32_t>(rng+0x20);
        return out;
    }
    if(op=="resync.witness"){
        // The state the Step checkpoint covers plus the object ID counter, so
        // two loads of the same bytes can be compared outside a session.
        native::WorldStatus world;native::SimulationState sim;std::string cause;
        require(native::read_world_status(world,cause)&&world.active_mode_index==3&&world.world_present&&!world.saves_in_progress,
            "Resync witness requires a loaded world without saves in progress: "+cause);
        require(native::read_simulation_state(sim,cause),"Resync witness simulation read failed: "+cause);
        const auto game=read<uintptr_t>(image+0x13eb8f0);require(game!=0,"Resync witness has no game receiver");
        const auto rng=default_rng();const auto random=read<std::array<uint64_t,4>>(rng);const auto extra=read<int32_t>(rng+0x20);
        mt2::determinism::WorkWitness work([](uintptr_t at,size_t count){
            mt2::determinism::WorkWitness::Bytes value(count);SIZE_T copied=0;
            require(ReadProcessMemory(GetCurrentProcess(),reinterpret_cast<void*>(at),value.data(),count,&copied)&&copied==count,"Resync witness native read failed");
            return value;
        },image,game);
        auto canonical=mt2::step_checkpoint::canonical(work,0,held?held->save_sha:std::string(),0,random,extra,sim.cash,sim.logged_in_subscribers);
        work.finish();
        canonical["schema"]="mt2-resync-witness-v1";canonical["object_id_counter"]=read<uint64_t>(image+ObjectCounter);
        const auto label=args.value("label",std::string("witness"));
        require(mt2::resync_archive::entry_name(label),"Resync witness label must be one path element");
        const auto path=root/"diagnostics"/("resync-"+label+".json");
        {std::ofstream file(path,std::ios::binary|std::ios::trunc);file<<canonical.dump(1);require(file.good(),"Resync witness write failed: "+path_text(path));}
        const auto hash=digest(canonical.dump());
        runtime->log("resync","info","Resync witness label="+label+" sha256="+hash+" object_id_counter="+std::to_string(canonical["object_id_counter"].get<uint64_t>()));
        return {{"sha256",hash},{"object_id_counter",canonical["object_id_counter"]},{"path",path_text(path)}};
    }
    throw std::runtime_error("Unknown resync operation");
}
}
