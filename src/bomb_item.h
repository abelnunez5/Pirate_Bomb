#pragma once
#include "Entity.h"
#include "Animation.h"
#include <box2d/box2d.h>
#include <SDL3/SDL.h>

class Bomb_Item : public Entity
{
public:
    Bomb_Item();
    virtual ~Bomb_Item();

    bool Awake();
    bool Start();
    bool Update(float dt);
    void Draw(float dt) override;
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