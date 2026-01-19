#pragma once

#include <vector>
#include "task.h"

class TTaskScheduler {
private:
    std::vector<std::shared_ptr<ITask>> tasks_;
    std::vector<std::vector<size_t>> tasks_adj_;
    size_t curr_task_id_ = 0;

    template <typename T>
    class DeferredStorage {
    public:
        DeferredStorage(const std::shared_ptr<ITask>& other) : ptr_(other) {};

        operator T() {
            return any_cast<T>(ptr_->GetResult());
        }
        
    private:
        std::shared_ptr<ITask> ptr_;
    };

    void correct_adj_size(size_t task_id) {
        if (task_id >= tasks_adj_.size()) {
            tasks_adj_.resize(task_id + 1);
        }
    }

public:
    TTaskScheduler() = default;

    template <typename Func, typename... Args>
    size_t add(Func&& func, Args&&... args) {
        std::shared_ptr<ITask> new_task = std::make_shared<Task<Func, Args...>>(std::forward<Func>(func), std::forward<Args>(args)...);
        tasks_.push_back(new_task);
        correct_adj_size(curr_task_id_);
        return curr_task_id_++;
    }   

    template <typename U>
    DeferredStorage<U> getFutureResult(size_t prev_task_id) {
        if (curr_task_id_ <= prev_task_id) {
            throw std::out_of_range("");
        }
        correct_adj_size(curr_task_id_);
        tasks_adj_[curr_task_id_].push_back(prev_task_id);
        return DeferredStorage<U>(tasks_[prev_task_id]);
    }

    template <>
    DeferredStorage<void> getFutureResult(size_t prev_task_id) = delete;

    void executeAll() {
        std::vector<bool> visited(tasks_.size(), false);;
        for (size_t i = 0; i < tasks_.size(); ++i) {
            if (!visited[i]) {
                dfs(i, visited);
            }
        }
    }

    template <typename U>
    U getResult(size_t task_id) {
        if (task_id > curr_task_id_) {
            throw std::out_of_range("");
        }
        std::vector<bool> visited(tasks_.size(), false); 
        dfs(task_id, visited);
        return  any_cast<U>(tasks_[task_id]->GetResult());;
    }   

    template <>
    void getResult(size_t) = delete;

    void dfs(size_t task_id, std::vector<bool>& visited) {
        visited[task_id] = true;
        for (size_t neighbor : tasks_adj_[task_id]) {
            if (!visited[neighbor]) {
                dfs(neighbor, visited);
            }
        }
        if (!tasks_[task_id]->IsExecuted()) {
            tasks_[task_id]->Execute();
        }
    }
};
