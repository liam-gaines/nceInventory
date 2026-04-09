#include "stdafx.h"
#include "ItemObject.h"

ItemObject::ItemObject(const ItemObject& anOther)
{
	*this = anOther;
}

void ItemObject::SetItemInstance(ItemInstance* anItem)
{
	myItemInstance = anItem;
}

void ItemObject::SetCustomData(void* someData)
{
	myCustomData = someData;
}
