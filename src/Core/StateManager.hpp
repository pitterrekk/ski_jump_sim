#pragma once
#include <memory>
#include <vector>
#include "Core/State.hpp"

// Zmiany stosu czekają do apply(), żeby stan mógł bezpiecznie zdjąć sam siebie.
class StateManager {
public:
    void push(std::unique_ptr<State> s)    { queue_.push_back({Op::Push, std::move(s)}); }
    void pop()                             { queue_.push_back({Op::Pop, nullptr}); }
    void replace(std::unique_ptr<State> s) { queue_.push_back({Op::Replace, std::move(s)}); }

    void apply();
    bool empty() const { return stack_.empty(); }
    State& top() { return *stack_.back(); }

private:
    enum class Op { Push, Pop, Replace };
    struct Change { Op op; std::unique_ptr<State> state; };

    std::vector<std::unique_ptr<State>> stack_;
    std::vector<Change> queue_;
};
