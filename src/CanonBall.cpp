#include "CanonBall.h"
#include "Engine.h"
#include "Textures.h"
#include "Render.h"
#include "Physics.h"
#include "Log.h"
#include "EntityManager.h"

CanonBall::CanonBall() : Entity(EntityType::CANONBALL)
{
    name = "CanonBall";
}

CanonBall::~CanonBall() {}

bool CanonBall::Start()
{
	if (pbody != nullptr) return true;

    texture = Engine::GetInstance().textures->Load("Assets/Textures/Pirate Bomb/Sprites/7-Objects/16-Enemy-Cannon/CanonBall.png");

	if (texture)
	{
		Engine::GetInstance().textures->GetSize(texture, texW, texH);
	}
	else
	{
		texW = 16; 
		texH = 16;
	}

	pbody = Engine::GetInstance().physics->CreateCircle((int)initialPos.getX(), (int)initialPos.getY(), texW / 2, bodyType::DYNAMIC);

	pbody->ctype = ColliderType::CANONBALL;
	pbody->listener = this;

	Engine::GetInstance().physics->SetGravityScale(pbody, 0.0f);

	Engine::GetInstance().physics->SetLinearVelocity(pbody, initialVel.getX(), initialVel.getY());

	return true;
}

bool CanonBall::Update(float dt)
{
	if (pbody != nullptr)
	{
		int x, y;
		pbody->GetPosition(x, y);
		position.setX((float)x);
		position.setY((float)y);

		/*if (texture != nullptr) 
		{
			Engine::GetInstance().render->DrawTexture(texture, x - texW / 2, y - texH / 2, nullptr);
		}*/		
	}

	return true;
}

void CanonBall::Draw(float dt)
{
	if (pbody != nullptr && texture != nullptr)
	{
		// Usamos la posición guardada en la entidad (que se actualizó en el Update)
		Engine::GetInstance().render->DrawTexture(texture, (int)position.getX() - texW / 2, (int)position.getY() - texH / 2, nullptr);
	}
}

bool CanonBall::CleanUp()
{
	//Engine::GetInstance().textures->UnLoad(texture);
	Engine::GetInstance().physics->DeletePhysBody(pbody);
	return true;
}

void CanonBall::Configure(Vector2D startPos, Vector2D velocity)
{
	initialPos = startPos;
	initialVel = velocity;
}

void CanonBall::OnCollision(PhysBody* physA, int tagA, PhysBody* physB, int tagB)
{
	PhysBody* other = (physA == pbody) ? physB : physA;

	if (other->ctype == ColliderType::PLATFORM || other->ctype == ColliderType::PLAYER)
	{
		//LOG("Bala ha impactado");
		Destroy();
	}
}

bool CanonBall::Destroy()
{
	//LOG("Destroying item");
	active = false;
	pendingToDelete = true;
	return true;
}