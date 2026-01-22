#pragma once
#include "Entity.h"
#include "Animation.h"
#include "Engine.h"
#include "Textures.h"
#include "Physics.h"
#include "Explosion.h" 
#include <box2d/box2d.h>

class Bomb : public Entity {
public:
    Bomb() : Entity(EntityType::BOMB) {}
    Bomb(Vector2D pos) : Entity(EntityType::BOMB) { position = pos; }

    virtual ~Bomb() {
        if (pbody != nullptr) CleanUp();
    }

    bool Start() override {
        std::unordered_map<int, std::string> aliases1 = { {1, "ticking_A"} };
        anims.LoadFromTSX("Assets/Textures/Pirate Bomb/Sprites/7-Objects/1-BOMB/bomb_item.tsx", aliases1);

        std::unordered_map<int, std::string> aliases2 = { {1, "ticking_B"} };
        anims.LoadFromTSX("Assets/Textures/Pirate Bomb/Sprites/7-Objects/1-BOMB/bomb_item.tsx", aliases2);

        anims.SetCurrent("ticking_A");
        anims.SetAnimationLoop("ticking_A", false);
        anims.SetAnimationLoop("ticking_B", false);

        texture = Engine::GetInstance().textures->Load("Assets/Textures/Pirate Bomb/Sprites/7-Objects/1-BOMB/bomb_item.png");

        pbody = Engine::GetInstance().physics->CreateRectangle((int)position.getX(), (int)position.getY(), 32, 60, bodyType::DYNAMIC);

        if (pbody != nullptr) {
            pbody->listener = this;
            pbody->ctype = ColliderType::BOMB;
            pbody->SetFixedRotation(true);
            b2Body_SetGravityScale(pbody->body, 0.8f);

            b2ShapeId shapeId;
            b2Body_GetShapes(pbody->body, &shapeId, 1);
            b2Filter filter = b2DefaultFilter();
            filter.categoryBits = 0x0004;
            filter.maskBits = 0x0001 | 0x0004;
            b2Shape_SetFilter(shapeId, filter);
        }

        tickCounter = 0; // Reiniciamos contador
        return true;
    }

    bool Update(float dt) override {
        anims.Update(dt);

        if (pbody != nullptr) {
            int x, y;
            pbody->GetPosition(x, y);
            position.setX((float)x);
            position.setY((float)y);
        }

        if (anims.HasCurrentAnimationFinished()) {
            tickCounter++;

            if (tickCounter >= 3) {
                Explode();
            }
            else {
                if (tickCounter % 2 != 0) {
                    anims.SetCurrent("ticking_B"); // Cambia a la B
                }
                else {
                    anims.SetCurrent("ticking_A"); // Cambia a la A
                }
            }
        }
        // ----------------------------------------

        return true;
    }

    void Draw(float dt) override {
        const SDL_Rect& rect = anims.GetCurrentFrame();
        // Usamos tus coordenadas centradas
        Engine::GetInstance().render->DrawTexture(texture, (int)position.getX() - 88, (int)position.getY() - 80, &rect);
    }

    bool CleanUp() override {
        if (pbody != nullptr) {
            Engine::GetInstance().physics->DeletePhysBody(pbody);
            pbody = nullptr;
        }
        return true;
    }

    void Explode() {
        auto explosion = Engine::GetInstance().entityManager->CreateEntity(EntityType::EXPLOSION);
        if (explosion) {
            explosion->position = position;
            explosion->Start();
        }
        pendingToDelete = true;
    }

private:
    PhysBody* pbody = nullptr;
    SDL_Texture* texture = nullptr;
    AnimationSet anims;

    int tickCounter = 0;
};