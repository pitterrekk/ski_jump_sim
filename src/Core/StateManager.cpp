#include "Core/StateManager.hpp"

void StateManager::apply()
{
    for (auto& c : queue_) {
        if (c.op != Op::Push && !stack_.empty()) stack_.pop_back();
        if (c.state) stack_.push_back(std::move(c.state));
    }
    queue_.clear();
}
