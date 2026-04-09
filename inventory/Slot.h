#pragma once
#include "InteractableUI.h"
#include "InputCommon.h"
#include "item/ItemToolTip.h"
#include "InventoryCommon.h"
#include <tge/scene/SceneObjectDefinitionManager.h>

class ItemInstance;
class Inventory;
class ItemMenu;
class ActionSlot;

class Slot : public InteractableUI
{
public:
	Slot() = default;
	Slot(Inventory* anInventory) : myInventory(anInventory) {};
	~Slot() = default;
	void Init(Tga::SceneObjectDefinitionManager& aSceneObjectDefinitionManager, 
				const Tga::SceneObject& aSceneObject, 
				const std::vector<Tga::ScenePropertyDefinition>& someProperties);


	void SetInventory(Inventory* anInventory);
	Inventory* GetInventory();

	void Render() override;

	const Tga::Matrix4x4f& GetTransform() const;

	// Events
	virtual void OnInventoryOpen();
	virtual void OnInventoryClose();

	void ReceiveEvent(Tga::StringId anEvent, void* someData) override;
	bool OnHoverEnter() override;
	
	void OnDisable() override; // No counterpart for this - we use InteractableUI::OnEnable() instead
	void DisableAllForItemMenu();

	// Item
	void SetCurrentItem(std::shared_ptr<ItemInstance> anItem);
	const std::shared_ptr<ItemInstance>& GetCurrentItem() const;
	void RemoveCurrentItem();
	void SwitchItemWithSlot(Slot* aSlot);
	void UpdateToolTipInfo();
	const Tga::Text* GetItemAmountText() const;

	// Actions
	void MapActionEvent(Tga::StringId anEvent, Tga::SlotActionType anAction);
	void Item_UsePrimaryAction();
	void Item_UseSecondaryAction();
	void Item_SplitOne();
	void Item_SplitHalf();
	void Item_GrabOne();
	void Item_GrabHalf();
	void Item_GrabAll();
	void Item_Drop();
	void Item_Destroy();
	void ItemMenu_Open();

protected:
	Inventory* myInventory = nullptr;
	std::shared_ptr<ItemInstance> myCurrentItem = nullptr;

	// Optional
	std::shared_ptr<ItemToolTip> myToolTip = nullptr;
	std::shared_ptr<ItemMenu> myItemMenu = nullptr;

	// Actions
	std::unordered_map<Tga::StringId, std::function<void()>> myMappedActions;
};