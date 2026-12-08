#include "engine/app_state.h"
#include "state_listener_helpers.h"

#include <gtest/gtest.h>

#include <stdexcept>
#include <vector>

namespace {

// 用 AppState 作为测试用的状态类型；规则为空时允许任意不同状态之间切换，
// 这里只验证状态机本身的派发逻辑。转换规则在 app_state_test 中单独验证。
using GameStateManager = StateMachine<AppState>;
using GameState = AppState;
using GameStateChangedEvent = StateChangedEvent<AppState>;

struct LoadWhenInGameListener {
    GameStateManager& stateManager;

    void operator()(const GameStateChangedEvent& event) const {
        if (event.currentState == GameState::InGame) {
            stateManager.transitionTo(GameState::Loading);
        }
    }
};

struct StateSequenceRecorder {
    const GameStateManager& stateManager;
    std::vector<GameState>& receivedEventStates;
    std::vector<GameState>& observedCurrentStates;

    void operator()(const GameStateChangedEvent& event) const {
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
    const GameStateManager& stateManager;
    const GameStateManager::ListenerId& listenerId;

    void operator()(const GameStateChangedEvent&) const {
        stateManager.removeStateChangedListener(listenerId);
    }
};

} // namespace

TEST(StateMachineTest, KeepsTheExplicitInitialState) {
    const GameStateManager stateManager(GameState::MainMenu);

    EXPECT_EQ(stateManager.getCurrentState(), GameState::MainMenu);
}

TEST(StateMachineTest, TransitionUpdatesStateAndSendsPreviousAndCurrentState) {
    GameStateManager stateManager(GameState::MainMenu);
    GameStateChangedEvent receivedEvent{
        GameState::Booting, GameState::Booting};
    int notificationCount = 0;
    stateManager.addStateChangedListener(
        StateChangeRecorder<AppState>{receivedEvent, notificationCount});

    EXPECT_TRUE(stateManager.transitionTo(GameState::InGame));
    EXPECT_EQ(stateManager.getCurrentState(), GameState::InGame);
    EXPECT_EQ(notificationCount, 1);
    EXPECT_EQ(receivedEvent.previousState, GameState::MainMenu);
    EXPECT_EQ(receivedEvent.currentState, GameState::InGame);
}

TEST(StateMachineTest, SameStateDoesNotSendADuplicateEvent) {
    GameStateManager stateManager(GameState::InGame);
    int notificationCount = 0;
    stateManager.addStateChangedListener(
        StateChangeCounter{notificationCount});

    EXPECT_FALSE(stateManager.transitionTo(GameState::InGame));
    EXPECT_EQ(notificationCount, 0);
}

TEST(StateMachineTest, NotifiesEveryRegisteredListener) {
    GameStateManager stateManager(GameState::Loading);
    int firstListenerCount = 0;
    int secondListenerCount = 0;
    stateManager.addStateChangedListener(
        StateChangeCounter{firstListenerCount});
    stateManager.addStateChangedListener(
        StateChangeCounter{secondListenerCount});

    stateManager.transitionTo(GameState::InGame);

    EXPECT_EQ(firstListenerCount, 1);
    EXPECT_EQ(secondListenerCount, 1);
}

TEST(StateMachineTest, RemovedListenerDoesNotReceiveLaterEvents) {
    GameStateManager stateManager(GameState::InGame);
    int notificationCount = 0;
    const GameStateManager::ListenerId listenerId =
        stateManager.addStateChangedListener(
            StateChangeCounter{notificationCount});

    EXPECT_TRUE(stateManager.removeStateChangedListener(listenerId));
    EXPECT_FALSE(stateManager.removeStateChangedListener(listenerId));
    stateManager.transitionTo(GameState::Loading);

    EXPECT_EQ(notificationCount, 0);
}

TEST(StateMachineTest, QueuesNestedTransitionsUntilCurrentEventFinishes) {
    GameStateManager stateManager(GameState::MainMenu);
    std::vector<GameState> receivedEventStates;
    std::vector<GameState> observedCurrentStates;
    stateManager.addStateChangedListener(
        LoadWhenInGameListener{stateManager});
    stateManager.addStateChangedListener(StateSequenceRecorder{
        stateManager, receivedEventStates, observedCurrentStates});

    EXPECT_TRUE(stateManager.transitionTo(GameState::InGame));

    ASSERT_EQ(receivedEventStates.size(), 2U);
    EXPECT_EQ(receivedEventStates[0], GameState::InGame);
    EXPECT_EQ(receivedEventStates[1], GameState::Loading);
    EXPECT_EQ(observedCurrentStates, receivedEventStates);
    EXPECT_EQ(stateManager.getCurrentState(), GameState::Loading);
}

TEST(StateMachineTest, RemovalDuringAnEventSkipsTheRemovedListener) {
    GameStateManager stateManager(GameState::InGame);
    GameStateManager::ListenerId removedListenerId = 0;
    int removedListenerCount = 0;
    stateManager.addStateChangedListener(
        RemoveListenerOnStateChange{stateManager, removedListenerId});
    removedListenerId = stateManager.addStateChangedListener(
        StateChangeCounter{removedListenerCount});

    stateManager.transitionTo(GameState::Loading);

    EXPECT_EQ(removedListenerCount, 0);
}

TEST(StateMachineTest, RejectsAnEmptyListener) {
    GameStateManager stateManager(GameState::InGame);

    EXPECT_THROW(
        stateManager.addStateChangedListener(
            GameStateManager::StateChangedListener{}),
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
