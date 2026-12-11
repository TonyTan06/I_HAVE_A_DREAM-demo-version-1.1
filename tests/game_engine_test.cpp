#include "engine/game_engine.h"
#include "engine/scene.h"
#include "state_listener_helpers.h"

#include <gtest/gtest.h>

#include <memory>

namespace {

class StubScene final : public Scene {
public:
    bool load() override {
        return true;
    }

    void update(float deltaTime) override {
        (void)deltaTime;
    }

    void draw(const UiText&) const override {
    }
};

} // namespace

TEST(GameEngineTest, OwnsInjectedSceneBeforeRun) {
    GameEngine engine(std::make_unique<StubScene>());

    EXPECT_TRUE(engine.hasScene());
    EXPECT_FALSE(engine.isRunning());
    EXPECT_EQ(engine.getAppState(), AppState::Booting);
    EXPECT_FALSE(engine.isPaused());
    EXPECT_EQ(engine.getCurrentPage(), UIPage::None);
}

TEST(GameEngineTest, AcceptsMissingSceneWithoutOpeningWindow) {
    GameEngine engine(nullptr);
    AppStateChangedEvent receivedEvent{
        AppState::Booting, AppState::Booting};
    int notificationCount = 0;
    const AppStateMachine::ListenerId listenerId =
        engine.getAppStateMachine().addStateChangedListener(
            StateChangeRecorder<AppState>{receivedEvent, notificationCount});

    EXPECT_FALSE(engine.hasScene());
    EXPECT_NE(engine.run(), 0);
    EXPECT_EQ(engine.getAppState(), AppState::Exiting);
    EXPECT_EQ(notificationCount, 1);
    EXPECT_EQ(receivedEvent.previousState, AppState::Booting);
    EXPECT_EQ(receivedEvent.currentState, AppState::Exiting);
    EXPECT_TRUE(
        engine.getAppStateMachine().removeStateChangedListener(listenerId));
}

TEST(GameEngineTest, UpdatesSceneOnlyWhileInGameNotPausedAndNoPageOpen) {
    EXPECT_TRUE(GameEngine::shouldUpdateScene(
        AppState::InGame, false, UIPage::None));
    EXPECT_FALSE(GameEngine::shouldUpdateScene(
        AppState::InGame, true, UIPage::None));
    EXPECT_FALSE(GameEngine::shouldUpdateScene(
        AppState::Loading, false, UIPage::None));
    EXPECT_FALSE(GameEngine::shouldUpdateScene(
        AppState::Booting, false, UIPage::None));
    EXPECT_FALSE(GameEngine::shouldUpdateScene(
        AppState::Exiting, false, UIPage::None));
    // 死亡页面不请求暂停，但打开期间场景同样停止推进。
    EXPECT_FALSE(GameEngine::shouldUpdateScene(
        AppState::InGame, false, UIPage::Defeat));
    EXPECT_FALSE(GameEngine::shouldUpdateScene(
        AppState::InGame, false, UIPage::Results));
}

TEST(GameEngineTest, SceneIsNotDefeatedAndCannotRestartByDefault) {
    StubScene scene;
    EXPECT_FALSE(scene.isDefeated());
    EXPECT_FALSE(scene.restartLevel());
}
