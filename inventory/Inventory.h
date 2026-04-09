#pragma once
#include <tge/sprite/sprite.h>
#include <tge/inventory/InteractableUI.h>

class Slot;
class ActionSlot;
class ActionSlot;
class ItemInstance;
class ItemObject;

class Inventory : public InteractableUI
{
	friend class InventoryManager;
	friend class Item_Backpack;
public:
	Inventory() = default;
	~Inventory() = default;
	void Init();
	bool Update();
	void Render() override;

	void ReceiveEvent(Tga::StringId anEvent, void* someData) override;

	void OnEnable() override;
	void OnDisable() override;

	void OnOpen();
	void OnClose();

	void AddSelectableSlot(ActionSlot* aScrollSlot);
	void ActivateActionSlots();
	void OpenAllSlots();
	void DisableAllSlotsForItemMenu();

	// Alternatives for adding items
	std::shared_ptr<ItemObject> AddItem(Tga::StringId anItemTgoName, int anAmount = 1);
	std::shared_ptr<ItemObject> AddItem(Tga::StringId anItemTgoName, std::vector<std::any> someArguments);
	std::shared_ptr<ItemObject> AddItem(std::shared_ptr<ItemObject> anItemObject);

	void SpawnItem(std::shared_ptr<ItemInstance> anItem);
	void AddItem(std::shared_ptr<ItemInstance> anItem);
	Slot* FindSlotByPosition(const Tga::Vector2f& aPosition);
	const Tga::StringId& GetName() const;

private:
	void SortGrid();
	
	// Info
	bool myIsOpen = false;
	bool myActionScroll = false;
	Tga::StringId myName = ""_tgaid;

	// Elements
	std::vector<std::shared_ptr<Slot>> mySlots;
	std::vector<ActionSlot*> myActionSlots;
	std::vector<ActionSlot*> mySelectableSlots;

	std::vector<std::shared_ptr<ItemObject>> myItems;
	
	// Rendering
	std::vector<std::pair<Tga::Sprite3DInstanceData, Tga::SpriteSharedData>> myDecorativeSprites;
	std::vector<std::pair<Tga::Text, Tga::Matrix4x4f>> myTexts;
	std::shared_ptr<Tga::Camera> myCamera = nullptr;
};