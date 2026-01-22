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

	std::unordered_map<int, std::string> aliases = { {0,"giro"},{8,"idle"},{16,"preparaSalto?"},{17,"saltoPaArriba"},{20,"caida"},{22,"aterrizaje"}, {24, "daño"}, {29,"daño_suelo"}, {32,"llora_suelo"}, {35,"ataque"}, {42,"escupe"} };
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
	pbody = Engine::GetInstance().physics->CreateRectangle((int)position.getX(), (int)position.getY() + 2, 36, 54, bodyType::DYNAMIC, 1, 0.0f);
	pbody->SetFixedRotation(true);
	pbody->listener = this;
	pbody->ctype = ColliderType::ENEMY;

	int headSensorW = 36;
	int headSensorH = 15;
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

	if (pbody != nullptr) {
		int shapeCount = b2Body_GetShapeCount(pbody->body);
		std::vector<b2ShapeId> shapeIds(shapeCount);
		b2Body_GetShapes(pbody->body, shapeIds.data(), shapeCount);

		b2Filter filter = b2DefaultFilter();
		filter.categoryBits = 0x0008;
		filter.maskBits = 0x0001 | 0x0002 | 0x0008;

		for (int i = 0; i < shapeCount; i++) {
			b2Shape_SetFilter(shapeIds[i], filter);
		}
	}
	// ------------------------------------------------------

	return true;
}

bool Pickle::Update(float dt) {

	SDL_Rect enemyRect = { (int)position.getX(), (int)position.getY(), texW, texH };

	bool isVisible = Engine::GetInstance().render->IsOnScreen(enemyRect);

	if (isVisible) {

		pathfindingTimer += dt;
		if (pathfindingTimer >= timeBetweenPathfinding)
		{
			pathfinding();
			pathfindingTimer = 0.0f;
		}

		GetPhysicsValues();
		updateState(dt);
		ApplyPhysics();
	}
	else
	{
		int x, y;
		pbody->GetPosition(x, y);
		position.setX((float)x);
		position.setY((float)y);
	}
	
	int x, y;
	pbody->GetPosition(x, y);
	position.setX((float)x);
	position.setY((float)y);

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
	{
		// Actualizamos cooldown
		if (jumpCooldown > 0) jumpCooldown -= dt;

		//posiciones
		Vector2D myTile = Engine::GetInstance().map->WorldToMap((int)position.getX(), (int)position.getY());
		Vector2D playerPos = Engine::GetInstance().scene->GetPlayerPosition();
		Vector2D targetTile = Engine::GetInstance().map->WorldToMap((int)playerPos.getX(), (int)playerPos.getY());

		//en pixeles
		float pixelDistX = abs(playerPos.getX() - position.getX());
		float pixelDistY = abs(playerPos.getY() - position.getY());

		//hacer el Pathfinding
		Engine::GetInstance().map->pathfinding->ResetPath(myTile);
		Engine::GetInstance().map->pathfinding->PropagateAStar(ASTAR_HEURISTICS::MANHATTAN);
		std::list<Vector2D>& path = Engine::GetInstance().map->pathfinding->pathTiles;

		// Variables de movimiento
		float targetX = position.getX(); 
		bool shouldMove = false;

		if (pixelDistX < 100.0f && pixelDistY < 64.0f)
		{
			targetX = playerPos.getX();
			shouldMove = true;
		}
		else if (path.size() > 1)
		{
			auto it = path.begin();
			std::advance(it, 1);
			Vector2D nextTile = *it;

			if (nextTile == targetTile) {
				targetX = playerPos.getX();
			}
			else {
				Vector2D nextPosWorld = Engine::GetInstance().map->MapToWorld((int)nextTile.getX(), (int)nextTile.getY());
				targetX = nextPosWorld.getX() + 32;
			}
			shouldMove = true;
		}

		if (shouldMove)
		{
			if (position.getX() < targetX - 2) {
				velocity.x = speed;
				facingRight = true;
				anims.SetCurrent("idle");
			}
			else if (position.getX() > targetX + 2) {
				velocity.x = -speed;
				facingRight = false;
				anims.SetCurrent("idle");
			}
			else {
				velocity.x = 0;
			}
		}
		else {
			velocity.x = 0;
			anims.SetCurrent("idle");
		}
		if (path.size() > 1 && onGround && jumpCooldown <= 0.0f)
		{
			auto it = path.begin();
			std::advance(it, 1);
			Vector2D nextTile = *it;

			bool pathGoesUp = (nextTile.getY() < myTile.getY());
			bool pathGoesDown = (nextTile.getY() > myTile.getY());

			int lookAheadX = facingRight ? (int)position.getX() + 30 : (int)position.getX() - 30;
			bool isGroundAhead = Engine::GetInstance().map->IsTileSolid(lookAheadX, (int)position.getY() + 40);
			bool isWallAhead = Engine::GetInstance().map->IsTileSolid(lookAheadX, (int)position.getY());

			if (pathGoesUp || isWallAhead || (!isGroundAhead && !pathGoesDown))
			{
				Engine::GetInstance().physics->ApplyLinearImpulseToCenter(pbody, 0.0f, -jumpForce, true);
				onGround = false;
				anims.SetCurrent("preparaSalto?");
				jumpCooldown = 1000.0f;
			}
		}
		break;
	}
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
	case ColliderType::DEATH_ZONE:
	{
		LOG("Sa matao");
		Destroy();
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

void Pickle::pathfinding() {
	Vector2D playerPos = Engine::GetInstance().scene->GetPlayerPosition();
	Vector2D myPos = position;

	Vector2D playerTile = Engine::GetInstance().map->WorldToMap((int)playerPos.getX(), (int)playerPos.getY());
	Vector2D myTile = Engine::GetInstance().map->WorldToMap((int)myPos.getX(), (int)myPos.getY());

	int distance = myTile.distanceManhattan(playerTile);

	int detectionRange = 5; // Tiles de distancia

	if (distance <= detectionRange && currentState == PickleState::IDLE) {
		currentState = PickleState::CHASING;
	}
	else if (distance > detectionRange * 1.5 && currentState == PickleState::CHASING) {
		currentState = PickleState::IDLE;
	}
}

bool Pickle::Destroy()
{
	//LOG("Destroying item");
	active = false;
	pendingToDelete = true;
	return true;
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
	int headSensorH = 7;
	int headOffsetY = -10 - (headSensorH / 2);

	Engine::GetInstance().physics->AddSensorFixture(
		pbody,
		headSensorW,
		headSensorH,
		0,
		headOffsetY,
		ENEMY_HEAD_TAG
	);

	if (pbody != nullptr) {

		int shapeCount = b2Body_GetShapeCount(pbody->body);

		std::vector<b2ShapeId> shapeIds(shapeCount);
		b2Body_GetShapes(pbody->body, shapeIds.data(), shapeCount);

		b2Filter filter = b2DefaultFilter();
		filter.categoryBits = 0x0008;
		filter.maskBits = 0x0001 | 0x0002 | 0x0008;

		for (int i = 0; i < shapeCount; i++) {
			b2Shape_SetFilter(shapeIds[i], filter);
		}
	}


	return true;
}

bool Whale::Update(float dt) {
	SDL_Rect enemyRect = { (int)position.getX(), (int)position.getY(), texW, texH };

	bool isVisible = Engine::GetInstance().render->IsOnScreen(enemyRect);

	if (isVisible) 
	{
		pathfindingTimer += dt;
		if (pathfindingTimer >= timeBetweenPathfinding) 
		{
			pathfinding();
			pathfindingTimer = 0.0f;
		}
		GetPhysicsValues();
		updateState(dt);
		ApplyPhysics();
	}
	else
	{
		int x, y;
		pbody->GetPosition(x, y);
		position.setX((float)x);
		position.setY((float)y);
	}

	int x, y;
	pbody->GetPosition(x, y);
	position.setX((float)x);
	position.setY((float)y);

	return true;
}

void Whale::pathfinding() {
	// Obtenemos posiciones del jugador y de la ballena en tiles
	Vector2D playerPos = Engine::GetInstance().scene->GetPlayerPosition();
	Vector2D playerTile = Engine::GetInstance().map->WorldToMap((int)playerPos.getX(), (int)playerPos.getY());
	Vector2D myTile = Engine::GetInstance().map->WorldToMap((int)position.getX(), (int)position.getY());

	// Calculamos la distancia Manhattan (suma de diferencia X e Y)
	int distance = myTile.distanceManhattan(playerTile);

	// Si el jugador entra en el rango (8 casillas), perseguimos
	if (distance <= (int)detectionRange && currentState == WhaleStates::IDLE) {
		currentState = WhaleStates::CHASING;
	}
	// Si el jugador se aleja más de 12 casillas (rango * 1.5), volvemos a patrullar
	else if (distance > (int)detectionRange * 1.5f && currentState == WhaleStates::CHASING) {
		currentState = WhaleStates::IDLE;
	}
}

void Whale::GetPhysicsValues() {
	//velocity = Engine::GetInstance().physics->GetLinearVelocity(pbody);

	//// Forzamos Y a 0 para que siempre se mantenga a la misma altura (vuelo horizontal)
	//velocity = { 0, 0 };
	velocity.x = 0;
	velocity.y = 0;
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
	Vector2D myTile = Engine::GetInstance().map->WorldToMap((int)position.getX(), (int)position.getY());
	Vector2D playerPos = Engine::GetInstance().scene->GetPlayerPosition();

	float deltaX, deltaY, pixelDist;

	std::list<Vector2D>& path = Engine::GetInstance().map->pathfinding->pathTiles;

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
	case Whale::WhaleStates::CHASING:
		playerPos = Engine::GetInstance().scene->GetPlayerPosition();

		// 2. Calculamos la distancia real en píxeles para saber si estamos en rango de ataque
		 deltaX = playerPos.getX() - position.getX();
		 deltaY = playerPos.getY() - position.getY();
		 pixelDist = sqrt(deltaX * deltaX + deltaY * deltaY);

		float targetX, targetY;

		// 3. Lógica de "Cierre de distancia": Si está muy cerca, ignora los tiles y va directo al jugador
		if (pixelDist < 40.0f) { // Ajusta este valor (40px) según el tamaño de tu ballena
			targetX = playerPos.getX();
			targetY = playerPos.getY();
		}
		else {
			// Si está lejos, usamos el Pathfinding A* para evitar paredes del mapa
			myTile = Engine::GetInstance().map->WorldToMap((int)position.getX(), (int)position.getY());
			Engine::GetInstance().map->pathfinding->ResetPath(myTile);
			Engine::GetInstance().map->pathfinding->PropagateAStar(ASTAR_HEURISTICS::MANHATTAN);
			path = Engine::GetInstance().map->pathfinding->pathTiles;

			if (path.size() > 1) {
				auto it = path.begin();
				std::advance(it, 1);
				Vector2D nextPosWorld = Engine::GetInstance().map->MapToWorld((int)it->getX(), (int)it->getY());
				targetX = nextPosWorld.getX() + 16; // Apuntamos al centro del tile
				targetY = nextPosWorld.getY() + 16;
			}
			else {
				targetX = playerPos.getX();
				targetY = playerPos.getY();
			}
		}

		if (position.getX() < targetX - 2) {
			velocity.x = speed;
			facingRight = true;
		}
		else if (position.getX() > targetX + 2) {
			velocity.x = -speed;
			facingRight = false;
		}

		if (position.getY() < targetY - 2) {
			velocity.y = speed;
		}
		else if (position.getY() > targetY + 2) {
			velocity.y = -speed;
		}

		if (pixelDist < 40.0f) {
			anims.SetCurrent("ataque?"); 
		}
		else {
			anims.SetCurrent("idle"); 
		}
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


//PICKLE BOSS CODE 

Pickle_boss::Pickle_boss() : Entity(EntityType::BOSS)
{
	name = "Boss";
	pbody = nullptr;
}

Pickle_boss::~Pickle_boss() {

}

bool Pickle_boss::Awake() {

	return true;
}

bool Pickle_boss::Start() {

	if (pbody != nullptr) return true;

	std::unordered_map<int, std::string> aliases = { {0,"giro"},{8,"idle"},{16,"preparaSalto?"},{17,"saltoPaArriba"},{20,"caida"},{22,"aterrizaje"}, {24, "daño"}, {29,"daño_suelo"}, {32,"llora_suelo"}, {35,"ataque"}, {42,"escupe"} };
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
	pbody = Engine::GetInstance().physics->CreateRectangle((int)position.getX(), (int)position.getY() + 2, 36, 54, bodyType::DYNAMIC, 1, 0.0f);
	pbody->SetFixedRotation(true);
	pbody->listener = this;
	pbody->ctype = ColliderType::BOSS;

	int headSensorW = 36;
	int headSensorH = 15;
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

	if (pbody != nullptr) {
		int shapeCount = b2Body_GetShapeCount(pbody->body);
		std::vector<b2ShapeId> shapeIds(shapeCount);
		b2Body_GetShapes(pbody->body, shapeIds.data(), shapeCount);

		b2Filter filter = b2DefaultFilter();
		filter.categoryBits = 0x0008;
		filter.maskBits = 0x0001 | 0x0002 | 0x0008;

		for (int i = 0; i < shapeCount; i++) {
			b2Shape_SetFilter(shapeIds[i], filter);
		}
	}
	// ------------------------------------------------------

	return true;
}

bool Pickle_boss::Update(float dt) {

	SDL_Rect enemyRect = { (int)position.getX(), (int)position.getY(), texW, texH };

	bool isVisible = Engine::GetInstance().render->IsOnScreen(enemyRect);

	if (isVisible) {

		pathfindingTimer += dt;
		if (pathfindingTimer >= timeBetweenPathfinding)
		{
			pathfinding();
			pathfindingTimer = 0.0f;
		}

		GetPhysicsValues();
		updateState(dt);
		ApplyPhysics();
	}
	else
	{
		int x, y;
		pbody->GetPosition(x, y);
		position.setX((float)x);
		position.setY((float)y);
	}

	int x, y;
	pbody->GetPosition(x, y);
	position.setX((float)x);
	position.setY((float)y);

	return true;
}

void Pickle_boss::GetPhysicsValues() {
	// Read current velocity
	velocity = Engine::GetInstance().physics->GetLinearVelocity(pbody);
	velocity = { 0, velocity.y };
}

void Pickle_boss::Move() {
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

	if (currentState == PickleState::IDLE && facingRight)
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

void Pickle_boss::ApplyPhysics() {
	if (onGround == false)
	{
		velocity.y = Engine::GetInstance().physics->GetYVelocity(pbody);
	}
	// Aplicar velocidad
	Engine::GetInstance().physics->SetLinearVelocity(pbody, velocity);
}

void Pickle_boss::updateState(float dt)
{
	switch (currentState)
	{
	case Pickle_boss::PickleState::IDLE:
		Move();
		break;
	case Pickle_boss::PickleState::JUMP_PREPARE:
		break;
	case Pickle_boss::PickleState::JUMP_RISE:
		break;
	case Pickle_boss::PickleState::JUMP_FALL:
		break;
	case Pickle_boss::PickleState::LANDING:
		break;
	case Pickle_boss::PickleState::GIRO:
		anims.SetCurrent("giro");
		if (anims.HasCurrentAnimationFinished())
		{
			facingRight = !facingRight; // Cambiamos dirección
			currentState = PickleState::IDLE; // Volvemos a estado IDLE después de girar
		}

		break;
	case Pickle_boss::PickleState::ATAQUE:
		anims.SetCurrent("ataque");
		break;
	case Pickle_boss::PickleState::CHASING:
	{
		// Actualizamos cooldown
		if (jumpCooldown > 0) jumpCooldown -= dt;

		//posiciones
		Vector2D myTile = Engine::GetInstance().map->WorldToMap((int)position.getX(), (int)position.getY());
		Vector2D playerPos = Engine::GetInstance().scene->GetPlayerPosition();
		Vector2D targetTile = Engine::GetInstance().map->WorldToMap((int)playerPos.getX(), (int)playerPos.getY());

		//en pixeles
		float pixelDistX = abs(playerPos.getX() - position.getX());
		float pixelDistY = abs(playerPos.getY() - position.getY());

		//hacer el Pathfinding
		Engine::GetInstance().map->pathfinding->ResetPath(myTile);
		Engine::GetInstance().map->pathfinding->PropagateAStar(ASTAR_HEURISTICS::MANHATTAN);
		std::list<Vector2D>& path = Engine::GetInstance().map->pathfinding->pathTiles;

		// Variables de movimiento
		float targetX = position.getX();
		bool shouldMove = false;

		if (pixelDistX < 100.0f && pixelDistY < 64.0f)
		{
			targetX = playerPos.getX();
			shouldMove = true;
		}
		else if (path.size() > 1)
		{
			auto it = path.begin();
			std::advance(it, 1);
			Vector2D nextTile = *it;

			if (nextTile == targetTile) {
				targetX = playerPos.getX();
			}
			else {
				Vector2D nextPosWorld = Engine::GetInstance().map->MapToWorld((int)nextTile.getX(), (int)nextTile.getY());
				targetX = nextPosWorld.getX() + 32;
			}
			shouldMove = true;
		}

		if (shouldMove)
		{
			if (position.getX() < targetX - 2) {
				velocity.x = speed;
				facingRight = true;
				anims.SetCurrent("idle");
			}
			else if (position.getX() > targetX + 2) {
				velocity.x = -speed;
				facingRight = false;
				anims.SetCurrent("idle");
			}
			else {
				velocity.x = 0;
			}
		}
		else {
			velocity.x = 0;
			anims.SetCurrent("idle");
		}
		if (path.size() > 1 && onGround && jumpCooldown <= 0.0f)
		{
			auto it = path.begin();
			std::advance(it, 1);
			Vector2D nextTile = *it;

			bool pathGoesUp = (nextTile.getY() < myTile.getY());
			bool pathGoesDown = (nextTile.getY() > myTile.getY());

			int lookAheadX = facingRight ? (int)position.getX() + 30 : (int)position.getX() - 30;
			bool isGroundAhead = Engine::GetInstance().map->IsTileSolid(lookAheadX, (int)position.getY() + 40);
			bool isWallAhead = Engine::GetInstance().map->IsTileSolid(lookAheadX, (int)position.getY());

			if (pathGoesUp || isWallAhead || (!isGroundAhead && !pathGoesDown))
			{
				Engine::GetInstance().physics->ApplyLinearImpulseToCenter(pbody, 0.0f, -jumpForce, true);
				onGround = false;
				anims.SetCurrent("preparaSalto?");
				jumpCooldown = 1000.0f;
			}
		}
		break;
	}
	case Pickle_boss::PickleState::DAÑO:
		anims.SetCurrent("daño");
		break;
	case Pickle_boss::PickleState::DAÑO_SUELO:
		break;
	case Pickle_boss::PickleState::SUELO_LLORA:
		break;
	case Pickle_boss::PickleState::ESCUPE:
		break;
	default:
		break;
	}
}

void Pickle_boss::Draw(float dt) {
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

bool Pickle_boss::CleanUp() {
	LOG("Cleanup Pickle");
	Engine::GetInstance().textures->UnLoad(texture);
	if (pbody != nullptr) {
		Engine::GetInstance().physics->DeletePhysBody(pbody);
		pbody = nullptr;
	}
	return true;
}

void Pickle_boss::OnCollision(PhysBody* physA, int tagA, PhysBody* physB, int tagB) {
	PhysBody* other = (physA == pbody) ? physB : physA;
	switch (other->ctype)
	{
	case ColliderType::PLATFORM:
	{
		onGround = true;
	}
	break;
	case ColliderType::DEATH_ZONE:
	{
		LOG("Sa matao");
		Destroy();
	}
	break;
	default:
		break;
	}
}

void Pickle_boss::OnCollisionEnd(PhysBody* physA, int tagA, PhysBody* physB, int tagB) {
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

void Pickle_boss::pathfinding() {
	Vector2D playerPos = Engine::GetInstance().scene->GetPlayerPosition();
	Vector2D myPos = position;

	Vector2D playerTile = Engine::GetInstance().map->WorldToMap((int)playerPos.getX(), (int)playerPos.getY());
	Vector2D myTile = Engine::GetInstance().map->WorldToMap((int)myPos.getX(), (int)myPos.getY());

	int distance = myTile.distanceManhattan(playerTile);

	int detectionRange = 5; // Tiles de distancia

	if (distance <= detectionRange && currentState == PickleState::IDLE) {
		currentState = PickleState::CHASING;
	}
	else if (distance > detectionRange * 1.5 && currentState == PickleState::CHASING) {
		currentState = PickleState::IDLE;
	}
}

bool Pickle_boss::Destroy()
{
	//LOG("Destroying item");
	active = false;
	pendingToDelete = true;
	return true;
}

