#include "UIToggle.h"
#include "Engine.h"
#include "Textures.h"
#include "Render.h"

UIToggle::UIToggle(int id, SDL_Rect bounds, const char* text) : UIElement(UIElementType::TOGGLE, id)
{
    this->bounds = bounds;
    this->text = text;
}

bool UIToggle::Update(float dt)
{
    if (state == UIElementState::DISABLED) return true;

    Vector2D mousePos = Engine::GetInstance().input->GetMousePosition();
    SDL_Rect r = bounds;

    if (mousePos.getX() > r.x && mousePos.getX() < r.x + r.w && mousePos.getY() > r.y && mousePos.getY() < r.y + r.h) {
        state = UIElementState::FOCUSED;
        if (Engine::GetInstance().input->GetMouseButtonDown(SDL_BUTTON_LEFT) == KEY_UP) {
            isChecked = !isChecked;
            NotifyObserver();
        }
    }
    else {
        state = UIElementState::NORMAL;
    }

    return true;
}

bool UIToggle::Draw(float dt)
{
    if (texture != nullptr)
    {
        int texW, texH;
        Engine::GetInstance().textures->GetSize(texture, texW, texH);

        int frameWidth = texW / 2;

        section.x = isChecked ? frameWidth : 0;
        section.y = 0;
        section.w = frameWidth;
        section.h = texH;

        Engine::GetInstance().render->DrawTexture(texture, bounds.x, bounds.y, &section, 0.0f);
    }
    else
    {
        Uint8 rCol = isChecked ? 0 : 255;
        Uint8 gCol = isChecked ? 255 : 0;
        Engine::GetInstance().render->DrawRectangle(bounds, rCol, gCol, 0, 255, true, false);
    }

	return true;
}