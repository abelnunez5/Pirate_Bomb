#pragma once

#include "Module.h"
#include "Player.h"
#include "UIButton.h"
#include "UISlider.h"
#include "UIToggle.h"
#include <fstream>
#include <list>
#include <memory>

struct SDL_Texture;

// IDs UI
#define ID_PLAY 1
#define ID_CONTINUE 2
#define ID_SETTINGS_MAIN 3
#define ID_CREDITS 4
#define ID_EXIT 5

#define ID_CREDITS_BACK 6 

#define ID_PAUSE_RESUME 10
#define ID_PAUSE_SETTINGS 11
#define ID_PAUSE_MENU 12
#define ID_PAUSE_EXIT 13

#define ID_DEATH_RESTART 15
#define ID_DEATH_MENU 16

#define ID_VICTORY_MENU 17
#define ID_VICTORY_EXIT 18

// IDs Settings
#define ID_SETTINGS_CLOSE 20
#define ID_SETTINGS_MUSIC 21
#define ID_SETTINGS_FX 22
#define ID_SETTINGS_FULLSCREEN 23

enum class SceneID
{
	INTRO_SCREEN,
	MAIN_MENU,
	CREDITS,
	LEVEL1,
	LEVEL2,
	DEATH_SCREEN,
	VICTORY_SCREEN
};

enum class SettingsSource
{
	NONE,
	MAIN_MENU,
	PAUSE_MENU
};

class Scene : public Module
{
public:

	Scene();

	// Destructor
	virtual ~Scene();

	// Called before render is available
	bool Awake();

	// Called before the first frame
	bool Start();

	// Called before all Updates
	bool PreUpdate() override;

	// Called each loop iteration
	bool Update(float dt);

	// Called before all Updates
	bool PostUpdate();

	// Called before quitting
	bool CleanUp();

	Vector2D GetPlayerPosition();

	bool OnUIMouseClickEvent(UIElement* uiElement);

	void ChangeScene(SceneID newScene);
	void UnloadCurrentScene();
	void LoadScene(SceneID newScene);

	SceneID GetCurrentScene() const { return currentScene; }

private:

	void LoadMainMenuUI();
	void UnloadMainMenuUI();

	void LoadPauseMenuUI();
	void UnloadPauseMenuUI();

	void LoadSettingsUI();
	void UnloadSettingsUI();

	void HandleMainMenuUIEvents(UIElement* uiElement);
	void HandleCreditsUIEvents(UIElement* uiElement);
	void HandleSettingsUIEvents(UIElement* uiElement);
	void HandlePauseMenuUIEvents(UIElement* uiElement);
	void HandleDeathScreenUIEvents(UIElement* uiElement);
	void HandleVictoryScreenUIEvents(UIElement* uiElement);

	void LoadIntro();
	void UnloadIntro();
	void UpdateIntro(float dt);

	void LoadMainMenu();
	void UnloadMainMenu();
	void UpdateMainMenu(float dt);

	void LoadCredits();
	void UnloadCredits();
	void UpdateCredits(float dt);	

	void LoadLevel1();
	void UnloadLevel1();
	void UpdateLevel1(float dt);
	void PostUpdateLevel1();

	void LoadLevel2();
	void UnloadLevel2();
	void UpdateLevel2(float dt);

	void LoadDeathScreen();
	void UnloadDeathScreen();
	void UpdateDeathScreen(float dt);

	void LoadVictoryScreen();
	void UnloadVictoryScreen();
	void UpdateVictoryScreen(float dt);

	bool HasSaveGame() const;

	void TogglePause();

private:

	SDL_Texture* introTexture = nullptr;

	float introCurrentTime = 0.0f;
	const float introWaitTime = 2.0f;
	const float introFadeTime = 1.5f;

	//L03: TODO 3b: Declare a Player attribute
	std::shared_ptr<Player> player;

	bool moveToNewScene = false;
	SceneID sceneToLoad;
	SceneID currentScene = SceneID::INTRO_SCREEN;

	bool isPaused = false;
	SettingsSource settingsSource = SettingsSource::NONE;

	float levelTimer = 0.0f;
	TTF_Font* uiFont = nullptr;

	std::string FormatTime(float timeInMs);

	bool showDebugMenu = false;
	SDL_Texture* debugMenuTexture = nullptr;
	int debugMenuW = 0;
	int debugMenuH = 0;

	SDL_Texture* mainMenuBackground = nullptr;
	SDL_Texture* play_btnTexture = nullptr;
	SDL_Texture* continue_btnTexture = nullptr;
	SDL_Texture* settings_btnTexture = nullptr;
	SDL_Texture* credits_btnTexture = nullptr;
	SDL_Texture* exit_btnTexture = nullptr;

	SDL_Texture* creditsBackground = nullptr;

	SDL_Texture* pauseMenuBackground = nullptr;
	SDL_Texture* settingsBackground = nullptr;
	SDL_Texture* menu_btnTexture = nullptr;	

	bool showSettings = false;

	SDL_Texture* texCloseBtn = nullptr;
	SDL_Texture* texMusicSliderKnob = nullptr;
	SDL_Texture* texFXSliderKnob = nullptr;
	SDL_Texture* texToggle = nullptr;

	std::shared_ptr<UIElement> btnSettingsClose;
	std::shared_ptr<UIElement> sliderMusic;
	std::shared_ptr<UIElement> sliderFx;
	std::shared_ptr<UIElement> toggleFullscreen;

	SDL_Texture* deathScreenTexture = nullptr;
	SceneID lastLevelPlayed = SceneID::LEVEL1;

	SDL_Texture* victoryScreenTexture = nullptr;
};