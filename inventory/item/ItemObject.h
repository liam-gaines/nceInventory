#pragma once

class ItemInstance;

class ItemObject
{
public:
    ItemObject(std::vector<std::any> someArguments = {}) {};
    ItemObject(const ItemObject& anOther);
    ~ItemObject() = default;

    virtual void Init(void* someData) { someData; };
    virtual void OnEnable() {};
    virtual void OnDisable() {};

    virtual void OnPrimaryAction() {};
    virtual void OnSecondaryAction() {};
    virtual void OnSelect() {};
    virtual void OnDeselect() {};
    virtual void OnDrop() {};
    virtual void OnDestroy() {};

    void SetItemInstance(ItemInstance* anItem);
    void SetCustomData(void* someData);
private:
    ItemInstance* myItemInstance = nullptr;
    Tga::StringId myName = ""_tgaid;
    void* myCustomData = nullptr;
};