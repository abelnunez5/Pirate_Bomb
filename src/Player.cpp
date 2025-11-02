//std::unordered_map<int, std::string> animNames = { {0,"idle"},{8,"move"},{16,"jumpPre"},{17,"jump"},{20,"fall"},{22,"ground"},{24,"hit"},{29,"deadHit"},{32,"deadGround"},{35,"doorIn"},{49,"doorOut"} };

#include "Player.h"
#include "Engine.h"
#include "Textures.h"
#include "Audio.h"
#include "Input.h"
#include "Render.h"
#include "Scene.h"
#include "Log.h"
#include "Physics.h"
#include "EntityManager.h"
#include "Map.h"

#include <algorithm>
#include <cmath>

Player::Player() : Entity(EntityType::PLAYER)
{
	name = "Player";
}

Player::~Player() {

}

bool Player::Awake() {

	//L03: TODO 2: Initialize Player parameters
	position = Vector2D(96, 96);
	return true;
}

bool Player::Start() {

	// load
	std::unordered_map<int, std::string> aliases = { {0,"idle"},{8,"move"},{16,"preparaSalto?"},{17,"saltoPaArriba"},{20,"caida"},{22,"aterrizaje"} };
	anims.LoadFromTSX("Assets/Textures/Pirate Bomb/Sprites/1-Player-Bomb Guy/1-Player-Bomb Guy.tsx", aliases);
	anims.SetCurrent("idle");

	anims.SetAnimationLoop("preparaSalto?", false);

	anims.SetAnimationLoop("saltoPaArriba", false);
	anims.SetAnimationLoop("caida", false);

	anims.SetAnimationLoop("aterrizaje", false);

	currentState = PlayerState::IDLE;
	onGround = true;

	//L03: TODO 2: Initialize Player parameters
	texture = Engine::GetInstance().textures->Load("Assets/Textures/Pirate Bomb/Sprites/1-Player-Bomb Guy/1-Player-Bomb Guy.png");

	// L08 TODO 5: Add physics to the player - initialize physics body
	//Engine::GetInstance().textures->GetSize(texture, texW, texH);
	texW = 58;
	texH = 58;
	pbody = Engine::GetInstance().physics->CreateRectangle((int)position.getX(), (int)position.getY(), 36, 53, bodyType::DYNAMIC);
	pbody->SetFixedRotation(true);
	// L08 TODO 6: Assign player class (using "this") to the listener of the pbody. This makes the Physics module to call the OnCollision method
	pbody->listener = this;
	// L08 TODO 7: Assign collider type
	pbody->ctype = ColliderType::PLAYER;


	//initialize audio effect
	pickCoinFxId = Engine::GetInstance().audio->LoadFx("Assets/Audio/Fx/coin-collision-sound-342335.wav");
	dieFxId = Engine::GetInstance().audio->LoadFx("Assets/Audio/Fx/Retro Swooosh 02.wav");
	return true;
}

bool Player::Update(float dt)
{

	GetPhysicsValues();
	Move();
	Jump();
	Teleport();
	UpdateState(dt);
	ApplyPhysics();
	Draw(dt);
	return true;
}

void Player::Teleport() {
	// Teleport the player to a specific position for testing purposes
	if (Engine::GetInstance().input->GetKey(SDL_SCANCODE_T) == KEY_DOWN) {
		pbody->SetPosition(96, 96);
	}
}

void Player::GetPhysicsValues() {
	// Read current velocity
	velocity = Engine::GetInstance().physics->GetLinearVelocity(pbody);
	velocity = { 0, velocity.y }; // Reset horizontal velocity by default, this way the player stops when no key is pressed
}

void Player::Move() {

	if (currentState == PlayerState::LANDING)
	{
		return;
	}

	if (Engine::GetInstance().input->GetKey(SDL_SCANCODE_A) == KEY_REPEAT) {
		facingRight = false;
		velocity.x = -speed;
	}
	else if (Engine::GetInstance().input->GetKey(SDL_SCANCODE_D) == KEY_REPEAT) {
		facingRight = true;
		velocity.x = speed;
	}
}

void Player::Jump() {
	if (Engine::GetInstance().input->GetKey(SDL_SCANCODE_SPACE) == KEY_DOWN && onGround == true) {
		Engine::GetInstance().physics->ApplyLinearImpulseToCenter(pbody, 0.0f, -jumpForce, true);

		currentState = PlayerState::JUMP_PREPARE;
		anims.SetCurrent("preparaSalto?");
		onGround = false;

	}
}

void Player::UpdateState(float dt) {
	float yVel = Engine::GetInstance().physics->GetYVelocity(pbody);

	bool isMoving = (Engine::GetInstance().input->GetKey(SDL_SCANCODE_A) == KEY_REPEAT) || (Engine::GetInstance().input->GetKey(SDL_SCANCODE_D) == KEY_REPEAT);
	// Máquina de estados

	if (currentState == PlayerState::JUMP_FALL && onGround)
	{
		currentState = PlayerState::LANDING;
		anims.SetCurrent("aterrizaje");
	}
	else if (currentState == PlayerState::JUMP_RISE && yVel < 0.1f) 
	{
		currentState = PlayerState::JUMP_FALL;
		anims.SetCurrent("caida");
	}
	else if ((currentState == PlayerState::IDLE || currentState == PlayerState::MOVING) &&  !onGround)
	{
		currentState = PlayerState::JUMP_FALL;
		anims.SetCurrent("caida");
	}

	switch (currentState)
	{
	case PlayerState::IDLE:
	
		if (onGround && isMoving) {
			currentState = PlayerState::MOVING;
			anims.SetCurrent("move");
		}		
		break;

	case PlayerState::MOVING:
		
		if (onGround && !isMoving) {
			currentState = PlayerState::IDLE;
			anims.SetCurrent("idle");
		}
		break;

	case PlayerState::JUMP_PREPARE:
		if (anims.HasCurrentAnimationFinished())
		{
			currentState = PlayerState::JUMP_RISE;
			anims.SetCurrent("saltoPaArriba");
		}
		break;

	case PlayerState::JUMP_RISE:
		/*if (yVel > 0.1f)
		{
			currentState = PlayerState::JUMP_FALL;
			anims.SetCurrent("caida");
		}*/
		break;

	case PlayerState::JUMP_FALL:
	
		break;

	case PlayerState::LANDING:

		if (anims.HasCurrentAnimationFinished())
		{
	
			if (isMoving) {
				currentState = PlayerState::MOVING;
				anims.SetCurrent("move");
			}
			else {
				currentState = PlayerState::IDLE;
				anims.SetCurrent("idle");
			}
		}
		break;
	}

	//Muerte por caida
	if (position.getY() > 2000)
	{
		Engine::GetInstance().audio->PlayFx(dieFxId);
		pbody->SetPosition(96, 96);

		Engine::GetInstance().physics->SetLinearVelocity(pbody, { 0.0f, 0.0f });

		currentState = PlayerState::IDLE;
		anims.SetCurrent("idle");
		onGround = true;
	}
}

void Player::ApplyPhysics() {
	// Preserve vertical speed while jumping
	if (onGround == false) {
		velocity.y = Engine::GetInstance().physics->GetYVelocity(pbody);
	}

	// Aplicar velocidad
	Engine::GetInstance().physics->SetLinearVelocity(pbody, velocity);
}

void Player::Draw(float dt) {

	anims.Update(dt);

	const SDL_Rect& animFrame = anims.GetCurrentFrame();
	// Update render position using your PhysBody helper
	int x, y;
	pbody->GetPosition(x, y);
	position.setX((float)x);
	position.setY((float)y);

	//L10: TODO 7: Center the camera on the player
	/*Vector2D mapSize = Engine::GetInstance().map->GetMapSizeInPixels();
	float limitLeft = Engine::GetInstance().render->camera.w / 4;
	float limitRight = mapSize.getX() - Engine::GetInstance().render->camera.w * 3 / 4;
	if (position.getX() - limitLeft > 0 && position.getX() < limitRight) {
		Engine::GetInstance().render->camera.x = -position.getX() + Engine::GetInstance().render->camera.w / 4;
	}*/

	Vector2D mapSize = Engine::GetInstance().map->GetMapSizeInPixels();

	float screenW = (float)Engine::GetInstance().render->camera.w;
	float screenH = (float)Engine::GetInstance().render->camera.h;
	
	// Pos actual de la camara
	float currentCamX = (float)Engine::GetInstance().render->camera.x;
	float currentCamY = (float)Engine::GetInstance().render->camera.y;

	float targetX = -position.getX() + (screenW / 2);	//	Posicion en x para centrar la camara
	float targetY = -position.getY() + (screenH / 2);	//	Posicion en y para centrar la camara

	float limitRight = std::max(0.0f, mapSize.getX() - screenW);	// Limite por la derecha
	float limitBottom = std::max(0.0f, mapSize.getY() - screenH);	// Limite por abajo

	//	Aplicar llos limites en horizontal
	targetX = std::min(targetX, 0.0f);
	targetX = std::max(targetX, -limitRight);

	//	Aplicar llos limites en vertical
	targetY = std::min(targetY, 0.0f);
	targetY = std::max(targetY, -limitBottom);

	float lerpSpeed = 5.0f;	// Subir para que el mov sea mas rapido o bajar para que sea mas lento
	float smoothing = std::min(1.0f, lerpSpeed * (dt / 1000.0f));

	float newCamX = currentCamX + (targetX - currentCamX) * smoothing;
	float newCamY = currentCamY + (targetY - currentCamY) * smoothing;

	Engine::GetInstance().render->camera.x = (int)newCamX;
	Engine::GetInstance().render->camera.y = (int)newCamY;


	if (facingRight)
	{
		Engine::GetInstance().render->DrawTexture(texture, x - texW / 2, y - texH / 2, &animFrame);
	}
	else
	{
		Engine::GetInstance().render->DrawTexture(texture, x - texW / 2, y - texH / 2, &animFrame,1.0f, 0.0, INT_MAX, INT_MAX, SDL_FLIP_HORIZONTAL);
	}
	
}

bool Player::CleanUp()
{
	LOG("Cleanup player");
	Engine::GetInstance().textures->UnLoad(texture);
	Engine::GetInstance().physics->DeletePhysBody(pbody);
	return true;
}

// L08 TODO 6: Define OnCollision function for the player. 
void Player::OnCollision(PhysBody* physA, PhysBody* physB) {
	switch (physB->ctype)
	{
	case ColliderType::PLATFORM:
	{ 
		LOG("Collision PLATFORM");
		float yVel = Engine::GetInstance().physics->GetYVelocity(pbody);

		if (yVel >= 0.0f) {
			onGround = true;
		}

		break;

		//if (!onGround && yVel > 0)
		//{
		//	// Comprueba si ya estábamos en un estado de caída
		//	if (currentState == PlayerState::JUMP_FALL || currentState == PlayerState::MOVING || currentState == PlayerState::IDLE)
		//	{
		//		currentState = PlayerState::LANDING;
		//		anims.SetCurrent("aterrizaje");
		//		onGround = true;
		//	}
		//}
		//break;
	}
	case ColliderType::ITEM:
		LOG("Collision ITEM");
		Engine::GetInstance().audio->PlayFx(pickCoinFxId);
		physB->listener->Destroy();
		break;

	case ColliderType::UNKNOWN:
		LOG("Collision UNKNOWN");
		break;

	default:
		break;
	}
}

void Player::OnCollisionEnd(PhysBody* physA, PhysBody* physB) {
	switch (physB->ctype)
	{
	case ColliderType::PLATFORM:
		LOG("End Collision PLATFORM");
		onGround = false;
		break;
	case ColliderType::ITEM:
		LOG("End Collision ITEM");
		break;
	case ColliderType::UNKNOWN:
		LOG("End Collision UNKNOWN");
		break;
	default:
		break;
	}
}
