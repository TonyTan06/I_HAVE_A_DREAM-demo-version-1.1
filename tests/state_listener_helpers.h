#pragma once

#include "engine/state_machine.h"

// 测试中复用的具名状态监听 helper，避免各测试重复定义匿名回调。
struct StateChangeCounter {
    int& notificationCount;

    template <typename TState>
    void operator()(const StateChangedEvent<TState>&) const {
        ++notificationCount;
    }
};

template <typename TState>
struct StateChangeRecorder {
    StateChangedEvent<TState>& receivedEvent;
    int& notificationCount;

    void operator()(const StateChangedEvent<TState>& event) const {
        receivedEvent = event;
        ++notificationCount;
    }
};
