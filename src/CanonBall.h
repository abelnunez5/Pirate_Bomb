#pragma once
#include "Entity.h"
#include "Physics.h"

struct SDL_Texture;

class CanonBall : public Entity
{
public:
    CanonBall();
    virtual ~CanonBall();

    bool Start() override;
    bool Update(float dt) override;
    bool CleanUp() override;
    void Draw(float dt) override;
    bool Destroy() override;

    void Configure(Vector2D startPos, Vector2D velocity);

    void OnCollision(PhysBody* physA, int tagA, PhysBody* physB, int tagB) override;

private:
    SDL_Texture* texture = nullptr;
    PhysBody* pbody = nullptr;

    Vector2D initialPos;
    Vector2D initialVel;
    int texW, texH;
    //bool pendingToDelete = false;
};

