#include "stdafx.h"
#include "InteractableUI.h"
#include "tge/engine.h"
#include <tge/texture/TextureManager.h>
#include <tge/script/BaseProperties.h>
#include <tge/scene/ScenePropertyTypes.h>
#include <tge/graphics/GraphicsEngine.h>
#include <tge/graphics/GraphicsStateStack.h>
#include <tge/scene/SceneObjectDefinition.h>
#include <tge/drawers/SpriteDrawer.h>
#include <tge/scene/SceneObject.h>
#include "../Game/source/Utilities/ConstantIdentifiers.h"
#include <tge/drawers/DebugDrawer.h>
#include "InventoryManager.h"

using namespace Tga;


InteractableUI::InteractableUI() {}
InteractableUI::~InteractableUI() {}

void InteractableUI::Init(const Tga::SceneObject& aSceneObject, const std::vector<ScenePropertyDefinition>& someProperties)
{
	myCanBeClicked = true;

	Tga::Vector2ui resolution = Tga::Engine::GetInstance()->GetRenderSize();
	myPosition = Tga::Vector2f{ 0.5f * (float)resolution.x, 0.5f * (float)resolution.y };
	myPosition = { aSceneObject.GetPosition().x, aSceneObject.GetPosition().y };
	myTransform = aSceneObject.GetTransform();
	Tga::Vector3f scale = aSceneObject.GetScale();
	Tga::Vector2f colliderSize = Tga::Vector2f{ 0.f,0.f };
	mySprite.SetTransform(myTransform);

	InitColors();

	for (auto& property : someProperties)
	{
		if (property.name == "Unlocked"_tgaid)
		{
			myCanBeClicked = *property.value.Get<bool>();
		}
		else if (property.type == GetPropertyType<CopyOnWriteWrapper<AnimatedSpriteData>>())
		{
			mySprite.Init(property.value.Get<CopyOnWriteWrapper<AnimatedSpriteData>>()->Get(), aSceneObject);

			// TODO :: InteractableUI hover color
			mySprite.SetColor(myColors[(int)InteractState::Default]);
			myHalfSize = mySprite.GetScaledSize() * 0.5f;
		}
		else if (property.type == GetPropertyType<CopyOnWriteWrapper<SceneText>>())
		{
			Tga::SceneText values = property.value.Get<CopyOnWriteWrapper<SceneText>>()->Get();
			Tga::Text text(values.fontPath.GetString(), values.fontSize);
			text.SetAlignment(values.horizontalAlignment, values.verticalAlignment);
			text.SetText(values.text.GetString());
			//text.SetScale((scale.x + scale.y) / 2.f);
			text.SetPosition(values.localPosition);
			text.SetColor(values.color);
			myTexts.emplace(property.name, text);
		}
		else if (property.type == GetPropertyType<CopyOnWriteWrapper<ColliderData>>())
		{
			Tga::ColliderData values = property.value.Get<CopyOnWriteWrapper<ColliderData>>()->Get();
			colliderSize = Tga::Vector2f{ values.boxSize.x, values.boxSize.y } *0.5f * Tga::Vector2f{ scale.x, scale.y };
		}
	}

	if (myCanBeClicked)
	{
		mySprite.PlayAnimation("Default"_tgaid);
	}
	else
	{
		mySprite.PlayAnimation("Locked"_tgaid);
	}

	if (colliderSize.Length() >= 0.1f)
		myHalfSize = colliderSize;


	myDebugDrawing = false;
	myUseColors = true;
	myUseDefaultAnimations = true;
}

void InteractableUI::Init(const Tga::SceneObject& aSceneObject, const std::span<const Tga::ScenePropertyDefinition>& someProperties)
{
	std::vector<Tga::ScenePropertyDefinition> properties;
	for (auto& property : someProperties)
	{
		properties.push_back(property);
	}
	Init(aSceneObject, properties);
}

void InteractableUI::InitColors()
{
	Tga::Color color(1.f, 1.f, 1.f, 1.f);
	for (int i = 0; i < 4; i++)
	{
		switch (static_cast<InteractState>(i))
		{
			case InteractState::Default:
			{
				color = { 1.f,1.f,1.f,1.f };
				break;
			}
			case InteractState::Hovered:
			{
				color = { 0.7f,0.7f,0.7f,1.f };
				break;
			}
			case InteractState::Clicked:
			{
				color = { 0.5f,0.5f,0.5f,1.f };
				break;
			}
			case InteractState::Selected:
			{
				color = { 0.6f,0.6f,0.6f,1.f };
				break;
			}
		}
		myColors.emplace_back(color);
	}
}

void InteractableUI::Render()
{
	Tga::GraphicsStateStack& graphicsStateStack = Tga::Engine::GetInstance()->GetGraphicsEngine().GetGraphicsStateStack();

	graphicsStateStack.Push();
	mySprite.UpdateAndRender();
	graphicsStateStack.SetTransform(myTransform);
	graphicsStateStack.Translate({ 0.f,0.f,-5.f });
	for (auto& text : myTexts)
	{
		text.second.Render();
	}
	graphicsStateStack.Pop();

#ifdef _DEBUG
	if (myDebugDrawing)
	{
		auto& debugDrawer = Tga::Engine::GetInstance()->GetDebugDrawer();
		Color color = ((int)myInteractState >= (int)InteractState::Hovered) ? Tga::Color{ 0.f, 1.f, 0.f, 1.f } : Tga::Color{ 1.f, 0.f, 0.f, 1.f };

		Tga::Vector2f halfLength = myHalfSize;
		Tga::Vector2f pos = myPosition;

		debugDrawer.DrawLine(Vector2f{ pos.x - halfLength.x, pos.y - halfLength.y }, { pos.x - halfLength.x, pos.y + halfLength.y }, color);
		debugDrawer.DrawLine(Vector2f{ pos.x - halfLength.x, pos.y - halfLength.y }, { pos.x + halfLength.x, pos.y - halfLength.y }, color);
		debugDrawer.DrawLine(Vector2f{ pos.x - halfLength.x, pos.y + halfLength.y }, { pos.x + halfLength.x, pos.y + halfLength.y }, color);
		debugDrawer.DrawLine(Vector2f{ pos.x + halfLength.x, pos.y - halfLength.y }, { pos.x + halfLength.x, pos.y + halfLength.y }, color);
	}
#endif

}

void InteractableUI::OnEnable()
{
	myIsEnabled = true;
	InventoryManager::GetInstance()->SubscribeToEvent("Hover"_tgaid, this);
	InventoryManager::GetInstance()->SubscribeToEvent("LMB_Click"_tgaid, this);
	InventoryManager::GetInstance()->SubscribeToEvent("LMB_Release"_tgaid, this);
}

void InteractableUI::OnDisable()
{
	myIsEnabled = false;
	InventoryManager::GetInstance()->UnsubscribeFromEvent("Hover"_tgaid, this);
	InventoryManager::GetInstance()->UnsubscribeFromEvent("LMB_Click"_tgaid, this);
	InventoryManager::GetInstance()->UnsubscribeFromEvent("LMB_Release"_tgaid, this);
}

void InteractableUI::SetIsEnabled(bool aStatus)
{
	myIsEnabled = aStatus;
	if (myIsEnabled)
		OnEnable();
	else
		OnDisable();
}

bool InteractableUI::GetIsEnabled()
{
	return myIsEnabled;
}

void InteractableUI::ReceiveEvent(Tga::StringId anEvent, void* someData)
{
	if (!myCanBeClicked)
		return;

	if (anEvent == "Hover"_tgaid)
	{
		Tga::Vector2f mouseScreenPos = *static_cast<Tga::Vector2f*>(someData);
		Tga::Vector2f mousePos = InventoryManager::GetInstance()->GetCamera()->GetScreenToWorldCoordinatesVec2(mouseScreenPos);

		if (mousePos.x >= myPosition.x - myHalfSize.x && 
			mousePos.x <= myPosition.x + myHalfSize.x && 
			mousePos.y >= myPosition.y - myHalfSize.y && 
			mousePos.y <= myPosition.y + myHalfSize.y)
		{
			if ((int)myInteractState < (int)InteractState::Hovered)
			{
				Initiate_HoverEnter();
			}
		}
		else if ((int)myInteractState >= (int)InteractState::Hovered)
		{
			Initiate_HoverExit();
		}
	}
	else if (anEvent == "LMB_Click"_tgaid)
	{
		if ((int)myInteractState >= (int)InteractState::Hovered)
		{
			Initiate_LeftClickStart();
		}
	}
	else if (anEvent == "LMB_Release"_tgaid)
	{
		if ((int)myInteractState == (int)InteractState::Clicked || (int)myInteractState == (int)InteractState::Hover_Clicked)
		{
			Initiate_LeftClickEnd();
		}
	}
	else if (anEvent == "RMB_Click"_tgaid)
	{
		if ((int)myInteractState >= (int)InteractState::Hovered)
		{
			Initiate_RightClickStart();
		}
	}
	else if (anEvent == "Move"_tgaid)
	{
		Tga::Vector2f mouseScreenPos = *static_cast<Tga::Vector2f*>(someData);
		Tga::Vector2f mousePos = InventoryManager::GetInstance()->GetCamera()->GetScreenToWorldCoordinatesVec2(mouseScreenPos);
		Initiate_Move(mousePos);
	}
}

void InteractableUI::SetPosition(Tga::Vector2f aPosition)
{
	myPosition = aPosition;
	mySprite.SetPosition(aPosition);
	myTransform.SetPosition(Tga::Vector3f{ myPosition.x, myPosition.y, myTransform.GetPosition().z});
	//for (auto& text : myTexts)
	//{
	//	text.second.SetPosition(myPosition);
	//}
}

void InteractableUI::SetDebugDrawing(bool aStatus)
{
	myDebugDrawing = aStatus;
}

bool InteractableUI::Initiate_HoverEnter()
{
	Tga::Engine::GetInstance()->SetCursorState("Hover"_tgaid);

	switch (myInteractState)
	{
		case InteractState::Hover_Clicked:
		{
			[[fallthrough]];
		}
		case InteractState::Clicked:
		{
			myInteractState = InteractState::Hover_Clicked;
			if (myUseDefaultAnimations)
				mySprite.PlayAnimation("Clicked_Hover"_tgaid);
			if (myUseColors)
				mySprite.SetColor(myColors[(int)InteractState::Clicked]);
			break;
		}
		default:
		{
			myInteractState = InteractState::Hovered;
			if (myUseDefaultAnimations)
				mySprite.PlayAnimation("Hover"_tgaid);
			if (myUseColors)
				mySprite.SetColor(myColors[(int)InteractState::Hovered]);
			break;
		}
	}

	return OnHoverEnter();
}

void InteractableUI::Initiate_HoverExit()
{
	Tga::Engine::GetInstance()->SetCursorState("Default"_tgaid);

	switch (myInteractState)
	{
		case InteractState::Hover_Clicked:
		{
			[[fallthrough]];
		}
		case InteractState::Clicked:
		{
			myInteractState = InteractState::Clicked;
			if (myUseDefaultAnimations)
				mySprite.PlayAnimation("Clicked"_tgaid);
			if (myUseColors)
				mySprite.SetColor(myColors[(int)InteractState::Clicked]);
			break;
		}
		default:
		{
			myInteractState = InteractState::Default;
			if (myUseDefaultAnimations)
				mySprite.PlayAnimation("Default"_tgaid);
			if (myUseColors)
				mySprite.SetColor(myColors[(int)InteractState::Default]);
			break;
		}
	}

	OnHoverExit();
}

void InteractableUI::Initiate_LeftClickStart()
{
	if ((int)myInteractState >= (int)InteractState::Hovered)
	{
		myInteractState = InteractState::Hover_Clicked;
		if (myUseDefaultAnimations)
			mySprite.PlayAnimation("Clicked_Hover"_tgaid);
	}
	else
	{
		myInteractState = InteractState::Clicked;
		if (myUseDefaultAnimations)
			mySprite.PlayAnimation("Clicked"_tgaid);
	}
	if (myUseColors)
		mySprite.SetColor(myColors[(int)InteractState::Clicked]);

	OnLeftClickStart();
}

void InteractableUI::Initiate_LeftClickEnd()
{
	if (myInteractState == InteractState::Hover_Clicked)
	{
		myInteractState = InteractState::Hovered;
		if (myUseDefaultAnimations)
			mySprite.PlayAnimation("Hover"_tgaid);
		if (myUseColors)
			mySprite.SetColor(myColors[(int)InteractState::Hovered]);
	}
	else
	{
		myInteractState = InteractState::Default;
		if (myUseDefaultAnimations)
			mySprite.PlayAnimation("Default"_tgaid);
		if (myUseColors)
			mySprite.SetColor(myColors[(int)InteractState::Default]);
	}

	OnLeftClickEnd();
}

void InteractableUI::Initiate_RightClickStart()
{
	//if (myInteractState == InteractState::Hovered)
	//{
	//	myInteractState = InteractState::Hover_Clicked;
	//	if (myUseDefaultAnimations)
	//		mySprite.PlayAnimation("Clicked_Hover"_tgaid);
	//}
	//else
	//{
	//	myInteractState = InteractState::Clicked;
	//	if (myUseDefaultAnimations)
	//		mySprite.PlayAnimation("Clicked"_tgaid);
	//}
	//if (myUseColors)
	//	mySprite.SetColor(myColors[(int)InteractState::Clicked]);

	OnRightClickStart();
}

void InteractableUI::Initiate_RightClickEnd()
{
	if ((int)myInteractState >= (int)InteractState::Hovered)
	{
		myInteractState = InteractState::Hovered;
		if (myUseDefaultAnimations)
			mySprite.PlayAnimation("Hover"_tgaid);
		if (myUseColors)
			mySprite.SetColor(myColors[(int)InteractState::Hovered]);
	}
	else
	{
		myInteractState = InteractState::Default;
		if (myUseDefaultAnimations)
			mySprite.PlayAnimation("Default"_tgaid);
		if (myUseColors)
			mySprite.SetColor(myColors[(int)InteractState::Default]);
	}

	OnRightClickEnd();
}

void InteractableUI::Initiate_Move(const Tga::Vector2f& aMousePos)
{
	OnMove(aMousePos);
}

Tga::Vector2f InteractableUI::GetMouseToWorldCoordinatesVec2(Tga::Vector2f aMousePos) const
{
	Tga::Engine& engine = *Tga::Engine::GetInstance();
	const Tga::Camera& camera = engine.GetGraphicsEngine().GetGraphicsStateStack().GetCamera();

	Tga::Vector2f renderSize = { (float)engine.GetRenderSize().x, (float)engine.GetRenderSize().y };
	//Tga::Vector2f windowSize = { (float)Tga::Engine::GetInstance()->GetWindowSize().x, (float)Tga::Engine::GetInstance()->GetWindowSize().y };
	//Tga::Vector2f renderWindowOffset = windowSize - renderSize;

	// Edit later so we can resize window as well
	Tga::Vector2f ogSize = Tga::Vector2f{ renderSize.x, renderSize.y };
	//Tga::Vector2f ogSize = Tga::Vector2f{ static_cast<float>(MainSingleton::GetInstance().GetOriginalRenderSize().x), static_cast<float>(MainSingleton::GetInstance().GetOriginalRenderSize().y) };
	Tga::Vector2f scale = ogSize / renderSize;


	float screenWidth = ogSize.x;
	float screenHeight = ogSize.y;

	Tga::Vector3f mouseNDC = { 0.f,0.f,1.f };
	mouseNDC.x = ((aMousePos.x * scale.x * 2.f) / screenWidth) - 1.f;
	mouseNDC.y = 1.f - ((aMousePos.y * scale.y * 2.f) / screenHeight);

	Tga::Vector4f mouseView = { 0.f,0.f,1.f,1.f };
	mouseView.x = (mouseNDC.x / camera.GetProjection()(1, 1));
	mouseView.y = (mouseNDC.y / camera.GetProjection()(2, 2));

	Tga::Vector3f mouseWorld = { 0.f, 0.f, 1.f };
	mouseWorld = mouseView * camera.GetTransform();
	return { mouseWorld.x , -mouseWorld.y }; // something weird with the calculations. up and down is reversed for y, thats why it's -y for now
}
