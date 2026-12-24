// Included after the recovery runtime. Decides whether the member list may change now.
namespace membership {
// Throws for a request that cannot succeed at this hold; returns the cause while
// ordered native work is still running.
std::string pending(){
    require(driver&&driver->frozen()&&!driver->failed()&&failure.empty()&&outer_entered&&thread==GetCurrentThreadId()&&
        control.phase==Control::Phase::Held&&!control.entered&&!timer_step::frame.active,"Member list change is outside the held native frame");
    require(!quit_attempted&&!exit_requested,"Member list cannot change while the game is quitting");
    require(!recovery_runtime::attempted,"Member list cannot change after recovery preparation");
    require(snapshot_prepare::phase!=snapshot_prepare::Phase::Failed,"Member list cannot change after a failed ordered snapshot");
    held();
    if(snapshot_prepare::phase!=snapshot_prepare::Phase::Idle&&snapshot_prepare::phase!=snapshot_prepare::Phase::Released)
        return "An ordered snapshot is not released yet";
    if(async_save::retained||async_save::published.load(std::memory_order_acquire)||read<int32_t>(bootstrap.mode+0x30c)!=0||
        mt2::PreparedSaveScope::current||mt2::BlockingSaveScope::current)return "A native Save is not finished yet";
    return {};
}
// The held bootstrap names the members too, and every later proof is compared with it.
void retain(uint8_t mask){driver->retain_members(mask);bootstrap.identity.peer_mask=mask;}
}
