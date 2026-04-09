#include "stdafx.h"
#include "ItemInstance.h"
#include "../Slot.h"
#include "../InventoryManager.h"
#include "../Inventory.h"
#include "ItemObject.h"

//ItemInstance::ItemInstance(ItemObject* anItemObject) : myItemObject(anItemObject){}

ItemInstance::ItemInstance(const ItemBase& anItemBase, std::vector<std::any> someArguments)
{
	myData = anItemBase.myData;

	myItemObject = ItemFactory::GetInstance()->GetItemObject(myData.tgoName, someArguments);
	if (myItemObject)
		myItemObject->SetItemInstance(this);
}

ItemInstance::ItemInstance(const ItemBase& anItemBase, std::shared_ptr<ItemObject> anItemObject)
{
	myData = anItemBase.myData;

	myItemObject = anItemObject;
	if (myItemObject)
		myItemObject->SetItemInstance(this);
}

void ItemInstance::Init()
{
	InitColors();
	Tga::TRS trs;
	mySprite.Init(myData.sprite, trs);
	myHalfSize = mySprite.GetScaledSize() * 0.5f;
	myDebugDrawing = false;
	myUseColors = false;
	Tga::Text text = Tga::Text("Text/BarlowSemiCondensed-Regular.ttf", Tga::FontSize_24);
	text.SetPosition(Tga::Vector2f{ 0.f, -myHalfSize.y * 1.1f });
	myTexts.emplace("Amount Text"_tgaid, text);
}

void ItemInstance::Render()
{
	if (myGrabLeftoverAmount > 0)
	{
		Tga::Vector2f hoverPosition = myPosition;
		unsigned int grabAmount = myAmount;
		myPosition = GetCurrentSlot()->GetPosition();
		mySprite.SetPosition(myPosition);
		myTransform.SetPosition({ myPosition.x, myPosition.y, myTransform.GetPosition().z});
		SetAmount(myGrabLeftoverAmount);

		// Render in original slot
		InteractableUI::Render();

		// Render the new stack in current hover position
		myPosition = hoverPosition;
		mySprite.SetPosition(hoverPosition);
		myTransform.SetPosition({ myPosition.x, myPosition.y, myTransform.GetPosition().z });
		SetAmount(grabAmount);
	}
	
	if (myIsMoving)
	{
		// Ensure that that moving item always renders in front of the others
		Tga::Vector3f pos = mySprite.GetPosition();
		mySprite.SetPosition({ pos.x, pos.y, pos.z - 20.f });
		myTransform.SetPosition({ pos.x, pos.y, myTransform.GetPosition().z -25.f });
		InteractableUI::Render();
		mySprite.SetPosition(pos);
		myTransform.SetPosition({ myPosition.x, myPosition.y, myTransform.GetPosition().z + 25.f });
	}
	else
		InteractableUI::Render();
}

void ItemInstance::SetCurrentSlot(Slot* aSlot)
{
	std::vector<Slot*> slots = { aSlot };

	Tga::Matrix4x4f transform = aSlot->GetTransform();
	transform.Scale(mySprite.GetScale());
	mySprite.SetTransform(aSlot->GetTransform());
	mySprite.SetScaledSize(aSlot->GetSize() * 0.8f);
	myHalfSize = mySprite.GetScaledSize() * 0.5f;
	myPosition = aSlot->GetPosition();
	myTransform.SetPosition({ myPosition.x, myPosition.y, aSlot->GetPosVec3().z - 5.f});
	mySprite.SetPosition(myPosition);
	if (aSlot->GetItemAmountText())
		myTexts["Amount Text"_tgaid] = *aSlot->GetItemAmountText();
	else
		myTexts["Amount Text"_tgaid].SetPosition(Tga::Vector2f{ 0.f, myHalfSize.y * -1.1f });
	UpdateAmountText();

	myCurrentSlots = slots;
}

// For tactical grid inventory, not implemented
// 
//void ItemInstance::SetCurrentSlots(const std::vector<Slot*>& someSlots)
//{
//	for (auto& slot : myCurrentSlots)
//	{
//		slot->RemoveCurrentItem();
//	}
//
//	myCurrentSlots = someSlots;
//
//	for (auto& slot : myCurrentSlots)
//	{
//		slot->SetCurrentItem(std::make_shared<ItemInstance>(*this));
//
//	}
//}

unsigned int ItemInstance::SetAmount(unsigned int anAmount)
{
	unsigned int overrun = (anAmount > myData.maxAmount) ? anAmount - myData.maxAmount : 0;
	myAmount = anAmount;
	UpdateAmountText();
	return overrun;
}

const unsigned int& ItemInstance::GetCurrentAmount() const
{
	return myAmount;
}

Slot* ItemInstance::GetCurrentSlot()
{
	return myCurrentSlots.back();
}

std::vector<Slot*>& ItemInstance::GetCurrentSlots()
{
	return myCurrentSlots;
}

void ItemInstance::SetItemObject(ItemObject* anItemObject)
{
	myItemObject = std::make_shared<ItemObject>(*anItemObject);
}

const std::shared_ptr<ItemObject>& ItemInstance::GetItemObject() const
{
	return myItemObject;
}

void ItemInstance::TryGrab(unsigned int anAmount)
{
	int amount = (anAmount > 0) ? anAmount : myAmount;
	Initiate_LeftClickStart();
	InventoryManager::GetInstance()->SubscribeToEvent("LMB_Click"_tgaid, this);
	myGrabLeftoverAmount = myAmount - amount;
	SetAmount(amount);
}

void ItemInstance::TrySplit(unsigned int anAmount)
{
	int amount = (anAmount > 0) ? anAmount : myAmount;
	std::shared_ptr<ItemInstance> splitItem = std::make_shared<ItemInstance>(*this);
	splitItem->SetAmount(amount);
	GetCurrentSlot()->GetInventory()->SpawnItem(splitItem);
	if (splitItem->GetCurrentAmount() <= 0)
	{
		ForceRemoveAmount(amount);
		if (myAmount <= 0)
			Consume();
	}
}

bool ItemInstance::GetIsMoving()
{
	return myIsMoving;
}

unsigned int ItemInstance::AddAmount(unsigned int anAmount)
{
	unsigned int overrun = 0;
	myAmount += anAmount;
	if (myAmount > myData.maxAmount)
	{
		overrun = myAmount - myData.maxAmount;
		myAmount = myData.maxAmount;
	}
	UpdateAmountText();
	return overrun;
}

unsigned int ItemInstance::TryRemoveAmount(unsigned int anAmount)
{
	if (anAmount > myAmount)
	{
		return anAmount - myAmount;
	}
	else
	{
		myAmount -= anAmount;
		UpdateAmountText();
		return 0;
	}
}

unsigned int ItemInstance::ForceRemoveAmount(unsigned int anAmount)
{
	unsigned int missingAmount = 0;
	if (anAmount > myAmount)
	{
		missingAmount = anAmount - myAmount;
		myAmount = 0;
	}
	else
	{
		myAmount -= anAmount;
	}
	UpdateAmountText();
	return missingAmount;
}

void ItemInstance::ResetGrabLeftoverAmount()
{
	myGrabLeftoverAmount = 0;
}

void ItemInstance::UpdateAmountText()
{
	myTexts["Amount Text"_tgaid].SetText(myAmount > 1 ? std::to_string(myAmount) : "");
	//myTexts["Amount Text"_tgaid].SetPosition(Tga::Vector2f{ 0.f, myHalfSize.y * 1.1f });
}

const Tga::ItemData& ItemInstance::GetItemData() const
{
	return myData;
}

void ItemInstance::OnPrimaryUse()
{
	if (myItemObject)
	{
		myItemObject->OnPrimaryAction();
	}
	std::cout << "Item " << myData.name.GetString() << " used primary action!" << std::endl;

	if (!myData.consumable)
	{
		return;
	}
	ForceRemoveAmount(1);
	if (myAmount <= 0)
	{
		Consume();
	}
}

void ItemInstance::OnSecondaryUse()
{
	if (myItemObject)
	{
		myItemObject->OnSecondaryAction();
	}
	std::cout << "Item " << myData.name.GetString() << " used secondary action!" << std::endl;
}

void ItemInstance::OnSelect()
{
	if (myItemObject)
	{
		myItemObject->OnSelect();
	}
	std::cout << "Item " << myData.name.GetString() << " was selected!" << std::endl;
}

void ItemInstance::OnDeselect()
{
	if (myItemObject)
	{
		myItemObject->OnDeselect();
	}
	std::cout << "Item " << myData.name.GetString() << " was deselected!" << std::endl;
}

void ItemInstance::Consume()
{
	OnDisable();
	for (auto& slot : myCurrentSlots)
	{
		slot->RemoveCurrentItem();
	}
}


void ItemInstance::RemoveSlot(Slot* aSlot)
{
	int slotAmount = static_cast<int>(myCurrentSlots.size());
	for (size_t i = 0; i < slotAmount; i++)
	{
		if (myCurrentSlots[i] == aSlot)
		{
			myCurrentSlots[i] = myCurrentSlots[slotAmount - 1];
			myCurrentSlots.pop_back();
			break;
		}
	}
}

void ItemInstance::OnEnable()
{
	myIsEnabled = true;
	if (myItemObject)
		myItemObject->OnEnable();

	if (myGrabLeftoverAmount <= 0)
		InventoryManager::GetInstance()->UnsubscribeFromEvent("LMB_Release"_tgaid, this);
}

void ItemInstance::OnDisable()
{
	InteractableUI::OnDisable();
	if (myItemObject)
		myItemObject->OnDisable();
	InventoryManager::GetInstance()->UnsubscribeFromEvent("Move"_tgaid, this);
	InventoryManager::GetInstance()->UnsubscribeFromEvent("LMB_Release"_tgaid, this);
	if (myIsMoving)
		OnLeftClickEnd();
}

void ItemInstance::OnMove(const Tga::Vector2f& aMousePos)
{
	if (myInteractState == InteractState::Clicked || myInteractState == InteractState::Hover_Clicked)
	{
		InventoryManager::GetInstance()->SubscribeToEvent("LMB_Release"_tgaid, this);
		myPosition = aMousePos;
		mySprite.SetPosition(aMousePos);
		UpdateAmountText();
	}
}

void ItemInstance::OnLeftClickStart()
{
	if (myGrabLeftoverAmount <= 0)
	{
		myIsMoving = true;
		InventoryManager::GetInstance()->SubscribeToEvent("Move"_tgaid, this);
		InventoryManager::GetInstance()->SubscribeToEvent("LMB_Release"_tgaid, this);
	}
	else
	{
		Initiate_LeftClickEnd();
	}
}

// TODO :: Rename this "OnDeselect" and CLEAN IT UP - break out into several functions?
void ItemInstance::OnLeftClickEnd()
{
	myIsMoving = false;
	InventoryManager::GetInstance()->UnsubscribeFromEvent("Move"_tgaid, this);
	InventoryManager::GetInstance()->UnsubscribeFromEvent("LMB_Release"_tgaid, this);

	bool cancelMove = false;
	Slot* slot = InventoryManager::GetInstance()->SearchForSlotByPosition(myPosition);
	if (slot && slot != GetCurrentSlot())
	{
		if (slot->GetCurrentItem())
		{
			auto& otherItem = slot->GetCurrentItem();
			if (otherItem->GetName() == GetName())
			{
				unsigned int overrun = otherItem->AddAmount(myAmount);
				if (overrun > 0)
				{
					if (myGrabLeftoverAmount > 0)
						myGrabLeftoverAmount += overrun;
					else if (overrun == myAmount)
					{
						slot->SwitchItemWithSlot(myCurrentSlots.back());
					}
					else
					{
						myAmount = overrun;
					}
					cancelMove = true;
				}
				else if (myGrabLeftoverAmount <= 0)
				{
					slot->UpdateToolTipInfo();
					GetCurrentSlot()->RemoveCurrentItem();
					return;
				}
				else
				{
					cancelMove = true;
				}
			}
			else if (myGrabLeftoverAmount > 0)
			{
				cancelMove = true;
				if (myGrabLeftoverAmount > 0)
					myGrabLeftoverAmount += myAmount;
			}
			else
			{
				slot->SwitchItemWithSlot(myCurrentSlots.back());
			}
		}
		else if (myGrabLeftoverAmount > 0)
		{
			Slot* oldSlot = GetCurrentSlot();
			std::shared_ptr<ItemInstance> leftStack = std::make_shared<ItemInstance>(*this);
			leftStack->ResetGrabLeftoverAmount();
			leftStack->SetAmount(myGrabLeftoverAmount);
			leftStack->OnEnable();
			slot->SwitchItemWithSlot(myCurrentSlots.back());
			oldSlot->SetCurrentItem(leftStack);
		}
		else
		{
			slot->SwitchItemWithSlot(myCurrentSlots.back());
		}
	}
	else
	{
		cancelMove = true;
		if (myGrabLeftoverAmount > 0)
			myGrabLeftoverAmount += myAmount;
	}

	if (cancelMove)
	{
		myPosition = GetCurrentSlot()->GetPosition();
		mySprite.SetPosition(myPosition);
		myTransform.SetPosition({ myPosition.x, myPosition.y, myTransform.GetPosition().z });
		SetAmount((myGrabLeftoverAmount > 0) ? myGrabLeftoverAmount : myAmount);
	}
	myGrabLeftoverAmount = 0;
}

void ItemInstance::OnRightClickStart()
{
	//ForceRemoveAmount(myAmount);
	//Consume();
}
