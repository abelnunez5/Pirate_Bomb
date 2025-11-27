#pragma once
#include "Entity.h"
#include "Physics.h"
#include "Animation.h"
#include <vector>

struct SDL_Texture;

class Checkpoint : public Entity {
public:
    Checkpoint();
    virtual ~Checkpoint();

    bool Start();
    bool Update(float dt);
    bool CleanUp();

    void OnCollision(PhysBody* physA, int tagA, PhysBody* physB, int tagB) override;

    void SetActive(bool active);

public:
    static std::vector<Checkpoint*> allCheckpoints;
    //bool isActivated = false; // Para cambiar la textura

private:
    PhysBody* pbody;
    
    SDL_Texture* texture = nullptr;
    AnimationSet anims;

    int w = 32, h = 32;
    int texW, texH;

    bool isActive = false;
};