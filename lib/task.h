#pragma once

#include "any.h"
#include "arg_handler.h"
#include "call_func.h"
#include "is_same.h"
#include <memory>

class ITask {
public:
    virtual ~ITask() = default;
    virtual void Execute() = 0;
    virtual const any& GetResult() = 0;
    virtual bool IsExecuted() = 0;
};

template <typename Func, typename... Args>
class Task : public ITask {
public:
    Task() : is_executed_(false), result_(nullptr) {};

    Task(Func&& func, Args&&... args) : func_(std::forward<Func>(func)), is_executed_(false), result_(nullptr), 
    args_(std::forward<Args>(args)...) {};

    void Execute() override {
        if constexpr (is_same_v<decltype(call(func_, args_)), void>) {
            call(func_, args_);
        } else {
            result_ = std::make_shared<any>(call(func_, args_));
        }
        is_executed_ = true;
    } 

    bool IsExecuted() override {
        return is_executed_;
    }

    const any& GetResult() override {
        return *result_;
    }

private:
    Func func_;
    bool is_executed_;
    std::shared_ptr<any> result_;
    arg_handler<Args...> args_;
};