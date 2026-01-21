#include "Engine.h"
#include "Input.h"
#include "Textures.h"
#include "Audio.h"
#include "Render.h"
#include "Window.h"
#include "Scene.h"
#include "Log.h"
#include "Entity.h"
#include "EntityManager.h"
#include "Player.h"
#include "Map.h"
#include "Item.h"
#include "UIManager.h"
#include "Physics.h"

Scene::Scene() : Module()
{
	name = "scene";
	moveToNewScene = false;
	sceneToLoad = SceneID::MAIN_MENU;
}

// Destructor
Scene::~Scene()
{}

// Called before render is available
bool Scene::Awake()
{
	LOG("Loading Scene");
	bool ret = true;
	
	return ret;
}

// Called before the first frame
bool Scene::Start()
{
	debugMenuTexture = Engine::GetInstance().textures->Load("Assets/Textures/DebugMenu.png");

	if (debugMenuTexture) 
	{
		Engine::GetInstance().textures->GetSize(debugMenuTexture, debugMenuW, debugMenuH);
	}

	LoadScene(currentScene);

	return true;
}

// Called each loop iteration
bool Scene::PreUpdate()
{
	if (moveToNewScene)
	{
		UnloadCurrentScene();
		LoadScene(sceneToLoad);
		moveToNewScene = false;
	}

	return true;
}

// Called each loop iteration
bool Scene::Update(float dt)
{	
	switch (currentScene)
	{
	case SceneID::INTRO_SCREEN:
		break;
	case SceneID::MAIN_MENU:
		UpdateMainMenu(dt);
		break;
	case SceneID::LEVEL1:
		UpdateLevel1(dt);
		break;
	case SceneID::LEVEL2:
		UpdateLevel2(dt);
		break;
	}

	if (isPaused && pauseMenuBackground != nullptr)
	{
		int winW, winH, texW, texH;
		Engine::GetInstance().window->GetWindowSize(winW, winH);
		Engine::GetInstance().textures->GetSize(pauseMenuBackground, texW, texH);

		int x = (winW - texW) / 2;
		int y = (winH - texH) / 2;

		int camX = -Engine::GetInstance().render->camera.x;
		int camY = -Engine::GetInstance().render->camera.y;

		Engine::GetInstance().render->DrawTexture(pauseMenuBackground, x + camX, y + camY, nullptr);
	}

	if (Engine::GetInstance().input->GetKey(SDL_SCANCODE_H) == KEY_DOWN)
	{
		showDebugMenu = !showDebugMenu;
	}

	return true;
}

// Called each loop iteration
bool Scene::PostUpdate()
{
	bool ret = true;

	/*if (Engine::GetInstance().input->GetKey(SDL_SCANCODE_ESCAPE) == KEY_DOWN)
		ret = false;*/

	if (currentScene == SceneID::LEVEL1)
	{
		PostUpdateLevel1();
	}

	if (player != nullptr && currentScene != SceneID::MAIN_MENU)
	{
		float dt = Engine::GetInstance().GetDt();
		player->Draw(dt);
	}

	if (showDebugMenu && debugMenuTexture != nullptr)
	{
		int screenW = Engine::GetInstance().render->camera.w;

		int x = (screenW / Engine::GetInstance().window->GetScale()) - debugMenuW - 10;
		int y = 10;

		Engine::GetInstance().render->DrawTexture(debugMenuTexture, x, y, NULL, 0.0f);
	}

	return ret;
}


// Called before quitting
bool Scene::CleanUp()
{
	LOG("Freeing scene");

	UnloadCurrentScene();
	Engine::GetInstance().textures->UnLoad(debugMenuTexture);

	return true;
}

// *********************************************
// Scene change functions
// *********************************************

void Scene::ChangeScene(SceneID newScene)
{
	moveToNewScene = true;
	sceneToLoad = newScene;
}

void Scene::LoadScene(SceneID newScene)
{
	currentScene = newScene;

	switch (newScene)
	{
	case SceneID::INTRO_SCREEN:
		break;
	case SceneID::MAIN_MENU:
		LoadMainMenu();
		break;
	case SceneID::LEVEL1:
		LoadLevel1();
		break;
	case SceneID::LEVEL2:
		LoadLevel2();
		break;
	default:
		break;
	}
	currentScene = newScene;
}

void Scene::UnloadCurrentScene() {

	switch (currentScene)
	{
	case SceneID::MAIN_MENU:
		UnloadMainMenu();
		break;

	case SceneID::LEVEL1:
		UnloadLevel1();
		break;

	case SceneID::LEVEL2:
		UnloadLevel2();
		break;
	}
}

// *********************************************
// MAIN MENU functions
// *********************************************

void Scene::LoadMainMenu()
{
	//LOG("Loading Main Menu");

	Engine::GetInstance().audio->PlayMusic("Assets/Audio/Music/MainMenuMusic.wav");

	Engine::GetInstance().render->camera.x = 0;
	Engine::GetInstance().render->camera.y = 0;

	mainMenuBackground = Engine::GetInstance().textures->Load("Assets/Textures/GUI/MainMenuBG.jpg");

	// Instantiate a UIButton in the Scene
	play_btnTexture = Engine::GetInstance().textures->Load("Assets/Textures/GUI/PlayButton.png");
	continue_btnTexture = Engine::GetInstance().textures->Load("Assets/Textures/GUI/ContinueButton.png");
	settings_btnTexture = Engine::GetInstance().textures->Load("Assets/Textures/GUI/SettingsButton.png");
	credits_btnTexture = Engine::GetInstance().textures->Load("Assets/Textures/GUI/CreditsButton.png");
	exit_btnTexture = Engine::GetInstance().textures->Load("Assets/Textures/GUI/ExitButton.png");

	std::shared_ptr<UIElement> playButton = Engine::GetInstance().uiManager->CreateUIElement(UIElementType::BUTTON,	1, " ", { 500, 255, 210, 70 }, this);
	std::shared_ptr<UIElement> continueButton = Engine::GetInstance().uiManager->CreateUIElement(UIElementType::BUTTON, 2, " ", { 500, 330, 210, 70 }, this);
	std::shared_ptr<UIElement> settingsButton = Engine::GetInstance().uiManager->CreateUIElement(UIElementType::BUTTON, 3, " ", { 500, 405, 210, 70 }, this);
	std::shared_ptr<UIElement> creditsButton = Engine::GetInstance().uiManager->CreateUIElement(UIElementType::BUTTON, 4, " ", { 500, 480, 210, 70 }, this);
	std::shared_ptr<UIElement> exitButton = Engine::GetInstance().uiManager->CreateUIElement(UIElementType::BUTTON, 5, " ", { 500, 580, 210, 70 }, this);

	if (HasSaveGame())
	{
		continueButton->SetState(UIElementState::NORMAL);
	}
	else
	{
		continueButton->SetState(UIElementState::DISABLED);
	}

	playButton->SetTexture(play_btnTexture);
	continueButton->SetTexture(continue_btnTexture);
	settingsButton->SetTexture(settings_btnTexture);
	creditsButton->SetTexture(credits_btnTexture);
	exitButton->SetTexture(exit_btnTexture);
}

void Scene::UpdateMainMenu(float dt) 
{
	int winW, winH;
	Engine::GetInstance().window->GetWindowSize(winW, winH);

	if (mainMenuBackground != nullptr)
	{
		Engine::GetInstance().render->DrawTextureSized(mainMenuBackground, 0, 0, winW, winH);
	}
}

void Scene::UnloadMainMenu() 
{
	//LOG("Unloading Main Menu");
	Engine::GetInstance().textures->UnLoad(mainMenuBackground);
	mainMenuBackground = nullptr;
	Engine::GetInstance().textures->UnLoad(play_btnTexture);
	play_btnTexture = nullptr;
	Engine::GetInstance().textures->UnLoad(continue_btnTexture);
	continue_btnTexture = nullptr;
	Engine::GetInstance().textures->UnLoad(settings_btnTexture);
	settings_btnTexture = nullptr;
	Engine::GetInstance().textures->UnLoad(credits_btnTexture);
	credits_btnTexture = nullptr;
	Engine::GetInstance().textures->UnLoad(exit_btnTexture);
	exit_btnTexture = nullptr;

	Engine::GetInstance().uiManager->UIElementsList.clear();
	Engine::GetInstance().uiManager->CleanUp();
}

// *********************************************
// Level 1 functions
// *********************************************

void Scene::LoadLevel1() {

	LOG("Loading Level 1");

	Engine::GetInstance().audio->PlayMusic("Assets/Audio/Music/Level1Music.wav");

	Engine::GetInstance().map->Load("Assets/Maps/", "Map.tmx");

	player = std::dynamic_pointer_cast<Player>(Engine::GetInstance().entityManager->CreateEntity(EntityType::PLAYER));

	player->Awake();
	player->Start();

	Engine::GetInstance().map->LoadEntities(player);
}

void Scene::UpdateLevel1(float dt) {

	if (Engine::GetInstance().input->GetKey(SDL_SCANCODE_ESCAPE) == KEY_DOWN)
	{
		TogglePause();
	}

	if (isPaused) return;

	if (Engine::GetInstance().input->GetKey(SDL_SCANCODE_F10) == KEY_DOWN)
	{
		player->ToggleGodMode();
	}

	if (Engine::GetInstance().input->GetKey(SDL_SCANCODE_2) == KEY_DOWN) {
		ChangeScene(SceneID::LEVEL2);
	}	

	if (Engine::GetInstance().input.get()->GetKey(SDL_SCANCODE_F9) == KEY_DOWN)
	{
		Engine::GetInstance().render->debugDraw = !Engine::GetInstance().render->debugDraw;
		Engine::GetInstance().map->pathfinding->DrawPath();
	}

	if (Engine::GetInstance().input->GetKey(SDL_SCANCODE_F11) == KEY_DOWN)
	{
		if (Engine::GetInstance().GetTargetFrameRate() == 30)
		{
			Engine::GetInstance().SetTargetFrameRate(60);
			LOG("Límite de FPS: 60");
		}
		else
		{
			Engine::GetInstance().SetTargetFrameRate(30);
			LOG("Límite de FPS: 30");
		}
	}
}

void  Scene::PostUpdateLevel1() {

	//L15 TODO 3: Call the function to load entities from the map
	if (Engine::GetInstance().input->GetKey(SDL_SCANCODE_F5) == KEY_DOWN) {
		Engine::GetInstance().map->LoadEntities(player);
	}

	//L15 TODO 4: Call the function to save entities from the map
	if (Engine::GetInstance().input->GetKey(SDL_SCANCODE_F6) == KEY_DOWN) {
		Engine::GetInstance().map->SaveEntities(player);
	}
}

void Scene::UnloadLevel1() {

	LOG("Unloading Level 1");

	Engine::GetInstance().map->CleanUp();
	Engine::GetInstance().entityManager->CleanUp();

	player = nullptr;
}

// *********************************************
// Level 2 functions
// *********************************************

void Scene::LoadLevel2() {

	LOG("Loading Level 2");

	Engine::GetInstance().map->Load("Assets/Maps/", "Map.tmx"); // Cambiar mapa luego

	// Música diferente
	// Engine::GetInstance().audio->PlayMusic("Assets/Audio/Music/otra_cancion.wav");

	player = std::dynamic_pointer_cast<Player>(Engine::GetInstance().entityManager->CreateEntity(EntityType::PLAYER));

	player->Awake();
	player->Start();

	Engine::GetInstance().map->LoadEntities(player);
}

void Scene::UpdateLevel2(float dt) {

	if (Engine::GetInstance().input->GetKey(SDL_SCANCODE_ESCAPE) == KEY_DOWN)
	{
		TogglePause();
	}

	if (Engine::GetInstance().input->GetKey(SDL_SCANCODE_1) == KEY_DOWN)
	{
		ChangeScene(SceneID::LEVEL1);
	}
}

void Scene::UnloadLevel2() {

	LOG("Unloading Level 2");

	Engine::GetInstance().map->CleanUp();
	Engine::GetInstance().entityManager->CleanUp();

	player = nullptr;
}

// *********************************************
// Pause Menu functions
// *********************************************

void Scene::TogglePause()
{
	isPaused = !isPaused;
	if (isPaused)
	{
		LOG("Game Paused");

		LoadPauseMenu();

		if (player != nullptr) {
			player->renderable = false;
		}

		Engine::GetInstance().entityManager->active = false;
		Engine::GetInstance().physics->active = false;
	}
	else
	{
		LOG("Game Resumed");

		UnloadPauseMenu();

		if (player != nullptr) {
			player->renderable = true;
		}

		Engine::GetInstance().entityManager->active = true;
		Engine::GetInstance().physics->active = true;
	}
}

void Scene::LoadPauseMenu()
{
	pauseMenuBackground = Engine::GetInstance().textures->Load("Assets/Textures/GUI/PauseMenuBase.png");

	continue_btnTexture = Engine::GetInstance().textures->Load("Assets/Textures/GUI/ContinueButton.png");
	settings_btnTexture = Engine::GetInstance().textures->Load("Assets/Textures/GUI/SettingsButton.png");
	menu_btnTexture = Engine::GetInstance().textures->Load("Assets/Textures/GUI/MainMenuButton.png");
	exit_btnTexture = Engine::GetInstance().textures->Load("Assets/Textures/GUI/ExitButton.png");

	int winW, winH;
	Engine::GetInstance().window->GetWindowSize(winW, winH);

	int bgW = 430;
	int bgH = 530;
	int bgX = (winW - bgW) / 2;
	int bgY = (winH - bgH) / 2;

	int btnW = 210;
	int btnH = 70;
	int btnX = (winW - btnW) / 2;
	int startY = bgY + btnH + 40;
	int spacing = 75;

	std::shared_ptr<UIElement> resumeButton = Engine::GetInstance().uiManager->CreateUIElement(UIElementType::BUTTON, ID_PAUSE_RESUME, " ", { btnX, startY, btnW, btnH }, this);
	std::shared_ptr<UIElement> settingsButton = Engine::GetInstance().uiManager->CreateUIElement(UIElementType::BUTTON, ID_PAUSE_SETTINGS, " ", { btnX, startY + spacing, btnW, btnH }, this);
	std::shared_ptr<UIElement> mainMenuButton = Engine::GetInstance().uiManager->CreateUIElement(UIElementType::BUTTON, ID_PAUSE_MENU, " ", { btnX, startY + spacing * 2, btnW, btnH }, this);
	std::shared_ptr<UIElement> exitButton = Engine::GetInstance().uiManager->CreateUIElement(UIElementType::BUTTON, ID_PAUSE_EXIT, " ", { btnX, startY + spacing * 3, btnW, btnH }, this);

	resumeButton->SetTexture(continue_btnTexture);
	settingsButton->SetTexture(settings_btnTexture);
	mainMenuButton->SetTexture(menu_btnTexture);
	exitButton->SetTexture(exit_btnTexture);
}

void Scene::UnloadPauseMenu()
{
	Engine::GetInstance().textures->UnLoad(pauseMenuBackground);
	Engine::GetInstance().textures->UnLoad(continue_btnTexture);
	Engine::GetInstance().textures->UnLoad(settings_btnTexture);
	Engine::GetInstance().textures->UnLoad(menu_btnTexture);
	Engine::GetInstance().textures->UnLoad(exit_btnTexture);

	pauseMenuBackground = nullptr;
	continue_btnTexture = nullptr;
	settings_btnTexture = nullptr;
	menu_btnTexture = nullptr;
	exit_btnTexture = nullptr;

	Engine::GetInstance().uiManager->UIElementsList.clear();
	Engine::GetInstance().uiManager->CleanUp();
}

void Scene::HandlePauseMenuUIEvents(UIElement* uiElement)
{
	switch (uiElement->id)
	{
	case 10:
		TogglePause();
		break;

	case 11:
		LOG("Pause: Settings clicked");
		break;

	case 12:
		TogglePause();
		UnloadCurrentScene();
		ChangeScene(SceneID::MAIN_MENU);
		break;

	case 13:
		Engine::GetInstance().QuitGame();
		break;

	default:
		break;
	}
}

// *********************************************
// Events and getters
// *********************************************

Vector2D Scene::GetPlayerPosition() {
	if (player != nullptr) {
		return player->GetPosition();
	}
	return Vector2D(0, 0);
}

bool Scene::OnUIMouseClickEvent(UIElement* uiElement)
{
	if (isPaused)
	{
		HandlePauseMenuUIEvents(uiElement);
		return true;
	}

	switch (currentScene)
	{
	case SceneID::INTRO_SCREEN:
		break;
	case SceneID::MAIN_MENU:
		HandleMainMenuUIEvents(uiElement);
		break;
	case SceneID::LEVEL1:
		break;
	case SceneID::LEVEL2:
		break;
	default:
		break;
	}

	return true;
}

void Scene::HandleMainMenuUIEvents(UIElement* uiElement)
{
	switch (uiElement->id)
	{
	case 1: // Play Button
		LOG("Main Menu: Play clicked!");
		ChangeScene(SceneID::LEVEL1);
		break;
	case 2: // Continue Button
		LOG("Main Menu: Continue clicked!");
		// Load saved game logic
		break;
	case 3: // Settings Button
		LOG("Main Menu: Settings clicked!");
		// Settings logic
		break;
	case 4: // Credits Button
		LOG("Main Menu: Credits clicked!");
		// Credits logic
		break;
	case 5: // Exit Button
		LOG("Main Menu: Exit clicked!");
		UnloadCurrentScene();
		Engine::GetInstance().QuitGame();
		break;
	default:
		break;
	}
}

bool Scene::HasSaveGame() const
{
	//Logica archivo de guardado
	
	//....

	return false;
}
