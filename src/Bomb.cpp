#include "Bomb.h"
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


Bomb::Bomb() : Entity(EntityType::BOMB)
{
	name = "bomb";
}

Bomb::~Bomb() {}

bool Bomb::Awake() {
	return true;
}

bool Bomb::Start() {
	std::unordered_map<int, std::string> aliases = { {0,"idle"},{1,"bomb_on"},{11, "explosion"} };
	anims.LoadFromTSX("Assets/Textures/Pirate Bomb/Sprites/7-Objects/1-BOMB/bomb_item.tsx", aliases);

	anims.SetCurrent("idle");

	anims.SetAnimationLoop("idle", true);

	anims.SetAnimationLoop("bomb_on", false);

	anims.SetAnimationLoop("explosion", false);

	texture = Engine::GetInstance().textures->Load("Assets/Textures/Pirate Bomb/Sprites/7-Objects/1-BOMB/bomb_item.png");

	texW = 176;
	texH = 160;
	pbody = Engine::GetInstance().physics->CreateRectangleSensor((int)position.getX(), (int)position.getY(), 35, 38, bodyType::STATIC);

	pbody->SetFixedRotation(true);
	pbody->listener = this;
	pbody->ctype = ColliderType::BOMB_ITEM;

	return true;
}

bool Bomb::Update(float dt)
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

	Engine::GetInstance().render->DrawTexture(texture, x - 88, y - 92, &anims.GetCurrentFrame());

	return true;
}

void Bomb::OnPicked()
{
	isPicked = true;
}

bool Bomb::CleanUp()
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

bool Bomb::Destroy()
{
	if (pendingToDelete) return true;

	active = false;
	pendingToDelete = true;

	if (pbody != nullptr) {
		pbody->listener = nullptr;
	}
	return true;
}


