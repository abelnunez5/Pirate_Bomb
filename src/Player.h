#pragma once

#include "Entity.h"
#include "Animation.h"
#include <box2d/box2d.h>
#include <SDL3/SDL.h>

struct SDL_Texture;

class Player : public Entity
{
public:

	Player();
	
	virtual ~Player();

	bool Awake();

	bool Start();

	bool Update(float dt);

	bool CleanUp();

	void Jump();

	void Move();

	void GetPhysicsValues();

	void Teleport();

	void ApplyPhysics();

	void Die();

	void Draw(float dt);

	// L08 TODO 6: Define OnCollision function for the player. 
	void OnCollision(PhysBody* physA, PhysBody* physB);
	void OnCollisionEnd(PhysBody* physA, PhysBody* physB);

public:

	//Declare player parameters
	float speed = 5.0f;
	SDL_Texture* texture = NULL;

	int texW, texH;

	//Audio fx
	int pickCoinFxId;

	// L08 TODO 5: Add physics to the player - declare a Physics body
	PhysBody* pbody;
	float jumpForce = 9.2f; // The force to apply when jumping
	bool isJumping = false; // Flag to check if the player is currently jumping
	bool facingRight = true;
private: 
	b2Vec2 velocity;
	// L10: TODO 4: Declare an AnimationSet to hold all player animations
	AnimationSet anims;

};