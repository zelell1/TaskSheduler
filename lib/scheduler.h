#pragma once

#include <vector>
#include "task.h"

class TTaskScheduler {
public:
    TTaskScheduler() = default;
   


private:
    std::vector<std::shared_ptr<ITask>> tasks_;
    
};
