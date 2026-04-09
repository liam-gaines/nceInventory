#pragma once
#include "ItemBase.h"
#include "../InteractableUI.h"

class ItemObject;
class Slot;
class Inventory;

class ItemInstance : public ItemBase, public InteractableUI
{
public:
    ItemInstance() = default;
    ItemInstance(const ItemBase& anItemBase, std::vector<std::any> someArguments = {});
    ItemInstance(const ItemBase& anItemBase, std::shared_ptr<ItemObject> anItemObject);
    ~ItemInstance() = default;

    void Init();
    void Render() override;

    const Tga::ItemData& GetItemData() const;
    
    // Slot
    void SetCurrentSlot(Slot* aSlot);
    Slot* GetCurrentSlot();
    void RemoveSlot(Slot* aSlot);
    // For grid-based inventory -- not implemented 
    //void SetCurrentSlots(const std::vector<Slot*>& someSlots);
    std::vector<Slot*>& GetCurrentSlots();

    // ItemObject
    void SetItemObject(ItemObject* anItemObject);
    const std::shared_ptr<ItemObject>& GetItemObject() const;

    // Item Stacking
    unsigned int SetAmount(unsigned int anAmount);
    const unsigned int& GetCurrentAmount() const;
    unsigned int AddAmount(unsigned int anAmount);
    unsigned int TryRemoveAmount(unsigned int anAmount);
    unsigned int ForceRemoveAmount(unsigned int anAmount);
    void ResetGrabLeftoverAmount();
    void UpdateAmountText();

    void TryGrab(unsigned int anAmount);
    void TrySplit(unsigned int anAmount);
    bool GetIsMoving();
    
    // Item Actions
    void OnPrimaryUse();
    void OnSecondaryUse();
    void OnSelect();
    void OnDeselect();
    void Consume();

    // UI Actions
    void OnEnable() override;
    void OnDisable() override;
    void OnMove(const Tga::Vector2f& aMousePos) override;
    void OnLeftClickStart() override;
    void OnLeftClickEnd() override;
    void OnRightClickStart() override;

private:
    std::vector<Slot*> myCurrentSlots; // For grid-based inventory -- not implemented 
    std::shared_ptr<ItemObject> myItemObject = nullptr;

    unsigned int myAmount = 1;
    unsigned int myGrabLeftoverAmount = 0;
    bool myIsMoving = false;
};