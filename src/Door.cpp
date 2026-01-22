#include "Door.h"
#include "Engine.h"
#include "Textures.h"
#include "Physics.h"
#include "Render.h"
#include "Input.h"
#include "Scene.h"
#include "Log.h"

Door::Door() : Entity(EntityType::DOOR)
{
    name = "Door";
}

Door::~Door() {}

bool Door::Awake() {
    return true;
}

bool Door::Start() 
{    
    texture = Engine::GetInstance().textures->Load("Assets/Textures/Pirate Bomb/Sprites/7-Objects/2-Door/BaseDoor.png");

    if (texture) {
        Engine::GetInstance().textures->GetSize(texture, texW, texH);
    }
    else {
        texW = 64; texH = 96; // Por si falla la carga
    }

    pbody = Engine::GetInstance().physics->CreateRectangleSensor((int)position.getX() + texW / 2,(int)position.getY() + texH / 2, texW, texH, bodyType::STATIC);

    pbody->ctype = ColliderType::DOOR;
    pbody->listener = this;

    return true;
}

bool Door::Update(float dt)
{
    if (texture) 
    {     
        Engine::GetInstance().render->DrawTexture(texture, (int)position.getX(), (int)position.getY(), nullptr);
    }

    if (isExitDoor && playerInTrigger)
    {
        if (Engine::GetInstance().input->GetKey(SDL_SCANCODE_W) == KEY_DOWN)
        {
            LOG("Jugador atravesando puerta hacia el siguiente nivel");

            SceneID current = Engine::GetInstance().scene->GetCurrentScene();

            if (current == SceneID::LEVEL1) {
                Engine::GetInstance().scene->ChangeScene(SceneID::LEVEL2);
            }
            else if (current == SceneID::LEVEL2) {
                Engine::GetInstance().scene->ChangeScene(SceneID::VICTORY_SCREEN);
            }
        }
    }

    return true;
}

bool Door::CleanUp()
{
    Engine::GetInstance().textures->UnLoad(texture);
    Engine::GetInstance().physics->DeletePhysBody(pbody);
    return true;
}

void Door::OnCollision(PhysBody* physA, int tagA, PhysBody* physB, int tagB)
{
    PhysBody* other = (physA == pbody) ? physB : physA;

    if (other->ctype == ColliderType::PLAYER) {
        playerInTrigger = true;
    }
}

void Door::OnCollisionEnd(PhysBody* physA, int tagA, PhysBody* physB, int tagB)
{
    PhysBody* other = (physA == pbody) ? physB : physA;

    if (other->ctype == ColliderType::PLAYER) {
        playerInTrigger = false;
    }
}
