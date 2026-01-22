#include "Live_Item.h"
#include "Player.h"
#include "Engine.h"
#include "Textures.h"
#include "Audio.h"
#include "Input.h"
#include "Render.h"
#include "Scene.h"
#include "Log.h"
#include "Physics.h"
#include "EntityManager.h"
#include "Map.h"
#include "Enemy.h"

#include <algorithm>
#include <cmath>


Live_Item::Live_Item() : Entity(EntityType::LIVE)
{
	name = "live_item";
}

Live_Item::~Live_Item() {}

bool Live_Item::Awake() {
	return true;
}

bool Live_Item::Start() {
	std::unordered_map<int, std::string> aliases = { {0,"idle"},{22,"pickup"}};
	anims.LoadFromTSX("Assets/Textures/Pirate Bomb/Sprites/7-Objects/17-Heart/Hearts.tsx", aliases);

	anims.SetCurrent("idle");

	anims.SetAnimationLoop("idle", true);

	anims.SetAnimationLoop("pickup", false);

	texture = Engine::GetInstance().textures->Load("Assets/Textures/Pirate Bomb/Sprites/7-Objects/17-Heart/Hearts.png");

	texW = 176;
	texH = 160;
	pbody = Engine::GetInstance().physics->CreateRectangleSensor((int)position.getX(), (int)position.getY(), 22, 19, bodyType::STATIC);

	pbody->SetFixedRotation(true);
	pbody->listener = this;
	pbody->ctype = ColliderType::LIVE;

	return true;
}

bool Live_Item::Update(float dt)
{
	if (pendingToDelete) return true;

	// 1. Obtener la posición del cuerpo físico
	int x, y;
	if (pbody != nullptr) {
		pbody->GetPosition(x, y);
		position.setX((float)x);
		position.setY((float)y);
	}

	anims.Update(dt);

	if (isPicked && anims.HasCurrentAnimationFinished()) {
		pendingToDelete = true;
	}

	Engine::GetInstance().render->DrawTexture(texture, x - 88, y - 80, &anims.GetCurrentFrame());

	return true;
}

void Live_Item::OnPicked()
{
	isPicked = true;
	anims.SetCurrent("pickup");
}

bool Live_Item::CleanUp()
{
	if (pbody != nullptr) {
		Engine::GetInstance().physics->DeletePhysBody(pbody);
		pbody = nullptr;
	}
	if (texture != nullptr) {
		Engine::GetInstance().textures->UnLoad(texture);
		texture = nullptr;
	}
	return true;
}

bool Live_Item::Destroy()
{
	if (pendingToDelete) return true;

	active = false;
	pendingToDelete = true;

	if (pbody != nullptr) {
		pbody->listener = nullptr;
	}
	return true;
}


