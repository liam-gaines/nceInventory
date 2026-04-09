#pragma once
#include <string_view>
#include <tge/stringRegistry/StringRegistry.h>
#include <tge/inventory/InputCommon.h>
#include "item/ItemFactory.h"

namespace std {
    template <>
    struct hash<KeyCombo>
    {
        size_t operator()(const KeyCombo& k) const
        {
            size_t h = std::hash<KeyCode>()(k.key) ^
                std::hash<KeyState>()(k.state);

            for (auto& key : k.comboKeys)
            {
                h ^= std::hash<KeyCode>()(key) + 0x9e3779b9 + (h << 6) + (h >> 2);
            }

            return h;
        }
    };
}

class Tga::InputManager;
class Inventory;
class InteractableUI;
class ItemFactory;
class ActionSlot;

class InventoryManager
{
    friend class Inventory;
public:
    InventoryManager() = default;
    ~InventoryManager();
    bool Init(Tga::InputManager* anInputManager, std::string_view anInventoryDirectoryPath, std::string_view anItemDirectoryPath);
    bool Init(Tga::InputManager* anInputManager, std::string_view aDirectoryPath);
    void Update();


    // Inventory
    std::weak_ptr<Inventory> GetInventory(Tga::StringId aName);
    bool EnableInventory(Tga::StringId aName);
    void DisableInventory(Tga::StringId aName);
    bool OpenInventory(Tga::StringId aName);
    void CloseInventory(Tga::StringId aName);
    
    // Slots
    Slot* SearchForSlotByPosition(const Tga::Vector2f& aPosition);
    void EnableAllSlots(bool anOnlyEnableOpen = true);
    void DisableSlotsForItemMenu();
    bool GetAnyItemMenuIsOpen();

    // Action Slots
    void SetSelectedActionSlot(ActionSlot* anActionSlot);
    ActionSlot* GetSelectedActionSlot();
    void DeselectActionSlot();
    void RegisterActiveScrollSlots(const std::vector<ActionSlot*> someActionSlots);
    void UnregisterActiveScrollSlots(const std::vector<ActionSlot*> someActionSlots);
    void ActionBarScroll(float aScrollDelta);

    // Events
    void SendEvent(Tga::StringId anEvent, void* someData);
    void KeyBindEvent(Tga::StringId anEvent, KeyCode aKeyCode, KeyState aKeyState);
    void KeyBindEvent(Tga::StringId anEvent, KeyCode aKeyCode, KeyState aKeyState, std::vector<KeyCode> someComboKeys);
    void UnbindEvent(Tga::StringId anEvent, KeyCode aKeyCode, KeyState aKeyState);
    void UnbindEvent(Tga::StringId anEvent, KeyCode aKeyCode, KeyState aKeyState, std::vector<KeyCode> someComboKeys);
    Tga::Vector2f GetMouseScreenPos();

    void SubscribeToEvent(Tga::StringId anEvent, InteractableUI* anObserver);
    void UnsubscribeFromEvent(Tga::StringId anEvent, InteractableUI* anObserver);

    void EnableAllInputs();
    void DisableAllInputs();

    // Other
    const Tga::Camera* GetCamera();

    // Static
    static InventoryManager* GetInstance();
    static void CloseManager();

private:
    static InventoryManager* myInstance;
    
    // Load
    bool LoadInventories(std::string_view aDirectoryPath, Tga::SceneObjectDefinitionManager& aSceneObjectDefinitionManager);
    std::shared_ptr<Inventory> LoadInventoryFromScene(Tga::SceneObjectDefinitionManager& aSceneObjectDefinitionManager, Tga::Scene& aScene);
    void LoadGrid(Tga::SceneObjectDefinitionManager& aSceneObjectDefinitionManager, 
                    const std::shared_ptr<Tga::SceneObject>& aSceneObject, 
                    const std::shared_ptr<Inventory>& anInventory);


    Tga::StringId DrawOpenCloseInventoryWindow();
    void SortActiveScrollSlots();

    // Input
    void SendInputEvents();
    bool CheckInput(KeyCode aKeyCode, KeyState aKeyState);

    // Inventories
    std::vector<Inventory*> myEnabledInventories;
    std::unordered_map<Tga::StringId, std::shared_ptr<Inventory>> myInventories;

    // Input
    std::unordered_map<Tga::StringId, std::vector<InteractableUI*>> myObservers;
    std::unordered_map<KeyCombo, std::vector<Tga::StringId>> myMappedEvents;
    Tga::InputManager* myInputManager = nullptr;
    bool myInputsEnabled = true;

    // Action Slots
    ActionSlot* mySelectedActionSlot = nullptr;
    std::vector<ActionSlot*> myActiveScrollSlots;
    bool myScrolledThisFrame = false;
    
    // Other
    std::shared_ptr<Tga::Camera> myCamera;
    bool myAnyItemMenuOpen = false;
};

//template<typename T>
//inline const void InventoryManager::RegisterItemObject(const char* aName)
//{
//    if (myItemFactory)
//        myItemFactory->RegisterItemObject<T>(aName);
//}
