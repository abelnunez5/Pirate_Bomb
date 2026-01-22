#include "Entity.h"
#include "Physics.h"

struct SDL_Texture;

class Door : public Entity
{
public:
    Door();
    virtual ~Door();

    bool Awake();
    bool Start();
    bool Update(float dt);
    bool CleanUp();

    void OnCollision(PhysBody* physA, int tagA, PhysBody* physB, int tagB) override;
    void OnCollisionEnd(PhysBody* physA, int tagA, PhysBody* physB, int tagB) override;

    void SetIsExit(bool isExit) { isExitDoor = isExit; }

private:
    SDL_Texture* texture = nullptr;
    PhysBody* pbody = nullptr;

    int texW = 0, texH = 0;
    bool isExitDoor = false;
    bool playerInTrigger = false;
};

