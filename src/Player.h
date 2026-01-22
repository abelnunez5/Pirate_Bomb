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

	bool Destroy();

	bool Jump();

	bool DoubleJump();

	void Move();

	void Bomb_UP();

	void GetPhysicsValues();

	void Teleport();

	void Death();

	void UpdateState(float dt);

	void ApplyPhysics();

	void Draw(float dt);

	void DrawHUD();

	// L08 TODO 6: Define OnCollision function for the player. 
	void OnCollision(PhysBody* physA, int tagA, PhysBody* physB, int tagB);
	void OnCollisionEnd(PhysBody* physA, int tagA, PhysBody* physB, int tagB);

	void ToggleGodMode();

	Vector2D GetPosition();
	void SetPosition(Vector2D pos);

	void SetRespawnPosition(Vector2D pos);
	Vector2D GetRespawnPosition() const { return respawnPosition; }

public:

	//Declare player parameters
	float speed = 5.0f;
	SDL_Texture* texture = NULL;

	int texW, texH;

	//Audio fx
	int pickCoinFxId;
	int dieFxId;
	// L08 TODO 5: Add physics to the player - declare a Physics body
	PhysBody* pbody;
	float jumpForce = 4.5f; // The force to apply when jumping
	
	bool onGround = true;
	bool facingRight = true;
	int groundContacts_ = 0;
	bool canDoubleJump = true;
	bool isGodMode = false;

	float invulnerabilityTimer = 0.0f;
	bool isInvulnerable = false;
	float maxInvulnerabilityTime = 1.0f;


	Vector2D respawnPosition;

	//HUD variables
	SDL_Texture* hud = NULL;
	SDL_Texture* hud_lives = NULL;
	SDL_Texture* hud_bombs = NULL;
	int lives = 3;
	int bombs = 3;



private: 
	b2Vec2 velocity;
	// L10: TODO 4: Declare an AnimationSet to hold all player animations
	AnimationSet anims;

	enum class PlayerState {
		IDLE,
		MOVING,
		JUMP_PREPARE,
		JUMP_RISE,
		JUMP_FALL,
		LANDING
	};

	PlayerState currentState = PlayerState::IDLE;
};