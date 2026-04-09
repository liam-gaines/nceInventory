#include "stdafx.h"
#include "Item_Backpack.h"
#include "../../InventoryManager.h"
#include "../../Inventory.h"

Item_Backpack::Item_Backpack(std::vector<std::any> someArguments) : ItemObject(someArguments)
{
	if (someArguments.empty())
	{
		// vvv Example Inventory
		myInventoryToOpen = InventoryManager::GetInstance()->GetInventory("Blue_INV"_tgaid).lock().get();
	}
	else
	{
		const char* name = std::any_cast<const char*>(someArguments[0]);
		std::string stringName = name;
		Tga::StringId stringId = Tga::StringRegistry::RegisterOrGetString(name);
		myInventoryToOpen = InventoryManager::GetInstance()->GetInventory(stringId).lock().get();
	}
}

Item_Backpack::Item_Backpack(const Item_Backpack& anOther)
{
	*this = anOther;
}

void Item_Backpack::OnPrimaryAction()
{
	if (!myInventoryToOpen)
		return;

	if (!myInventoryToOpen->myIsOpen)
	{
		InventoryManager::GetInstance()->OpenInventory(myInventoryToOpen->GetName());
	}
	else
	{
		InventoryManager::GetInstance()->CloseInventory(myInventoryToOpen->GetName());
	}
}

//REGISTER_ITEM_OBJECT(Item_Backpack, "Item_Key");