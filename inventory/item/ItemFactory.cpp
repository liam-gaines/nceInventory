#include "stdafx.h"
#include "ItemFactory.h"
#include <tge/scene/SceneObjectDefinitionManager.h>
#include <tge/math/FMath.h>
#include "ItemObject.h"

ItemFactory* ItemFactory::myInstance = nullptr;

ItemFactory* ItemFactory::GetInstance()
{
	if (myInstance == nullptr)
	{
		myInstance = new ItemFactory;
	}

	return myInstance;
}

void ItemFactory::CloseFactory()
{
	if (myInstance)
	{
		delete myInstance;
		myInstance = nullptr;
	}
}

void ItemFactory::Init(std::string_view aDirectoryPath, Tga::SceneObjectDefinitionManager& aSceneObjectDefinitionManager)
{
	for (const auto& entry : std::filesystem::recursive_directory_iterator(Tga::Settings::ResolveAssetPath(aDirectoryPath)))
	{
		if (entry.path().extension() != ".tgo")
			continue;

		std::filesystem::path relPath = fs::relative(entry.path(), Tga::Settings::ResolveAssetPath(aDirectoryPath));
		relPath.replace_extension("");
		std::string name = relPath.string();
		size_t pos = name.find_last_of("\\");
		if (pos != std::string::npos)
			name = name.substr(pos + 1, name.length());
		Tga::StringId itemName = Tga::StringRegistry::RegisterOrGetString(name);

		Tga::SceneObjectDefinition* objDef = aSceneObjectDefinitionManager.Get(itemName);
		for (auto& property : objDef->GetProperties())
		{
			if (property.type == Tga::GetPropertyType<Tga::CopyOnWriteWrapper<Tga::Inv_ElementData>>())
			{
				if (property.value.Get<Tga::CopyOnWriteWrapper<Tga::Inv_ElementData>>()->Get().element == Tga::InventoryElement::Item)
				{
					std::shared_ptr<ItemBase> item = std::make_shared<ItemBase>();
					item->Init(objDef);
					RegisterItemBase(item, itemName);
				}
			}
		}
	}
}

std::shared_ptr<ItemInstance> ItemFactory::GetItemInstance(Tga::StringId aName, std::vector<std::any> someArguments)
{
	auto it = myRegisteredItems.find(aName);
	if (it != myRegisteredItems.end())
	{
		std::shared_ptr<ItemInstance> item = std::make_shared<ItemInstance>(*it->second.get(), someArguments);
		item->Init();
		return item;
	}
	return std::shared_ptr<ItemInstance>();
}

std::vector<std::shared_ptr<ItemInstance>> ItemFactory::SpawnItemWindow()
{
	std::vector<std::shared_ptr<ItemInstance>> items;
	std::shared_ptr<ItemInstance> item = nullptr;

	if (ImGui::Begin("Spawn Item"))
	{
		std::vector<std::string> itemNames;
		itemNames.emplace_back("Select Item");

		for (auto& entry : myRegisteredItems | std::views::keys)
		{
			itemNames.emplace_back(entry.GetString());
		}

		auto getItemName = [](void* data, int idx)
			{
				std::string* itemName = (std::string*)data;
				return itemName[idx].c_str();
			};

		static int itemIndex = 0;
		static int amount = 1;
		ImGui::Combo("##items", &itemIndex, getItemName, itemNames.data(), (int)itemNames.size());
		if (ImGui::InputInt("Amount", &amount, 1))
		{
			amount = (amount < 1) ? 1 : amount;
		}

		if (ImGui::SmallButton("Spawn!") && itemIndex > 0)
		{
			Tga::StringId name = Tga::StringRegistry::RegisterOrGetString(itemNames[itemIndex]);
			unsigned int overrun = static_cast<unsigned int>(amount);
			while (overrun > 0)
			{
				item = GetItemInstance(name);
				item->Init();
				overrun = item->AddAmount(overrun - 1);
				items.push_back(item);
			}
		}

		ImGui::End();
	}

	return items;
}

std::vector<std::shared_ptr<ItemInstance>> ItemFactory::SpawnItems(Tga::StringId aName, int anAmount)
{
	std::vector<std::shared_ptr<ItemInstance>> items;
	std::shared_ptr<ItemInstance> item = nullptr;
	if (anAmount <= 0)
		return items;

	unsigned int overrun = static_cast<unsigned int>(anAmount);
	// Keep spawning new stacks if needed
	while (overrun > 0)
	{
		item = GetItemInstance(aName);
		item->Init();
		overrun = item->AddAmount(overrun - 1);
		items.push_back(item);
	}

	return items;
}

std::shared_ptr<ItemInstance> ItemFactory::GetItemInstance(std::shared_ptr<ItemObject> anItemObject)
{
	auto itName = myTypeToInstances.find(std::type_index(typeid(*anItemObject)));
	if (itName != myTypeToInstances.end())
	{
		auto itItem = myRegisteredItems.find(itName->second);
		if (itItem != myRegisteredItems.end())
		{
			std::shared_ptr<ItemInstance> item = std::make_shared<ItemInstance>(*itItem->second.get(), std::static_pointer_cast<ItemObject>(anItemObject));
			item->Init();
			return item;
		}
	}
	return std::shared_ptr<ItemInstance>();
}

std::shared_ptr<ItemObject> ItemFactory::GetItemObject(Tga::StringId aName, std::vector<std::any> someArguments)
{
	if (myMappedItems.contains(aName))
	{
		return myMappedItems.find(aName)->second(someArguments);
	}
	return nullptr;
}

void ItemFactory::RegisterItemBase(std::shared_ptr<ItemBase>& anItem, Tga::StringId aName)
{
	myRegisteredItems.try_emplace(aName, anItem);
}
