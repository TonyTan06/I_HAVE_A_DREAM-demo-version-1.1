#pragma once

#include <cstddef>
#include <deque>
#include <functional>
#include <stdexcept>
#include <utility>
#include <vector>

// 表示一次状态切换，包含切换前后的状态。
template <typename TState>
struct StateChangedEvent {
    TState previousState;
    TState currentState;
};

// 通用状态机：保存当前状态，按转换规则拒绝非法切换，并把状态变化同步通知给监听者。
// AppState、LevelState 等各层状态共用这一实现，规则由各自头文件提供。
// 当前项目在主线程使用该对象，不负责线程同步。
template <typename TState>
class StateMachine {
public:
    using ListenerId = std::size_t;
    using Event = StateChangedEvent<TState>;
    using StateChangedListener = std::function<void(const Event&)>;
    // 返回 from -> to 是否允许；为空时允许所有不同状态之间的切换。
    using TransitionRule = bool (*)(TState from, TState to);

    explicit StateMachine(
        TState initialState, TransitionRule transitionRule = nullptr)
        : currentState_(initialState),
          transitionRule_(transitionRule),
          isDispatching_(false),
          nextListenerId_(1) {
    }

    TState getCurrentState() const {
        return currentState_;
    }

    // 以“已排队的最后一个状态”为起点判断，嵌套切换时也按顺序校验。
    bool canTransitionTo(TState nextState) const {
        return isAllowed(lastScheduledState(), nextState);
    }

    // 状态不变或规则不允许时返回 false，且不发送事件。
    // 监听回调中发起的切换会排队，等当前事件通知完所有监听者后再执行。
    bool transitionTo(TState nextState) {
        if (!canTransitionTo(nextState)) return false;

        pendingStates_.push_back(nextState);
        if (isDispatching_) return true;

        isDispatching_ = true;
        try {
            while (!pendingStates_.empty()) {
                const TState scheduledState = pendingStates_.front();
                pendingStates_.pop_front();
                if (scheduledState == currentState_) continue;

                const Event event{currentState_, scheduledState};
                currentState_ = scheduledState;
                notifyListeners(event);
            }
        } catch (...) {
            pendingStates_.clear();
            isDispatching_ = false;
            throw;
        }

        isDispatching_ = false;
        return true;
    }

    ListenerId addStateChangedListener(StateChangedListener listener) const {
        if (!listener) {
            throw std::invalid_argument(
                "State changed listener cannot be empty");
        }

        const ListenerId listenerId = nextListenerId_++;
        listeners_.push_back(
            ListenerRegistration{listenerId, std::move(listener)});
        return listenerId;
    }

    bool removeStateChangedListener(ListenerId listenerId) const {
        const std::size_t listenerIndex = findListenerIndex(listenerId);
        if (listenerIndex == listeners_.size()) return false;

        listeners_.erase(
            listeners_.begin() +
            static_cast<std::ptrdiff_t>(listenerIndex));
        return true;
    }

private:
    struct ListenerRegistration {
        ListenerId id;
        StateChangedListener listener;
    };

    TState currentState_;
    TransitionRule transitionRule_;
    std::deque<TState> pendingStates_;
    bool isDispatching_;
    mutable std::vector<ListenerRegistration> listeners_;
    mutable ListenerId nextListenerId_;

    TState lastScheduledState() const {
        return pendingStates_.empty() ? currentState_ : pendingStates_.back();
    }

    bool isAllowed(TState from, TState to) const {
        if (from == to) return false;
        return transitionRule_ == nullptr || transitionRule_(from, to);
    }

    void notifyListeners(const Event& event) const {
        // 只快照 ID；每次调用前重新确认监听仍存在，取消监听立即生效。
        std::vector<ListenerId> listenerIds;
        listenerIds.reserve(listeners_.size());
        for (const ListenerRegistration& registration : listeners_) {
            listenerIds.push_back(registration.id);
        }
        for (const ListenerId listenerId : listenerIds) {
            const std::size_t listenerIndex = findListenerIndex(listenerId);
            if (listenerIndex == listeners_.size()) continue;

            // 回调可能删除自身，因此在调用前复制函数对象。
            const StateChangedListener listener =
                listeners_[listenerIndex].listener;
            listener(event);
        }
    }

    std::size_t findListenerIndex(ListenerId listenerId) const {
        for (std::size_t index = 0; index < listeners_.size(); ++index) {
            if (listeners_[index].id == listenerId) return index;
        }
        return listeners_.size();
    }
};
