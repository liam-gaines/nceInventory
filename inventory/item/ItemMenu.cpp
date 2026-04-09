#include "stdafx.h"
#include "ItemMenu.h"
#include "../Slot.h"
#include <magic_enum/magic_enum.hpp>
#include "../InventoryManager.h"

void ItemMenuItem::SetMenuItemType(Tga::SlotActionType aType)
{
	myMenuItemType = aType;
}

Tga::SlotActionType ItemMenuItem::GetMenuItemType()
{
	return myMenuItemType;
}

void ItemMenuItem::SetCurrentItem(ItemInstance* anItem)
{
	myCurrentItem = anItem;
}

void ItemMenuItem::OnLeftClickEnd()
{
	if (!myParentMenu || !myParentMenu->GetSlot())
		return;

	Slot* slot = myParentMenu->GetSlot();

	switch (myMenuItemType)
	{
		case Tga::SlotActionType::Use_Item:
		{
			slot->Item_UsePrimaryAction();
			break;
		}
		case Tga::SlotActionType::Use_Primary_Action:
		{
			slot->Item_UsePrimaryAction();
			break;
		}
		case Tga::SlotActionType::Use_Secondary_Action:
		{
			slot->Item_UseSecondaryAction();
			break;
		}
		case Tga::SlotActionType::Split_One:
		{
			slot->Item_SplitOne();
			break;
		}
		case Tga::SlotActionType::Split_Half:
		{
			slot->Item_SplitHalf();
			break;
		}
		case Tga::SlotActionType::Grab_One:
		{
			slot->Item_GrabOne();
			break;
		}
		case Tga::SlotActionType::Grab_Half:
		{
			slot->Item_GrabHalf();
			break;
		}
		case Tga::SlotActionType::Grab_All:
		{
			slot->Item_GrabHalf();
			break;
		}
		case Tga::SlotActionType::Drop:
		{
			slot->Item_Drop();
			break;
		}
		case Tga::SlotActionType::Destroy:
		{
			slot->Item_Destroy();
			break;
		}
	}

	myInteractState = InteractState::Default;
	Initiate_HoverExit();
	myParentMenu->Close();
}

void ItemMenu::Init(const Tga::SceneObject& aSceneObject, const std::span<const Tga::ScenePropertyDefinition>& someProperties, const Tga::Inv_ItemMenuData& someMenuData)
{
	if (someMenuData.prefab.tgo.IsEmpty() || someMenuData.buttons.empty())
		return;

	myCanBeClicked = true;

	myPosition = { aSceneObject.GetPosition().x, aSceneObject.GetPosition().y };
	myTransform = aSceneObject.GetTransform();
	myTransform.SetRotation({ 0.f, 0.f, 0.f });
	Tga::Vector3f scale = aSceneObject.GetScale();

	InitColors();

	Tga::CopyOnWriteWrapper<Tga::AnimatedSpriteData> sprite;
	Tga::CopyOnWriteWrapper<Tga::SceneText> text;
	Tga::Vector2f cropSize = { 0.f,0.f };

	for (auto& property : someProperties)
	{
		if (property.type == Tga::GetPropertyType<Tga::CopyOnWriteWrapper<Tga::AnimatedSpriteData>>())
		{
			Tga::AnimatedSpriteData spriteData = property.value.Get<Tga::CopyOnWriteWrapper<Tga::AnimatedSpriteData>>()->Get();

			if (spriteData.defaultIndex >= 0)
			{
				cropSize = spriteData.sprites[spriteData.defaultIndex].cropSize/* * Tga::Vector2f{ scale.x, scale.y }*/;
				//spriteData.sprites[spriteData.defaultIndex].cropSize = cropSize;
				myHalfSize.x = 0.5f * cropSize.x * scale.x;
				myHalfSize.y = 0.5f * cropSize.y * scale.y * static_cast<float>(someMenuData.buttons.size());
			}

			sprite.Edit() = spriteData;
		}
		else if (property.type == Tga::GetPropertyType<Tga::CopyOnWriteWrapper<Tga::SceneText>>())
		{
			text = *property.value.Get<Tga::CopyOnWriteWrapper<Tga::SceneText>>();
		}

	}

	std::vector<Tga::ScenePropertyDefinition> properties;
	Tga::ScenePropertyDefinition propertyDefinition = {};
	Tga::SceneObject sceneObject = aSceneObject;
	Tga::Matrix4x4f transform =  myTransform;
	//transform.Scale({ someMenuData.scale.x, someMenuData.scale.y, 1.f});
	float y = (scale.y * (static_cast<float>(someMenuData.buttons.size() - 1.f) * 0.5f));
	transform.Translate(Tga::Vector3f{ 0.f, y, -50.f });

	// Sprite
	propertyDefinition.type = Tga::GetPropertyType<Tga::CopyOnWriteWrapper<Tga::AnimatedSpriteData>>();
	propertyDefinition.value = Tga::Property::Create<Tga::CopyOnWriteWrapper<Tga::AnimatedSpriteData>>(sprite);
	properties.push_back(propertyDefinition);

	propertyDefinition.type = Tga::GetPropertyType<Tga::CopyOnWriteWrapper<Tga::SceneText>>();

	for (auto& button : someMenuData.buttons)
	{
		// Text
		Tga::StringId name = ""_tgaid;
		if (!button.label.IsEmpty())
		{
			name = button.label;
		}
		else
		{
			std::string buttonName(magic_enum::enum_name<Tga::SlotActionType>(static_cast<Tga::SlotActionType>(button.type)));
			while (buttonName.find("_") != std::string::npos)
			{
				auto it = buttonName.begin() + buttonName.find("_");
				buttonName.replace(it, it + 1, " ");
			}
			name = Tga::StringRegistry::RegisterOrGetString(buttonName);
		}

		text.Edit().text = name;
		propertyDefinition.value = Tga::Property::Create<Tga::CopyOnWriteWrapper<Tga::SceneText>>(text);
		properties.push_back(propertyDefinition);

		std::shared_ptr<ItemMenuItem> menuItem = std::make_shared<ItemMenuItem>(button.type, this);
		menuItem->Init(sceneObject, properties);
		myMenuItems.push_back(menuItem);

		properties.pop_back();

		transform.Translate(Tga::Vector3f{ 0.f, -cropSize.y, 0.f });

	}
}

void ItemMenu::SetEvent(Tga::StringId anEvent)
{
	myEvent = anEvent;
}

const Tga::StringId& ItemMenu::GetEvent()
{
	return myEvent;
}

void ItemMenu::OpenAtPosition(Tga::Vector2f aPos)
{
	myIsOpen = true;

	myPosition = aPos;
	myPosition.x += myHalfSize.x;
	Tga::Vector2f menuItemPos = myPosition;
	myPosition.y -= myHalfSize.y;
	float menuItemHalfY = myHalfSize.y / static_cast<float>(myMenuItems.size());
	menuItemPos.y -= menuItemHalfY;
	
	// Check so the item menu won't be cut off at the bottom - if so, open it "upwards" instead of "downwards"
	Tga::Vector2ui resolution = Tga::Engine::GetInstance()->GetRenderSize();
	float lowestPos = myPosition.y - myHalfSize.y;
	if (lowestPos < -static_cast<float>(resolution.y))
		menuItemPos.y += myHalfSize.y * 2.f;

	for (int i = 0; i < myMenuItems.size(); i++)
	{
		myMenuItems[i]->SetPosition(menuItemPos);
		myMenuItems[i]->SetCurrentItem(mySlot->GetCurrentItem().get());
		myMenuItems[i]->OnEnable();
		menuItemPos.y -= menuItemHalfY * 2.f;
	}
	InventoryManager::GetInstance()->DisableSlotsForItemMenu();
	OnEnable();
}

void ItemMenu::Close()
{
	myIsOpen = false;

	for (auto& menuItem : myMenuItems)
	{
		menuItem->OnDisable();
	}
	InventoryManager::GetInstance()->EnableAllSlots();
	OnDisable();
}

bool ItemMenu::GetIsOpen()
{
	return myIsOpen;
}

void ItemMenu::OnEnable()
{
	InteractableUI::OnEnable();
	InventoryManager::GetInstance()->SubscribeToEvent(myEvent, this);
}

void ItemMenu::OnDisable()
{
	InteractableUI::OnDisable();
	InventoryManager::GetInstance()->UnsubscribeFromEvent(myEvent, this);
}

void ItemMenu::ReceiveEvent(Tga::StringId anEvent, void* someData)
{
	InteractableUI::ReceiveEvent(anEvent, someData);

	if (anEvent == "LMB_Release"_tgaid)
	{
		if ((int)myInteractState < (int)InteractState::Hovered)
		{
			Close();
		}
	}
	else if (anEvent == myEvent)
	{
		if ((int)mySlot->GetInteractState() < (int)InteractState::Hovered)
		{
			Close();
		}
	}
}

void ItemMenu::SetSlot(Slot* aSlot)
{
	mySlot = aSlot;
}

Slot* ItemMenu::GetSlot()
{
	return mySlot;
}

void ItemMenu::Render()
{
	for (auto& menuItem : myMenuItems)
	{
		menuItem->Render();
	}
}
