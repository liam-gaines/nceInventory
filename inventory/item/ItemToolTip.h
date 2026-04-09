#pragma once
#include "../Game/source/Graphics/AnimatedSprite.h"
#include <tge/stringRegistry/StringRegistry.h>
#include <tge/scene/ScenePropertyTypes.h>

class ItemToolTip
{
	enum class ToolTipField
	{
		Name,
		Description,
		Amount,
		Stats,
		Tags,
		Count
	};
public:
	ItemToolTip() {};
	~ItemToolTip() {};
	void Init(const Tga::SceneObject& aSceneObject, 
				const std::span<const Tga::ScenePropertyDefinition>& someProperties);

	void SetItemInfo(const Tga::ItemData& someData, const unsigned int& aCurrentAmount);
	void UpdatePosition();
	void Render();
protected:
	bool myUseIcon = false;
	AnimatedSprite myIcon;
	AnimatedSprite myBackground;
	std::unordered_map<ToolTipField, Tga::Text> myTexts;
	Tga::Vector2f myPosition;
	Tga::Vector2f myIconPosition;
	Tga::Vector2f myHalfSize;
};