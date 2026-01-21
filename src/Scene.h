#pragma once

#include "Module.h"
#include "Player.h"
#include "UIButton.h"
#include <fstream>

struct SDL_Texture;

enum class SceneID
{
	INTRO_SCREEN,
	MAIN_MENU,
	LEVEL1,
	LEVEL2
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

private:

	// L17 TODO 3: Define specific function for main menu scene: Load, Unload, Handle UI events
	void LoadMainMenu();
	void UnloadMainMenu();
	void UpdateMainMenu(float dt);

	void HandleMainMenuUIEvents(UIElement* uiElement);
	void HandlePauseMenuUIEvents(UIElement* uiElement);

	// L17 TODO 4: Define specific functions for level1 scene: Load, Unload, Update, PostUpdate
	void LoadLevel1();
	void UnloadLevel1();
	void UpdateLevel1(float dt);
	void PostUpdateLevel1();

	// L17 TODO 5: Define specific functions for level2 scene: Load, Unload, Update
	void LoadLevel2();
	void UnloadLevel2();
	void UpdateLevel2(float dt);

	bool HasSaveGame() const;

private:

	//L03: TODO 3b: Declare a Player attribute
	std::shared_ptr<Player> player;

	bool moveToNewScene = false;
	SceneID sceneToLoad;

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

	SceneID currentScene = SceneID::MAIN_MENU;

	bool isPaused = false;

	SDL_Texture* pauseMenuBackground = nullptr;
	SDL_Texture* menu_btnTexture = nullptr;

	void TogglePause();
	void LoadPauseMenu();
	void UnloadPauseMenu();

	const int ID_PAUSE_RESUME = 10;
	const int ID_PAUSE_SETTINGS = 11;
	const int ID_PAUSE_MENU = 12;
	const int ID_PAUSE_EXIT = 13;

};