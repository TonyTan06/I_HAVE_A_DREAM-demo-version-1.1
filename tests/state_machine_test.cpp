#include "engine/app_state.h"
#include "state_listener_helpers.h"

#include <gtest/gtest.h>

#include <stdexcept>
#include <vector>

namespace {

// 用 AppState 作为测试用的状态类型；规则为空时允许任意不同状态之间切换，
// 这里只验证状态机本身的派发逻辑。转换规则在 app_state_test 中单独验证。
using TestStateMachine = StateMachine<AppState>;
using TestStateChangedEvent = StateChangedEvent<AppState>;

struct LoadWhenInGameListener {
    TestStateMachine& stateManager;

    void operator()(const TestStateChangedEvent& event) const {
        if (event.currentState == AppState::InGame) {
            stateManager.transitionTo(AppState::Loading);
        }
    }
};

struct StateSequenceRecorder {
    const TestStateMachine& stateManager;
    std::vector<AppState>& receivedEventStates;
    std::vector<AppState>& observedCurrentStates;

    void operator()(const TestStateChangedEvent& event) const {
        receivedEventStates.push_back(event.currentState);
        observedCurrentStates.push_back(stateManager.getCurrentState());
    }
};

// Loading 生效后立即请求进入 InGame，并记录嵌套切换是否被接受。
struct EnterInGameAfterLoadingListener {
    AppStateMachine& stateMachine;
    bool& nestedResult;

    void operator()(const AppStateChangedEvent& event) const {
        if (event.currentState == AppState::Loading) {
            nestedResult = stateMachine.transitionTo(AppState::InGame);
        }
    }
};

struct RemoveListenerOnStateChange {
    const TestStateMachine& stateManager;
    const TestStateMachine::ListenerId& listenerId;

    void operator()(const TestStateChangedEvent&) const {
        stateManager.removeStateChangedListener(listenerId);
    }
};

} // namespace

TEST(StateMachineTest, KeepsTheExplicitInitialState) {
    const TestStateMachine stateManager(AppState::MainMenu);

    EXPECT_EQ(stateManager.getCurrentState(), AppState::MainMenu);
}

TEST(StateMachineTest, TransitionUpdatesStateAndSendsPreviousAndCurrentState) {
    TestStateMachine stateManager(AppState::MainMenu);
    TestStateChangedEvent receivedEvent{
        AppState::Booting, AppState::Booting};
    int notificationCount = 0;
    stateManager.addStateChangedListener(
        StateChangeRecorder<AppState>{receivedEvent, notificationCount});

    EXPECT_TRUE(stateManager.transitionTo(AppState::InGame));
    EXPECT_EQ(stateManager.getCurrentState(), AppState::InGame);
    EXPECT_EQ(notificationCount, 1);
    EXPECT_EQ(receivedEvent.previousState, AppState::MainMenu);
    EXPECT_EQ(receivedEvent.currentState, AppState::InGame);
}

TEST(StateMachineTest, SameStateDoesNotSendADuplicateEvent) {
    TestStateMachine stateManager(AppState::InGame);
    int notificationCount = 0;
    stateManager.addStateChangedListener(
        StateChangeCounter{notificationCount});

    EXPECT_FALSE(stateManager.transitionTo(AppState::InGame));
    EXPECT_EQ(notificationCount, 0);
}

TEST(StateMachineTest, NotifiesEveryRegisteredListener) {
    TestStateMachine stateManager(AppState::Loading);
    int firstListenerCount = 0;
    int secondListenerCount = 0;
    stateManager.addStateChangedListener(
        StateChangeCounter{firstListenerCount});
    stateManager.addStateChangedListener(
        StateChangeCounter{secondListenerCount});

    stateManager.transitionTo(AppState::InGame);

    EXPECT_EQ(firstListenerCount, 1);
    EXPECT_EQ(secondListenerCount, 1);
}

TEST(StateMachineTest, RemovedListenerDoesNotReceiveLaterEvents) {
    TestStateMachine stateManager(AppState::InGame);
    int notificationCount = 0;
    const TestStateMachine::ListenerId listenerId =
        stateManager.addStateChangedListener(
            StateChangeCounter{notificationCount});

    EXPECT_TRUE(stateManager.removeStateChangedListener(listenerId));
    EXPECT_FALSE(stateManager.removeStateChangedListener(listenerId));
    stateManager.transitionTo(AppState::Loading);

    EXPECT_EQ(notificationCount, 0);
}

TEST(StateMachineTest, QueuesNestedTransitionsUntilCurrentEventFinishes) {
    TestStateMachine stateManager(AppState::MainMenu);
    std::vector<AppState> receivedEventStates;
    std::vector<AppState> observedCurrentStates;
    stateManager.addStateChangedListener(
        LoadWhenInGameListener{stateManager});
    stateManager.addStateChangedListener(StateSequenceRecorder{
        stateManager, receivedEventStates, observedCurrentStates});

    EXPECT_TRUE(stateManager.transitionTo(AppState::InGame));

    ASSERT_EQ(receivedEventStates.size(), 2U);
    EXPECT_EQ(receivedEventStates[0], AppState::InGame);
    EXPECT_EQ(receivedEventStates[1], AppState::Loading);
    EXPECT_EQ(observedCurrentStates, receivedEventStates);
    EXPECT_EQ(stateManager.getCurrentState(), AppState::Loading);
}

TEST(StateMachineTest, RemovalDuringAnEventSkipsTheRemovedListener) {
    TestStateMachine stateManager(AppState::InGame);
    TestStateMachine::ListenerId removedListenerId = 0;
    int removedListenerCount = 0;
    stateManager.addStateChangedListener(
        RemoveListenerOnStateChange{stateManager, removedListenerId});
    removedListenerId = stateManager.addStateChangedListener(
        StateChangeCounter{removedListenerCount});

    stateManager.transitionTo(AppState::Loading);

    EXPECT_EQ(removedListenerCount, 0);
}

TEST(StateMachineTest, RejectsAnEmptyListener) {
    TestStateMachine stateManager(AppState::InGame);

    EXPECT_THROW(
        stateManager.addStateChangedListener(
            TestStateMachine::StateChangedListener{}),
        std::invalid_argument);
}

TEST(StateMachineTest, RejectedTransitionKeepsStateAndSendsNoEvent) {
    AppStateMachine stateMachine(AppState::Booting);
    int notificationCount = 0;
    stateMachine.addStateChangedListener(
        StateChangeCounter{notificationCount});

    EXPECT_FALSE(stateMachine.canTransitionTo(AppState::InGame));
    EXPECT_FALSE(stateMachine.transitionTo(AppState::InGame));
    EXPECT_EQ(stateMachine.getCurrentState(), AppState::Booting);
    EXPECT_EQ(notificationCount, 0);
}

TEST(StateMachineTest, NestedTransitionIsCheckedAgainstTheQueuedState) {
    AppStateMachine stateMachine(AppState::Booting);
    bool nestedResult = false;
    stateMachine.addStateChangedListener(
        EnterInGameAfterLoadingListener{stateMachine, nestedResult});

    EXPECT_TRUE(stateMachine.transitionTo(AppState::Loading));
    EXPECT_TRUE(nestedResult);
    EXPECT_EQ(stateMachine.getCurrentState(), AppState::InGame);
}
