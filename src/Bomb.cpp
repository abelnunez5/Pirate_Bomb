#include "Bomb.h"
#include "Engine.h"
#include "Textures.h"
#include "Render.h"
#include "Physics.h"
#include "Log.h"
#include "EntityManager.h"

//BOMBA
Bomb::Bomb() : Entity(EntityType::BOMB)
{
    name = "Bomb";
}

Bomb::~Bomb() {}

bool Bomb::Awake() {
    return true;
}

bool Bomb::Start()
{

}

bool Bomb::Update(float dt) 
{

}

bool Bomb::CleanUp()
{

}


//ITEM DE BOMBA
Bomb_Item::Bomb_Item() : Entity(EntityType::BOMB)
{
    name = "Bomb";
}

Bomb_Item::~Bomb_Item() {}

bool Bomb_Item::Awake() {
    return true;
}

bool Bomb_Item::Start()
{

}

bool Bomb_Item::Update(float dt)
{

}

void Bomb_Item::SetBombs(int num)
{
    numBomb = num;
}

bool Bomb_Item::CleanUp()
{

}