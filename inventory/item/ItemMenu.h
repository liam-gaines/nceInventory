#pragma once
#include "../InteractableUI.h"
#include "ItemInstance.h"
#include <tge/scene/ScenePropertyTypes.h>

class ItemMenuItem;

class ItemMenu : public InteractableUI
{
public:
	ItemMenu(Slot* aSlot) : mySlot(aSlot) {};
	ItemMenu() {};
	~ItemMenu() {};

	void Init(const Tga::SceneObject& aSceneObject, 
				const std::span<const Tga::ScenePropertyDefinition>& someProperties, 
				const Tga::Inv_ItemMenuData& someMenuData);

	void SetEvent(Tga::StringId anEvent);
	const Tga::StringId& GetEvent();

	void OpenAtPosition(Tga::Vector2f aPos);
	void Close();

	bool GetIsOpen();

	void OnEnable();
	void OnDisable();

	void ReceiveEvent(Tga::StringId anEvent, void* someData) override;

	void SetSlot(Slot* aSlot);
	Slot* GetSlot();
	void Render() override;
private:
	bool myIsOpen = false;
	Slot* mySlot = nullptr;
	std::vector<std::shared_ptr<ItemMenuItem>> myMenuItems;
	Tga::StringId myEvent = "RMB_Click"_tgaid; // This may change depending on chosen settings
};

class ItemMenuItem : public InteractableUI
{
	friend class ItemInstance;
public:
	ItemMenuItem(Tga::SlotActionType aType, ItemMenu* aMenu) : myMenuItemType(aType), myParentMenu(aMenu) {};
	ItemMenuItem() {};
	~ItemMenuItem() {};

	void SetMenuItemType(Tga::SlotActionType aType);
	Tga::SlotActionType GetMenuItemType();

	void SetCurrentItem(ItemInstance* anItem);

	void OnLeftClickEnd() override;

private:
	Tga::SlotActionType myMenuItemType = Tga::SlotActionType::Count;
	ItemMenu* myParentMenu = nullptr;
	ItemInstance* myCurrentItem = nullptr;
};