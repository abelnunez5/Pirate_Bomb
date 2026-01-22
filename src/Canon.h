#pragma once
#include "Entity.h"
#include "Physics.h"
#include "Animation.h"

struct SDL_Texture;

class Canon : public Entity {
public:
	Canon();
	virtual ~Canon();

	bool Awake();
	bool Start();
	bool Update(float dt);
	void Draw(float dt) override;
	bool CleanUp();

	//void OnCollision(PhysBody* physA, int tagA, PhysBody* physB, int tagB) override;

public:

private: 
	PhysBody* pbody;
	SDL_Texture* texture = nullptr;
	AnimationSet anims;

	int w = 64;
	int h = 64;
	int texW, texH;
	bool isFacingRight = false;

	float cooldown = 2000.0f;	// 2 segundos
	float timer = 0.0f;
	bool isShooting = false;
	bool shotFired = false;
};
