#include "stdafx.h"
#include "ItemToolTip.h"
#include "../InventoryManager.h"
#include <tge/engine.h>
#include <tge/graphics/GraphicsEngine.h>
#include <tge/graphics/GraphicsStateStack.h>

void ItemToolTip::Init(const Tga::SceneObject& aSceneObject, const std::span<const Tga::ScenePropertyDefinition>& someProperties)
{
	Tga::Vector3f scale3D = aSceneObject.GetScale();
	Tga::Vector2f scale2D = { scale3D.x, scale3D.y };
	float scale = (scale3D.x + scale3D.y + scale3D.z) / 3.f;

	std::vector<Tga::ScenePropertyDefinition> properties;
	Tga::Inv_ToolTipSettingsData settings;

	for (auto& property : someProperties)
	{
		if (property.name == "Name"_tgaid)
		{
			Tga::SceneText textData = property.value.Get<Tga::CopyOnWriteWrapper<Tga::SceneText>>()->Get();
			Tga::Text text = Tga::Text(textData.fontPath.GetString(), textData.fontSize);
			text.SetAlignment(textData.horizontalAlignment, textData.verticalAlignment);
			text.SetColor(textData.color);
			text.SetScale(scale);
			text.SetPosition(textData.localPosition * scale2D);
			myTexts.emplace(ToolTipField::Name, text);
		}
		else if (property.name == "Description"_tgaid)
		{
			Tga::SceneText textData = property.value.Get<Tga::CopyOnWriteWrapper<Tga::SceneText>>()->Get();
			Tga::Text text = Tga::Text(textData.fontPath.GetString(), textData.fontSize);
			text.SetAlignment(textData.horizontalAlignment, textData.verticalAlignment);
			text.SetColor(textData.color);
			text.SetScale(scale);
			text.SetPosition(textData.localPosition * scale2D);
			myTexts.emplace(ToolTipField::Description, text);
		}
		else if (property.name == "Icon"_tgaid)
		{
			myUseIcon = true;
			Tga::AnimatedSpriteData iconData = property.value.Get<Tga::CopyOnWriteWrapper<Tga::AnimatedSpriteData>>()->Get();
			Tga::TRS trs = aSceneObject.GetTRS();
			trs.translation = { 0.f,0.f,0.f };
			trs.rotation = { 0.f,0.f,0.f };
			//trs.translation += {iconData.localPos.x, iconData.localPos.y, 0.f};
			myIcon.Init(iconData, trs);
			myIconPosition = myIcon.GetPosVec2();
		}
		else if (property.name == "Amount"_tgaid)
		{
			Tga::SceneText textData = property.value.Get<Tga::CopyOnWriteWrapper<Tga::SceneText>>()->Get();
			Tga::Text text = Tga::Text(textData.fontPath.GetString(), textData.fontSize);
			text.SetAlignment(textData.horizontalAlignment, textData.verticalAlignment);
			text.SetColor(textData.color);
			text.SetScale(scale);
			text.SetPosition(textData.localPosition * scale2D);
			myTexts.emplace(ToolTipField::Amount, text);
		}
		else if (property.name == "Background"_tgaid)
		{
			Tga::AnimatedSpriteData bgData = property.value.Get<Tga::CopyOnWriteWrapper<Tga::AnimatedSpriteData>>()->Get();
			Tga::TRS trs = aSceneObject.GetTRS();
			trs.translation = { 0.f,0.f,0.f };
			trs.rotation = { 0.f,0.f,0.f };
			//trs.translation += {bgData.localPos.x, bgData.localPos.y, 0.f};
			myBackground.Init(bgData, trs);
			myHalfSize = myBackground.GetScaledSize() / 2.f;
		}
		else if (property.name == "Tags"_tgaid)
		{
			Tga::SceneText textData = property.value.Get<Tga::CopyOnWriteWrapper<Tga::SceneText>>()->Get();
			Tga::Text text = Tga::Text(textData.fontPath.GetString(), textData.fontSize);
			text.SetAlignment(textData.horizontalAlignment, textData.verticalAlignment);
			text.SetColor(textData.color);
			text.SetScale(scale);
			text.SetPosition(textData.localPosition * scale2D);
			myTexts.emplace(ToolTipField::Tags, text);
		}
		else if (property.name == "Stats"_tgaid)
		{
			Tga::SceneText textData = property.value.Get<Tga::CopyOnWriteWrapper<Tga::SceneText>>()->Get();
			Tga::Text text = Tga::Text(textData.fontPath.GetString(), textData.fontSize);
			text.SetAlignment(textData.horizontalAlignment, textData.verticalAlignment);
			text.SetColor(textData.color);
			text.SetScale(scale);
			text.SetPosition(textData.localPosition * scale2D);
			myTexts.emplace(ToolTipField::Stats, text);
		}
		else if (property.type == Tga::GetPropertyType<Tga::CopyOnWriteWrapper<Tga::Inv_ToolTipSettingsData>>())
		{
			settings = property.value.Get<Tga::CopyOnWriteWrapper<Tga::Inv_ToolTipSettingsData>>()->Get();
		}
	}

	myUseIcon = settings.showIcon;
	if (!settings.showAmount && myTexts.contains(ToolTipField::Amount))
		myTexts.erase(ToolTipField::Amount);
	if (!settings.showDescription && myTexts.contains(ToolTipField::Description))
		myTexts.erase(ToolTipField::Description);
	if (!settings.showStats && myTexts.contains(ToolTipField::Stats))
		myTexts.erase(ToolTipField::Stats);
	if (!settings.showTags && myTexts.contains(ToolTipField::Tags))
		myTexts.erase(ToolTipField::Tags);
		
}

void ItemToolTip::SetItemInfo(const Tga::ItemData& someData, const unsigned int& aCurrentAmount)
{
	// Name
	auto it = myTexts.find(ToolTipField::Name);
	if (it != myTexts.end())
	{
		it->second.SetText(someData.name.GetString());
	}

	// Icon
	if (myUseIcon)
	{
		Tga::Vector3f scale = myIcon.GetScale();
		Tga::Vector2f size = myIcon.GetRawSize();

		Tga::TRS trs;
		myIcon.Init(someData.sprite, trs);
		myIcon.SetScale(scale);
		myIcon.SetRawSize(size);
		myIcon.SetPosition({ 0.f,0.f,0.f });
	}

	// Description
	it = myTexts.find(ToolTipField::Description);
	if (it != myTexts.end())
	{
		it->second.SetText(someData.description.GetString());
	}

	// Amount
	it = myTexts.find(ToolTipField::Amount);
	if (it != myTexts.end())
	{
		std::string amount = std::to_string(aCurrentAmount) + "/" + std::to_string(someData.maxAmount);
		it->second.SetText(amount);
	}

	// Stats
	it = myTexts.find(ToolTipField::Stats);
	if (it != myTexts.end())
	{
		std::string text;
		std::string colon = ": ";
		int amount = static_cast<int>(someData.intStats.size());
		for (int i = 0; i < amount; i++)
		{
			if (i > 0)
			{
				std::string divider = " | ";
				text = text + divider;
			}
			std::string stat = someData.intStats[i].first.GetString() + colon + std::to_string(someData.intStats[i].second);
			text = text + stat;
		}
		it->second.SetText(text);
	}

	// Tags
	it = myTexts.find(ToolTipField::Tags);
	if (it != myTexts.end())
	{
		std::string text;
		int amount = static_cast<int>(someData.tags.size());
		for (int i = 0; i < amount; i++)
		{
			if (i > 0)
			{
				std::string divider = " | ";
				text = text + divider;
			}
			std::string tag = someData.tags[i].GetString();
			text = text + tag;
		}
		it->second.SetText(text);
	}

}

void ItemToolTip::UpdatePosition()
{
	Tga::Vector2f mousePos = InventoryManager::GetInstance()->GetMouseScreenPos();
	Tga::Vector2ui resolution = Tga::Engine::GetInstance()->GetRenderSize();
	myPosition.x = (mousePos.x + (myHalfSize.x * 2.f) <= static_cast<float>(resolution.x)) ? mousePos.x + myHalfSize.x : mousePos.x - myHalfSize.x;
	myPosition.y = (mousePos.y - (myHalfSize.y * 2.f) >= -static_cast<float>(resolution.y)) ? mousePos.y - myHalfSize.y : mousePos.y + myHalfSize.y;
}

void ItemToolTip::Render()
{
	Tga::GraphicsStateStack& graphicsStateStack = Tga::Engine::GetInstance()->GetGraphicsEngine().GetGraphicsStateStack();
	graphicsStateStack.Push();
	graphicsStateStack.SetBlendState(Tga::BlendState::AlphaBlend);
	Tga::Matrix4x4f oldTransform = graphicsStateStack.GetTransform();
	graphicsStateStack.SetTransform(Tga::Matrix4x4f::CreateFromTranslation(Tga::Vector3f{ myPosition.x, myPosition.y, oldTransform.GetPosition().z - 25.f }));


	myBackground.UpdateAndRender();

	if (myUseIcon)
	{
		graphicsStateStack.Translate(Tga::Vector3f{ myIconPosition.x, myIconPosition.y, -10.f });
		myIcon.Render();
		graphicsStateStack.Translate(Tga::Vector3f{ -myIconPosition.x, -myIconPosition.y,0.f });
	}

	graphicsStateStack.Translate(Tga::Vector3f{ 0.f,0.f,-10.f });
	
	for (auto& text : myTexts)
	{
		text.second.Render();
	}

	graphicsStateStack.SetTransform(oldTransform);
	graphicsStateStack.Pop();
}