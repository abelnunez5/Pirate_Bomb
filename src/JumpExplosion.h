#pragma once
#include "Entity.h"
#include "Animation.h"
#include "Engine.h"
#include "Render.h"
#include "Textures.h" // Necesario para el puntero a texturas
#include <SDL3/SDL.h>

class JumpExplosion : public Entity {
public:
    JumpExplosion(Vector2D pos) : Entity(EntityType::JUMP_EXPLOSION)
    {
        position = pos;
    }

    bool Start() override 
    {
        std::unordered_map<int, std::string> aliases = { {11, "explosion"} };
        anims.LoadFromTSX("Assets/Textures/Pirate Bomb/Sprites/7-Objects/1-BOMB/bomb_item.tsx", aliases);
        anims.SetCurrent("explosion");
        anims.SetAnimationLoop("explosion", false);

        texture = Engine::GetInstance().textures->Load("Assets/Textures/Pirate Bomb/Sprites/7-Objects/1-BOMB/bomb_item.png");
        return true;
    }

    bool Update(float dt) override 
    {
        anims.Update(dt);
        if (anims.HasCurrentAnimationFinished()) pendingToDelete = true;

        const SDL_Rect& rect = anims.GetCurrentFrame();
        Engine::GetInstance().render->DrawTexture(texture, (int)position.getX()-86, (int)position.getY()-100, &rect);

        return true;
    }

    void Draw(float dt)
    {
        const SDL_Rect& rect = anims.GetCurrentFrame();
        Engine::GetInstance().render->DrawTexture(texture, (int)position.getX() - 32, (int)position.getY() - 32, &rect);
    }
        
private:
    SDL_Texture* texture = nullptr;
    AnimationSet anims;
};