#pragma once
#include <cstdint>
#include <string>

namespace mt2fw {
// Receives the start and end of every call the Framework makes into a mod, and of
// every API operation the mod runs. The adapter turns them into profiling scopes.
class CallbackTrace {
public:
    struct Scope {uint32_t section=0;uint64_t epoch=0,token=0;};
    virtual ~CallbackTrace()=default;
    // False without a running capture; callers then skip building a label.
    virtual bool tracing() const noexcept=0;
    virtual Scope enter(const std::string& mod,const char* kind,const std::string& name) noexcept=0;
    virtual void leave(const Scope& scope) noexcept=0;
};
class CallbackSpan {
public:
    CallbackSpan(CallbackTrace* trace,const std::string& mod,const char* kind,const std::string& name) noexcept
        :trace_(trace&&trace->tracing()?trace:nullptr){if(trace_)scope_=trace_->enter(mod,kind,name);}
    ~CallbackSpan(){if(trace_&&scope_.token)trace_->leave(scope_);}
    CallbackSpan(const CallbackSpan&)=delete;
    CallbackSpan& operator=(const CallbackSpan&)=delete;
private:
    CallbackTrace* trace_;
    CallbackTrace::Scope scope_;
};
}
