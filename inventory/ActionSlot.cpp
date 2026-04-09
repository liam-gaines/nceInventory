#include "stdafx.h"
#include "ActionSlot.h"
#include <tge/scene/ScenePropertyTypes.h>
#include "InventoryManager.h"
#include <magic_enum/magic_enum.hpp>
#include "item/ItemMenu.h"
#include "Inventory.h"

// ACTION SLOT
void ActionSlot::Init(Tga::SceneObjectDefinitionManager& aSceneObjectDefinitionManager, const Tga::SceneObject& aSceneObject)
{
	std::vector<Tga::ScenePropertyDefinition> properties;
	aSceneObject.CalculateCombinedPropertySet(aSceneObjectDefinitionManager, properties);

	//Slot::Init(aSceneObjectDefinitionManager, aSceneObject, properties);
	myDebugDrawing = false;

	Tga::Vector2f scale2D = Tga::Vector2f{ aSceneObject.GetScale().x, aSceneObject.GetScale().y };

	for (auto& property : properties)
	{
		// Slot
		if (property.type == Tga::GetPropertyType<Tga::CopyOnWriteWrapper<Tga::TgoRefData>>())
		{
			Tga::TgoRefData prefab = property.value.Get<Tga::CopyOnWriteWrapper<Tga::TgoRefData>>()->Get();

			if (prefab.tgo.IsEmpty())
				continue;

			Tga::SceneObjectDefinition* obj = aSceneObjectDefinitionManager.Get(prefab.tgo);
			if (!obj)
				continue;

			std::vector<Tga::ScenePropertyDefinition> slotProperties;
			for (auto& slotProperty : obj->GetProperties())
			{
				slotProperties.push_back(slotProperty);
			}
			Slot::Init(aSceneObjectDefinitionManager, aSceneObject, slotProperties);
		}
		// Action
		else if (property.type == Tga::GetPropertyType<Tga::CopyOnWriteWrapper<Tga::Inv_ActionSlotData>>())
		{
			Tga::Inv_ActionSlotData data = property.value.Get<Tga::CopyOnWriteWrapper<Tga::Inv_ActionSlotData>>()->Get();
			myName = Tga::StringRegistry::RegisterOrGetString(aSceneObject.GetName());

			myShowToolTipWhenClosed = data.toolTipWhenClosed;
			myActivation = data.activationSetting;
			switch (data.usageSetting)
			{
				case ActionSlot_UsageSetting::KeyToUse:
				{
					myUsage = std::make_unique<ActionSlot_Usage_KeyToUse>(ActionSlot_Usage_KeyToUse(this));
					break;
				}
				case ActionSlot_UsageSetting::KeyToSelect:
				{
					myUsage = std::make_unique<ActionSlot_Usage_KeyToSelect>(ActionSlot_Usage_KeyToSelect(this));
					break;
				}
				case ActionSlot_UsageSetting::ClickOnToUse:
				{
					myUsage = std::make_unique<ActionSlot_Usage_ClickOnToUse>(ActionSlot_Usage_ClickOnToUse(this));
					break;
				}
				case ActionSlot_UsageSetting::OnlyUseFromMenu:
				{
					myUsage = std::make_unique<ActionSlot_Usage_OnlyUseFromMenu>(ActionSlot_Usage_OnlyUseFromMenu(this));
					break;
				}
			}


			if ((int)data.usageSetting <= (int)ActionSlot_UsageSetting::KeyToSelect)
			{
				myInputKey = data.keyCode.keyCode;
				myInputName = Tga::StringRegistry::RegisterOrGetString(std::string(magic_enum::enum_name<KeyCode>(myInputKey)));
				std::string key = myInputName.GetString();
				key += "_Select";
				InventoryManager::GetInstance()->KeyBindEvent(Tga::StringRegistry::RegisterOrGetString(key), myInputKey, KeyState::Down);
				key = myInputName.GetString();
				key += "_Deselect";
				InventoryManager::GetInstance()->KeyBindEvent(Tga::StringRegistry::RegisterOrGetString(key), myInputKey, KeyState::Released);

				if (myInventory && data.usageSetting == ActionSlot_UsageSetting::KeyToSelect)
					myInventory->AddSelectableSlot(this);
			}
		}
		// Keybind Text
		else if (property.type == Tga::GetPropertyType<Tga::CopyOnWriteWrapper<Tga::SceneText>>())
		{
			Tga::SceneText textData = property.value.Get<Tga::CopyOnWriteWrapper<Tga::SceneText>>()->Get();
			Tga::Text text = Tga::Text(textData.fontPath.GetString(), textData.fontSize);
			text.SetAlignment(textData.horizontalAlignment, textData.verticalAlignment);
			text.SetColor(textData.color);
			text.SetPosition(textData.localPosition);

			std::string_view key = magic_enum::enum_name<KeyCode>(myInputKey);
			key = key.substr(key.find_first_of("_") + 1, key.length() - key.find_first_of("_"));
			text.SetText(std::string(key));

			myTexts.emplace(property.name, text);
		}
		// Select Indicator
		else if (property.type == Tga::GetPropertyType<Tga::CopyOnWriteWrapper<Tga::AnimatedSpriteData>>())
		{
			Tga::AnimatedSpriteData spriteData = property.value.Get<Tga::CopyOnWriteWrapper<Tga::AnimatedSpriteData>>()->Get();
			Tga::TRS trs = aSceneObject.GetTRS();
			trs.translation += Tga::Vector3f{ spriteData.localPos.x * scale2D.x, spriteData.localPos.y * scale2D.y, -5.f };
			mySelectIndicator.Init(spriteData, trs);
		}
	}
}

void ActionSlot::Render()
{
	InteractableUI::Render();
	if (myCurrentItem)
	{
		myCurrentItem->Render();
		if (myToolTip && (int)myInteractState >= (int)InteractState::Hovered && !InventoryManager::GetInstance()->GetAnyItemMenuIsOpen())
		{
			if (myActivationState == ActivationState::Inventory || myShowToolTipWhenClosed)
			{
				myToolTip->UpdatePosition();
				myToolTip->Render();
			}
		}
	}

	if (myItemMenu)
	{
		if (myItemMenu->GetIsOpen())
			myItemMenu->Render();
	}

	if (myIsSelected)
		mySelectIndicator.UpdateAndRender();
}

void ActionSlot::OnEnable()
{
	InteractableUI::OnEnable();
	OnInventoryClose();

	std::string key = myInputName.GetString();
	key += "_Select";
	InventoryManager::GetInstance()->SubscribeToEvent(Tga::StringRegistry::RegisterOrGetString(key), this);
	key = myInputName.GetString();
	key += "_Deselect";
	InventoryManager::GetInstance()->SubscribeToEvent(Tga::StringRegistry::RegisterOrGetString(key), this);

	if (ActionSlot_Usage_KeyToUse* usage = dynamic_cast<ActionSlot_Usage_KeyToUse*>(myUsage.get()))
		return;
	InventoryManager::GetInstance()->SubscribeToEvent("RMB_Click"_tgaid, this);
}

void ActionSlot::OnDisable()
{
	Slot::OnInventoryClose();

	std::string key = myInputName.GetString();
	key += "_Select";
	InventoryManager::GetInstance()->UnsubscribeFromEvent(Tga::StringRegistry::RegisterOrGetString(key), this);
	key = myInputName.GetString();
	key += "_Deselect";
	InventoryManager::GetInstance()->UnsubscribeFromEvent(Tga::StringRegistry::RegisterOrGetString(key), this);
}

void ActionSlot::OnInventoryOpen()
{
	Slot::OnInventoryOpen();
	
	myActivationState = ActivationState::Inventory;
}

void ActionSlot::OnInventoryClose()
{
	myActivationState = ActivationState::Active;
	InventoryManager::GetInstance()->SubscribeToEvent("LMB_Click"_tgaid, this);
	InventoryManager::GetInstance()->SubscribeToEvent("LMB_Release"_tgaid, this);

	if (myCurrentItem)
		myCurrentItem->OnDisable();
}

void ActionSlot::OnLeftClickStart()
{
	if (myActivationState == ActivationState::Inventory)
		Slot::OnLeftClickStart();
}

void ActionSlot::OnRightClickStart()
{
	if (myActivationState == ActivationState::Inventory)
		Slot::OnRightClickStart();
}

void ActionSlot::SetActivationState(ActivationState aState)
{
	myActivationState = aState;
}

const Tga::StringId& ActionSlot::GetName() const
{
	return myName;
}

const Tga::StringId& ActionSlot::GetInputName() const
{
	return myInputName;
}

void ActionSlot::ReceiveEvent(Tga::StringId anEvent, void* someData)
{
	if (myActivationState == ActivationState::Inventory)
	{
		Slot::ReceiveEvent(anEvent, someData);
	}
	else
	{
		InteractableUI::ReceiveEvent(anEvent, someData);
	}

	// Making sure it listens to its actual keybind
	std::string key = myInputName.GetString();
	switch (myActivationState)
	{
		case ActivationState::Active:
		{
			if (anEvent == Tga::StringRegistry::RegisterOrGetString(key + "_Select") ||
				anEvent == Tga::StringRegistry::RegisterOrGetString(key + "_Deselect") ||
				anEvent == "LMB_Click"_tgaid ||
				anEvent == "RMB_Click"_tgaid)
			{
				myUsage->OnActiveEvent(anEvent);
			}
			break;
		}
		case ActivationState::Inventory:
		{
			if (anEvent == Tga::StringRegistry::RegisterOrGetString(key + "_Select") &&
				(int)myInteractState < (int)InteractState::Hovered)
			{
				Tga::Vector2f mouseScreenPos = *static_cast<Tga::Vector2f*>(someData);
				Tga::Vector2f mousePos = InventoryManager::GetInstance()->GetCamera()->GetScreenToWorldCoordinatesVec2(mouseScreenPos);
				Slot* newSlot = InventoryManager::GetInstance()->SearchForSlotByPosition(mousePos);
				if (newSlot)
				{
					newSlot->SwitchItemWithSlot(this);
				}
			}
			break;
		}
		case ActivationState::Inactive:
		{
			return;
		}
	}
}

bool ActionSlot::OnHoverEnter()
{
	bool toolTipShown = Slot::OnHoverEnter();
	if (!myIsSelected)
		InventoryManager::GetInstance()->DeselectActionSlot();

	return toolTipShown;
}

void ActionSlot::OnSelect()
{
	myIsSelected = true;
	if (myCurrentItem)
	{
		myCurrentItem->OnSelect();
	}
}

void ActionSlot::OnDeselect()
{
	myIsSelected = false;
	if (myCurrentItem)
	{
		myCurrentItem->OnDeselect();
	}
}

// ACTION SLOT USAGE

void ActionSlot_Usage_KeyToUse::OnActiveEvent(Tga::StringId anEvent)
{
	std::string key = myActionSlot->GetInputName().GetString();
	if (anEvent == Tga::StringRegistry::RegisterOrGetString(key + "_Select"))
	{
		myActionSlot->Initiate_LeftClickStart();
		myActionSlot->Item_UsePrimaryAction();
	}
	else if (anEvent == Tga::StringRegistry::RegisterOrGetString(key + "_Deselect"))
	{
		myActionSlot->Initiate_LeftClickEnd();
	}
}

void ActionSlot_Usage_KeyToSelect::OnActiveEvent(Tga::StringId anEvent)
{
	std::string key = myActionSlot->GetInputName().GetString();
	if (myActionSlot->myIsSelected)
	{
		if (anEvent == Tga::StringRegistry::RegisterOrGetString(key + "_Select"))
		{
			InventoryManager::GetInstance()->DeselectActionSlot();
		}
		else if (anEvent == "LMB_Click"_tgaid)
		{
			myActionSlot->Item_UsePrimaryAction();
		}
		else if (anEvent == "RMB_Click"_tgaid)
		{
			myActionSlot->Item_UseSecondaryAction();
		}
	}
	else
	{
		if (anEvent == Tga::StringRegistry::RegisterOrGetString(key + "_Select"))
		{
			InventoryManager::GetInstance()->SetSelectedActionSlot(myActionSlot);
		}
	}
}

void ActionSlot_Usage_ClickOnToUse::OnActiveEvent(Tga::StringId anEvent)
{
	if ((int)myActionSlot->GetInteractState() >= (int)InteractableUI::InteractState::Hovered)
	{
		if (anEvent == "LMB_Click"_tgaid)
		{
			myActionSlot->Item_UsePrimaryAction();
		}
		else if (anEvent == "RMB_Click"_tgaid)
		{
			myActionSlot->Item_UseSecondaryAction();
		}
	}
}

void ActionSlot_Usage_OnlyUseFromMenu::OnActiveEvent(Tga::StringId anEvent)
{
	anEvent;
	// Do nothing, it will happen through the ItemMenu instead
}