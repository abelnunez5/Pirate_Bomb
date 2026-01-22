#pragma once
#include "Entity.h"
#include "Animation.h"
#include <box2d/box2d.h>
#include <SDL3/SDL.h>



class Bomb : public Entity
{
public:
    Bomb();
    virtual ~Bomb();

    bool Awake();
    bool Start();
    bool Update(float dt);
    bool CleanUp();
    bool Destroy();
    void OnPicked();

public:
    SDL_Texture* texture = nullptr;
    bool isPicked = false;
    AnimationSet anims;
    PhysBody* pbody = nullptr;

    int texW = 0;
    int texH = 0;
};

