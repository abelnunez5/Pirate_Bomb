#pragma once
#include "Entity.h"
#include "Animation.h"
#include <box2d/box2d.h>
#include <SDL3/SDL.h>

class Live_Item : public Entity
{
public:

	Live_Item();
	virtual ~Live_Item();

	bool Awake();

	bool Start();

	bool Update(float dt);

	bool CleanUp();

	bool Destroy();

	void OnPicked();

private:
	SDL_Texture* texture;
	AnimationSet anims;
	int texW, texH;
	bool active = true;
	bool isPicked = false;
	PhysBody* pbody;
};

