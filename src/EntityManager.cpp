#include "EntityManager.h"
#include "Player.h"
#include "Enemy.h"
#include "Engine.h"
#include "Textures.h"
#include "Scene.h"
#include "Log.h"
#include "Item.h"
#include "Checkpoint.h"
#include "Canon.h"
#include "CanonBall.h"
#include "Live_item.h"
#include "Bomb_Item.h"
#include "JumpExplosion.h"
#include "Door.h"
#include "Bomb.h"
#include "Explosion.h"

EntityManager::EntityManager() : Module()
{
	name = "entitymanager";
}

// Destructor
EntityManager::~EntityManager()
{}

// Called before render is available
bool EntityManager::Awake()
{
	LOG("Loading Entity Manager");
	bool ret = true;

	//Iterates over the entities and calls the Awake
	for(const auto entity : entities)
	{
		if (entity->active == false) continue;
		ret = entity->Awake();
	}

	return ret;

}

bool EntityManager::Start() {

	bool ret = true; 

	//Iterates over the entities and calls Start
	for(const auto entity : entities)
	{
		if (entity->active == false) continue;
		ret = entity->Start();
	}

	return ret;
}

// Called before quitting
bool EntityManager::CleanUp()
{
	bool ret = true;

	for (const auto entity : entities)
	{
		ret = entity->CleanUp();
	}

	entities.clear();

	return ret;
}

std::shared_ptr<Entity> EntityManager::CreateEntity(EntityType type)
{
	std::shared_ptr<Entity> entity = std::make_shared<Entity>();

	//L04: TODO 3a: Instantiate entity according to the type and add the new entity to the list of Entities
	switch (type)
	{
	case EntityType::PLAYER:
		entity = std::make_shared<Player>();
		break;
	case EntityType::ITEM:
		entity = std::make_shared<Item>();
		break;
	case EntityType::CHECKPOINT:
		entity = std::make_shared<Checkpoint>();
		break;
	case EntityType::CANON:
		entity = std::make_shared<Canon>();
		break;
	case EntityType::CANONBALL:
		entity = std::make_shared<CanonBall>();
		break;
	case EntityType::PICKLE:
		entity = std::make_shared<Pickle>();
		break;
	case EntityType::WHALE:
		entity = std::make_shared<Whale>();
		break;
	case EntityType::LIVE:
		entity = std::make_shared<Live_Item>();
		break;
	case EntityType::BOMB_ITEM:
		entity = std::make_shared<Bomb_Item>();
		break;
	case EntityType::JUMP_EXPLOSION:
		entity = std::make_shared<JumpExplosion>(Vector2D(0, 0));
		break;
	case EntityType::DOOR:
		entity = std::make_shared<Door>();
		break;
	case EntityType::BOMB:
		entity = std::make_shared<Bomb>();
		break;
	case EntityType::EXPLOSION:
		entity = std::make_shared<Explosion>();
		break;
	case EntityType::BOSS:
		entity = std::make_shared<Pickle_boss>();
		break;
	case EntityType::UNKNOWN:
	default:
		break;
	}

	entities.push_back(entity);

	return entity;
}

void EntityManager::Draw(float dt)
{
	for (const auto entity : entities)
	{
		if (entity->active && entity->renderable)
		{
			entity->Draw(dt);
		}
	}
}

void EntityManager::DestroyEntity(std::shared_ptr<Entity> entity)
{
	entity->CleanUp();
	entities.remove(entity);
}

void EntityManager::AddEntity(std::shared_ptr<Entity> entity)
{
	if ( entity != nullptr) entities.push_back(entity);
}

bool EntityManager::Update(float dt)
{
	if (!active) return true;

	bool ret = true;

	//List to store entities pending deletion
	std::list<std::shared_ptr<Entity>> pendingDelete;

	//Iterates over the entities and calls Update
	for(const auto entity : entities)
	{
		//If the entity is marked for deletion, add it to the pendingDelete list
		if (entity->pendingToDelete)
		{
			pendingDelete.push_back(entity);
		}
		//If the entity is not active, skip it
		if (entity->active == false) continue;
		ret = entity->Update(dt);
	}

	//Now iterates over the pendingDelete list and destroys the entities
	for (const auto entity : pendingDelete)
	{
		DestroyEntity(entity);
	}

	return ret;
}

void EntityManager::DestroyAllEnemies()
{
	for (const auto& entity : entities)
	{
		if (entity->type == EntityType::PICKLE || entity->type == EntityType::WHALE)
		{
			entity->pendingToDelete = true;
		}
	}
}

void EntityManager::SetEnemiesRendering(bool visible)
{
	for (const auto& entity : entities)
	{
		for (const auto& entity : entities)
		{
			entity->renderable = visible;
		}
	}
}