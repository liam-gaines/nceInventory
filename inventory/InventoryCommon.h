#pragma once
//#pragma message(__FILE__" was compiled")

enum class ActionSlot_ActivationSetting
{
	OnAllClosed,
	OnInventoryClosed,
	Always,
	Count
};

enum class ActionSlot_UsageSetting
{
	KeyToUse,
	KeyToSelect,
	ClickOnToUse,
	OnlyUseFromMenu,
	Count
};