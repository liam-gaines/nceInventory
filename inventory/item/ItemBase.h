#pragma once
#include "../Game/source/Graphics/AnimatedSprite.h"
#include <tge/stringRegistry/StringRegistry.h>
#include <tge/scene/ScenePropertyTypes.h>

class ItemBase
{
	friend class ItemInstance;
public:
	ItemBase() = default;
	ItemBase(const ItemBase& anOther);
	~ItemBase() = default;
	void Init(Tga::SceneObjectDefinition* aDefinition);

	Tga::StringId GetName();
	unsigned int GetMaxAmount();
	int GetIntStat(Tga::StringId aStatName);

protected:
	Tga::ItemData myData;
};