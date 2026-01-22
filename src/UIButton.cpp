#include "UIButton.h"
#include "Render.h"
#include "Engine.h"
#include "Textures.h"
#include "Audio.h"

UIButton::UIButton(int id, SDL_Rect bounds, const char* text) : UIElement(UIElementType::BUTTON, id)
{
	this->bounds = bounds;
	this->text = text;

	canClick = true;
	drawBasic = false;
}

UIButton::~UIButton()
{

}

bool UIButton::Update(float dt)
{
	if (state != UIElementState::DISABLED)
	{
		// L16: TODO 3: Update the state of the GUiButton according to the mouse position
		Vector2D mousePos = Engine::GetInstance().input->GetMousePosition();

		//If the position of the mouse if inside the bounds of the button 
		if (mousePos.getX() > bounds.x && mousePos.getX() < bounds.x + bounds.w && mousePos.getY() > bounds.y && mousePos.getY() < bounds.y + bounds.h) {

			state = UIElementState::FOCUSED;

			if (Engine::GetInstance().input->GetMouseButtonDown(SDL_BUTTON_LEFT) == KEY_REPEAT) {
				state = UIElementState::PRESSED;
			}

			if (Engine::GetInstance().input->GetMouseButtonDown(SDL_BUTTON_LEFT) == KEY_UP) {
				NotifyObserver();
			}
		}
		else {
			state = UIElementState::NORMAL;
		}
	}

	return false;
}

bool UIButton::Draw(float dt)
{
	if (texture != nullptr)
	{
		int texW, texH;
		Engine::GetInstance().textures->GetSize(texture, texW, texH);

		int frameHeight = texH / 4;

		section.x = 0;
		section.w = texW;
		section.h = frameHeight;

		switch (state)
		{
		case UIElementState::DISABLED:
			section.y = 0;
			break;
		case UIElementState::NORMAL:
			section.y = frameHeight;
			break;
		case UIElementState::FOCUSED:
			section.y = frameHeight * 2;
			break;
		case UIElementState::PRESSED:
		case UIElementState::SELECTED:
			section.y = frameHeight * 3;
			break;
		default:
			section.y = frameHeight;
			break;
		}

		Engine::GetInstance().render->DrawTexture(texture, bounds.x, bounds.y, &section, 0.0f);
	}
	else
	{
		switch (state)
		{
		case UIElementState::DISABLED:
			Engine::GetInstance().render->DrawRectangle(bounds, 200, 200, 200, 255, true, false);
			break;
		case UIElementState::NORMAL:
			Engine::GetInstance().render->DrawRectangle(bounds, 0, 0, 255, 255, true, false);
			break;
		case UIElementState::FOCUSED:
			Engine::GetInstance().render->DrawRectangle(bounds, 255, 0, 255, 255, true, false);
			break;
		case UIElementState::PRESSED:
			Engine::GetInstance().render->DrawRectangle(bounds, 0, 255, 0, 255, true, false);
			break;
		}
	}

	return true;
}

bool UIButton::CleanUp()
{
	pendingToDelete = true;
	return true;
}