#include "determinism_task_fence.h"
#include <iostream>
#include <stdexcept>

namespace tf=mt2fw::mt2::determinism::task_fence;
static int checks=0;
static void need(bool condition,const char* message){if(!condition)throw std::runtime_error(message);++checks;}

static void check_tally(){
    tf::Tally tally;tally.reset(0x1709b90);
    need(tally.empty()&&tally.type==0x1709b90,"a reset tally is empty and keeps its type");
    tally.add(tf::Change::DefaultDraw);tally.add_object(0x1000);tally.add_object(0x1000);
    need(!tally.empty()&&tally.used==1&&tally.objects[0].second==2,"an object RNG is counted once per address");
    for(uintptr_t i=0;i<tf::Tally::sources+3;++i)tally.add_object(0x2000+i*8);
    need(tally.used==tf::Tally::sources&&tally.object_overflow==4,"distinct objects past the capacity count as overflow");
    tally.reset(0);need(tally.empty()&&tally.type==0,"reset clears the counts");
}

static void check_census(){
    tf::Census census;const std::set<uintptr_t> regions{0x5268};
    tf::Tally plan;plan.reset(0x1709b90);plan.add(tf::Change::DefaultDraw);
    auto merge=census.add(plan,true,true,regions);
    need(merge.shared&&!merge.first_unordered&&census.unordered_changes()==0,"an ordered type that draws Default is shared but not unordered");

    tf::Tally region;region.reset(0x171ae60);region.add_object(0x5268);
    merge=census.add(region,false,true,regions);
    need(merge.shared&&merge.first_unordered,"a region RNG draw makes an unordered type shared and reports it");
    merge=census.add(region,false,false,regions);
    need(merge.shared&&!merge.first_unordered&&census.unordered_changes()==2,"an unordered type reports once and counts every task");
    const auto& row=census.rows().at(0x171ae60);
    need(row.tasks==2&&row.drain_tasks==1&&row.counts[size_t(tf::Change::RegionDraw)]==2,"rows count tasks, drain tasks and region draws");
    census.name(0x171ae60,"17mmoPathfinderTask");census.name(0x9999,"absent");
    need(census.rows().at(0x171ae60).name=="17mmoPathfinderTask"&&!census.rows().count(0x9999),"a class name attaches only to an existing row");

    tf::Tally entity;entity.reset(0x1700000);entity.add_object(0x9000);entity.add_object(0x9000);
    merge=census.add(entity,false,false,regions);
    need(!merge.shared&&!merge.first_unordered,"an entity-owned RNG alone does not make a type shared");
    need(census.rows().at(0x1700000).counts[size_t(tf::Change::ObjectDraw)]==2,"object draws are counted");

    tf::Tally counter;counter.reset(0x1800000);counter.add(tf::Change::Counter);
    need(census.add(counter,false,false,regions).first_unordered,"a registered counter change makes a type shared");
    need(census.unordered_types()==2,"two unordered shared types are reported");
    counter.overlapped=true;census.add(counter,false,false,regions);
    need(census.rows().at(0x1800000).overlapped==1&&census.rows().at(0x1800000).tasks==2,"overlapped tasks are counted per type");
    need(census.summary().at("overlapped_types")==nlohmann::json::array({"0x1800000"}),"the summary names overlapped types");
    counter.reset(0x1800000);need(!counter.overlapped,"reset clears the overlap mark");

    const auto json=census.json();
    need(json.at("types")==4&&json.at("shared_types").size()==3&&json.at("rows").size()==4,"json lists every type and the shared ones");
    need(json.at("rows")[0].at("vtable_rva")=="0x1700000"&&json.at("rows")[0].at("changes").at("object_draw")==2,"json rows name the type and its changes");
    need(json.at("rows")[2].at("class")=="17mmoPathfinderTask","json rows carry the class name");

    tf::Census full;
    for(uint32_t i=0;i<tf::Census::capacity+2;++i){tf::Tally one;one.reset(i+1);one.add(tf::Change::DefaultDraw);full.add(one,false,false,{});}
    need(full.rows().size()==tf::Census::capacity&&full.overflow()==2,"types past the capacity count as overflow");
    full.clear();need(full.empty()&&full.unordered_changes()==0,"clear empties the census");
}

int main(){
    try{
        check_tally();check_census();
        std::cout<<"info: "<<checks<<" task fence assertions passed\n";
        return 0;
    }catch(const std::exception& error){std::cerr<<"error: "<<error.what()<<"\n";return 1;}
}
