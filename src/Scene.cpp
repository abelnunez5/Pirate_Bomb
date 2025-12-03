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

Scene::Scene() : Module()
{
	name = "scene";
}

// Destructor
Scene::~Scene()
{}

// Called before render is available
bool Scene::Awake()
{
	LOG("Loading Scene");
	bool ret = true;

	//L04: TODO 3b: Instantiate the player using the entity manager
	player = std::dynamic_pointer_cast<Player>(Engine::GetInstance().entityManager->CreateEntity(EntityType::PLAYER));
	
	//L08: TODO 4: Create a new item using the entity manager and set the position to (200, 672) to test
	std::shared_ptr<Item> item = std::dynamic_pointer_cast<Item>(Engine::GetInstance().entityManager->CreateEntity(EntityType::ITEM));
	item->position = Vector2D(200, 672);

	return ret;
}

// Called before the first frame
bool Scene::Start()
{

	Engine::GetInstance().audio->PlayMusic("Assets/Audio/Music/level-iv-339695.wav");

	//L06 TODO 3: Call the function to load the map. 
	//Engine::GetInstance().map->Load("Assets/Maps/", "MapTemplate.tmx");
	Engine::GetInstance().map->Load("Assets/Textures/Pirate Bomb/Sprites/8-Tile-Sets/", "Map.tmx");

	Engine::GetInstance().map->LoadEntities(player);

	debugMenuTexture = Engine::GetInstance().textures->Load("Assets/Textures/DebugMenu.png");
	Engine::GetInstance().textures->GetSize(debugMenuTexture, debugMenuW, debugMenuH);

	return true;
}

// Called each loop iteration
bool Scene::PreUpdate()
{
	return true;
}

// Called each loop iteration
bool Scene::Update(float dt)
{
	//L03 TODO 3: Make the camera movement independent of framerate
	float camSpeed = 1;

	if(Engine::GetInstance().input->GetKey(SDL_SCANCODE_UP) == KEY_REPEAT)
		Engine::GetInstance().render->camera.y -= (int)ceil(camSpeed * dt);

	if(Engine::GetInstance().input->GetKey(SDL_SCANCODE_DOWN) == KEY_REPEAT)
		Engine::GetInstance().render->camera.y += (int)ceil(camSpeed * dt);

	if(Engine::GetInstance().input->GetKey(SDL_SCANCODE_LEFT) == KEY_REPEAT)
		Engine::GetInstance().render->camera.x -= (int)ceil(camSpeed * dt);
	
	if(Engine::GetInstance().input.get()->GetKey(SDL_SCANCODE_RIGHT) == KEY_REPEAT)
		Engine::GetInstance().render.get()->camera.x += (int)ceil(camSpeed * dt);

	if (Engine::GetInstance().input->GetMouseButtonDown(SDL_BUTTON_LEFT) == KEY_DOWN)
	{
		int mouseX, mouseY;
		Engine::GetInstance().input->GetMousePosition(mouseX, mouseY);

		// Ajustar coordenadas de cámara
		int cameraX = Engine::GetInstance().render->camera.x;
		int cameraY = Engine::GetInstance().render->camera.y;

		int worldX = mouseX - cameraX;
		int worldY = mouseY - cameraY;

		// Convertir a Grid
		Vector2D tileCoords = Engine::GetInstance().map->WorldToMap(worldX, worldY);

		LOG("DEBUG CLICK - Pantalla: (%d, %d) | Mundo: (%d, %d) | Tile: (%.0f, %.0f)", mouseX, mouseY, worldX, worldY, tileCoords.getX(), tileCoords.getY());
	}

	if (Engine::GetInstance().input->GetKey(SDL_SCANCODE_H) == KEY_DOWN)
	{
		showDebugMenu = !showDebugMenu;
	}

	if (Engine::GetInstance().input->GetKey(SDL_SCANCODE_F10) == KEY_DOWN)
	{
		player->ToggleGodMode();
	}

	if (Engine::GetInstance().input.get()->GetKey(SDL_SCANCODE_F9) == KEY_DOWN)	
	{
		Engine::GetInstance().render->debugDraw = !Engine::GetInstance().render->debugDraw;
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
	return true;
}

// Called each loop iteration
bool Scene::PostUpdate()
{
	bool ret = true;

	if(Engine::GetInstance().input->GetKey(SDL_SCANCODE_ESCAPE) == KEY_DOWN)
		ret = false;

	if (player != nullptr)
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

	if (Engine::GetInstance().input->GetKey(SDL_SCANCODE_F5) == KEY_DOWN) {
		Engine::GetInstance().entityManager->DestroyAllEnemies();
		Engine::GetInstance().map->LoadEntities(player);
	}

	if (Engine::GetInstance().input->GetKey(SDL_SCANCODE_F6) == KEY_DOWN) {
		Engine::GetInstance().map->SaveEntities(player);
	}

	return ret;
}

Vector2D Scene::GetPlayerPosition() {
	if (player != nullptr) {
		return player->GetPosition();
	}
	return Vector2D(0, 0);
}

// Called before quitting
bool Scene::CleanUp()
{
	LOG("Freeing scene");

	Engine::GetInstance().textures->UnLoad(debugMenuTexture);

	return true;
}
