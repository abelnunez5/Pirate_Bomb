#include "UIManager.h"
#include "UIButton.h"
#include "UISlider.h"
#include "UIToggle.h"
#include "Engine.h"
#include "Textures.h"
#include "Audio.h"

UIManager::UIManager() :Module()
{
	name = "UIManager";
}

UIManager::~UIManager() {}

bool UIManager::Start()
{
	return true;
}

std::shared_ptr<UIElement> UIManager::CreateUIElement(UIElementType type, int id, const char* text, SDL_Rect bounds, Module* observer, SDL_Rect sliderBounds)
{
	std::shared_ptr<UIElement> uiElement = std::make_shared<UIElement>();

	// L16: TODO 1: Implement CreateUIElement function that instantiates a new UIElement according to the UIElementType and add it to the list of UIElements
	//Call the constructor according to the UIElementType
	switch (type)
	{
	case UIElementType::BUTTON:
		uiElement = std::make_shared<UIButton>(id, bounds, text);
		break;
	case UIElementType::SLIDER:
		uiElement = std::make_shared<UISlider>(id, bounds, text);
		break;
	case UIElementType::TOGGLE:
		uiElement = std::make_shared<UIToggle>(id, bounds, text);
		break;
	}

	//Set the observer
	uiElement->observer = observer;

	// Created GuiControls are add it to the list of controls
	UIElementsList.push_back(uiElement);

	return uiElement;
}

bool UIManager::Update(float dt)
{
	std::list<std::shared_ptr<UIElement>> currentElements = UIElementsList;

	for (const auto& uiElement : currentElements)
	{
		// Si el elemento está activo y no marcado para borrar
		if (uiElement != nullptr && !uiElement->pendingToDelete)
		{
			uiElement->Update(dt);

			if (uiElement->render)
			{
				uiElement->Draw(dt);
			}
		}
	}

	//List to store entities pending deletion
	std::list<std::shared_ptr<UIElement>> pendingDelete;

	for (const auto& uiElement : UIElementsList)
	{
		//If the entity is marked for deletion, add it to the pendingDelete list
		if (uiElement->pendingToDelete)
		{
			pendingDelete.push_back(uiElement);
		}
	}

	//Now iterates over the pendingDelete list and destroys the uiElement
	for (const auto uiElement : pendingDelete)
	{
		uiElement->CleanUp();
		UIElementsList.remove(uiElement);
	}

	return true;
}

bool UIManager::CleanUp()
{
	std::list<std::shared_ptr<UIElement>> elementsToClean = UIElementsList;

	for (const auto& uiElement : elementsToClean)
	{
		uiElement->CleanUp();
	}

	UIElementsList.clear();

	return true;
}


