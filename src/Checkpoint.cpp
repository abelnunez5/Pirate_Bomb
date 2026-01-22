#include "Checkpoint.h"
#include "Engine.h"
#include "Physics.h"
#include "Player.h"
#include "Scene.h"
#include "Textures.h"
#include "Render.h"
#include "Log.h"
#include <algorithm>

std::vector<Checkpoint*> Checkpoint::allCheckpoints;

Checkpoint::Checkpoint() :Entity(EntityType::CHECKPOINT) 
{
	name = "Checkpoint";
}

Checkpoint::~Checkpoint(){}

bool Checkpoint::Start() 
{
    allCheckpoints.push_back(this);

    texture = Engine::GetInstance().textures->Load("Assets/Textures/Pirate Bomb/Sprites/7-Objects/6-Candle/CandleSpritesheet.png");
    Engine::GetInstance().textures->GetSize(texture, texW, texH);

    std::unordered_map<int, std::string> aliases;
    aliases[0] = "inactive"; // Checkpoint inactivo (vela apagada)
    aliases[1] = "active";  // Checkpoint activo (vela encendida)

    anims.LoadFromTSX("Assets/Textures/Pirate Bomb/Sprites/7-Objects/6-Candle/Candle_Checkpoint.tsx", aliases); 

    if (isActive)
    {
        anims.SetCurrent("active");
    }
    else
    {
        anims.SetCurrent("inactive");
    }

    w = 40;
    h = 64;

    int startX = (int)position.getX();
    int startY = (int)position.getY();

    pbody = Engine::GetInstance().physics->CreateRectangleSensor(startX + 32, startY + 32, w, h, bodyType::STATIC);
    pbody->ctype = ColliderType::CHECKPOINT;
    pbody->listener = this;

    return true;
}

bool Checkpoint::Update(float dt) 
{
    anims.Update(dt);

    if (texture != nullptr)
    {
        const SDL_Rect& rect = anims.GetCurrentFrame();
        Engine::GetInstance().render->DrawTexture(texture, (int)position.getX(), (int)position.getY(), &rect);
    }

    return true;
}

bool Checkpoint::CleanUp() 
{
    if (!allCheckpoints.empty())
    {
        auto it = std::remove(allCheckpoints.begin(), allCheckpoints.end(), this);
        if (it != allCheckpoints.end()) {
            allCheckpoints.erase(it, allCheckpoints.end());
        }
    }

    if (texture != nullptr)
    {
        Engine::GetInstance().textures->UnLoad(texture);
        texture = nullptr;
    }

    if (pbody != nullptr) 
    {
        Engine::GetInstance().physics->DeletePhysBody(pbody);
        pbody = nullptr;
    }

    return true;
}

void Checkpoint::OnCollision(PhysBody* physA, int tagA, PhysBody* physB, int tagB) 
{
    if (isActive) return;

    PhysBody* other = (physA == pbody) ? physB : physA;

    if (other->ctype == ColliderType::PLAYER) 
    {
        Player* player = (Player*)other->listener;

        if (player != nullptr) 
        {
            player->SetRespawnPosition(position);
            LOG("Checkpoint activado en: %f, %f", position.getX(), position.getY());

            for (Checkpoint* cp : allCheckpoints)
            {
                cp->SetActive(false);
            }

            SetActive(true);
        }
    }
}

void Checkpoint::SetActive(bool active) {
    isActive = active;
    if (isActive) {
        anims.SetCurrent("active");
    }
    else {
        anims.SetCurrent("inactive");
    }
}