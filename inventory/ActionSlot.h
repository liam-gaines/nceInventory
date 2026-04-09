#pragma once
#include "InteractableUI.h"
#include "InputCommon.h"
#include "Slot.h"
#include "InventoryCommon.h"
#include <tge/scene/SceneObjectDefinitionManager.h>

class ItemInstance;
class Inventory;
class ItemMenu;
class ActionSlot_Usage;

class ActionSlot : public Slot
{
	friend class ActionSlot_Usage_KeyToUse;
	friend class ActionSlot_Usage_KeyToSelect;
	friend class ActionSlot_Usage_ClickOnToUse;
	friend class ActionSlot_Usage_OnlyUseFromMenu;
public:
	enum class ActivationState
	{
		Active,
		Inventory,
		Inactive,
		Count
	};

	ActionSlot() = default;
	ActionSlot(Inventory* anInventory) : Slot(anInventory) {};
	~ActionSlot() = default;
	void Init(Tga::SceneObjectDefinitionManager& aSceneObjectDefinitionManager, const Tga::SceneObject& aSceneObject);

	void Render();

	// Events
	void OnEnable() override;
	void OnDisable() override;
	void OnInventoryOpen() override;
	void OnInventoryClose() override;

	void OnLeftClickStart() override;
	void OnRightClickStart() override;
	void OnSelect();
	void OnDeselect();

	void ReceiveEvent(Tga::StringId anEvent, void* someData) override;
	bool OnHoverEnter() override;

	// Info
	void SetActivationState(ActivationState aState);
	const Tga::StringId& GetName() const;
	const Tga::StringId& GetInputName() const;

private:
	Tga::StringId myName;

	// Usage
	std::unique_ptr<ActionSlot_Usage> myUsage;
	KeyCode myInputKey;
	Tga::StringId myInputName;

	// Activation
	ActivationState myActivationState;
	ActionSlot_ActivationSetting myActivation = ActionSlot_ActivationSetting::OnAllClosed; // Not implemented yet
	bool myShowToolTipWhenClosed = false;

	// Selected
	AnimatedSprite mySelectIndicator;
	bool myIsSelected = false;
};

// ActionSlot_Usage

class ActionSlot_Usage
{
public:
	ActionSlot_Usage(ActionSlot* anActionSlot) : myActionSlot(anActionSlot) {};
	ActionSlot_Usage() = delete;
	~ActionSlot_Usage() = default;

	virtual void OnActiveEvent(Tga::StringId anEvent) { anEvent; };

protected:
	ActionSlot* myActionSlot = nullptr;
};

class ActionSlot_Usage_KeyToUse : public ActionSlot_Usage
{
public:
	ActionSlot_Usage_KeyToUse(ActionSlot* anActionSlot) : ActionSlot_Usage(anActionSlot) {};
	void OnActiveEvent(Tga::StringId anEvent) override;
};
class ActionSlot_Usage_KeyToSelect : public ActionSlot_Usage
{
public:
	ActionSlot_Usage_KeyToSelect(ActionSlot* anActionSlot) : ActionSlot_Usage(anActionSlot) {};
	void OnActiveEvent(Tga::StringId anEvent) override;
};
class ActionSlot_Usage_ClickOnToUse : public ActionSlot_Usage
{
public:
	ActionSlot_Usage_ClickOnToUse(ActionSlot* anActionSlot) : ActionSlot_Usage(anActionSlot) {};
	void OnActiveEvent(Tga::StringId anEvent) override;
};
class ActionSlot_Usage_OnlyUseFromMenu : public ActionSlot_Usage
{
public:
	ActionSlot_Usage_OnlyUseFromMenu(ActionSlot* anActionSlot) : ActionSlot_Usage(anActionSlot) {};
	void OnActiveEvent(Tga::StringId anEvent) override;
};