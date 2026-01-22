#pragma once
#include "UIElement.h"

class UIToggle : public UIElement
{
public:
    UIToggle(int id, SDL_Rect bounds, const char* text);

    bool Update(float dt) override;
    bool Draw(float dt) override;

    bool GetValue() const { return isChecked; }
    void SetValue(bool value) { isChecked = value; }

private:
    bool isChecked = false;
};