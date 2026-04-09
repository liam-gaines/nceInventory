#include "stdafx.h"
#include "ItemBase.h"

ItemBase::ItemBase(const ItemBase& anOther)
{
	*this = anOther;
}

void ItemBase::Init(Tga::SceneObjectDefinition* aDefinition)
{
	for (auto& property : aDefinition->GetProperties())
	{
		if (property.type == Tga::GetPropertyType<Tga::CopyOnWriteWrapper<Tga::ItemData>>())
		{
			// We save this in case it's already been found, so it's not overwritten
			Tga::AnimatedSpriteData sprite = myData.sprite;
			myData = property.value.Get<Tga::CopyOnWriteWrapper<Tga::ItemData>>()->Get();
			myData.sprite = sprite;
		}
		else if (property.type == Tga::GetPropertyType<Tga::CopyOnWriteWrapper<Tga::AnimatedSpriteData>>())
		{
			myData.sprite = property.value.Get<Tga::CopyOnWriteWrapper<Tga::AnimatedSpriteData>>()->Get();
		}
	}
	myData.tgoName = aDefinition->GetName();
}

Tga::StringId ItemBase::GetName()
{
	return myData.name;
}

unsigned int ItemBase::GetMaxAmount()
{
	return myData.maxAmount;
}

int ItemBase::GetIntStat(Tga::StringId aStatName)
{
	for (auto& stat : myData.intStats)
	{
		if (stat.first == aStatName)
			return stat.second;
	}
	return 0;
}
