#include "stdafx.h"
#include "Slot.h"
#include <tge/scene/ScenePropertyTypes.h>
#include "InventoryManager.h"
#include <magic_enum/magic_enum.hpp>
#include "item/ItemMenu.h"
#include "Inventory.h"

void Slot::Init(Tga::SceneObjectDefinitionManager& aSceneObjectDefinitionManager, const Tga::SceneObject& aSceneObject, const std::vector<Tga::ScenePropertyDefinition>& someProperties)
{
	InteractableUI::Init(aSceneObject, someProperties);
	myDebugDrawing = false;
	Tga::Inv_SlotActionData slotActions;

	for (auto& property : someProperties)
	{
		// Sprite
		if (property.type == Tga::GetPropertyType<Tga::CopyOnWriteWrapper<Tga::AnimatedSpriteData>>())
		{
			// Already Inited in InteractableUI::Init()
		}
		// Item Menu
		else if (property.type == Tga::GetPropertyType<Tga::CopyOnWriteWrapper<Tga::Inv_ItemMenuData>>())
		{
			Tga::Inv_ItemMenuData itemMenuData = property.value.Get<Tga::CopyOnWriteWrapper<Tga::Inv_ItemMenuData>>()->Get();

			if (itemMenuData.prefab.tgo.IsEmpty() || itemMenuData.buttons.empty())
				continue;

			Tga::SceneObjectDefinition* obj = aSceneObjectDefinitionManager.Get(itemMenuData.prefab.tgo);
			if (!obj)
				continue;

			Tga::SceneObject sceneObject = aSceneObject;
			Tga::Matrix4x4f transform = sceneObject.GetTransform();
			transform.Scale({ itemMenuData.scale.x, itemMenuData.scale.y, 1.f });
			transform.Translate({ 0.f,0.f,-10.f });
			sceneObject.SetTransform(transform);

			myItemMenu = std::make_shared<ItemMenu>(this);
			myItemMenu->Init(sceneObject, obj->GetProperties(), itemMenuData);
		}
		// Actions
		else if (property.type == Tga::GetPropertyType<Tga::CopyOnWriteWrapper<Tga::Inv_SlotActionData>>())
		{
			slotActions = property.value.Get<Tga::CopyOnWriteWrapper<Tga::Inv_SlotActionData>>()->Get();
			myUseColors = slotActions.useDefaultColors;
			myUseDefaultAnimations = slotActions.useDefaultAnimations;
		}
		// ToolTip
		else if (property.type == Tga::GetPropertyType<Tga::CopyOnWriteWrapper<Tga::Inv_ToolTipData>>())
		{
			Tga::Inv_ToolTipData toolTipData = property.value.Get<Tga::CopyOnWriteWrapper<Tga::Inv_ToolTipData>>()->Get();

			if (toolTipData.prefab.tgo.IsEmpty())
				continue;

			Tga::SceneObjectDefinition* obj = aSceneObjectDefinitionManager.Get(toolTipData.prefab.tgo);
			if (!obj)
				continue;

			Tga::SceneObject sceneObject = aSceneObject;
			Tga::Matrix4x4f transform = sceneObject.GetTransform();
			transform.Scale({ toolTipData.scale.x, toolTipData.scale.y, 1.f });
			sceneObject.SetTransform(transform);

			myToolTip = std::make_shared<ItemToolTip>();
			myToolTip->Init(sceneObject, obj->GetProperties());
		}
		// Trigger Area
		else if (property.type == Tga::GetPropertyType<Tga::CopyOnWriteWrapper<Tga::ColliderData>>())
		{
			// Already Inited in InteractableUI::Init()
		}
	}

	if (myTexts.contains("Amount Text"_tgaid))
		myTexts["Amount Text"_tgaid].SetText("");

	// We do these last because they might use Item Menu, which could be inited after the slot action info is extracted
	MapActionEvent("LMB_Click"_tgaid, slotActions.LMB);
	MapActionEvent("RMB_Click"_tgaid, slotActions.RMB);
	MapActionEvent("Shift_LMB"_tgaid, slotActions.Shift_LMB);
	MapActionEvent("Shift_RMB"_tgaid, slotActions.Shift_RMB);
	MapActionEvent("Ctrl_LMB"_tgaid, slotActions.Ctrl_LMB);
	MapActionEvent("Ctrl_RMB"_tgaid, slotActions.Ctrl_RMB);
}

void Slot::SetInventory(Inventory* anInventory)
{
	myInventory = anInventory;
}

Inventory* Slot::GetInventory()
{
	return myInventory;
}

void Slot::Render()
{
	InteractableUI::Render();
	if (myCurrentItem)
	{
		myCurrentItem->Render();
		if (myToolTip && (int)myInteractState >= (int)InteractState::Hovered && !InventoryManager::GetInstance()->GetAnyItemMenuIsOpen())
		{
			myToolTip->UpdatePosition();
			myToolTip->Render();
		}
	}

	if (myItemMenu)
	{
		if (myItemMenu->GetIsOpen())
			myItemMenu->Render();
	}
}

const Tga::Matrix4x4f& Slot::GetTransform() const
{
	return mySprite.GetTransform();
}

void Slot::OnInventoryOpen()
{
	InteractableUI::OnEnable();

	for (auto& event : myMappedActions | std::views::keys)
	{
		InventoryManager::GetInstance()->SubscribeToEvent(event, this);
	}
	if (myCurrentItem)
		myCurrentItem->OnEnable();
}

void Slot::OnInventoryClose()
{
	InteractableUI::OnDisable();

	for (auto& event : myMappedActions | std::views::keys)
	{
		InventoryManager::GetInstance()->UnsubscribeFromEvent(event, this);
	}
	if (myCurrentItem)
		myCurrentItem->OnDisable();
}

void Slot::OnDisable()
{
	OnInventoryClose();
}

void Slot::DisableAllForItemMenu()
{
	InventoryManager::GetInstance()->UnsubscribeFromEvent("LMB_Click"_tgaid, this);
	InventoryManager::GetInstance()->UnsubscribeFromEvent("LMB_Release"_tgaid, this);
	for (auto& event : myMappedActions | std::views::keys)
	{
		if (myItemMenu)
		{
			if (myItemMenu->GetIsOpen() && event == myItemMenu->GetEvent())
				continue;
		}
		InventoryManager::GetInstance()->UnsubscribeFromEvent(event, this);
	}
	if (myCurrentItem)
		myCurrentItem->OnDisable();
}


bool Slot::OnHoverEnter()
{
	if (myCurrentItem)
	{
		if (myToolTip)
			myToolTip->SetItemInfo(myCurrentItem->GetItemData(), myCurrentItem->GetCurrentAmount());
		return true;
	}
	return false;
}

void Slot::SetCurrentItem(std::shared_ptr<ItemInstance> anItem)
{
	myCurrentItem = anItem;
	if (myCurrentItem)
		myCurrentItem->SetCurrentSlot(this);
}

const std::shared_ptr<ItemInstance>& Slot::GetCurrentItem() const
{
	return myCurrentItem;
}

void Slot::RemoveCurrentItem()
{
	myCurrentItem->OnDisable();
	myCurrentItem = nullptr;
}

void Slot::SwitchItemWithSlot(Slot* aSlot)
{
	auto currentItem = myCurrentItem;
	auto otherItem = aSlot->GetCurrentItem();

	if (aSlot)
	{
		SetCurrentItem(otherItem);
		aSlot->SetCurrentItem(currentItem);
	}
	UpdateToolTipInfo();
}

void Slot::UpdateToolTipInfo()
{
	if (myToolTip && myCurrentItem)
	{
		myToolTip->SetItemInfo(myCurrentItem->GetItemData(), myCurrentItem->GetCurrentAmount());
	}
}

const Tga::Text* Slot::GetItemAmountText() const
{
	if (myTexts.contains("Amount Text"_tgaid))
		return &myTexts.find("Amount Text"_tgaid)->second;
	return nullptr;
}

void Slot::ReceiveEvent(Tga::StringId anEvent, void* someData)
{
	InteractableUI::ReceiveEvent(anEvent, someData);

	if ((int)myInteractState >= (int)InteractState::Hovered)
	{
		if (myMappedActions.find(anEvent) != myMappedActions.end())
		{
			myMappedActions[anEvent]();
		}
	}
}

void Slot::MapActionEvent(Tga::StringId anEvent, Tga::SlotActionType anAction)
{
	switch (anAction)
	{
		case Tga::SlotActionType::Use_Item:
		{
			[[fallthrough]];
		}
		case Tga::SlotActionType::Use_Primary_Action:
		{
			myMappedActions[anEvent] = [this]() { Item_UsePrimaryAction(); };
			break;
		}
		case Tga::SlotActionType::Use_Secondary_Action:
		{
			myMappedActions[anEvent] = [this]() { Item_UseSecondaryAction(); };
			break;
		}
		case Tga::SlotActionType::Split_One:
		{
			myMappedActions[anEvent] = [this]() { Item_SplitOne(); };
			break;
		}
		case Tga::SlotActionType::Split_Half:
		{
			myMappedActions[anEvent] = [this]() { Item_SplitHalf(); };
			break;
		}
		case Tga::SlotActionType::Grab_One:
		{
			myMappedActions[anEvent] = [this]() { Item_GrabOne(); };
			break;
		}
		case Tga::SlotActionType::Grab_Half:
		{
			myMappedActions[anEvent] = [this]() { Item_GrabHalf(); };
			break;
		}
		case Tga::SlotActionType::Grab_All:
		{
			myMappedActions[anEvent] = [this]() { Item_GrabAll(); };
			break;
		}
		case Tga::SlotActionType::Drop:
		{
			myMappedActions[anEvent] = [this]() { Item_Drop(); };
			break;
		}
		case Tga::SlotActionType::Destroy:
		{
			myMappedActions[anEvent] = [this]() { Item_Destroy(); };
			break;
		}
		case Tga::SlotActionType::Open_Item_Menu:
		{
			myMappedActions[anEvent] = [this]() { ItemMenu_Open(); };
			if (myItemMenu)
				myItemMenu->SetEvent(anEvent);
			break;
		}
	}
}

void Slot::Item_UsePrimaryAction()
{
	if (!myCurrentItem) return;

	myCurrentItem->OnPrimaryUse();
}

void Slot::Item_UseSecondaryAction()
{
	if (!myCurrentItem) return;

	myCurrentItem->OnSecondaryUse();
}

void Slot::Item_SplitOne()
{
	if (!myCurrentItem) return;
	
	myCurrentItem->TrySplit(1);
}

void Slot::Item_SplitHalf()
{
	if (!myCurrentItem) return;

	myCurrentItem->TrySplit(myCurrentItem->GetCurrentAmount() / 2);
}

void Slot::Item_GrabOne()
{
	if (!myCurrentItem) return;

	myCurrentItem->TryGrab(1);
}

void Slot::Item_GrabHalf()
{
	if (!myCurrentItem) return;

	myCurrentItem->TryGrab(myCurrentItem->GetCurrentAmount()/2);
}

void Slot::Item_GrabAll()
{
	if (!myCurrentItem) return;

	if (!myCurrentItem->GetIsMoving())
		myCurrentItem->TryGrab(myCurrentItem->GetCurrentAmount());
}

void Slot::Item_Drop()
{
	if (!myCurrentItem) return;

	myCurrentItem->Consume();
}

void Slot::Item_Destroy()
{
	if (!myCurrentItem) return;

	myCurrentItem->Consume();
}

void Slot::ItemMenu_Open()
{
	if (!myCurrentItem)
	{
		InventoryManager::GetInstance()->EnableAllSlots();
	}
	else if (myItemMenu && !myCurrentItem->GetIsMoving())
	{
		myItemMenu->OpenAtPosition(InventoryManager::GetInstance()->GetMouseScreenPos());
		myCurrentItem->OnDisable();
	}
}
