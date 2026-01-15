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

	LoadScene(currentScene);
	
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

	if (Engine::GetInstance().input->GetKey(SDL_SCANCODE_ESCAPE) == KEY_DOWN)
		ret = false;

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
	// 
	//Engine::GetInstance().audio->PlayMusic("Assets/Audio/Music/MUSICADELMENU.wav");

	Engine::GetInstance().render->camera.x = 0;
	Engine::GetInstance().render->camera.y = 0;

	// Instantiate a UIButton in the Scene
	SDL_Rect btPos = { 500, 300, 200, 50 };
	std::dynamic_pointer_cast<UIButton>(Engine::GetInstance().uiManager->CreateUIElement(UIElementType::BUTTON, 1, "MyButton", btPos, this));
}

void Scene::UpdateMainMenu(float dt) {}

void Scene::UnloadMainMenu() 
{
	//LOG("Unloading Main Menu");
	Engine::GetInstance().uiManager->CleanUp();
}

// *********************************************
// Level 1 functions
// *********************************************

void Scene::LoadLevel1() {

	LOG("Loading Level 1");

	Engine::GetInstance().audio->PlayMusic("Assets/Audio/Music/level-iv-339695.wav");

	Engine::GetInstance().map->Load("Assets/Maps/", "Map.tmx");

	player = std::dynamic_pointer_cast<Player>(Engine::GetInstance().entityManager->CreateEntity(EntityType::PLAYER));

	player->Awake();
	player->Start();

	Engine::GetInstance().map->LoadEntities(player);
}

void Scene::UpdateLevel1(float dt) {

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
	case 1: // Button MyButton
		LOG("Main Menu: MyButton clicked!");
		ChangeScene(SceneID::LEVEL1);
		break;
	default:
		break;
	}
}
