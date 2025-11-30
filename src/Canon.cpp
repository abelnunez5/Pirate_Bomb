#include "Canon.h"
#include "Engine.h"
#include "Textures.h"
#include "Render.h"
#include "Physics.h"
#include "Log.h"
#include "CanonBall.h"
#include "EntityManager.h"

Canon::Canon() : Entity(EntityType::CANON)
{
    name = "Canon";
}

Canon::~Canon() {}

bool Canon::Awake() {
    return true;
}

bool Canon::Start()
{
    texture = Engine::GetInstance().textures->Load("Assets/Textures/Pirate Bomb/Sprites/7-Objects/16-Enemy-Cannon/Canon_Spritesheet.png");
    Engine::GetInstance().textures->GetSize(texture, texW, texH);

    std::unordered_map<int, std::string> aliases;
    aliases[0] = "idle";
    aliases[1] = "fire";

    anims.LoadFromTSX("Assets/Textures/Pirate Bomb/Sprites/7-Objects/16-Enemy-Cannon/Canon.tsx", aliases);

    anims.SetAnimationLoop("fire", false);
    anims.SetCurrent("idle");

    int startX = (int)position.getX();
    int startY = (int)position.getY();

    //LOG("DEBUG: Canon generado en la posición Map (Centro): X=%d, Y=%d", startX, startY);

    pbody = Engine::GetInstance().physics->CreateRectangle(startX, startY, w, h, bodyType::STATIC);

    pbody->ctype = ColliderType::CANON;
    pbody->listener = this;

    return true;
}

bool Canon::Update(float dt)
{
    anims.Update(dt);

    if (!isShooting)
    {
        timer += dt;

        if (timer >= cooldown)
        {
            isShooting = true;
            shotFired = false;
            timer = 0.0f;
            anims.SetCurrent("fire");     
            LOG("Iniciando animacion de disparo");
        }
    }
    else
    {
        if (anims.GetCurrentName() == "fire" && anims.GetCurrentFrameIndex() >= 6)
        {
            if (!shotFired)
            {
                int x, y;
                pbody->GetPosition(x, y);

                Vector2D spawnPos((float)x - 20, (float)y - 5);
                Vector2D bulletVelocity(-7.0f, 0.0f);

                auto entity = Engine::GetInstance().entityManager->CreateEntity(EntityType::CANONBALL);
                std::shared_ptr<CanonBall> ball = std::dynamic_pointer_cast<CanonBall>(entity);

                if (ball != nullptr)
                {
                    ball->Configure(spawnPos, bulletVelocity);
                    LOG("Bala disparada");
                }
                else
                {
                    LOG("ERROR: La entidad creada no es un CanonBall");
                }

                //LOG("intento de disparo");
                shotFired = true;
            }
        }

        if (anims.HasCurrentAnimationFinished())
        {
            isShooting = false;
            anims.SetCurrent("idle");
            LOG("DEBUG: Fin disparo, volviendo a Idle");
        }
    }

    if (texture != nullptr)
    {
        const SDL_Rect& rect = anims.GetCurrentFrame();

        int x, y;
        pbody->GetPosition(x, y);

        Engine::GetInstance().render->DrawTexture(texture, x - (rect.w / 2), y - (rect.h / 2), &rect);
    }

    return true;
}

bool Canon::CleanUp()
{
    Engine::GetInstance().textures->UnLoad(texture);
    Engine::GetInstance().physics->DeletePhysBody(pbody);
    return true;
}