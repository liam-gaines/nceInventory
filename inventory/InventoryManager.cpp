#include "stdafx.h"
#include "InventoryManager.h"
#include "Inventory.h"
#include "InteractableUI.h"
#include <tge/input/InputManager.h>
#include <tge/scene/Scene.h>
#include <tge/scene/SceneSerialize.h>
#include <tge/scene/SceneObjectDefinitionManager.h>
#include "Slot.h"
#include "ActionSlot.h"
#include <tge/scene/ScenePropertyTypes.h>
#include <tge/script/Property.h>
#include "../Game/source/Graphics/AnimatedSprite.h"
#include <tge/graphics/DX11.h>
#include <tge/engine.h>
#include <tge/graphics/GraphicsEngine.h>
#include "item\objects\Item_Backpack.h"

REGISTER_ITEM_OBJECT(Item_Backpack, "Item_Key");

InventoryManager* InventoryManager::myInstance = nullptr;

InventoryManager* InventoryManager::GetInstance()
{
	if (myInstance == nullptr)
	{
		myInstance = new InventoryManager;
	}

	return myInstance;
}

void InventoryManager::CloseManager()
{
	if (myInstance)
	{
		delete myInstance;
		myInstance = nullptr;
	}
}

bool InventoryManager::LoadInventories(std::string_view aDirectoryPath, Tga::SceneObjectDefinitionManager& aSceneObjectDefinitionManager)
{
	aDirectoryPath;
	// Search path and load all inventories
	for (const auto& entry : std::filesystem::recursive_directory_iterator(Tga::Settings::GameAssetRoot() / aDirectoryPath))
	{
		if (entry.path().extension() != ".tgs")
			continue;

		Tga::Scene scene;
		Tga::LoadScene(entry.path().string().c_str(), scene);
		std::filesystem::path relPath = fs::relative(entry.path(), Tga::Settings::ResolveAssetPath(aDirectoryPath));
		relPath.replace_extension("");
		std::string inventoryName = relPath.string();
		size_t pos = inventoryName.find_last_of("\\");
		if (pos != std::string::npos)
			inventoryName = inventoryName.substr(pos + 1, inventoryName.length());

		std::shared_ptr<Inventory> inventory = LoadInventoryFromScene(aSceneObjectDefinitionManager, scene);
		if (inventory)
		{
			inventory->myName = Tga::StringRegistry::RegisterOrGetString(inventoryName);
			inventory->Init();
			myInventories.emplace(inventory->myName, inventory);
			
			Tga::SceneSettings settings = scene.GetSettings();
			
			if (!settings.myINV_IsBackPack)
			{
				std::string event = inventoryName;
				event += "_Select";
				InventoryManager::GetInstance()->KeyBindEvent(Tga::StringRegistry::RegisterOrGetString(event), settings.myINV_OpenKey, KeyState::Down);
			}
			if (settings.myINV_StartsEnabled)
			{
				EnableInventory(inventory->myName);
			}
		}
	}

	return !myInventories.empty();
}

std::shared_ptr<Inventory> InventoryManager::LoadInventoryFromScene(Tga::SceneObjectDefinitionManager& aSceneObjectDefinitionManager, Tga::Scene& aScene)
{
	std::shared_ptr<Inventory> inventory = std::make_shared<Inventory>();
	std::vector<Tga::ScenePropertyDefinition> properties;
	std::pair<Tga::Sprite3DInstanceData, Tga::SpriteSharedData> sprite;

	for (const auto& sceneObject : aScene.GetSceneObjects() | std::views::values)
	{
		properties.clear();
		sceneObject->CalculateCombinedPropertySet(aSceneObjectDefinitionManager, properties);
		Tga::InventoryElement element = Tga::InventoryElement::Count;
		for (auto& property : properties)
		{
			if (property.type == Tga::GetPropertyType<Tga::CopyOnWriteWrapper<Tga::Inv_ElementData>>())
			{
				element = property.value.Get<Tga::CopyOnWriteWrapper<Tga::Inv_ElementData>>()->Get().element;
			}
		}

		switch (element)
		{
			case Tga::InventoryElement::Slot:
			{
				inventory->mySlots.push_back(std::make_shared<Slot>(inventory.get()));
				inventory->mySlots.back()->Init(aSceneObjectDefinitionManager, *sceneObject.get(), properties);
				break;
			}
			case Tga::InventoryElement::ActionSlot:
			{
				std::shared_ptr<ActionSlot> actionSlot = std::make_shared<ActionSlot>(inventory.get());
				actionSlot->Init(aSceneObjectDefinitionManager, *sceneObject.get());
				actionSlot->SetActivationState(ActionSlot::ActivationState::Inventory);
				inventory->mySlots.push_back(actionSlot);
				inventory->myActionSlots.push_back(static_cast<ActionSlot*>(inventory->mySlots.back().get()));
				break;
			}
			case Tga::InventoryElement::Grid:
			{
				LoadGrid(aSceneObjectDefinitionManager, sceneObject, inventory);
				break;
			}
			case Tga::InventoryElement::Button:
			{
				// Aint happenin in a scene lol
				break;
			}
			case Tga::InventoryElement::ToolTip:
			{
				// Aint happenin in a scene lol
				break;
			}
			case Tga::InventoryElement::Container:
			{
				break;
			}
			default:
			{
				for (auto& property : properties)
				{
					if (property.type == Tga::GetPropertyType<Tga::CopyOnWriteWrapper<Tga::AnimatedSpriteData>>())
					{
						AnimatedSprite tempSprite;
						tempSprite.Init(property.value.Get<Tga::CopyOnWriteWrapper<Tga::AnimatedSpriteData>>()->Get(), *sceneObject.get());
						sprite.first = tempSprite.GetInstanceData();
						sprite.second = tempSprite.GetSharedData();
						inventory->myDecorativeSprites.push_back(sprite);
					}
					else if (property.type == Tga::GetPropertyType<Tga::CopyOnWriteWrapper<Tga::SceneText>>())
					{
						Tga::SceneText values = property.value.Get<Tga::CopyOnWriteWrapper<Tga::SceneText>>()->Get();
						Tga::Text text(values.fontPath.GetString(), values.fontSize);
						text.SetAlignment(values.horizontalAlignment, values.verticalAlignment);
						text.SetText(values.text.GetString());
						//text.SetScale((scale.x + scale.y) / 2.f);
						Tga::Vector2f scale = { sceneObject->GetScale().x, sceneObject->GetScale().y };
						Tga::Vector2f pos = {values.localPosition.x * scale.x, values.localPosition.y * scale.y};
						Tga::Matrix4x4f transform = sceneObject->GetTransform();
						transform.Translate({ pos.x, pos.y, 0.f});
						text.SetColor(values.color);
						inventory->myTexts.emplace_back(std::pair<Tga::Text, Tga::Matrix4x4f>(text, transform));
					}
				}
			}
		}
	}

	return inventory;
}

void InventoryManager::LoadGrid(Tga::SceneObjectDefinitionManager& aSceneObjectDefinitionManager, const std::shared_ptr<Tga::SceneObject>& aSceneObject, const std::shared_ptr<Inventory>& anInventory)
{
	std::vector<Tga::ScenePropertyDefinition> properties;
	aSceneObject->CalculateCombinedPropertySet(aSceneObjectDefinitionManager, properties);
	Tga::Vector3f scale3D = aSceneObject->GetScale();
	Tga::Vector3f scale2D = { scale3D.x, scale3D.y };
	Tga::SceneObject sceneObject = *aSceneObject.get();
	Tga::Matrix4x4f transform = sceneObject.GetTransform();
	Tga::Vector3f gridPos = transform.GetPosition();

	std::pair<Tga::Sprite3DInstanceData, Tga::SpriteSharedData> decorativeSprite;
	for (auto& property : properties)
	{
		if (property.type == Tga::GetPropertyType<Tga::CopyOnWriteWrapper<Tga::Inv_GridData>>())
		{
			const Tga::Inv_GridData& gridData = property.value.Get<Tga::CopyOnWriteWrapper<Tga::Inv_GridData>>()->Get();
			if (gridData.prefab.tgo.IsEmpty())
				return;
			Tga::SceneObjectDefinition* obj = aSceneObjectDefinitionManager.Get(gridData.prefab.tgo);
			if (!obj)
				return;
			
			float halfColumns = static_cast<float>(gridData.columns) * 0.5f;
			float halfRows = static_cast<float>(gridData.rows) * 0.5f;

			transform.Scale({ gridData.slotScale.x, gridData.slotScale.y, 1.f });
			Tga::Vector3f slotPosition = gridPos;
			Tga::Vector3f slotSize = { 0.f,0.f,0.f };
			Tga::Vector3f triggerSize = { 0.f,0.f,0.f };
			std::vector<Tga::ScenePropertyDefinition> slotProperties;
			for (auto& slotProperty : obj->GetProperties())
			{
				slotProperties.push_back(slotProperty);
				if (slotProperty.type == Tga::GetPropertyType<Tga::CopyOnWriteWrapper<Tga::AnimatedSpriteData>>())
				{
					Tga::AnimatedSpriteData sprite = slotProperty.value.Get< Tga::CopyOnWriteWrapper<Tga::AnimatedSpriteData>>()->Get();
					if (sprite.defaultIndex >= 0)
						slotSize = { sprite.sprites[sprite.defaultIndex].cropSize.x, sprite.sprites[sprite.defaultIndex].cropSize.y, 0.f };
				}
				else if (slotProperty.type == Tga::GetPropertyType<Tga::CopyOnWriteWrapper<Tga::ColliderData>>())
				{
					Tga::ColliderData collider = slotProperty.value.Get< Tga::CopyOnWriteWrapper<Tga::ColliderData>>()->Get();
					triggerSize = { collider.boxSize.x, collider.boxSize.y, 0.f };
				}
			}

			if (slotSize.x == 0.f || slotSize.y == 0.f)
				slotSize = triggerSize;

			slotSize.x *= scale3D.x * gridData.slotScale.x;
			slotSize.y *= scale3D.y * gridData.slotScale.y;

			for (float c = 0.f; c < halfColumns; c++)
			{
				for (float r = 0.f; r < halfRows; r++)
				{
					float posX = (c * slotSize.x) + slotSize.x * 0.5f;
					posX += (c * gridData.padding) + gridData.padding * 0.5f;
					posX -= (gridData.columns % 2 != 0) ? slotSize.x * 0.5f + gridData.padding * 0.5f : 0.f;

					float posY = (r * slotSize.y) + slotSize.y * 0.5f;
					posY += (r * gridData.padding) + gridData.padding * 0.5f;
					posY -= (gridData.rows % 2 != 0) ? slotSize.y * 0.5f + gridData.padding * 0.5f : 0.f;

					slotPosition = { posX + gridPos.x, posY + gridPos.y, slotPosition.z };
					transform.SetPosition(slotPosition);
					sceneObject.SetTransform(transform);
					anInventory->mySlots.push_back(std::make_shared<Slot>(anInventory.get()));
					anInventory->mySlots.back()->Init(aSceneObjectDefinitionManager, sceneObject, slotProperties);

					if (c != 0.f || gridData.columns % 2 == 0)
					{
						slotPosition = { -posX + gridPos.x, posY + gridPos.y, slotPosition.z };
						transform.SetPosition(slotPosition);
						sceneObject.SetTransform(transform);
						anInventory->mySlots.push_back(std::make_shared<Slot>(anInventory.get()));
						anInventory->mySlots.back()->Init(aSceneObjectDefinitionManager, sceneObject, slotProperties);
					}
					if (r != 0.f || gridData.rows % 2 == 0)
					{
						slotPosition = { posX + gridPos.x, -posY + gridPos.y, slotPosition.z };
						transform.SetPosition(slotPosition);
						sceneObject.SetTransform(transform);
						anInventory->mySlots.push_back(std::make_shared<Slot>(anInventory.get()));
						anInventory->mySlots.back()->Init(aSceneObjectDefinitionManager, sceneObject, slotProperties);

						slotPosition = { -posX + gridPos.x, -posY + gridPos.y, slotPosition.z };
						transform.SetPosition(slotPosition);
						sceneObject.SetTransform(transform);
						anInventory->mySlots.push_back(std::make_shared<Slot>(anInventory.get()));
						anInventory->mySlots.back()->Init(aSceneObjectDefinitionManager, sceneObject, slotProperties);
					}
				}
			}
		}
		else if (property.type == Tga::GetPropertyType<Tga::CopyOnWriteWrapper<Tga::AnimatedSpriteData>>())
		{
			AnimatedSprite tempSprite;
			tempSprite.Init(property.value.Get<Tga::CopyOnWriteWrapper<Tga::AnimatedSpriteData>>()->Get(), aSceneObject->GetTRS());
			decorativeSprite.first = tempSprite.GetInstanceData();
			decorativeSprite.second = tempSprite.GetSharedData();
			anInventory->myDecorativeSprites.push_back(decorativeSprite);
		}
	}
}

Tga::StringId InventoryManager::DrawOpenCloseInventoryWindow()
{
	Tga::StringId currentlySelectedInventory = ""_tgaid;
	if (ImGui::Begin("Handle Inventories"))
	{
		std::vector<std::string> inventoryNames;
		inventoryNames.emplace_back("Select Inventory");
		for (auto& inventory : myInventories)
		{
			inventoryNames.emplace_back(inventory.first.GetString());
		}

		auto getInventoryName = [](void* data, int idx)
			{
				std::string* inventoryName = (std::string*)data;
				return inventoryName[idx].c_str();
			};

		static int inventoryIndex = 0;
		ImGui::Combo("##inventories", &inventoryIndex, getInventoryName, inventoryNames.data(), (int)inventoryNames.size());
		if (inventoryIndex > 0)
		{
			currentlySelectedInventory = Tga::StringRegistry::RegisterOrGetString(getInventoryName(inventoryNames.data(), inventoryIndex));
			if (ImGui::SmallButton("Enable"))
			{
				EnableInventory(Tga::StringRegistry::RegisterOrGetString(getInventoryName(inventoryNames.data(), inventoryIndex)));
			}
			ImGui::SameLine();
			if (ImGui::SmallButton("Disable"))
			{
				DisableInventory(Tga::StringRegistry::RegisterOrGetString(getInventoryName(inventoryNames.data(), inventoryIndex)));
			}
			if (ImGui::SmallButton("Open"))
			{
				OpenInventory(Tga::StringRegistry::RegisterOrGetString(getInventoryName(inventoryNames.data(), inventoryIndex)));
			}
			ImGui::SameLine();
			if (ImGui::SmallButton("Close"))
			{
				CloseInventory(Tga::StringRegistry::RegisterOrGetString(getInventoryName(inventoryNames.data(), inventoryIndex)));
			}
		}
		ImGui::End();
	}
	return currentlySelectedInventory;
}

InventoryManager::~InventoryManager()
{
	ItemFactory::GetInstance()->CloseFactory();
}

bool InventoryManager::Init(Tga::InputManager* anInputManager, std::string_view anInventoryDirectoryPath, std::string_view anItemDirectoryPath)
{
	myInputManager = anInputManager;
	KeyBindEvent("Hover"_tgaid, KeyCode::Key_MouseMove, KeyState::Holding);
	KeyBindEvent("LMB_Click"_tgaid, KeyCode::Key_MouseLeft, KeyState::Down);
	KeyBindEvent("LMB_Release"_tgaid, KeyCode::Key_MouseLeft, KeyState::Released);
	KeyBindEvent("Move"_tgaid, KeyCode::Key_MouseMove, KeyState::Down);
	KeyBindEvent("RMB_Click"_tgaid, KeyCode::Key_MouseRight, KeyState::Down);

	KeyBindEvent("Shift_LMB"_tgaid, KeyCode::Key_MouseLeft, KeyState::Down, std::vector<KeyCode>{KeyCode::Key_Shift});
	KeyBindEvent("Shift_RMB"_tgaid, KeyCode::Key_MouseRight, KeyState::Down, std::vector<KeyCode>{KeyCode::Key_Shift});
	KeyBindEvent("Ctrl_LMB"_tgaid, KeyCode::Key_MouseLeft, KeyState::Down, std::vector<KeyCode>{KeyCode::Key_Control});
	KeyBindEvent("Ctrl_RMB"_tgaid, KeyCode::Key_MouseRight, KeyState::Down, std::vector<KeyCode>{KeyCode::Key_Control});

	KeyBindEvent("Scroll"_tgaid, KeyCode::Scroll, KeyState::Down);

	myCamera = std::make_shared<Tga::Camera>();
	myCamera->Init(Tga::Camera::ProjectionType::Ortoraphic);
	myCamera->SetTransform(myCamera->GetTransform().Translate(Tga::Vector3f{ 0.f,0.f,-1200.f }));

	Tga::SceneObjectDefinitionManager sceneObjectDefinitionManager;
	sceneObjectDefinitionManager.Init(Tga::Settings::GameAssetRoot().string().c_str());
	LoadInventories(anInventoryDirectoryPath, sceneObjectDefinitionManager);

	ItemFactory::GetInstance()->Init(anItemDirectoryPath, sceneObjectDefinitionManager);
	return true;
}

bool InventoryManager::Init(Tga::InputManager* anInputManager, std::string_view aDirectoryPath)
{
	return Init(anInputManager, aDirectoryPath, aDirectoryPath);
}

void InventoryManager::Update()
{
	Tga::StringId currentlySelectedInventory = DrawOpenCloseInventoryWindow();
	
	if (myEnabledInventories.empty())
		return;

	myScrolledThisFrame = false;
	SendInputEvents();

	if (!myEnabledInventories.empty() && !currentlySelectedInventory.IsEmpty())
	{
		auto items = ItemFactory::GetInstance()->SpawnItemWindow();
		for (auto& item : items)
		{
			auto inventory = GetInventory(currentlySelectedInventory);
			inventory.lock()->AddItem(item);
			if (item->GetCurrentAmount() <= 0)
				break;

			if (item->GetCurrentAmount() > 0)
			{
				inventory.lock()->SpawnItem(item);
				if (item->GetCurrentAmount() <= 0)
					break;
			}
		}
	}

	// Setup Render
	Tga::DX11::BackBuffer->SetAsActiveTarget(Tga::DX11::DepthBuffer);
	auto& engine = *Tga::Engine::GetInstance();
	auto& graphicsStateStack = engine.GetGraphicsEngine().GetGraphicsStateStack();
	graphicsStateStack.Push();
	graphicsStateStack.SetSamplerState(Tga::SamplerFilter::Trilinear, Tga::SamplerAddressMode::Clamp);
	graphicsStateStack.SetCamera(*myCamera.get());
	graphicsStateStack.SetBlendState(Tga::BlendState::AlphaBlend);
	graphicsStateStack.SetAlphaTestThreshold(0.3f);

	for (auto& inventory : myEnabledInventories)
	{
		//if (!inventory->Update() && inventory->myIsOpen)
		//{
		//	CloseInventory(inventory->GetName());
		//	continue;
		//}
		inventory->Render();
	}
	graphicsStateStack.SetAlphaTestThreshold(0.f);
	graphicsStateStack.Pop();
}

const Tga::Camera* InventoryManager::GetCamera()
{
	return myCamera.get();
}

bool InventoryManager::OpenInventory(Tga::StringId aName)
{
	for (auto& inventory : myEnabledInventories)
	{
		if (inventory->GetName() == aName && !inventory->myIsOpen)
		{
			inventory->OnOpen();
			return true;
		}
	}
	return false;
}

void InventoryManager::CloseInventory(Tga::StringId aName)
{
	for (auto& inventory : myEnabledInventories)
	{
		if (inventory->GetName() == aName && inventory->myIsOpen)
		{
			inventory->OnClose();
			return;
		}
	}
}

void InventoryManager::EnableAllSlots(bool anOnlyEnableOpen)
{
	if (anOnlyEnableOpen)
	{
		for (auto& inventory : myEnabledInventories)
		{
			if (inventory->myIsOpen)
				inventory->OpenAllSlots();
		}
	}
	else
	{
		for (auto& inventory : myInventories)
		{
			inventory.second->OpenAllSlots();
		}
	}
	myAnyItemMenuOpen = false;
}

void InventoryManager::DisableSlotsForItemMenu()
{
	for (auto& inventory : myInventories)
	{
		inventory.second->DisableAllSlotsForItemMenu();
	}
	myAnyItemMenuOpen = true;
}

bool InventoryManager::GetAnyItemMenuIsOpen()
{
	return myAnyItemMenuOpen;
}

void InventoryManager::SendEvent(Tga::StringId anEvent, void* someData)
{
	auto it = myObservers.find(anEvent);
	if (it != myObservers.end())
	{
		static std::vector<InteractableUI*> observers;
		observers.clear();
		observers.reserve(it->second.size());
		observers = it->second;
		for (auto& observer : observers)
		{
			observer->ReceiveEvent(anEvent, someData);
		}
	}
}

void InventoryManager::KeyBindEvent(Tga::StringId anEvent, KeyCode aKeyCode, KeyState aKeyState)
{
	KeyCombo combo = { aKeyCode, aKeyState, std::vector<KeyCode>()};
	auto it = myMappedEvents.find(combo);
	if (it != myMappedEvents.end())
	{
		it->second.push_back(anEvent);
	}
	else
		myMappedEvents.emplace(combo, std::vector<Tga::StringId>{ anEvent });
}

void InventoryManager::UnbindEvent(Tga::StringId anEvent, KeyCode aKeyCode, KeyState aKeyState)
{
	KeyCombo combo = { aKeyCode, aKeyState, std::vector<KeyCode>()};
	auto it = myMappedEvents.find(combo);
	if (it != myMappedEvents.end())
	{
		std::vector<Tga::StringId>& events = it->second;
		int eventAmount = static_cast<int>(events.size());
		for (int i = 0; i < eventAmount; i++)
		{
			if (events[i] == anEvent)
			{
				events[i] = events[eventAmount - 1];
				events.pop_back();
				eventAmount--;
				break;
			}
		}
		if (eventAmount <= 0)
			myMappedEvents.erase(it);
	}
}

void InventoryManager::KeyBindEvent(Tga::StringId anEvent, KeyCode aKeyCode, KeyState aKeyState, std::vector<KeyCode> someComboKeys)
{
	KeyCombo combo = { aKeyCode, aKeyState, someComboKeys };
	auto it = myMappedEvents.find(combo);
	if (it != myMappedEvents.end())
	{
		it->second.push_back(anEvent);
	}
	else
		myMappedEvents.emplace(combo, std::vector<Tga::StringId>{ anEvent });
}

void InventoryManager::UnbindEvent(Tga::StringId anEvent, KeyCode aKeyCode, KeyState aKeyState, std::vector<KeyCode> someComboKeys)
{
	KeyCombo combo = { aKeyCode, aKeyState, someComboKeys };
	auto it = myMappedEvents.find(combo);
	if (it != myMappedEvents.end())
	{
		std::vector<Tga::StringId>& events = it->second;
		int eventAmount = static_cast<int>(events.size());
		for (int i = 0; i < eventAmount; i++)
		{
			if (events[i] == anEvent)
			{
				events[i] = events[eventAmount - 1];
				events.pop_back();
				eventAmount--;
				break;
			}
		}
		if (eventAmount <= 0)
			myMappedEvents.erase(it);
	}
}

Tga::Vector2f InventoryManager::GetMouseScreenPos()
{
	const Tga::Vector2ui intResolution = Tga::Engine::GetInstance()->GetRenderSize();
	const Tga::Vector2f resolution = { static_cast<float>(intResolution.x), static_cast<float>(intResolution.y) };
	Tga::Vector2f mouseScreenPos = { myInputManager->GetMousePosition().x,  resolution.y - myInputManager->GetMousePosition().y };
	return InventoryManager::GetInstance()->GetCamera()->GetScreenToWorldCoordinatesVec2(mouseScreenPos);
}

void InventoryManager::SubscribeToEvent(Tga::StringId anEvent, InteractableUI* anObserver)
{
	auto it = myObservers.find(anEvent);
	if (it != myObservers.end())
	{
		for (auto& observer : it->second)
		{
			if (observer == anObserver)
				return;
		}
		it->second.push_back(anObserver);
	}
	else
	{
		myObservers.emplace(anEvent, std::vector<InteractableUI*>{ anObserver });
	}
}

void InventoryManager::UnsubscribeFromEvent(Tga::StringId anEvent, InteractableUI* anObserver)
{
	auto it = myObservers.find(anEvent);
	if (it != myObservers.end())
	{
		auto& observers = it->second;
		int amount = static_cast<int>(observers.size());
		for (size_t i = 0; i < amount; i++)
		{
			if (observers[i] == anObserver)
			{
				observers[i] = observers[amount - 1];
				observers.pop_back();
				return;
			}
		}
	}
}

void InventoryManager::EnableAllInputs()
{
	myInputsEnabled = true;
}

void InventoryManager::DisableAllInputs()
{
	myInputsEnabled = false;
}

Slot* InventoryManager::SearchForSlotByPosition(const Tga::Vector2f& aPosition)
{
	for (auto& inventory : myEnabledInventories)
	{
		Slot* slot = inventory->FindSlotByPosition(aPosition);
		if (slot)
		{
			if (inventory->myIsOpen || dynamic_cast<ActionSlot*>(slot))
				return slot;
			return nullptr;
		}
	}
	return nullptr;
}

void InventoryManager::SetSelectedActionSlot(ActionSlot* anActionSlot)
{
	if (mySelectedActionSlot)
		mySelectedActionSlot->OnDeselect();
	
	mySelectedActionSlot = anActionSlot;
	if (mySelectedActionSlot)
		mySelectedActionSlot->OnSelect();
}

ActionSlot* InventoryManager::GetSelectedActionSlot()
{
	return mySelectedActionSlot;
}

void InventoryManager::DeselectActionSlot()
{
	if (mySelectedActionSlot)
		mySelectedActionSlot->OnDeselect();
	mySelectedActionSlot = nullptr;
}

void InventoryManager::RegisterActiveScrollSlots(const std::vector<ActionSlot*> someActionSlots)
{
	for (auto& slot : someActionSlots)
	{
		myActiveScrollSlots.push_back(slot);
	}
	SortActiveScrollSlots();
}

void InventoryManager::UnregisterActiveScrollSlots(const std::vector<ActionSlot*> someActionSlots)
{
	int count = static_cast<int>(myActiveScrollSlots.size());
	for (int i = 0; i < count; i++)
	{
		for (auto& slot : someActionSlots)
		{
			if (slot == myActiveScrollSlots[i])
			{
				myActiveScrollSlots[i] = myActiveScrollSlots[count - 1];
				myActiveScrollSlots.pop_back();
				count--;
				i--;
				if (i <= 0)
					break;
				continue;
			}
		}
	}
	SortActiveScrollSlots();
}

void InventoryManager::ActionBarScroll(float aScrollDelta)
{
	if (myScrolledThisFrame)
		return;
	myScrolledThisFrame = true;

	int count = static_cast<int>(myActiveScrollSlots.size());
	if (count <= 0)
		return;
	ActionSlot* newSelected = nullptr;

	// If we already have a selected slot, scroll to the next one (or wrap around)
	if (mySelectedActionSlot)
	{
		if (count <= 1)
			return;
		for (int i = 0; i < count; i++)
		{
			if (mySelectedActionSlot == myActiveScrollSlots[i])
			{
				// If scrolling UP
				if (aScrollDelta > 0.f)
				{
					newSelected = (i > 0) ? myActiveScrollSlots[i - 1] : myActiveScrollSlots[count-1];
				}
				// If scrolling DOWN
				else
				{
					newSelected = (i < count-1) ? myActiveScrollSlots[i + 1] : myActiveScrollSlots[0];
				}
			}
		}
	}
	// If no slot is selected already, take the nearest on the end
	else
	{
		newSelected = (aScrollDelta > 0.f) ? myActiveScrollSlots[count - 1] : myActiveScrollSlots[0];
	}

	SetSelectedActionSlot(newSelected);
}

std::weak_ptr<Inventory> InventoryManager::GetInventory(Tga::StringId aName)
{
	auto it = myInventories.find(aName);
	if (it != myInventories.end())
	{
		return it->second;
	}
	return std::weak_ptr<Inventory>();
}

bool InventoryManager::EnableInventory(Tga::StringId aName)
{
	auto it = myInventories.find(aName);
	if (it != myInventories.end())
	{
		for (auto& inventory : myEnabledInventories)
		{
			if (it->second.get() == inventory)
				return false;
		}
		it->second->OnEnable();
		myEnabledInventories.push_back(it->second.get());
		return true;
	}
	return false;
}

void InventoryManager::DisableInventory(Tga::StringId aName)
{
	auto it = myInventories.find(aName);
	if (it != myInventories.end())
	{
		for (size_t i = 0; i < myEnabledInventories.size(); i++)
		{
			if (myEnabledInventories[i] == it->second.get())
			{
				it->second->OnDisable();
				myEnabledInventories.erase(myEnabledInventories.begin() + i);
				break;
			}
		}
	}
}

// Input

void InventoryManager::SendInputEvents()
{
	if (myMappedEvents.empty() || !myInputsEnabled)
		return;

	const Tga::Vector2ui intResolution = Tga::Engine::GetInstance()->GetRenderSize();
	const Tga::Vector2f resolution = { static_cast<float>(intResolution.x), static_cast<float>(intResolution.y) };
	Tga::Vector2f mouseScreenCoordinates = { myInputManager->GetMousePosition().x,  resolution.y - myInputManager->GetMousePosition().y };
	float wheelDelta = myInputManager->GetMouseWheelDelta();

	for (auto& mapped : myMappedEvents)
	{
		auto& key = mapped.first;
		bool scrollInput = false;

		if (key.key == KeyCode::Scroll && (wheelDelta <= -1.f || wheelDelta >= 1.f))
			scrollInput = true;

		if (CheckInput(key.key, key.state) || scrollInput)
		{
			// Ugly temporary hack because the keycombo thing was not working properly with released keys
			if (key.state != KeyState::Released)
			{
				// Check if all comboKeys are held down (or none if there are none)
				int keyComboAmount = static_cast<int>(key.comboKeys.size());
				int notMatching = keyComboAmount;
				for (auto& k : key.comboKeys)
				{
					if (k == KeyCode::Count)
						continue;
					if (CheckInput(k, KeyState::Holding))
						notMatching--;
				}
				if (notMatching > 0)
					continue;

				if (keyComboAmount + 1 != (int)myInputManager->GetActiveInputAmount() && !scrollInput && key.key != KeyCode::Key_MouseMove)
					continue;
			}

			for (auto& event : mapped.second)
			{
				if (scrollInput)
					SendEvent(event, &wheelDelta);
				else
					SendEvent(event, &mouseScreenCoordinates);
			}
		}
	}
}

bool InventoryManager::CheckInput(KeyCode aKeyCode, KeyState aKeyState)
{
	if (aKeyCode == KeyCode::Key_MouseMove)
	{
		if (myInputManager->GetMouseDelta().myX != 0.f || myInputManager->GetMouseDelta().myY != 0.f)
			return true;
		return false;
	}

	switch (aKeyState)
	{
		case KeyState::Down:
		{
			return myInputManager->IsKeyPressed((int)aKeyCode);
		}
		case KeyState::Holding:
		{
			return myInputManager->IsKeyHeld((int)aKeyCode);
		}
		case KeyState::Released:
		{
			return myInputManager->IsKeyReleased((int)aKeyCode);
		}
	}
	return false;
}

void InventoryManager::SortActiveScrollSlots()
{
	int slots = static_cast<int>(myActiveScrollSlots.size());
	// Sort up to down
	for (int i = 0; i < slots - 1; i++)
	{
		for (int j = 0; j < slots - i - 1; j++)
		{
			if (myActiveScrollSlots[j]->GetPosition().y < myActiveScrollSlots[j + 1]->GetPosition().y)
				std::swap(myActiveScrollSlots[j], myActiveScrollSlots[j + 1]);
		}
	}

	// Sort left to right
	for (int i = 0; i < slots - 1; i++)
	{
		for (int j = 0; j < slots - i - 1; j++)
		{
			if (myActiveScrollSlots[j]->GetPosition().x > myActiveScrollSlots[j + 1]->GetPosition().x &&
				myActiveScrollSlots[j]->GetPosition().y <= myActiveScrollSlots[j + 1]->GetPosition().y)
				std::swap(myActiveScrollSlots[j], myActiveScrollSlots[j + 1]);
		}
	}
}
