#include "engine/game_engine.h"

#include "engine/game_config.h"
#include "engine/page_pause_sync.h"
#include "engine/scene.h"
#include "raylib.h"

#include <cstdlib>
#include <utility>

GameEngine::GameEngine(std::unique_ptr<Scene> initialScene)
    : currentScene_(std::move(initialScene)),
      appState_(AppState::Booting),
      pendingConfirm_(ConfirmRequest::None),
      uiText_(localization_),
      windowInitialized_(false),
      running_(false) {
    // 暂停菜单是否打开决定 PauseReason::PauseMenu，二者不会不同步。
    pages_.addPageChangedListener(PauseFollowsPages{pause_, pages_});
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
    loadSettings();
    applyWindowSettings();
    loadLanguageResources();
    mainMenu_.loadAssets();
    appState_.transitionTo(AppState::MainMenu);
    openMainMenu();

    running_ = true;
    while (running_ && !WindowShouldClose()) {
        const float deltaTime = GetFrameTime();
        const bool inGame = appState_.getCurrentState() == AppState::InGame;

        if (inGame && shouldOpenDefeatPage(appState_.getCurrentState(),
                                           currentScene_->isDefeated(),
                                           pages_)) {
            // 死亡页面优先：替换掉其他页面（包括暂停菜单和它上面的确认页）。
            openDefeatPage();
        }

        if (inGame && pages_.isEmpty() &&
            (IsKeyPressed(KEY_ESCAPE) || !IsWindowFocused())) {
            // Esc 或窗口失焦都直接弹出暂停菜单，回到窗口后由玩家选择继续。
            openPauseMenu();
        } else if (!pages_.isEmpty()) {
            updateCurrentPage(deltaTime);
        } else if (shouldUpdateScene(appState_.getCurrentState(),
                                     pause_.isPaused(), pages_.current())) {
            currentScene_->update(deltaTime);
        }

        if (!running_) break;

        BeginDrawing();
        if (appState_.getCurrentState() == AppState::InGame) {
            currentScene_->draw(uiText_);
        } else {
            ClearBackground(BLACK);
        }
        drawPages();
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

UIPage GameEngine::getCurrentPage() const {
    return pages_.current();
}

const UIPageStack& GameEngine::getPageStack() const {
    return pages_;
}

const Localization& GameEngine::getLocalization() const {
    return localization_;
}

bool GameEngine::shouldUpdateScene(
    AppState appState, bool isPaused, UIPage currentPage) {
    return appState == AppState::InGame && !isPaused &&
        currentPage == UIPage::None;
}

bool GameEngine::shouldOpenDefeatPage(
    AppState appState, bool sceneDefeated, const UIPageStack& pages) {
    return appState == AppState::InGame && sceneDefeated &&
        !pages.contains(UIPage::Defeat);
}

void GameEngine::openMainMenu() {
    mainMenu_.open();
    pages_.open(UIPage::MainMenu);
}

void GameEngine::openPauseMenu() {
    pauseMenu_.open();
    pages_.open(UIPage::PauseMenu);
}

void GameEngine::openSettings() {
    if (!pages_.push(UIPage::Settings)) return;
    settingsMenu_.open();
}

void GameEngine::openDefeatPage() {
    pendingConfirm_ = ConfirmRequest::None;
    defeatMenu_.open();
    pages_.open(UIPage::Defeat);
}

void GameEngine::requestConfirm(ConfirmRequest request) {
    if (request == ConfirmRequest::None) return;
    if (!pages_.push(UIPage::Confirm)) return; // 只能叠在暂停菜单或死亡页面上

    pendingConfirm_ = request;
    switch (request) {
        case ConfirmRequest::None:
            return;
        case ConfirmRequest::ReturnToMainMenu:
            confirmMenu_.open(
                "confirm.main_menu_title", "confirm.main_menu_message");
            return;
        case ConfirmRequest::SaveAndExit:
            confirmMenu_.open(
                "confirm.save_and_quit_title",
                "confirm.save_and_quit_message");
            return;
    }
}

void GameEngine::updateCurrentPage(float deltaTime) {
    switch (pages_.current()) {
        case UIPage::None:
            return;
        case UIPage::MainMenu:
            handleMainMenuAction(mainMenu_.updateFromDevices(deltaTime));
            return;
        case UIPage::PauseMenu:
            handlePauseMenuAction(pauseMenu_.updateFromDevices(deltaTime));
            return;
        case UIPage::Settings:
            handleSettingsMenuAction(
                settingsMenu_.updateFromDevices(deltaTime));
            return;
        case UIPage::Results:
            // 预留：结算页面等胜利条件确定后再做。
            return;
        case UIPage::Defeat:
            handleDefeatMenuAction(defeatMenu_.updateFromDevices(deltaTime));
            return;
        case UIPage::Confirm:
            handleConfirmMenuAction(
                confirmMenu_.updateFromDevices(deltaTime));
            return;
    }
}

void GameEngine::drawPages() const {
    for (const UIPage page : pages_.getPages()) {
        switch (page) {
            case UIPage::None:
            case UIPage::Results:
                break;
            case UIPage::MainMenu:
                mainMenu_.draw(uiText_);
                break;
            case UIPage::PauseMenu:
                pauseMenu_.draw(uiText_);
                break;
            case UIPage::Settings:
                settingsMenu_.draw(
                    uiText_, IsWindowFullscreen(), getCurrentLanguageName());
                break;
            case UIPage::Defeat:
                defeatMenu_.draw(uiText_);
                break;
            case UIPage::Confirm:
                confirmMenu_.draw(uiText_);
                break;
        }
    }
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
        case MainMenuAction::OpenSettings:
            openSettings();
            return;
        case MainMenuAction::Quit:
            running_ = false;
            return;
    }
}

void GameEngine::startScene() {
    pages_.closeAll();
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

void GameEngine::loadSettings() {
    GameSettings defaults;
    defaults.language = GameConfig::DEFAULT_LANGUAGE;
    defaults.fullscreen = false;
    settings_ = SettingsStore::load(
        SettingsStore::getDefaultSettingsPath(), defaults);
}

void GameEngine::applyWindowSettings() {
    if (settings_.fullscreen != IsWindowFullscreen()) {
        ToggleFullscreen();
    }
}

void GameEngine::saveSettings() const {
    if (!SettingsStore::save(
            SettingsStore::getDefaultSettingsPath(), settings_)) {
        TraceLog(LOG_WARNING, "Could not save settings.json");
    }
}

void GameEngine::toggleFullscreen() {
    ToggleFullscreen();
    settings_.fullscreen = IsWindowFullscreen();
    saveSettings();
}

void GameEngine::loadLanguageResources() {
    languageDirectory_ = Localization::findLanguageDirectory();
    languages_ = Localization::listLanguages(languageDirectory_);

    if (!localization_.loadLanguage(languageDirectory_, settings_.language) &&
        !localization_.loadLanguage(
            languageDirectory_, Localization::FALLBACK_LANGUAGE)) {
        // 没有任何语言文件时，界面会直接显示 key。
        TraceLog(LOG_WARNING, "No language file found in %s",
                 languageDirectory_.string().c_str());
    }

    if (!uiText_.loadFont(
            Localization::collectCodepointsFromDirectory(languageDirectory_))) {
        TraceLog(LOG_WARNING,
                 "UI font could not be loaded; non-ASCII text will not render");
    }
}

void GameEngine::switchToNextLanguage() {
    const std::string nextCode = Localization::nextLanguageCode(
        languages_, localization_.getLanguageCode());
    if (nextCode == localization_.getLanguageCode() ||
        !localization_.loadLanguage(languageDirectory_, nextCode)) {
        return;
    }

    settings_.language = nextCode;
    saveSettings();
}

std::string GameEngine::getCurrentLanguageName() const {
    for (const LanguageInfo& language : languages_) {
        if (language.code == localization_.getLanguageCode()) {
            return language.name;
        }
    }
    return localization_.text("language.name");
}

void GameEngine::handlePauseMenuAction(PauseMenuAction action) {
    switch (action) {
        case PauseMenuAction::None:
            return;
        case PauseMenuAction::Resume:
            pages_.closeAll(); // 页面栈清空后自动解除 PauseReason::PauseMenu
            return;
        case PauseMenuAction::OpenSettings:
            openSettings();
            return;
        case PauseMenuAction::Save: {
            const SceneSaveResult result = currentScene_->save();
            pauseMenu_.showSaveResult(result == SceneSaveResult::Success);
            return;
        }
        case PauseMenuAction::SaveAndExit:
            requestConfirm(ConfirmRequest::SaveAndExit);
            return;
        case PauseMenuAction::ReturnToMainMenu:
            requestConfirm(ConfirmRequest::ReturnToMainMenu);
            return;
    }
}

void GameEngine::handleSettingsMenuAction(SettingsMenuAction action) {
    switch (action) {
        case SettingsMenuAction::None:
            return;
        case SettingsMenuAction::ToggleFullscreen:
            toggleFullscreen();
            return;
        case SettingsMenuAction::NextLanguage:
            switchToNextLanguage();
            return;
        case SettingsMenuAction::Back:
            // 回到打开设置之前的页面（主菜单或暂停菜单）。
            pages_.back();
            return;
    }
}

void GameEngine::returnToMainMenu() {
    // 玩家已在确认页选"是"。目前不存档；场景保持原样，再次进入训练会接着上次的进度。
    // 以后让场景放弃本关进度（重置关卡）也在这里接入。
    if (!appState_.transitionTo(AppState::MainMenu)) return;
    openMainMenu(); // 替换整个页面栈，暂停菜单关闭后自动解除暂停
}

void GameEngine::handleDefeatMenuAction(DefeatMenuAction action) {
    switch (action) {
        case DefeatMenuAction::None:
            return;
        case DefeatMenuAction::Continue:
            if (currentScene_->restartLevel()) {
                pages_.closeAll();
            }
            return;
        case DefeatMenuAction::SaveAndExit:
            requestConfirm(ConfirmRequest::SaveAndExit);
            return;
    }
}

void GameEngine::handleConfirmMenuAction(ConfirmMenuAction action) {
    switch (action) {
        case ConfirmMenuAction::None:
            return;
        case ConfirmMenuAction::No:
            pendingConfirm_ = ConfirmRequest::None;
            pages_.back(); // 回到暂停菜单或死亡页面
            return;
        case ConfirmMenuAction::Yes: {
            const ConfirmRequest request = pendingConfirm_;
            pendingConfirm_ = ConfirmRequest::None;
            runConfirmedRequest(request);
            return;
        }
    }
}

void GameEngine::runConfirmedRequest(ConfirmRequest request) {
    switch (request) {
        case ConfirmRequest::None:
            pages_.back();
            return;
        case ConfirmRequest::ReturnToMainMenu:
            returnToMainMenu(); // 打开主菜单时整个页面栈（含确认页）被替换
            return;
        case ConfirmRequest::SaveAndExit:
            if (!saveAndExit()) {
                showSaveFailedOnCurrentPage();
            }
            return;
    }
}

void GameEngine::showSaveFailedOnCurrentPage() {
    if (pages_.current() == UIPage::Confirm) {
        pages_.back();
    }
    if (pages_.current() == UIPage::PauseMenu) {
        pauseMenu_.showSaveResult(false);
    } else if (pages_.current() == UIPage::Defeat) {
        defeatMenu_.showSaveFailed();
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

    // 背景纹理和字体属于窗口的 GL 上下文，必须先释放。
    mainMenu_.unloadAssets();
    uiText_.unloadFont();
    CloseWindow();
    windowInitialized_ = false;
}
