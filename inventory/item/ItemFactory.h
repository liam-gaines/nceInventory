#pragma once
#include <tge/stringRegistry/StringRegistry.h>
#include "ItemInstance.h"
#include <typeindex>
#include <concepts>

class ItemBase;

class ItemFactory
{
public:
	ItemFactory() {};
	~ItemFactory() {};
	void Init(std::string_view aDirectoryPath, Tga::SceneObjectDefinitionManager& aSceneObjectDefinitionManager);
	std::vector<std::shared_ptr<ItemInstance>> SpawnItemWindow(); // Debug window to spawn items
	std::vector<std::shared_ptr<ItemInstance>> SpawnItems(Tga::StringId aName, int anAmount = 1);

	std::shared_ptr<ItemInstance> GetItemInstance(Tga::StringId aName, std::vector<std::any> someArguments = {});
	std::shared_ptr<ItemInstance> GetItemInstance(std::shared_ptr<ItemObject> anItemObject);
	std::shared_ptr<ItemObject> GetItemObject(Tga::StringId aName, std::vector<std::any> someArguments = {});

	template<typename T>
		requires std::derived_from<T, ItemObject>
	static void RegisterItemObject(const char* anItemName);

	static ItemFactory* GetInstance();
	static void CloseFactory();
private:
	static ItemFactory* myInstance;
	void RegisterItemBase(std::shared_ptr<ItemBase>& anItem, Tga::StringId aName);
	std::unordered_map<Tga::StringId, std::shared_ptr<ItemBase>> myRegisteredItems;
	std::unordered_map<Tga::StringId, std::function<std::shared_ptr<ItemObject>(std::vector<std::any>)>> myMappedItems;
	std::unordered_map<std::type_index, Tga::StringId> myTypeToInstances;
};

template<typename T>
struct ItemRegister
{
	ItemRegister(const char* aName)
	{
		ItemFactory::RegisterItemObject<T>(aName);
	}
};

#define REGISTER_ITEM_OBJECT(T, NAME) \
	static ItemRegister<T> ItemRegister_##T(NAME);


template<typename T>
	requires std::derived_from<T, ItemObject>
inline static void ItemFactory::RegisterItemObject(const char* anItemName)
{
	Tga::StringId name = Tga::StringRegistry::RegisterOrGetString(anItemName);
	if (name.IsEmpty())
		return;

	GetInstance()->myTypeToInstances.emplace(std::type_index(typeid(T)), name);

	GetInstance()->myMappedItems[name] = [](std::vector<std::any> someArguments) -> std::shared_ptr<ItemObject>
		{
			return std::make_shared<T>(someArguments);
		};
}