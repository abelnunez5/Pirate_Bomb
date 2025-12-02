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



Pickle::Pickle() : Entity(EntityType::ENEMY)
{
	name = "Pickle";
}

Pickle::~Pickle() {

}

bool Pickle::Awake() {
	
	return true;
}

bool Pickle::Start() {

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

	if (!isGroundAhead)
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
	Engine::GetInstance().physics->DeletePhysBody(pbody);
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


