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

	currentScene = SceneID::INTRO_SCREEN;

	sceneToLoad = SceneID::INTRO_SCREEN;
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
	if (debugMenuTexture) 
	{
		Engine::GetInstance().textures->GetSize(debugMenuTexture, debugMenuW, debugMenuH);
	}

	LoadScene(currentScene);

	uiFont = TTF_OpenFont("Assets/Fonts/SpaceMono-Bold.ttf", 24);
	if (uiFont == nullptr) 
	{
		LOG("Error loading font: %s", SDL_GetError());
	}

	return true;
}

// Called each loop iteration
bool Scene::PreUpdate()
{
	if (moveToNewScene)
	{
		UnloadCurrentScene();
		LoadScene(sceneToLoad);
		currentScene = sceneToLoad;
		moveToNewScene = false;
	}

	return true;
}

// Called each loop iteration
bool Scene::Update(float dt)
{	
	float gameDt = isPaused ? 0.0f : dt;

	if ((currentScene == SceneID::LEVEL1 || currentScene == SceneID::LEVEL2) && !isPaused)
	{
		levelTimer += dt;
	}

	switch (currentScene)
	{
	case SceneID::INTRO_SCREEN:
		UpdateIntro(dt);
		break;
	case SceneID::MAIN_MENU:
		UpdateMainMenu(dt);
		break;
	case SceneID::CREDITS:
		UpdateCredits(dt);
		break;
	case SceneID::LEVEL1:
		UpdateLevel1(gameDt);
		break;
	case SceneID::LEVEL2:
		UpdateLevel2(gameDt);
		break;
	case SceneID::DEATH_SCREEN:
		UpdateDeathScreen(dt);
		break;
	case SceneID::VICTORY_SCREEN:
		UpdateVictoryScreen(dt);
		break;
	}

	if (currentScene != SceneID::MAIN_MENU && settingsSource == SettingsSource::NONE)
	{
		if (Engine::GetInstance().input->GetKey(SDL_SCANCODE_ESCAPE) == KEY_DOWN)
		{
			TogglePause();

			Engine::GetInstance().entityManager->SetEnemiesRendering(!isPaused);
		}
	}

	if (settingsSource != SettingsSource::NONE)
	{
		if (!settingsBackground) settingsBackground = Engine::GetInstance().textures->Load("Assets/Textures/GUI/SettingsMenuBase.png");

		if (settingsBackground)
		{
			int w, h, winW, winH;
			Engine::GetInstance().textures->GetSize(settingsBackground, w, h);
			Engine::GetInstance().window->GetWindowSize(winW, winH);

			Engine::GetInstance().render->DrawTexture(settingsBackground, (winW / 2) - (w / 2), (winH / 2) - (h / 2), nullptr, 0.0f);
		}

		if (sliderMusic)
		{
			int vol = std::static_pointer_cast<UISlider>(sliderMusic)->GetValue();
			Engine::GetInstance().audio->SetMusicVolume(vol);
		}
		if (sliderFx)
		{
			int vol = std::static_pointer_cast<UISlider>(sliderFx)->GetValue();
			Engine::GetInstance().audio->SetFxVolume(vol);
		}
	}
	if (isPaused && !showSettings)
	{
		if (!pauseMenuBackground)
			pauseMenuBackground = Engine::GetInstance().textures->Load("Assets/Textures/GUI/PauseMenuBase.png"); 

		if (pauseMenuBackground)
		{
			int w, h, winW, winH;
			Engine::GetInstance().textures->GetSize(pauseMenuBackground, w, h);
			Engine::GetInstance().window->GetWindowSize(winW, winH);
			Engine::GetInstance().render->DrawTexture(pauseMenuBackground, (winW / 2) - (w / 2), (winH / 2) - (h / 2), nullptr, 0.0f);
		}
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
	}

	if (showDebugMenu && debugMenuTexture != nullptr)
	{
		int screenW = Engine::GetInstance().render->camera.w;

		int x = (screenW / Engine::GetInstance().window->GetScale()) - debugMenuW - 10;
		int y = 10;

		Engine::GetInstance().render->DrawTexture(debugMenuTexture, x, y, NULL, 0.0f);
	}

	if (currentScene == SceneID::LEVEL1 || currentScene == SceneID::LEVEL2)
	{
		float seconds = levelTimer / 1000.0f;

		char timeText[32];

		sprintf_s(timeText, 32, "TIME: %.2f", seconds);

		int winW, winH;
		Engine::GetInstance().window->GetWindowSize(winW, winH);
		int marginX = 180;
		int marginY = 20;
		int posX = winW - marginX;

		SDL_Color color = { 255, 255, 255, 255 };

		Engine::GetInstance().render->DrawText(uiFont, timeText, posX, marginY, 0, 0, color);
	}

	Engine::GetInstance().entityManager->Draw(Engine::GetInstance().GetDt());

	if (player != nullptr)
	{
		player->DrawHUD();
	}

	return ret;
}


// Called before quitting
bool Scene::CleanUp()
{
	LOG("Freeing scene");

	UnloadCurrentScene();
	Engine::GetInstance().textures->UnLoad(debugMenuTexture);

	if (mainMenuBackground) Engine::GetInstance().textures->UnLoad(mainMenuBackground);
	if (pauseMenuBackground) Engine::GetInstance().textures->UnLoad(pauseMenuBackground);
	if (settingsBackground) Engine::GetInstance().textures->UnLoad(settingsBackground);

	if (uiFont != nullptr) {
		TTF_CloseFont(uiFont);
		uiFont = nullptr;
	}

	return true;
}

// *********************************************
// Scene change functions
// *********************************************

void Scene::ChangeScene(SceneID newScene)
{
	if (newScene == SceneID::DEATH_SCREEN)
	{
		if (currentScene == SceneID::LEVEL1 || currentScene == SceneID::LEVEL2)
		{
			lastLevelPlayed = currentScene;
		}
	}

	moveToNewScene = true;
	sceneToLoad = newScene;
}

void Scene::LoadScene(SceneID newScene)
{
	if (newScene == SceneID::LEVEL1 || newScene == SceneID::LEVEL2) 
	{
		levelTimer = 0.0f;
	}

	switch (newScene)
	{
	case SceneID::INTRO_SCREEN:
		LoadIntro();
		break;
	case SceneID::MAIN_MENU:
		LoadMainMenu();
		break;
	case SceneID::CREDITS:
		LoadCredits();
		break;
	case SceneID::LEVEL1:
		LoadLevel1();
		break;
	case SceneID::LEVEL2:
		LoadLevel2();
		break;
	case SceneID::DEATH_SCREEN:
		LoadDeathScreen();
		break;
	case SceneID::VICTORY_SCREEN:
		LoadVictoryScreen();
		break;
	default:
		break;
	}
}

void Scene::UnloadCurrentScene() 
{
	if (settingsSource != SettingsSource::NONE) UnloadSettingsUI();

	switch (currentScene)
	{
	case SceneID::INTRO_SCREEN:
		UnloadIntro();
		break;
	case SceneID::MAIN_MENU:
		UnloadMainMenu();
		break;
	case SceneID::CREDITS:
		UnloadCredits();
		break;
	case SceneID::LEVEL1:
		UnloadLevel1();
		break;
	case SceneID::LEVEL2:
		UnloadLevel2();
		break;
	case SceneID::DEATH_SCREEN:
		UnloadDeathScreen();
		break;
	case SceneID::VICTORY_SCREEN:
		UnloadVictoryScreen();
		break;
	}
}

// *********************************************
// UI Loaders / Unloaders
// *********************************************

void Scene::LoadMainMenuUI()
{
	if (!play_btnTexture) play_btnTexture = Engine::GetInstance().textures->Load("Assets/Textures/GUI/PlayButton.png");
	if (!continue_btnTexture) continue_btnTexture = Engine::GetInstance().textures->Load("Assets/Textures/GUI/ContinueButton.png");
	if (!settings_btnTexture) settings_btnTexture = Engine::GetInstance().textures->Load("Assets/Textures/GUI/SettingsButton.png");
	if (!credits_btnTexture) credits_btnTexture = Engine::GetInstance().textures->Load("Assets/Textures/GUI/CreditsButton.png");
	if (!exit_btnTexture) exit_btnTexture = Engine::GetInstance().textures->Load("Assets/Textures/GUI/ExitButton.png");

	int w, h;
	Engine::GetInstance().window->GetWindowSize(w, h);
	int centerX = w / 2 - 105;

	auto btnPlay = Engine::GetInstance().uiManager->CreateUIElement(UIElementType::BUTTON, ID_PLAY, " ", { centerX, 255, 210, 70 }, this);
	btnPlay->SetTexture(play_btnTexture);

	auto btnCont = Engine::GetInstance().uiManager->CreateUIElement(UIElementType::BUTTON, ID_CONTINUE, " ", { centerX, 330, 210, 70 }, this);
	btnCont->SetTexture(continue_btnTexture);

	auto btnSet = Engine::GetInstance().uiManager->CreateUIElement(UIElementType::BUTTON, ID_SETTINGS_MAIN, " ", { centerX, 405, 210, 70 }, this);
	btnSet->SetTexture(settings_btnTexture);

	auto btnCred = Engine::GetInstance().uiManager->CreateUIElement(UIElementType::BUTTON, ID_CREDITS, " ", { centerX, 480, 210, 70 }, this);
	btnCred->SetTexture(credits_btnTexture);

	auto btnExit = Engine::GetInstance().uiManager->CreateUIElement(UIElementType::BUTTON, ID_EXIT, " ", { centerX, 580, 210, 70 }, this);
	btnExit->SetTexture(exit_btnTexture);

	if (HasSaveGame())
	{
		btnCont->SetState(UIElementState::NORMAL);
	}
	else
	{
		btnCont->SetState(UIElementState::DISABLED);
	}
}

void Scene::UnloadMainMenuUI()
{	
	for (auto& ui : Engine::GetInstance().uiManager->UIElementsList) {
		ui->pendingToDelete = true;
	}

	if (play_btnTexture) { Engine::GetInstance().textures->UnLoad(play_btnTexture); play_btnTexture = nullptr; }
	if (continue_btnTexture) { Engine::GetInstance().textures->UnLoad(continue_btnTexture); continue_btnTexture = nullptr; }
	if (settings_btnTexture) { Engine::GetInstance().textures->UnLoad(settings_btnTexture); settings_btnTexture = nullptr; }
	if (credits_btnTexture) { Engine::GetInstance().textures->UnLoad(credits_btnTexture); credits_btnTexture = nullptr; }
	if (exit_btnTexture) { Engine::GetInstance().textures->UnLoad(exit_btnTexture); exit_btnTexture = nullptr; }
}

void Scene::LoadPauseMenuUI()
{
	if (!continue_btnTexture) continue_btnTexture = Engine::GetInstance().textures->Load("Assets/Textures/GUI/ContinueButton.png");
	if (!settings_btnTexture) settings_btnTexture = Engine::GetInstance().textures->Load("Assets/Textures/GUI/SettingsButton.png");
	if (!menu_btnTexture) menu_btnTexture = Engine::GetInstance().textures->Load("Assets/Textures/GUI/MainMenuButton.png");
	if (!exit_btnTexture) exit_btnTexture = Engine::GetInstance().textures->Load("Assets/Textures/GUI/ExitButton.png");

	int w, h;
	Engine::GetInstance().window->GetWindowSize(w, h);
	int centerX = w / 2 - 100;
	int centerY = h / 2 - 150;

	// Botones menú pausa
	auto btnRes = Engine::GetInstance().uiManager->CreateUIElement(UIElementType::BUTTON, ID_PAUSE_RESUME, " ", { centerX, centerY, 200, 50 }, this);
	btnRes->SetTexture(continue_btnTexture);

	auto btnSet = Engine::GetInstance().uiManager->CreateUIElement(UIElementType::BUTTON, ID_PAUSE_SETTINGS, " ", { centerX, centerY + 75, 200, 50 }, this);
	btnSet->SetTexture(settings_btnTexture);

	auto btnMenu = Engine::GetInstance().uiManager->CreateUIElement(UIElementType::BUTTON, ID_PAUSE_MENU, " ", { centerX, centerY + 150, 200, 50 }, this);
	btnMenu->SetTexture(menu_btnTexture);

	auto btnExit = Engine::GetInstance().uiManager->CreateUIElement(UIElementType::BUTTON, ID_PAUSE_EXIT, " ", { centerX, centerY + 225, 200, 50 }, this);
	btnExit->SetTexture(exit_btnTexture);
}

void Scene::UnloadPauseMenuUI()
{
	for (auto& ui : Engine::GetInstance().uiManager->UIElementsList) {
		ui->pendingToDelete = true;
	}

	if (continue_btnTexture) { Engine::GetInstance().textures->UnLoad(continue_btnTexture); continue_btnTexture = nullptr; }
	if (settings_btnTexture) { Engine::GetInstance().textures->UnLoad(settings_btnTexture); settings_btnTexture = nullptr; }
	if (menu_btnTexture) { Engine::GetInstance().textures->UnLoad(menu_btnTexture); menu_btnTexture = nullptr; }
	if (exit_btnTexture) { Engine::GetInstance().textures->UnLoad(exit_btnTexture); exit_btnTexture = nullptr; }
}

void Scene::LoadSettingsUI()
{
	if (!texCloseBtn) texCloseBtn = Engine::GetInstance().textures->Load("Assets/Textures/GUI/SettingsExitButton.png");
	if (!texMusicSliderKnob) texMusicSliderKnob = Engine::GetInstance().textures->Load("Assets/Textures/GUI/MusicSliderButton.png");
	if (!texFXSliderKnob) texFXSliderKnob = Engine::GetInstance().textures->Load("Assets/Textures/GUI/FXSliderButton.png");
	if (!texToggle) texToggle = Engine::GetInstance().textures->Load("Assets/Textures/GUI/FSButton.png");

	int winW, winH;
	Engine::GetInstance().window->GetWindowSize(winW, winH);
	int bgW = 430, bgH = 430;
	if (settingsBackground) Engine::GetInstance().textures->GetSize(settingsBackground, bgW, bgH);

	int x = (winW / 2) - (bgW / 2);
	int y = (winH / 2) - (bgH / 2);

	int cw = 56, ch = 60;
	if (texCloseBtn) {
		Engine::GetInstance().textures->GetSize(texCloseBtn, cw, ch);
		ch /= 4;
	}
	btnSettingsClose = Engine::GetInstance().uiManager->CreateUIElement(UIElementType::BUTTON, ID_SETTINGS_CLOSE, " ", { x + bgW - (cw/2) - 15, y - (ch / 2) + 15, cw, ch}, this);
	btnSettingsClose->SetTexture(texCloseBtn);

	sliderMusic = Engine::GetInstance().uiManager->CreateUIElement(UIElementType::SLIDER, ID_SETTINGS_MUSIC, " ", { x + 75, y + 100, 250, 30 }, this);
	sliderMusic->SetTexture(texMusicSliderKnob);
	int currentMusicVol = Engine::GetInstance().audio->GetMusicVolume();
	std::static_pointer_cast<UISlider>(sliderMusic)->SetValue(currentMusicVol);

	sliderFx = Engine::GetInstance().uiManager->CreateUIElement(UIElementType::SLIDER, ID_SETTINGS_FX, " ", { x + 75, y + 223, 250, 30 }, this);
	sliderFx->SetTexture(texFXSliderKnob);
	int currentFxVol = Engine::GetInstance().audio->GetFxVolume();
	std::static_pointer_cast<UISlider>(sliderFx)->SetValue(currentFxVol);

	int tw = 60, th = 30;
	if (texToggle) 
	{
		Engine::GetInstance().textures->GetSize(texToggle, tw, th);
		tw /= 2;
	}
	toggleFullscreen = Engine::GetInstance().uiManager->CreateUIElement(UIElementType::TOGGLE, ID_SETTINGS_FULLSCREEN, " ", { x + 265, y + 307, tw, th }, this);
	toggleFullscreen->SetTexture(texToggle);
	bool isFull = Engine::GetInstance().window->IsFullscreen();
	std::static_pointer_cast<UIToggle>(toggleFullscreen)->SetValue(isFull);
}

void Scene::UnloadSettingsUI()
{
	for (auto& ui : Engine::GetInstance().uiManager->UIElementsList) {
		ui->pendingToDelete = true;
	}

	btnSettingsClose = nullptr;
	sliderMusic = nullptr;
	sliderFx = nullptr;
	toggleFullscreen = nullptr;
}

// *********************************************
// Scenes Logic
// *********************************************

// --- INTRO ---

void Scene::LoadIntro()
{
	LOG("Loading Intro Scene");

	introTexture = Engine::GetInstance().textures->Load("Assets/Textures/GUI/IntroBG.jpg");

	introCurrentTime = 0.0f;
}

void Scene::UnloadIntro()
{
	LOG("Unloading Intro Scene");

	Engine::GetInstance().textures->UnLoad(introTexture);
	introTexture = nullptr;
}

void Scene::UpdateIntro(float dt)
{
	float dtSeconds = dt / 1000.0f;

	introCurrentTime += dtSeconds;

	int w, h;
	Engine::GetInstance().window->GetWindowSize(w, h);


	if (introTexture != nullptr)
	{
		Engine::GetInstance().render->DrawTextureSized(introTexture, 0, 0, w, h);
	}

	if (introCurrentTime >= introWaitTime)
	{
		float timeInFade = introCurrentTime - introWaitTime;
		float fadeRatio = timeInFade / introFadeTime;

		float alphaRatio = (fadeRatio > 1.0f) ? 1.0f : fadeRatio;

		Uint8 alpha = (Uint8)(alphaRatio * 255.0f);
		SDL_Rect screenRect = { 0, 0, w, h };
		Engine::GetInstance().render->DrawRectangle(screenRect, 0, 0, 0, alpha, true, false);

		if (fadeRatio >= 1.0f)
		{
			ChangeScene(SceneID::MAIN_MENU);
		}
	}
}

// --- PAUSE ---

void Scene::TogglePause()
{
	isPaused = !isPaused;

	if (isPaused)
	{
		LOG("Game Paused");

		LoadPauseMenuUI();

		if (player != nullptr) {
			player->renderable = false;
		}

		Engine::GetInstance().entityManager->active = false;
		Engine::GetInstance().physics->active = false;
	}
	else
	{
		LOG("Game Resumed");

		UnloadPauseMenuUI();

		if (settingsSource != SettingsSource::NONE)
		{
			UnloadSettingsUI();
			settingsSource = SettingsSource::NONE;
		}

		if (player != nullptr) {
			player->renderable = true;
		}

		Engine::GetInstance().entityManager->active = true;
		Engine::GetInstance().physics->active = true;
	}
}

// --- MAIN MENU ---

void Scene::LoadMainMenu()
{
	//LOG("Loading Main Menu");

	Engine::GetInstance().audio->PlayMusic("Assets/Audio/Music/MainMenuMusic.wav");

	mainMenuBackground = Engine::GetInstance().textures->Load("Assets/Textures/GUI/MainMenuBG.jpg");

	LoadMainMenuUI();
}

void Scene::UnloadMainMenu()
{
	//LOG("Unloading Main Menu");
	Engine::GetInstance().textures->UnLoad(mainMenuBackground);
	mainMenuBackground = nullptr;
	UnloadMainMenuUI();
}

void Scene::UpdateMainMenu(float dt) 
{
	if (mainMenuBackground)
	{
		int w, h;
		Engine::GetInstance().window->GetWindowSize(w, h);
		Engine::GetInstance().render->DrawTextureSized(mainMenuBackground, 0, 0, w, h);
	}
}

// --- CREDITS ---

void Scene::LoadCredits()
{
	LOG("Loading Credits");

	if (!creditsBackground) creditsBackground = Engine::GetInstance().textures->Load("Assets/Textures/GUI/CreditsBG.jpg");
	if (!menu_btnTexture) menu_btnTexture = Engine::GetInstance().textures->Load("Assets/Textures/GUI/MainMenuButton.png");

	int w, h;
	Engine::GetInstance().window->GetWindowSize(w, h);

	int buttonW = 200;
	int buttonH = 50;
	int margin = 50;

	SDL_Rect backButtonRect = { w - buttonW - margin, h - buttonH - margin, buttonW, buttonH };
	auto btnBack =  Engine::GetInstance().uiManager->CreateUIElement(UIElementType::BUTTON, ID_CREDITS_BACK, " ", backButtonRect, this);
	btnBack->SetTexture(menu_btnTexture);
}

void Scene::UnloadCredits()
{
	//LOG("Unloading Credits");
	Engine::GetInstance().textures->UnLoad(creditsBackground);
	creditsBackground = nullptr;

	for (auto& element : Engine::GetInstance().uiManager->UIElementsList)
	{
		element->pendingToDelete = true;
	}

	if (menu_btnTexture) { Engine::GetInstance().textures->UnLoad(menu_btnTexture); menu_btnTexture = nullptr; }
}

void Scene::UpdateCredits(float dt)
{
	int windowW, windowH;
	Engine::GetInstance().window->GetWindowSize(windowW, windowH);

	if (creditsBackground != nullptr)
	{
		Engine::GetInstance().render->DrawTextureSized(creditsBackground, 0, 0, windowW, windowH);
	}
}


// --- LEVEL 1 ---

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

	if (isPaused) return;

	if (Engine::GetInstance().input->GetKey(SDL_SCANCODE_F10) == KEY_DOWN)
	{
		player->ToggleGodMode();
	}

	if (Engine::GetInstance().input->GetKey(SDL_SCANCODE_F2) == KEY_DOWN) {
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

// --- LEVEL 2 ---

void Scene::LoadLevel2() {

	LOG("Loading Level 2");

	Engine::GetInstance().audio->PlayMusic("Assets/Audio/Music/Level2Music.wav");

	Engine::GetInstance().map->Load("Assets/Maps/", "Map2.tmx"); // Cambiar mapa luego

	// Música diferente
	// Engine::GetInstance().audio->PlayMusic("Assets/Audio/Music/otra_cancion.wav");

	player = std::dynamic_pointer_cast<Player>(Engine::GetInstance().entityManager->CreateEntity(EntityType::PLAYER));

	player->Awake();
	player->Start();

	Engine::GetInstance().map->LoadEntities(player);
}

void Scene::UpdateLevel2(float dt) 
{
	if (isPaused) return;

	if (Engine::GetInstance().input->GetKey(SDL_SCANCODE_F10) == KEY_DOWN)
	{
		player->ToggleGodMode();
	}

	if (Engine::GetInstance().input->GetKey(SDL_SCANCODE_F1) == KEY_DOWN)
	{
		ChangeScene(SceneID::LEVEL1);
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

	if (Engine::GetInstance().input->GetKey(SDL_SCANCODE_V) == KEY_DOWN)
	{
		ChangeScene(SceneID::VICTORY_SCREEN);
	}
}

void Scene::UnloadLevel2() {

	LOG("Unloading Level 2");

	Engine::GetInstance().map->CleanUp();
	Engine::GetInstance().entityManager->CleanUp();

	player = nullptr;
}

// --- DEATH SCREEN ---

void Scene::LoadDeathScreen()
{
	//LOG("Loading Death Screen");
	Engine::GetInstance().audio->PlayMusic("Assets/Audio/Music/DeathScreenMusic.wav");

	if (!deathScreenTexture) deathScreenTexture = Engine::GetInstance().textures->Load("Assets/Textures/GUI/DeathScreen.jpg");

	if (!continue_btnTexture) continue_btnTexture = Engine::GetInstance().textures->Load("Assets/Textures/GUI/ContinueButton.png");
	if (!menu_btnTexture) menu_btnTexture = Engine::GetInstance().textures->Load("Assets/Textures/GUI/MainMenuButton.png");

	int w, h;
	Engine::GetInstance().window->GetWindowSize(w, h);

	int buttonW = 200;
	int buttonH = 50;
	int margin = 75;

	auto btnCont = Engine::GetInstance().uiManager->CreateUIElement(UIElementType::BUTTON, ID_DEATH_RESTART, " ", {(w/2) - margin - buttonW, h/2, buttonW, buttonH}, this);
	btnCont->SetTexture(continue_btnTexture);

	auto btnMenu = Engine::GetInstance().uiManager->CreateUIElement(UIElementType::BUTTON, ID_DEATH_MENU, " ", {(w/2) + margin, h/2, buttonW, buttonH}, this);
	btnMenu->SetTexture(menu_btnTexture);
}

void Scene::UnloadDeathScreen()
{
	//LOG("Unloading Death Screen");
	Engine::GetInstance().textures->UnLoad(deathScreenTexture);
	deathScreenTexture = nullptr;
	for (auto& element : Engine::GetInstance().uiManager->UIElementsList)
	{
		element->pendingToDelete = true;
	}
	if (continue_btnTexture) { Engine::GetInstance().textures->UnLoad(continue_btnTexture); continue_btnTexture = nullptr; }
	if (menu_btnTexture) { Engine::GetInstance().textures->UnLoad(menu_btnTexture); menu_btnTexture = nullptr; }
}

void Scene::UpdateDeathScreen(float dt)
{
	int windowW, windowH;
	Engine::GetInstance().window->GetWindowSize(windowW, windowH);
	if (deathScreenTexture != nullptr)
	{
		Engine::GetInstance().render->DrawTextureSized(deathScreenTexture, 0, 0, windowW, windowH);
	}
}

// --- VICTORY SCREEN ---

void Scene::LoadVictoryScreen()
{
	//LOG("Loading Victory Screen");
	Engine::GetInstance().audio->PlayMusic("Assets/Audio/Music/VictoryScreenMusic.wav");

	if (!victoryScreenTexture) victoryScreenTexture = Engine::GetInstance().textures->Load("Assets/Textures/GUI/VictoryScreen.jpg");

	if (!menu_btnTexture) menu_btnTexture = Engine::GetInstance().textures->Load("Assets/Textures/GUI/MainMenuButton.png");
	if (!exit_btnTexture) exit_btnTexture = Engine::GetInstance().textures->Load("Assets/Textures/GUI/ExitButton.png");


	int w, h;
	Engine::GetInstance().window->GetWindowSize(w, h);

	int buttonW = 200;
	int buttonH = 50;
	int margin = 75;

	auto btnMenu = Engine::GetInstance().uiManager->CreateUIElement(UIElementType::BUTTON, ID_VICTORY_MENU, " ", { (w / 2) - margin - buttonW, h / 2, buttonW, buttonH }, this);
	btnMenu->SetTexture(menu_btnTexture);

	auto btnExit = Engine::GetInstance().uiManager->CreateUIElement(UIElementType::BUTTON, ID_VICTORY_EXIT, " ", { (w / 2) + margin, h / 2, buttonW, buttonH }, this);
	btnExit->SetTexture(exit_btnTexture);
}

void Scene::UnloadVictoryScreen()
{
	//LOG("Unloading Victory Screen");
	Engine::GetInstance().textures->UnLoad(victoryScreenTexture);
	victoryScreenTexture = nullptr;
	for (auto& element : Engine::GetInstance().uiManager->UIElementsList)
	{
		element->pendingToDelete = true;
	}
	if (menu_btnTexture) { Engine::GetInstance().textures->UnLoad(menu_btnTexture); menu_btnTexture = nullptr; }
	if (exit_btnTexture) { Engine::GetInstance().textures->UnLoad(exit_btnTexture); exit_btnTexture = nullptr; }
}

void Scene::UpdateVictoryScreen(float dt)
{
	int windowW, windowH;
	Engine::GetInstance().window->GetWindowSize(windowW, windowH);
	if (victoryScreenTexture != nullptr)
	{
		Engine::GetInstance().render->DrawTextureSized(deathScreenTexture, 0, 0, windowW, windowH);
	}
}


// *********************************************
// UI Event Handlers
// *********************************************

bool Scene::OnUIMouseClickEvent(UIElement* uiElement)
{
	if (settingsSource != SettingsSource::NONE)
	{
		HandleSettingsUIEvents(uiElement);
	}
	else if (isPaused)
	{
		HandlePauseMenuUIEvents(uiElement);
	}
	else if (currentScene == SceneID::MAIN_MENU)
	{
		HandleMainMenuUIEvents(uiElement);
	}
	else if (currentScene == SceneID::CREDITS)
	{
		HandleCreditsUIEvents(uiElement);
	}
	else if (currentScene == SceneID::DEATH_SCREEN)
	{
		HandleDeathScreenUIEvents(uiElement);
	}
	else if (currentScene == SceneID::VICTORY_SCREEN)
	{
		HandleVictoryScreenUIEvents(uiElement);
	}
	
	return true;
}

void Scene::HandleMainMenuUIEvents(UIElement* uiElement)
{
	switch (uiElement->id)
	{
	case ID_PLAY:
		//LOG("Main Menu: Play clicked!");
		ChangeScene(SceneID::LEVEL1);
		break;
	case ID_CONTINUE:
		//LOG("Main Menu: Continue clicked!");
		// Load saved game logic
		break;
	case ID_SETTINGS_MAIN: // Settings Button
		//LOG("Main Menu: Settings clicked!");
		UnloadMainMenuUI();
		settingsSource = SettingsSource::MAIN_MENU;
		LoadSettingsUI();
		break;
	case ID_CREDITS: // Credits Button
		//LOG("Main Menu: Credits clicked!");
		ChangeScene(SceneID::CREDITS);
		break;
	case ID_EXIT: // Exit Button
		//LOG("Main Menu: Exit clicked!");
		//UnloadCurrentScene();
		Engine::GetInstance().QuitGame();
		break;
	default:
		break;
	}
}

void Scene::HandleCreditsUIEvents(UIElement* uiElement)
{
	switch (uiElement->id)
	{
	case ID_CREDITS_BACK:
		//LOG("Credits: Back to Main Menu clicked!");
		UnloadCredits();
		ChangeScene(SceneID::MAIN_MENU);
		break;
	default:
		break;
	}
}

void Scene::HandlePauseMenuUIEvents(UIElement* uiElement)
{
	switch (uiElement->id)
	{
	case ID_PAUSE_RESUME:
		TogglePause();
		Engine::GetInstance().entityManager->SetEnemiesRendering(true);
		break;

	case ID_PAUSE_SETTINGS:
		//LOG("Pause: Settings clicked");
		showSettings = true;
		UnloadPauseMenuUI();
		settingsSource = SettingsSource::PAUSE_MENU;
		LoadSettingsUI();
		break;

	case ID_PAUSE_MENU:
		TogglePause();
		UnloadCurrentScene();
		ChangeScene(SceneID::MAIN_MENU);
		break;

	case ID_PAUSE_EXIT:
		Engine::GetInstance().QuitGame();
		break;

	default:
		break;
	}
}

void Scene::HandleSettingsUIEvents(UIElement* uiElement)
{
	switch (uiElement->id)
	{
	case ID_SETTINGS_CLOSE:
		showSettings = false;
		UnloadSettingsUI();

		if (settingsSource == SettingsSource::MAIN_MENU)
		{
			LoadMainMenuUI();
		}
		else if (settingsSource == SettingsSource::PAUSE_MENU)
		{
			LoadPauseMenuUI();
		}

		settingsSource = SettingsSource::NONE;
		break;

	case ID_SETTINGS_FULLSCREEN:
		bool isFull = static_cast<UIToggle*>(uiElement)->GetValue();
		Engine::GetInstance().window->SetFullscreen(isFull);
		break;
	}
}

void Scene::HandleDeathScreenUIEvents(UIElement* uiElement)
{
	switch (uiElement->id)
	{
	case ID_DEATH_RESTART:
		UnloadDeathScreen();
		ChangeScene(lastLevelPlayed);
		break;
	case ID_DEATH_MENU:
		UnloadDeathScreen();
		ChangeScene(SceneID::MAIN_MENU);
		break;
	default:
		break;
	}
}

void Scene::HandleVictoryScreenUIEvents(UIElement* uiElement)
{
	switch (uiElement->id)
	{
	case ID_VICTORY_MENU:
		UnloadDeathScreen();
		ChangeScene(SceneID::MAIN_MENU);
		break;
	case ID_VICTORY_EXIT:
		UnloadDeathScreen();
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

bool Scene::HasSaveGame() const
{
	//Logica archivo de guardado
	
	//....

	return false;
}
