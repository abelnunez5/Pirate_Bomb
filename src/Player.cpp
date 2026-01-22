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
#include "Enemy.h"
#include "Live_Item.h"
#include "bomb_item.h"
#include "JumpExplosion.h"
#include "Bomb.h"
#include "Explosion.h"

#include <algorithm>
#include <cmath>



Player::Player() : Entity(EntityType::PLAYER)
{
	name = "Player";
	pbody = nullptr;
}

Player::~Player() {

}

bool Player::Awake() {

	//L03: TODO 2: Initialize Player parameters
	respawnPosition = Vector2D(96, 96);
    return true;
}

bool Player::Start() {

#define PLAYER_BODY_TAG 1
#define PLAYER_FEET_TAG 2

	// load
	std::unordered_map<int, std::string> aliases = { {0,"idle"},{8,"move"},{16,"preparaSalto?"},{17,"saltoPaArriba"},{20,"caida"},{22,"aterrizaje"} };
	anims.LoadFromTSX("Assets/Textures/Pirate Bomb/Sprites/1-Player-Bomb Guy/1-Player-Bomb Guy.tsx", aliases);
	anims.SetCurrent("idle");

	anims.SetAnimationLoop("preparaSalto?", false);

	anims.SetAnimationLoop("saltoPaArriba", false);
	/*anims.SetAnimationLoop("caida", false);*/

	anims.SetAnimationLoop("aterrizaje", false);

	currentState = PlayerState::IDLE;
	onGround = true;
	canDoubleJump = false;
	groundContacts_ = 0;

	//L03: TODO 2: Initialize Player parameters
	texture = Engine::GetInstance().textures->Load("Assets/Textures/Pirate Bomb/Sprites/1-Player-Bomb Guy/1-Player-Bomb Guy.png");

	// L08 TODO 5: Add physics to the player - initialize physics body
	//Engine::GetInstance().textures->GetSize(texture, texW, texH);
	texW = 58;
	texH = 58;
	pbody = Engine::GetInstance().physics->CreateRectangle((int)position.getX(), (int)position.getY(), 36, 48, bodyType::DYNAMIC, PLAYER_BODY_TAG, 0.0f); // Pasas el tag
	pbody->SetFixedRotation(true);
	pbody->listener = this;
	pbody->ctype = ColliderType::PLAYER;


	int sensorWidth = 30; // Un poco más estrecho que el cuerpo (36)
	int sensorHeight = 5; // Delgado

	// Lo colocamos en la parte de abajo del cuerpo principal
	int sensorOffsetY = (48 / 2) + (sensorHeight / 2);

	Engine::GetInstance().physics->AddSensorFixture(
		pbody,
		sensorWidth,
		sensorHeight,
		0, // Sin offset en X
		sensorOffsetY, // Offset en Y para ponerlo abajo
		PLAYER_FEET_TAG // <- Le pasamos el tag de los pies
	);

	//HUD loads
	hud = Engine::GetInstance().textures->Load("Assets/Textures/Pirate Bomb/Sprites/HUD/hud.png");
	hud_bombs = Engine::GetInstance().textures->Load("Assets/Textures/Pirate Bomb/Sprites/HUD/hud_bombs.png");
	hud_lives = Engine::GetInstance().textures->Load("Assets/Textures/Pirate Bomb/Sprites/HUD/Heart.png");
	//initialize audio effect
	pickCoinFxId = Engine::GetInstance().audio->LoadFx("Assets/Audio/Fx/coin-collision-sound-342335.wav");
	dieFxId = Engine::GetInstance().audio->LoadFx("Assets/Audio/Fx/Retro Swooosh 02.wav");

	if (pbody != nullptr) {
		// 1. Averiguamos cuántas formas tiene el cuerpo (cuerpo + pies = 2 normalmente)
		int shapeCount = b2Body_GetShapeCount(pbody->body);

		// 2. Preparamos un vector para guardar las IDs
		std::vector<b2ShapeId> shapeIds(shapeCount);
		b2Body_GetShapes(pbody->body, shapeIds.data(), shapeCount);

		// 3. Aplicamos el filtro a TODAS las formas del player
		b2Filter filter = b2DefaultFilter();
		filter.categoryBits = 0x0002; // PLAYER (Categoría 2)
		filter.maskBits = 0xFFFF;     // Choca con todo (menos lo que le filtre a él)

		for (int i = 0; i < shapeCount; i++) {
			b2Shape_SetFilter(shapeIds[i], filter);
		}
	}

	return true;
}

bool Player::Update(float dt)
{
	if (isInvulnerable) {
		invulnerabilityTimer -= (dt / 1000.0f); // Restamos segundos
		if (invulnerabilityTimer <= 0) {
			isInvulnerable = false;
		}
	}

	GetPhysicsValues();
	Move();
	Bomb_UP();
	if (Jump())
	{

	}
	else
	{
		if (bombs > 0)
		{
			DoubleJump();
		}
	}
	Teleport();
	UpdateState(dt);
	ApplyPhysics();
	//Draw(dt);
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
	//velocity = { 0, velocity.y }; // Reset horizontal velocity by default, this way the player stops when no key is pressed

	if (isGodMode)
	{
		velocity = { 0, 0 };
	}
	else
	{
		velocity = { 0, velocity.y };
	}
}

void Player::Move() {

	if (currentState == PlayerState::LANDING && !isGodMode)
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

	if (isGodMode)
	{
		if (Engine::GetInstance().input->GetKey(SDL_SCANCODE_W) == KEY_REPEAT)
		{
			velocity.y = -speed;
		}
		else if (Engine::GetInstance().input->GetKey(SDL_SCANCODE_S) == KEY_REPEAT)
		{
			velocity.y = speed;
		}
	}
}

void Player::Bomb_UP()
{
	if (Engine::GetInstance().input->GetKey(SDL_SCANCODE_E) == KEY_DOWN && bombs > 0)
	{
		int dir = facingRight ? 1 : -1;
		int px, py;
		pbody->GetPosition(px, py);

		Vector2D spawnPos((float)px + (0 * dir), (float)py - 10);

		auto bombEntity = Engine::GetInstance().entityManager->CreateEntity(EntityType::BOMB);

		if (bombEntity) {
			bombEntity->position = spawnPos;
			bombEntity->Start();
		}

		bombs--;
	}
}

bool Player::Jump() {
	if (isGodMode) return false;

	if (Engine::GetInstance().input->GetKey(SDL_SCANCODE_SPACE) == KEY_DOWN && onGround == true) {
		
		Engine::GetInstance().physics->ApplyLinearImpulseToCenter(pbody, 0.0f, -jumpForce, true);
		
		currentState = PlayerState::JUMP_PREPARE;
		anims.SetCurrent("preparaSalto?");
		onGround = false;
		canDoubleJump = true;
		//groundContacts_ = 0;
		return true;
	}
	return false;
}

bool Player::DoubleJump() {
	if (isGodMode) return false;

	if (Engine::GetInstance().input->GetKey(SDL_SCANCODE_SPACE) == KEY_DOWN && canDoubleJump == true && onGround == false)
	{
		Engine::GetInstance().physics->SetLinearVelocity(pbody, { 0,0 });
		Engine::GetInstance().physics->ApplyLinearImpulseToCenter(pbody, 0.0f, -jumpForce, true);

		int px, py;
		pbody->GetPosition(px, py);

		Vector2D explosionPos((float)px, (float)py + (texH / 2));

		auto explosion = Engine::GetInstance().entityManager->CreateEntity(EntityType::JUMP_EXPLOSION);

		if (explosion != nullptr) {
			explosion->position = explosionPos;
			explosion->Start();
		}

		anims.SetCurrent("preparaSalto?");
		onGround = false;
		canDoubleJump = false;
		groundContacts_ = 0;
		bombs--;
		return true;
	}
	return false;
}

void Player::UpdateState(float dt) {
	if (isGodMode) return;

	float yVel = Engine::GetInstance().physics->GetYVelocity(pbody);

	bool isMoving = (Engine::GetInstance().input->GetKey(SDL_SCANCODE_A) == KEY_REPEAT) || (Engine::GetInstance().input->GetKey(SDL_SCANCODE_D) == KEY_REPEAT);
	// Máquina de estados

	if (currentState == PlayerState::JUMP_FALL && onGround)
	{
		currentState = PlayerState::LANDING;
		anims.SetCurrent("aterrizaje");
	}
	else if (currentState == PlayerState::JUMP_RISE && yVel > 0.1f)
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
}

void Player::ApplyPhysics() {
	// Preserve vertical speed while jumping
	if (onGround == false && !isGodMode) 
	{
		velocity.y = Engine::GetInstance().physics->GetYVelocity(pbody);
	}

	// Aplicar velocidad
	Engine::GetInstance().physics->SetLinearVelocity(pbody, velocity);
}

void Player::Draw(float dt) {

	if (renderable == false) return;

	bool shouldDraw = true;
	if (isInvulnerable) {
		shouldDraw = (SDL_GetTicks() / 100) % 2 == 0;
	}

	anims.Update(dt);

	const SDL_Rect& animFrame = anims.GetCurrentFrame();
	// Update render position using your PhysBody helper
	int x, y;
	pbody->GetPosition(x, y);
	position.setX((float)x);
	position.setY((float)y);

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


	// --- CAMBIO AQUÍ: Envolvemos solo el dibujo del personaje ---
	if (shouldDraw)
	{
		if (facingRight)
		{
			Engine::GetInstance().render->DrawTexture(texture, x - texW / 2, y - texH / 2, &animFrame);
		}
		else
		{
			Engine::GetInstance().render->DrawTexture(texture, x - texW / 2, y - texH / 2, &animFrame, 1.0f, 0.0, INT_MAX, INT_MAX, SDL_FLIP_HORIZONTAL);
		}
	}
}

bool Player::CleanUp()
{
	LOG("Cleanup player");
	Engine::GetInstance().textures->UnLoad(texture);
	if (pbody != nullptr) {
		Engine::GetInstance().physics->DeletePhysBody(pbody);
		pbody = nullptr;
	}
	return true;
}

// L08 TODO 6: Define OnCollision function for the player. 
void Player::OnCollision(PhysBody* physA, int tagA, PhysBody* physB, int tagB) {
	if (isGodMode) return;

	int playerTag = (physA->ctype == ColliderType::PLAYER) ? tagA : tagB;
	PhysBody* other = (physA->ctype == ColliderType::PLAYER) ? physB : physA;
	int otherTag = (physA->ctype == ColliderType::PLAYER) ? tagB : tagA;

	int boss_lives = 3;

	Live_Item* heart = (Live_Item*)physB->listener;
	Bomb_Item* bomb = (Bomb_Item*)physB->listener;
	Entity* enemyEntity = (Entity*)other->listener;

	// Usamos el 'other' en el switch, como antes
	switch (other->ctype)
	{
	case ColliderType::PLATFORM:
	{
		// Solo reacciona si la colisión ha sido con los pies
		if (playerTag == PLAYER_FEET_TAG)
		{
			//LOG("Collision PLATFORM with FEET");
			
			groundContacts_++;
			onGround = true;
			canDoubleJump = false;
		}
		else if (playerTag == PLAYER_BODY_TAG)
		{

		}
		break;
	}
	case ColliderType::LIVE:
	{
		heart = (Live_Item*)physB->listener;
		if (heart == nullptr || heart->pendingToDelete) break;

		Engine::GetInstance().audio->PlayFx(pickCoinFxId);
		lives++;

		physB->listener = nullptr;

		heart->OnPicked();
	}
	break;
	case ColliderType::BOMB_ITEM:
		bomb = (Bomb_Item*)physB->listener;
		if (bomb == nullptr || bomb->pendingToDelete) break;

		Engine::GetInstance().audio->PlayFx(pickCoinFxId);
		bombs++;
	
		bomb->OnPicked();
		break;

	case ColliderType::DEATH_ZONE:
		//LOG("Collision DEATH_ZONE");
		lives--;
		if (lives <= 0)
		{
			Death();
		}
		else
		{
			pbody->SetPosition((int)respawnPosition.getX(), (int)respawnPosition.getY());
			Engine::GetInstance().physics->SetLinearVelocity(pbody, { 0.0f, 0.0f });
		}
		break;

	case ColliderType::CANONBALL:
		//LOG("Collision CANONBALL");
		if (isInvulnerable) return;

		if (!isGodMode)
		{
			lives--;
			if (lives <= 0)
			{
				Death();
			}
			else 
			{	
				isInvulnerable = true;
				invulnerabilityTimer = maxInvulnerabilityTime;

				float pushBack = (facingRight) ? -2.0f : 2.0f;
				Engine::GetInstance().physics->SetLinearVelocity(pbody, { 0, 0 });
				Engine::GetInstance().physics->ApplyLinearImpulseToCenter(pbody, pushBack, -3.0f, true);
			}
		}
		break;
	case ColliderType::ENEMY:
		//LOG("Collision ENEMY");
		// Si el enemigo ya está muerto, no hacemos nada
		if (enemyEntity != nullptr && enemyEntity->pendingToDelete)
		{
			return;
		}

		if (playerTag == PLAYER_FEET_TAG && otherTag == ENEMY_HEAD_TAG)
		{
			// Has pisado la cabeza
			if (enemyEntity != nullptr) {
				enemyEntity->pendingToDelete = true;
			}

			// Rebote
			Engine::GetInstance().physics->SetLinearVelocity(pbody, { velocity.x, 0 });
			Engine::GetInstance().physics->ApplyLinearImpulseToCenter(pbody, 0.0f, -jumpForce * 0.8f, true);
		}
		else
		{
			if (isInvulnerable) return;

			lives--;
			if (lives <= 0)
			{
				Death();
			}
			else 
			{
				isInvulnerable = true;
				invulnerabilityTimer = maxInvulnerabilityTime;

				float pushBack = (facingRight) ? -2.0f : 2.0f;
				Engine::GetInstance().physics->SetLinearVelocity(pbody, { 0, 0 });
				Engine::GetInstance().physics->ApplyLinearImpulseToCenter(pbody, pushBack, -3.0f, true);
			}
		}
		break;
	case ColliderType::BOMB:
		break;
	case ColliderType::EXPLOSION:
		if (isInvulnerable) return;

		lives--;
		if (lives <= 0)
		{
			Death();
		}
		else
		{
			isInvulnerable = true;
			invulnerabilityTimer = maxInvulnerabilityTime;

			float pushBack = (facingRight) ? -2.0f : 2.0f;
			Engine::GetInstance().physics->SetLinearVelocity(pbody, { 0, 0 });
			Engine::GetInstance().physics->ApplyLinearImpulseToCenter(pbody, pushBack, -3.0f, true);
		}
		break;
	case ColliderType::UNKNOWN:
		//LOG("Collision UNKNOWN");
		break;
	case ColliderType::BOSS:
		if (enemyEntity != nullptr && enemyEntity->pendingToDelete) return;

		if (playerTag == PLAYER_FEET_TAG && otherTag == ENEMY_HEAD_TAG)
		{
			// 1. Convertimos la entidad genérica al tipo específico del Boss para acceder a sus vidas
			Pickle_boss* boss = (Pickle_boss*)enemyEntity;

			if (boss != nullptr)
			{
				// 2. Restamos vida a la variable DE LA CLASE, no a una local
				boss->lives--;

				// LOG para ver en consola si funciona
				LOG("Boss Hit! Vidas restantes: %d", boss->lives);

				// 3. Comprobamos si ha muerto
				if (boss->lives <= 0) {
					
					boss->pendingToDelete = true;
					Engine::GetInstance().scene->ChangeScene(SceneID::VICTORY_SCREEN);
				}
			}

			// Rebote del jugador
			Engine::GetInstance().physics->SetLinearVelocity(pbody, { velocity.x, 0 });
			Engine::GetInstance().physics->ApplyLinearImpulseToCenter(pbody, 0.0f, -jumpForce * 0.8f, true);
		}
		else
		{
			// Lógica de daño al jugador (igual que antes)
			if (isInvulnerable) return;

			lives--;
			if (lives <= 0) Death();
			else
			{
				isInvulnerable = true;
				invulnerabilityTimer = maxInvulnerabilityTime;
				float pushBack = (facingRight) ? -2.0f : 2.0f;
				Engine::GetInstance().physics->SetLinearVelocity(pbody, { 0, 0 });
				Engine::GetInstance().physics->ApplyLinearImpulseToCenter(pbody, pushBack, -3.0f, true);
			}
		}
		break;
	default:
		break;
	}
}

void Player::OnCollisionEnd(PhysBody* physA, int tagA, PhysBody* physB, int tagB) {
	if (isGodMode) return;

	int playerTag = (physA->ctype == ColliderType::PLAYER) ? tagA : tagB;
	PhysBody* other = (physA->ctype == ColliderType::PLAYER) ? physB : physA;

	switch (other->ctype)
	{
	case ColliderType::PLATFORM:
		if (playerTag == PLAYER_FEET_TAG)
		{
			//LOG("End Collision PLATFORM with FEET");
			if (groundContacts_ > 0) {
				groundContacts_--;
			}
			if (groundContacts_ == 0) {
				onGround = false;
				canDoubleJump = true;
			}
		}
		break;
	case ColliderType::ITEM:
		//LOG("End Collision ITEM");
		break;
	case ColliderType::UNKNOWN:
		//LOG("End Collision UNKNOWN");
		break;
	default:
		break;
	}	
}

void Player::ToggleGodMode()
{
	isGodMode = !isGodMode;

	if (isGodMode)
	{
		Engine::GetInstance().physics->SetBodyType(pbody, bodyType::KINEMATIC);
		LOG("God Mode ON");
	}
	else
	{
		Engine::GetInstance().physics->SetBodyType(pbody, bodyType::DYNAMIC);
		LOG("God Mode OFF");
	}
}

void Player::DrawHUD()
{
	// Draw HUD
	SDL_Rect hudRect = { 0, 0, 200, 109 };
	SDL_Rect livesRect = { 0, 0, 22, 19 };
	SDL_Rect bombsRect = { 0, 0, 26, 23 };
	Engine::GetInstance().render->DrawTexture(hud, 10, 10, &hudRect, 0.0f);

	if (lives >= 3) {
		lives = 3;
	}
	for (int i = 0; i < lives; i++)
	{
		int posX = 73 + (i * 26);
		Engine::GetInstance().render->DrawTexture(hud_lives, posX, 24, &livesRect, 0.0f);
	}
	
	if (bombs >= 3)
	{
		bombs = 3;
	}
	for (int i = 0; i < bombs; i++)
	{
		int posX = 70 + (i * 27.25f);
		Engine::GetInstance().render->DrawTexture(hud_bombs, posX, 61, &bombsRect, 0.0f);
	}
}


Vector2D Player::GetPosition() {
	int x, y;
	pbody->GetPosition(x, y);
	// Adjust for center
	return Vector2D((float)x - texW / 2, (float)y - texH / 2);
}

void Player::SetPosition(Vector2D pos) {
	position = pos;
	respawnPosition = pos;

	if (pbody != nullptr)
	{
		pbody->SetPosition((int)pos.getX(), (int)pos.getY());
	}
}

void Player::SetRespawnPosition(Vector2D pos)
{
	respawnPosition = pos;
	LOG("Checkpoint reached! New respawn: %f, %f", pos.getX(), pos.getY());
}

void Player::Death()
{	
	Engine::GetInstance().audio->PlayFx(dieFxId);

	Engine::GetInstance().scene->ChangeScene(SceneID::DEATH_SCREEN);
}


bool Player::Destroy() {
	return true;
}



