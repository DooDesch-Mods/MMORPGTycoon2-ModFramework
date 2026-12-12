#pragma once
// Census of native worker task types that change shared state. A worker runs
// one task at a time between two native Retrieve calls; the trace tallies that
// task's shared changes on the worker without locks and merges the tally into
// the census when the worker retrieves its next task.
#include <nlohmann/json.hpp>
#include <algorithm>
#include <array>
#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace mt2fw::mt2::determinism::task_fence {
enum class Change : uint8_t { DefaultDraw, DefaultSeed, RegionDraw, ObjectDraw, Counter };
constexpr size_t change_count=5;
inline const char* change_name(Change change) noexcept {
    switch(change){
    case Change::DefaultDraw:return "default_draw";
    case Change::DefaultSeed:return "default_seed";
    case Change::RegionDraw:return "region_draw";
    case Change::ObjectDraw:return "object_draw";
    case Change::Counter:return "counter";
    }
    return "unknown";
}
// Region and object RNGs are told apart by address only when the tally merges.
// A task touching more distinct RNG objects keeps counting them as overflow.
struct Tally {
    static constexpr size_t sources=8;
    uint32_t type=0;
    std::array<uint64_t,change_count> counts{};
    std::array<std::pair<uintptr_t,uint64_t>,sources> objects{};
    size_t used=0;
    uint64_t object_overflow=0;
    // True when another task drew from Default while this task's Default draws
    // were in flight; then the order of the two tasks decides their values.
    bool overlapped=false;
    bool empty() const noexcept {
        return used==0&&object_overflow==0&&std::all_of(counts.begin(),counts.end(),[](uint64_t value){return value==0;});
    }
    void add(Change change) noexcept {++counts[size_t(change)];}
    void add_object(uintptr_t source) noexcept {
        for(size_t i=0;i<used;++i)if(objects[i].first==source){++objects[i].second;return;}
        if(used<objects.size()){objects[used++]={source,1};return;}
        ++object_overflow;
    }
    void reset(uint32_t next) noexcept {*this={};type=next;}
};
// A worker task type is shared when it changes Default, a region RNG or a
// registered counter. Object RNGs belong to one entity each, so they are
// counted but do not make a type shared.
inline bool shared(const std::array<uint64_t,change_count>& counts) noexcept {
    return counts[size_t(Change::DefaultDraw)]||counts[size_t(Change::DefaultSeed)]||
        counts[size_t(Change::RegionDraw)]||counts[size_t(Change::Counter)];
}

class Census {
public:
    static constexpr size_t capacity=256;
    struct Row {std::array<uint64_t,change_count> counts{};uint64_t tasks=0,drain_tasks=0,overlapped=0;bool ordered=false,reported=false;std::string name;};
    struct Merge {bool first_unordered=false;bool shared=false;};
    // Folds one finished task into its type row. first_unordered is true once
    // per type: the first time an unordered type changes shared state.
    Merge add(const Tally& tally,bool ordered,bool drain,const std::set<uintptr_t>& regions) {
        Merge result;
        auto found=rows_.find(tally.type);
        if(found==rows_.end()){
            if(rows_.size()>=capacity){++overflow_;return result;}
            found=rows_.emplace(tally.type,Row{}).first;
        }
        auto& row=found->second;
        std::array<uint64_t,change_count> counts=tally.counts;
        for(size_t i=0;i<tally.used;++i){
            const auto [source,count]=tally.objects[i];
            counts[size_t(regions.count(source)?Change::RegionDraw:Change::ObjectDraw)]+=count;
        }
        counts[size_t(Change::ObjectDraw)]+=tally.object_overflow;
        for(size_t i=0;i<change_count;++i)row.counts[i]+=counts[i];
        ++row.tasks;if(drain)++row.drain_tasks;if(tally.overlapped)++row.overlapped;row.ordered=ordered;
        result.shared=shared(counts);
        if(result.shared&&!ordered){
            ++unordered_changes_;
            if(!row.reported){row.reported=true;result.first_unordered=true;}
        }
        return result;
    }
    // Class name from the game's type information; empty until resolved.
    void name(uint32_t type,std::string value){auto found=rows_.find(type);if(found!=rows_.end())found->second.name=std::move(value);}
    uint64_t overflow() const noexcept {return overflow_;}
    uint64_t unordered_changes() const noexcept {return unordered_changes_;}
    size_t unordered_types() const noexcept {
        return size_t(std::count_if(rows_.begin(),rows_.end(),[](const auto& item){return item.second.reported;}));
    }
    const std::map<uint32_t,Row>& rows() const noexcept {return rows_;}
    bool empty() const noexcept {return rows_.empty()&&overflow_==0;}
    void clear() noexcept {rows_.clear();overflow_=0;unordered_changes_=0;}
    nlohmann::json summary() const {
        nlohmann::json shared_types=nlohmann::json::array();
        nlohmann::json overlapped_types=nlohmann::json::array();
        for(const auto& [type,row]:rows_){
            if(shared(row.counts))shared_types.push_back(hex(type));
            if(row.overlapped)overlapped_types.push_back(hex(type));
        }
        return {{"types",rows_.size()},{"shared_types",shared_types},{"overlapped_types",overlapped_types},{"unordered_types",unordered_types()},
            {"unordered_changes",unordered_changes_},{"overflow",overflow_}};
    }
    nlohmann::json json() const {
        auto out=summary();nlohmann::json rows=nlohmann::json::array();
        for(const auto& [type,row]:rows_){
            nlohmann::json changes=nlohmann::json::object();
            for(size_t i=0;i<change_count;++i)changes[change_name(Change(i))]=row.counts[i];
            rows.push_back({{"vtable_rva",hex(type)},{"class",row.name},{"tasks",row.tasks},{"overlapped",row.overlapped},{"drain_tasks",row.drain_tasks},
                {"ordered",row.ordered},{"shared",shared(row.counts)},{"changes",changes}});
        }
        out["rows"]=rows;return out;
    }
    static std::string hex(uint64_t value){
        static constexpr char digits[]="0123456789abcdef";std::string text;
        do{text.insert(text.begin(),digits[value&15]);value>>=4;}while(value);
        return "0x"+text;
    }
private:
    std::map<uint32_t,Row> rows_;
    uint64_t overflow_=0,unordered_changes_=0;
};
}
