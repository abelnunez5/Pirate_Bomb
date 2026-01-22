#pragma once
#include "Entity.h"
#include "Animation.h"
#include "Engine.h"
#include "Textures.h"
#include "Physics.h"

class Explosion : public Entity {
public:
    Explosion() : Entity(EntityType::EXPLOSION) {}
    Explosion(Vector2D pos) : Entity(EntityType::EXPLOSION) { position = pos; }

    virtual ~Explosion() {
        if (pbody != nullptr) CleanUp();
    }

    bool Start() override {
        std::unordered_map<int, std::string> aliases = { {11, "boom"} };
        anims.LoadFromTSX("Assets/Textures/Pirate Bomb/Sprites/7-Objects/1-BOMB/bomb_item.tsx", aliases);
        anims.SetCurrent("boom");
        anims.SetAnimationLoop("boom", false);

        texture = Engine::GetInstance().textures->Load("Assets/Textures/Pirate Bomb/Sprites/7-Objects/1-BOMB/bomb_item.png");

        pbody = Engine::GetInstance().physics->CreateRectangleSensor((int)position.getX(), (int)position.getY(), 64, 64, bodyType::KINEMATIC);
        pbody->listener = this;
        pbody->ctype = ColliderType::EXPLOSION;

        return true;
    }

    bool Update(float dt) override {
        anims.Update(dt);
        if (anims.HasCurrentAnimationFinished()) pendingToDelete = true;
        return true;
    }

    void Draw(float dt) override {
        const SDL_Rect& rect = anims.GetCurrentFrame();
        // Centrado de la explosión
        Engine::GetInstance().render->DrawTexture(texture, (int)position.getX() - 88, (int)position.getY() - 80, &rect);
    }

    // --- CORRECCIÓN CRASH ---
    bool CleanUp() override {
        if (pbody != nullptr) {
            Engine::GetInstance().physics->DeletePhysBody(pbody);
            pbody = nullptr;
        }
        return true;
    }

    void OnCollision(PhysBody* physA, int tagA, PhysBody* physB, int tagB) override {
        PhysBody* other = (physA == pbody) ? physB : physA;
        if (other->ctype == ColliderType::ENEMY) {
            Entity* enemy = (Entity*)other->listener;
            if (enemy) enemy->pendingToDelete = true;
        }
    }

private:
    SDL_Texture* texture = nullptr;
    AnimationSet anims;
    PhysBody* pbody = nullptr;
};