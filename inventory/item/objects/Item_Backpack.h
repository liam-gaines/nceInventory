#pragma once
#include "../ItemObject.h"

class Inventory;

class Item_Backpack : public ItemObject
{
public:
    Item_Backpack(std::vector<std::any> someArguments = {});
    Item_Backpack(const Item_Backpack& anOther);
    ~Item_Backpack() = default;

    void OnPrimaryAction() override;
    void OnSecondaryAction() override {};
    void OnSelect() override {};
    void OnDeselect() override {};
    void OnDrop() override {};
    void OnDestroy() override {};
private:
    Inventory* myInventoryToOpen = nullptr;
};