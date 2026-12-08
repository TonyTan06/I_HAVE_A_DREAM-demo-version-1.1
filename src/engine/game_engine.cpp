#include "engine/game_engine.h"

#include "engine/game_config.h"
#include "engine/scene.h"
#include "raylib.h"

#include <cstdlib>
#include <utility>

GameEngine::GameEngine(std::unique_ptr<Scene> initialScene)
    : currentScene_(std::move(initialScene)),
      appState_(AppState::Booting),
      defeatMenuOpen_(false),
      windowInitialized_(false),
      running_(false) {
}

GameEngine::~GameEngine() {
    // 场景可能持有显存资源，必须先于 raylib 窗口销毁。
    currentScene_.reset();
    shutdown();
}

int GameEngine::run() {
    if (currentScene_ == nullptr) {
        appState_.transitionTo(AppState::Exiting);
        return EXIT_FAILURE;
    }
    if (!initializeWindow()) {
        appState_.transitionTo(AppState::Exiting);
        return EXIT_FAILURE;
    }

    // 启动后先进入主页面，玩家选择"训练"后才加载场景。
    mainMenu_.loadAssets();
    mainMenu_.open();
    appState_.transitionTo(AppState::MainMenu);

    running_ = true;
    while (running_ && !WindowShouldClose()) {
        const float deltaTime = GetFrameTime();
        if (appState_.getCurrentState() == AppState::MainMenu) {
            // 主页面不响应暂停：Esc 只在选项页里用于返回。
            handleMainMenuAction(mainMenu_.updateFromDevices(deltaTime));
            if (!running_) break;

            BeginDrawing();
            mainMenu_.draw(IsWindowFullscreen());
            EndDrawing();
            continue;
        }

        if (!defeatMenuOpen_ && currentScene_->isDefeated()) {
            defeatMenu_.open();
            defeatMenuOpen_ = true;
        }

        if (defeatMenuOpen_) {
            // 死亡页面优先：此时不打开暂停菜单，也不推进场景。
            handleDefeatMenuAction(defeatMenu_.updateFromDevices(deltaTime));
        } else if (!pause_.isPaused() &&
            (IsKeyPressed(KEY_ESCAPE) || !IsWindowFocused())) {
            // Esc 或窗口失焦都直接弹出暂停菜单，回到窗口后由玩家选择继续。
            openPauseMenu();
        } else if (shouldUpdateScene(appState_.getCurrentState(),
                                     pause_.isPaused())) {
            currentScene_->update(deltaTime);
        } else if (pause_.isPausedBy(PauseReason::PauseMenu)) {
            handlePauseMenuAction(pauseMenu_.updateFromDevices(deltaTime));
        }

        if (!running_) break;

        BeginDrawing();
        currentScene_->draw();
        if (defeatMenuOpen_) {
            defeatMenu_.draw();
        } else if (pause_.isPausedBy(PauseReason::PauseMenu)) {
            pauseMenu_.draw(IsWindowFullscreen());
        }
        EndDrawing();
    }
    running_ = false;
    appState_.transitionTo(AppState::Exiting);

    // 保证纹理等场景资源在 CloseWindow 前释放。
    currentScene_.reset();
    shutdown();
    return EXIT_SUCCESS;
}

bool GameEngine::hasScene() const {
    return currentScene_ != nullptr;
}

bool GameEngine::isRunning() const {
    return running_;
}

AppState GameEngine::getAppState() const {
    return appState_.getCurrentState();
}

bool GameEngine::isPaused() const {
    return pause_.isPaused();
}

const AppStateMachine& GameEngine::getAppStateMachine() const {
    return appState_;
}

bool GameEngine::shouldUpdateScene(AppState appState, bool isPaused) {
    return appState == AppState::InGame && !isPaused;
}

void GameEngine::openPauseMenu() {
    pauseMenu_.open();
    pause_.request(PauseReason::PauseMenu);
}

void GameEngine::handleMainMenuAction(MainMenuAction action) {
    switch (action) {
        case MainMenuAction::None:
        case MainMenuAction::SelectLevel:
            // 选择关卡暂时没有后续内容，主页面自己显示提示。
            return;
        case MainMenuAction::StartTraining:
            startScene();
            return;
        case MainMenuAction::ToggleFullscreen:
            ToggleFullscreen();
            return;
        case MainMenuAction::Quit:
            running_ = false;
            return;
    }
}

void GameEngine::startScene() {
    appState_.transitionTo(AppState::Loading);
    if (!currentScene_->load()) {
        TraceLog(
            LOG_WARNING,
            "The current scene could not load all of its assets");
    }
    appState_.transitionTo(AppState::InGame);
}

bool GameEngine::initializeWindow() {
    InitWindow(
        GameConfig::WINDOW_WIDTH,
        GameConfig::WINDOW_HEIGHT,
        GameConfig::WINDOW_TITLE);
    windowInitialized_ = IsWindowReady();
    if (!windowInitialized_) {
        return false;
    }

    SetTargetFPS(GameConfig::TARGET_FPS);
    // raylib 默认将 Esc 作为退出键；关闭该默认行为后由暂停菜单接管。
    SetExitKey(KEY_NULL);
    return true;
}

void GameEngine::handlePauseMenuAction(PauseMenuAction action) {
    switch (action) {
        case PauseMenuAction::None:
            return;
        case PauseMenuAction::Resume:
            pause_.release(PauseReason::PauseMenu);
            return;
        case PauseMenuAction::Save: {
            const SceneSaveResult result = currentScene_->save();
            pauseMenu_.showSaveResult(result == SceneSaveResult::Success);
            return;
        }
        case PauseMenuAction::SaveAndExit:
            if (!saveAndExit()) {
                pauseMenu_.showSaveResult(false);
            }
            return;
        case PauseMenuAction::ToggleFullscreen:
            ToggleFullscreen();
            return;
    }
}

void GameEngine::handleDefeatMenuAction(DefeatMenuAction action) {
    switch (action) {
        case DefeatMenuAction::None:
            return;
        case DefeatMenuAction::Continue:
            if (currentScene_->restartLevel()) {
                defeatMenuOpen_ = false;
            }
            return;
        case DefeatMenuAction::SaveAndExit:
            if (!saveAndExit()) {
                defeatMenu_.showSaveFailed();
            }
            return;
    }
}

bool GameEngine::saveAndExit() {
    if (currentScene_->save() != SceneSaveResult::Success) return false;

    running_ = false;
    return true;
}

void GameEngine::shutdown() {
    running_ = false;
    if (!windowInitialized_) return;

    // 背景纹理属于窗口的 GL 上下文，必须先释放。
    mainMenu_.unloadAssets();
    CloseWindow();
    windowInitialized_ = false;
}
