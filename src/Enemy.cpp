#include "Enemy.h"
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
#include "Player.h"

#include <algorithm>
#include <cmath>

//PICKLE CODE

Pickle::Pickle() : Entity(EntityType::PICKLE)
{
	name = "Pickle";
	pbody = nullptr;
}

Pickle::~Pickle() {

}

bool Pickle::Awake() {
	
	return true;
}

bool Pickle::Start() {

	if (pbody != nullptr) return true;

	// load tsx with animations
	std::unordered_map<int, std::string> aliases = { {0,"giro"},{8,"idle"},{16,"preparaSalto?"},{17,"saltoPaArriba"},{20,"caida"},{22,"aterrizaje"}, {24, "daño"}, {29,"daño_suelo"}, {32,"llora_suelo"}, {35,"ataque"}, {42,"escupe"}};
	anims.LoadFromTSX("Assets/Textures/Pirate Bomb/Sprites/3-Enemy-Cucumber/EnemyCucumber_SpriteSheet.tsx", aliases);
	anims.SetCurrent("idle");

	anims.SetAnimationLoop("giro", false);

	anims.SetAnimationLoop("preparaSalto?", false);

	anims.SetAnimationLoop("saltoPaArriba", false);

	anims.SetAnimationLoop("aterrizaje", false);

	anims.SetAnimationLoop("daño", false);

	anims.SetAnimationLoop("daño_suelo", false);

	anims.SetAnimationLoop("llora_suelo", false);

	anims.SetAnimationLoop("ataque", false);

	anims.SetAnimationLoop("escupe", false);

	currentState = PickleState::IDLE;
	
	texture = Engine::GetInstance().textures->Load("Assets/Textures/Pirate Bomb/Sprites/3-Enemy-Cucumber/EnemyCucumber_SpriteSheet.png");

	texW = 64;
	texH = 68;
	pbody = Engine::GetInstance().physics->CreateRectangle((int)position.getX(), (int)position.getY()+2, 36, 54, bodyType::DYNAMIC, 1, 0.0f);
	pbody->SetFixedRotation(true);
	pbody->listener = this;
	pbody->ctype = ColliderType::ENEMY;

	int headSensorW = 36;
	int headSensorH = 15; // Altura de la hitbox de la cabeza

	int headOffsetY = -20 - (headSensorH / 2);

	Engine::GetInstance().physics->AddSensorFixture(
		pbody,
		headSensorW,
		headSensorH,
		0,              
		headOffsetY,         
		ENEMY_HEAD_TAG
	);

	onGround = true;

	return true;
}

bool Pickle::Update(float dt) {
	int x, y;
	pbody->GetPosition(x, y);
	position.setX((float)x);
	position.setY((float)y);

	GetPhysicsValues();
	updateState(dt);
	ApplyPhysics();
	Draw(dt);

	return true;
}

void Pickle::GetPhysicsValues() {
	// Read current velocity
	velocity = Engine::GetInstance().physics->GetLinearVelocity(pbody);
	velocity = { 0, velocity.y };
}

void Pickle::Move() {
	// Para detectar el suelo delante del Pickle
	int lookDownY = (int)position.getY() + 24 + 10;
	int lookAheadX;

	if (facingRight)
	{
		// Miramos a la derecha del centro + un margen extra para anticipar la caída
		lookAheadX = (int)position.getX() + 18 + 5;
	}
	else
	{
		// Miramos a la izquierda
		lookAheadX = (int)position.getX() - 18 - 5;
	}

	bool isGroundAhead = Engine::GetInstance().map->IsTileSolid(lookAheadX, lookDownY);

	bool isWallAhead = Engine::GetInstance().map->IsTileSolid(lookAheadX, (int)position.getY());

	if (!isGroundAhead || isWallAhead)
	{
		velocity.x = 0; // Opcional: frenar momentáneamente

		currentState = PickleState::GIRO;
	}

	if (currentState == PickleState::IDLE && facingRight )
	{
		anims.SetCurrent("idle");
		velocity.x = speed;
	}
	else if (currentState == PickleState::IDLE && !facingRight)
	{
		anims.SetCurrent("idle");
		velocity.x = -speed;
	}
}

void Pickle::ApplyPhysics() {
	if (onGround == false)
	{
		velocity.y = Engine::GetInstance().physics->GetYVelocity(pbody);
	}
	// Aplicar velocidad
	Engine::GetInstance().physics->SetLinearVelocity(pbody, velocity);
}

void Pickle::updateState(float dt)
{
	switch (currentState)
	{
	case Pickle::PickleState::IDLE:
		Move();
		break;
	case Pickle::PickleState::JUMP_PREPARE:
		break;
	case Pickle::PickleState::JUMP_RISE:
		break;
	case Pickle::PickleState::JUMP_FALL:
		break;
	case Pickle::PickleState::LANDING:
		break;
	case Pickle::PickleState::GIRO:
		anims.SetCurrent("giro");
		if (anims.HasCurrentAnimationFinished())
		{
			facingRight = !facingRight; // Cambiamos dirección
			currentState = PickleState::IDLE; // Volvemos a estado IDLE después de girar
		}
		
		break;
	case Pickle::PickleState::ATAQUE:
		anims.SetCurrent("ataque");
		break;
	case Pickle::PickleState::CHASING:
		anims.SetCurrent("idle");

		break;
	case Pickle::PickleState::DAÑO:
		anims.SetCurrent("daño");
		break;
	case Pickle::PickleState::DAÑO_SUELO:
		break;
	case Pickle::PickleState::SUELO_LLORA:
		break;
	case Pickle::PickleState::ESCUPE:
		break;
	default:
		break;
	}
}

void Pickle::Draw(float dt) {
	anims.Update(dt);
	const SDL_Rect& animFrame = anims.GetCurrentFrame();
	// Update render position using your PhysBody helper
	int x, y;
	pbody->GetPosition(x, y);
	position.setX((float)x);
	position.setY((float)y);

	if (!facingRight)
	{
		Engine::GetInstance().render->DrawTexture(texture, x - texW / 2, y - texH / 2, &animFrame);
	}
	else
	{
		Engine::GetInstance().render->DrawTexture(texture, x - texW / 2, y - texH / 2, &animFrame, 1.0f, 0.0, INT_MAX, INT_MAX, SDL_FLIP_HORIZONTAL);
	}
	
}

bool Pickle::CleanUp() {
	LOG("Cleanup Pickle");
	Engine::GetInstance().textures->UnLoad(texture);
	if (pbody != nullptr) {
		Engine::GetInstance().physics->DeletePhysBody(pbody);
		pbody = nullptr;
	}
	return true;
}

void Pickle::OnCollision(PhysBody* physA, int tagA, PhysBody* physB, int tagB) {
	PhysBody* other = (physA == pbody) ? physB : physA;
	switch (other->ctype)
	{
	case ColliderType::PLATFORM:
	{
		onGround = true;
	}
	break;
	default:
		break;
	}
}

void Pickle::OnCollisionEnd(PhysBody* physA, int tagA, PhysBody* physB, int tagB) {
	PhysBody* other = (physA == pbody) ? physB : physA;
	switch (other->ctype)
	{
	case ColliderType::PLATFORM:
	{
		onGround = false;
	}
	break;
	default:
		break;
	}
}


//---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
//---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------


//WHALE CODE


Whale::Whale() : Entity(EntityType::WHALE)
{
	name = "Whale";
	pbody = nullptr;
}

Whale::~Whale() {

}

bool Whale::Awake() {

	return true;
}

bool Whale::Start() {

	if (pbody != nullptr) return true;

	// load tsx with animations
	std::unordered_map<int, std::string> aliases = { {0,"giro"},{13,"idle"},{31,"ataque?"},{44,"daño1"},{48,"daño2"},{51,"findaño?"} };

	anims.LoadFromTSX("Assets/Textures/Pirate Bomb/Sprites/6-Enemy-Whale/EnemyWhale_SpriteSheet.tsx", aliases);
	anims.SetCurrent("idle");

	anims.SetAnimationLoop("giro", false);

	anims.SetAnimationLoop("daño1", false);

	anims.SetAnimationLoop("daño2", false);

	anims.SetAnimationLoop("findaño?", false);

	currentState = WhaleStates::IDLE;

	texture = Engine::GetInstance().textures->Load("Assets/Textures/Pirate Bomb/Sprites/6-Enemy-Whale/EnemyWhale_SpriteSheet.png");
	

	texW = 64;
	texH = 40;
	pbody = Engine::GetInstance().physics->CreateRectangle((int)position.getX(), (int)position.getY(), 50, 25, bodyType::KINEMATIC, 1, 0.0f);
	pbody->SetFixedRotation(true);
	pbody->listener = this;
	pbody->ctype = ColliderType::ENEMY;

	int headSensorW = 45;
	int headSensorH = 7; // Altura de la hitbox de la cabeza

	int headOffsetY = -10 - (headSensorH / 2);

	Engine::GetInstance().physics->AddSensorFixture(
		pbody,
		headSensorW,
		headSensorH,
		0,
		headOffsetY,
		ENEMY_HEAD_TAG
	);

	return true;
}

bool Whale::Update(float dt) {
	int x, y;
	pbody->GetPosition(x, y);
	position.setX((float)x);
	position.setY((float)y);

	GetPhysicsValues();
	updateState(dt);
	ApplyPhysics();
	Draw(dt);

	return true;
}

void Whale::GetPhysicsValues() {
	velocity = Engine::GetInstance().physics->GetLinearVelocity(pbody);

	// Forzamos Y a 0 para que siempre se mantenga a la misma altura (vuelo horizontal)
	velocity = { 0, 0 };
}

void Whale::Move() {

	int lookAheadX;

	if (facingRight)
	{
		// Miramos a la derecha del centro + un margen extra para anticipar la caída
		lookAheadX = (int)position.getX() + 18 + 5;
	}
	else
	{
		// Miramos a la izquierda
		lookAheadX = (int)position.getX() - 18 - 5;
	}

	bool isWallAhead = Engine::GetInstance().map->IsTileSolid(lookAheadX, (int)position.getY());

	if (isWallAhead)
	{
		velocity.x = 0; // Opcional: frenar momentáneamente

		currentState = WhaleStates::GIRO;
	}

	if (currentState == WhaleStates::IDLE && facingRight)
	{
		anims.SetCurrent("idle");
		velocity.x = speed;
	}
	else if (currentState == WhaleStates::IDLE && !facingRight)
	{
		anims.SetCurrent("idle");
		velocity.x = -speed;
	}
}

void Whale::ApplyPhysics() {
	Engine::GetInstance().physics->SetLinearVelocity(pbody, velocity);
}

void Whale::updateState(float dt)
{
	switch (currentState)
	{
	case Whale::WhaleStates::IDLE:
		Move();
		break;
	case Whale::WhaleStates::GIRO:
		anims.SetCurrent("giro");
		if (anims.HasCurrentAnimationFinished())
		{
			facingRight = !facingRight; // Cambiamos dirección
			currentState = WhaleStates::IDLE; // Volvemos a estado IDLE después de girar
		}
		break;
	case Whale::WhaleStates::DAÑO1:
		anims.SetCurrent("daño1");
		break;
	case Whale::WhaleStates::DAÑO2:
		anims.SetCurrent("daño2");
		break;
	case Whale::WhaleStates::FINDAÑO:
		anims.SetCurrent("findaño?");
		break;
	default:
		break;
	}
}

void Whale::Draw(float dt) {
	anims.Update(dt);
	const SDL_Rect& animFrame = anims.GetCurrentFrame();
	// Update render position using your PhysBody helper
	int x, y;
	pbody->GetPosition(x, y);
	position.setX((float)x);
	position.setY((float)y);

	if (!facingRight)
	{
		Engine::GetInstance().render->DrawTexture(texture, x - texW / 2, y - texH / 2, &animFrame);
	}
	else
	{
		Engine::GetInstance().render->DrawTexture(texture, x - texW / 2, y - texH / 2, &animFrame, 1.0f, 0.0, INT_MAX, INT_MAX, SDL_FLIP_HORIZONTAL);
	}

}

bool Whale::CleanUp() {
	LOG("Cleanup Whale");
	Engine::GetInstance().textures->UnLoad(texture);
	if (pbody != nullptr) {
		Engine::GetInstance().physics->DeletePhysBody(pbody);
		pbody = nullptr;
	}
	return true;
}

void Whale::OnCollision(PhysBody* physA, int tagA, PhysBody* physB, int tagB) {
	PhysBody* other = (physA == pbody) ? physB : physA;
	switch (other->ctype)
	{
	case ColliderType::PLATFORM:
	{

	}
	break;
	default:
		break;
	}
}

void Whale::OnCollisionEnd(PhysBody* physA, int tagA, PhysBody* physB, int tagB) {
	PhysBody* other = (physA == pbody) ? physB : physA;
	switch (other->ctype)
	{
	case ColliderType::PLATFORM:
	{
	}
	break;
	default:
		break;
	}
}