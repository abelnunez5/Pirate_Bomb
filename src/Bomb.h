#pragma once
#include "Entity.h"
#include "Physics.h"
#include "Animation.h"


class Bomb : public Entity
{
public:
	Bomb();
	virtual ~Bomb();

	bool Awake();
	bool Start();
	bool Update(float dt);
	bool CleanUp();

private:
	int numBomb = 0;

};


class Bomb_Item : public Entity
{
public:
	Bomb_Item();
	virtual ~Bomb_Item();

	bool Awake();
	bool Start();
	bool Update(float dt);
	bool CleanUp();

private:
	int numBomb = 0;
};
