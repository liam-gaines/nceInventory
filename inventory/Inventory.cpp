#include "stdafx.h"
#include "Inventory.h"
#include "item/ItemInstance.h"
#include "Slot.h"
#include "ActionSlot.h"
#include <tge/engine.h>
#include <tge/graphics/GraphicsEngine.h>
#include <tge/graphics/GraphicsStateStack.h>
#include <tge/drawers/SpriteDrawer.h>
#include <tge/inventory/InventoryManager.h>

void Inventory::Init()
{
	SortGrid();
}

bool Inventory::Update()
{
	// Currently unused
	return true;
}

void Inventory::OnEnable()
{
	for (auto& slot : mySlots)
	{
		if (ActionSlot* actionSlot = dynamic_cast<ActionSlot*>(slot.get()))
		{
			actionSlot->OnEnable();
		}
	}
	std::string event = myName.GetString();
	event += "_Select";
	InventoryManager::GetInstance()->SubscribeToEvent(Tga::StringRegistry::RegisterOrGetString(event), this);
	if (myActionScroll)
	{
		InventoryManager::GetInstance()->SubscribeToEvent("Scroll"_tgaid, this);
		InventoryManager::GetInstance()->RegisterActiveScrollSlots(mySelectableSlots);
	}
}

void Inventory::OnDisable()
{
	myIsOpen = false;
	for (auto& slot : mySlots)
	{
		slot->OnDisable();
	}
	std::string event = myName.GetString();
	event += "_Select";
	InventoryManager::GetInstance()->UnsubscribeFromEvent(Tga::StringRegistry::RegisterOrGetString(event), this);
	if (myActionScroll)
	{
		InventoryManager::GetInstance()->UnsubscribeFromEvent("Scroll"_tgaid, this);
		InventoryManager::GetInstance()->UnregisterActiveScrollSlots(mySelectableSlots);
	}
}

void Inventory::OnOpen()
{
	myIsOpen = true;
	InventoryManager::GetInstance()->DeselectActionSlot();
	OpenAllSlots();
	if (myActionScroll)
	{
		InventoryManager::GetInstance()->UnsubscribeFromEvent("Scroll"_tgaid, this);
		InventoryManager::GetInstance()->UnregisterActiveScrollSlots(mySelectableSlots);
	}
}

void Inventory::OnClose()
{
	myIsOpen = false;
	for (auto& slot : mySlots)
	{
		slot->OnInventoryClose();
	}
	if (myActionScroll)
	{
		InventoryManager::GetInstance()->SubscribeToEvent("Scroll"_tgaid, this);
		InventoryManager::GetInstance()->RegisterActiveScrollSlots(mySelectableSlots);
	}
}

void Inventory::AddSelectableSlot(ActionSlot* aScrollSlot)
{
	myActionScroll = true;
	mySelectableSlots.push_back(aScrollSlot);
}

void Inventory::ActivateActionSlots()
{
	for (auto& slot : mySlots)
	{
		if (ActionSlot* actionSlot = dynamic_cast<ActionSlot*>(slot.get()))
		{
			actionSlot->OnInventoryClose();
		}
	}
}

void Inventory::OpenAllSlots()
{
	for (auto& slot : mySlots)
	{
		slot->OnInventoryOpen();
	}
}

void Inventory::DisableAllSlotsForItemMenu()
{
	for (auto& slot : mySlots)
	{
		slot->DisableAllForItemMenu();
	}
}

void Inventory::Render()
{
	if (!myIsOpen)
	{
		for (auto& slot : mySlots)
		{
			if (ActionSlot* actionSlot = dynamic_cast<ActionSlot*>(slot.get()))
			{
				actionSlot->Render();
			}
		}
		return;
	}

	for (auto& sprite : myDecorativeSprites)
	{
		Tga::Engine::GetInstance()->GetGraphicsEngine().GetSpriteDrawer().Draw(sprite.second, sprite.first);
	}

	for (auto& slot : mySlots)
	{
		slot->Render();
	}

	Tga::Matrix4x4f transform = Tga::Engine::GetInstance()->GetGraphicsEngine().GetGraphicsStateStack().GetTransform();
	for (auto& text : myTexts)
	{
		Tga::Engine::GetInstance()->GetGraphicsEngine().GetGraphicsStateStack().SetTransform(text.second);
		text.first.Render();
	}
	Tga::Engine::GetInstance()->GetGraphicsEngine().GetGraphicsStateStack().SetTransform(transform);

}

// The event subscribed to below will ONLY ever trigger if the inventory is set to open with a key - if not, the event will never even be registered to begin with
void Inventory::ReceiveEvent(Tga::StringId anEvent, void* someData)
{
	someData;
	std::string event = myName.GetString();
	if (anEvent == Tga::StringRegistry::RegisterOrGetString(event + "_Select"))
	{
		if (myIsOpen)
		{
			InventoryManager::GetInstance()->CloseInventory(myName);
		}
		else
		{
			InventoryManager::GetInstance()->OpenInventory(myName);
		}
	}
	else if (anEvent == "Scroll"_tgaid)
	{
		float* wheelDelta = static_cast<float*>(someData);
		InventoryManager::GetInstance()->ActionBarScroll(*wheelDelta);
	}
}


void Inventory::SpawnItem(std::shared_ptr<ItemInstance> anItem)
{
	// Try to spawn the full stack - if able, return true, otherwise return false so we keep looking for another available slot
	auto spawnFullStack = [](std::shared_ptr<Slot>& slot, ItemInstance* item, Inventory* inventory)
		{
			if (slot->GetCurrentItem())
				return false;
			std::shared_ptr<ItemInstance> spawnItem = std::make_shared<ItemInstance>(*item);
			if (inventory->myIsOpen)
				spawnItem->OnEnable();

			spawnItem->SetCurrentSlot(slot.get());
			slot->SetCurrentItem(spawnItem);

			if (item->GetCurrentAmount() > item->GetMaxAmount())
			{
				item->ForceRemoveAmount(item->GetMaxAmount());
				spawnItem->ForceRemoveAmount(item->GetCurrentAmount());
				return false;
			}
			else
			{
				item->ForceRemoveAmount(spawnItem->GetCurrentAmount());
				return true;
			}
		};

	// Try to put in available action slot first if inventory is closed
	if (!myIsOpen)
	{
		for (auto& slot : mySlots)
		{
			if (!dynamic_cast<ActionSlot*>(slot.get()))
				continue;
			if (spawnFullStack(slot, anItem.get(), this))
				return;
		}
	}

	// Otherwise, try the first available slot in the open inventory
	// Also try this if it's closed but the action slots are full
	for (auto& slot : mySlots)
	{
		if (spawnFullStack(slot, anItem.get(), this))
			return;
	}
}

std::shared_ptr<ItemObject> Inventory::AddItem(Tga::StringId anItemTgoName, int anAmount)
{
	auto items = ItemFactory::GetInstance()->SpawnItems(anItemTgoName, anAmount);
	std::shared_ptr<ItemObject> itemObject = nullptr;
	for (auto& item : items)
	{
		AddItem(item);
		if (item->GetCurrentAmount() <= 0)
			break;

		if (item->GetCurrentAmount() > 0)
		{
			SpawnItem(item);
			if (item->GetCurrentAmount() <= 0)
				break;
		}
	}

	if (items.back())
		itemObject = items.back()->GetItemObject();

	return itemObject;
}

std::shared_ptr<ItemObject> Inventory::AddItem(Tga::StringId anItemTgoName, std::vector<std::any> someArguments)
{
	std::shared_ptr<ItemObject> itemObject = nullptr;
	std::shared_ptr<ItemInstance> item = ItemFactory::GetInstance()->GetItemInstance(anItemTgoName, someArguments);
	AddItem(item);

	if (item->GetCurrentAmount() > 0)
	{
		SpawnItem(item);
	}
	if (item->GetCurrentAmount() > 0)
		return itemObject;

	if (item)
		itemObject = item->GetItemObject();

	return itemObject;
}

std::shared_ptr<ItemObject> Inventory::AddItem(std::shared_ptr<ItemObject> anItemObject)
{
	std::shared_ptr<ItemObject> itemObject = nullptr;
	std::shared_ptr<ItemInstance> item = ItemFactory::GetInstance()->GetItemInstance(anItemObject);
	AddItem(item);

	if (item->GetCurrentAmount() > 0)
	{
		SpawnItem(item);
	}
	if (item->GetCurrentAmount() > 0)
		return itemObject;

	if (item)
		itemObject = item->GetItemObject();

	return itemObject;
}

void Inventory::AddItem(std::shared_ptr<ItemInstance> anItem)
{
	// Look through if any of the item already exists, and add to those
	for (auto& slot : mySlots)
	{
		if (auto& item = slot->GetCurrentItem())
		{
			if (item->GetName() == anItem->GetName() && item->GetMaxAmount() > item->GetCurrentAmount())
			{
				unsigned int overrun = item->AddAmount(anItem->GetCurrentAmount());
				anItem->ForceRemoveAmount(anItem->GetCurrentAmount() - overrun);
				if (overrun <= 0) return;
			}
		}
	}
}

Slot* Inventory::FindSlotByPosition(const Tga::Vector2f& aPosition)
{
	Slot* slot = nullptr;
	Tga::Vector2f slotPos = { 0.f,0.f };
	Tga::Vector2f slotHalfSize = { 0.f,0.f };
	for (auto& s : mySlots)
	{
		slotPos = s->GetPosition();
		slotHalfSize = s->GetSize() * 0.5f;

		if (aPosition.x > slotPos.x - slotHalfSize.x &&
			aPosition.x < slotPos.x + slotHalfSize.x &&
			aPosition.y > slotPos.y - slotHalfSize.y &&
			aPosition.y < slotPos.y + slotHalfSize.y)
		{
			slot = s.get();
		}
	}
	return slot;
}

const Tga::StringId& Inventory::GetName() const
{
	return myName;
}

void Inventory::SortGrid()
{
	int slots = static_cast<int>(mySlots.size());
	// Sort up to down
	for (int i = 0; i < slots - 1; i++)
	{
		for (int j = 0; j < slots - i - 1; j++)
		{
			if (mySlots[j]->GetPosition().y < mySlots[j + 1]->GetPosition().y)
				std::swap(mySlots[j], mySlots[j + 1]);
		}
	}

	// Sort left to right
	for (int i = 0; i < slots - 1; i++)
	{
		for (int j = 0; j < slots - i - 1; j++)
		{
			if (mySlots[j]->GetPosition().x > mySlots[j + 1]->GetPosition().x &&
				mySlots[j]->GetPosition().y <= mySlots[j + 1]->GetPosition().y)
				std::swap(mySlots[j], mySlots[j + 1]);
		}
	}
}
