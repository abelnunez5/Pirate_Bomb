#pragma once

#include "Entity.h"
#include "Animation.h"
#include <box2d/box2d.h>
#include <SDL3/SDL.h>

#define ENEMY_HEAD_TAG 99

struct SDL_Texture;

class Pickle : public Entity
{
public:

	Pickle();

	virtual ~Pickle();

	bool Awake();

	bool Start();

	bool Update(float dt);

	bool CleanUp();

	void Move();

	void GetPhysicsValues();

	void ApplyPhysics();

	void updateState(float dt);

	void Draw(float dt) override;

	void pathfinding();

	void OnCollision(PhysBody* physA, int tagA, PhysBody* physB, int tagB);
	void OnCollisionEnd(PhysBody* physA, int tagA, PhysBody* physB, int tagB);

	bool Destroy() override;

public:
	//Declare Pickle parameters
	float speed = 2.0f;
	SDL_Texture* texture = NULL;

	int texW, texH;

	//Audio fx

	PhysBody* pbody;
	float jumpForce = 6.0f; // The force to apply when jumping

	bool onGround = true;
	bool facingRight = false;

private:

	b2Vec2 velocity;

	AnimationSet anims;

	float jumpCooldown = 0.0f;
	float pathTimer = 0.0f;    
	Vector2D currentTarget;     

	enum class PickleState {
		IDLE,
		JUMP_PREPARE,
		JUMP_RISE,
		JUMP_FALL,
		LANDING,
		GIRO,
		ATAQUE,
		CHASING,
		DAÑO,
		DAÑO_SUELO,
		SUELO_LLORA,
		ESCUPE
	};

	PickleState currentState = PickleState::IDLE;
 
	float pathfindingTimer = 0.0f;
	float timeBetweenPathfinding = 0.5f;
};

class Whale : public Entity
{
public:

	Whale();

	virtual ~Whale();

	bool Awake();

	bool Start();

	bool Update(float dt);

	void pathfinding();

	bool CleanUp();

	void Move();

	void GetPhysicsValues();

	void ApplyPhysics();

	void updateState(float dt);

	void Draw(float dt) override;

	void OnCollision(PhysBody* physA, int tagA, PhysBody* physB, int tagB);
	void OnCollisionEnd(PhysBody* physA, int tagA, PhysBody* physB, int tagB);

public:
	//Declare parameters
	float speed = 2.0f;
	SDL_Texture* texture = NULL;

	int texW, texH;

	//Audio fx

	PhysBody* pbody;

	bool facingRight = false;

private:

	b2Vec2 velocity;

	AnimationSet anims;

	float attackRangePixels = 32.0f;
	float detectionRange = 4.0f;

	enum class WhaleStates {
		IDLE,
		GIRO,
		DAÑO1,
		DAÑO2,
		FINDAÑO,
		CHASING
	};

	WhaleStates currentState = WhaleStates::IDLE;

	float pathfindingTimer = 0.0f;
	float timeBetweenPathfinding = 0.5f;
};

class Pickle_boss : public Entity
{
public:

	Pickle_boss();

	virtual ~Pickle_boss();

	bool Awake();

	bool Start();

	bool Update(float dt);

	bool CleanUp();

	void Move();

	void GetPhysicsValues();

	void ApplyPhysics();

	void updateState(float dt);

	void Draw(float dt) override;

	void pathfinding();

	void OnCollision(PhysBody* physA, int tagA, PhysBody* physB, int tagB);
	void OnCollisionEnd(PhysBody* physA, int tagA, PhysBody* physB, int tagB);

	bool Destroy() override;

public:
	//Declare Pickle parameters
	float speed = 2.0f;
	SDL_Texture* texture = NULL;

	int texW, texH;

	//Audio fx

	PhysBody* pbody;
	float jumpForce = 6.0f; // The force to apply when jumping

	bool onGround = true;
	bool facingRight = false;

	float scale = 2.0f;
	int lives = 3;

private:

	b2Vec2 velocity;

	AnimationSet anims;

	float jumpCooldown = 0.0f;
	float pathTimer = 0.0f;
	Vector2D currentTarget;

	enum class PickleState {
		IDLE,
		JUMP_PREPARE,
		JUMP_RISE,
		JUMP_FALL,
		LANDING,
		GIRO,
		ATAQUE,
		CHASING,
		DAÑO,
		DAÑO_SUELO,
		SUELO_LLORA,
		ESCUPE
	};

	PickleState currentState = PickleState::IDLE;

	float pathfindingTimer = 0.0f;
	float timeBetweenPathfinding = 0.5f;
};