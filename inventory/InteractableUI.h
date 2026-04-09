#pragma once
#include "../Game/source/Graphics/AnimatedSprite.h"
#include <tge/text/text.h>

class InteractableUI
{
public:
	enum class InteractState
	{
		Default,
		Clicked,
		Selected,
		Hovered,
		Hover_Clicked,
		Hover_Selected,
		Count
	};

	InteractableUI();
	~InteractableUI();
	virtual void Init(const Tga::SceneObject& aSceneObject, const std::vector<Tga::ScenePropertyDefinition>& someProperties);
	virtual void Init(const Tga::SceneObject& aSceneObject, const std::span<const Tga::ScenePropertyDefinition>& someProperties);
	void InitColors();
	virtual void Render();

	virtual void OnEnable();
	virtual void OnDisable();

	virtual void SetIsEnabled(bool aStatus);
	virtual bool GetIsEnabled();

	virtual void ReceiveEvent(Tga::StringId anEvent, void* someData);

	void SetPosition(Tga::Vector2f aPosition);
	Tga::Vector2f GetPosition() { return myPosition; };
	Tga::Vector3f GetPosVec3() { return myTransform.GetPosition(); }
	Tga::Vector2f GetSize() { return myHalfSize * 2.f; };
	void SetDebugDrawing(bool aStatus);

	InteractState GetInteractState() { return myInteractState; }

protected:
	// These will run first when triggered - they will do default things like change animation
	// Then they will run their "child function" aka InitiateHoverEnter() will run OnHoverEnter()
	bool Initiate_HoverEnter();
	void Initiate_HoverExit();
	void Initiate_LeftClickStart();
	void Initiate_LeftClickEnd();
	void Initiate_RightClickStart();
	void Initiate_RightClickEnd();
	
	void Initiate_Move(const Tga::Vector2f& aMousePos);

	// These will run after the functions above - they are to be set in the derived class
	virtual bool OnHoverEnter() { return false; };
	virtual void OnHoverExit() {};
	virtual void OnLeftClickStart() {};
	virtual void OnLeftClickEnd() {};
	virtual void OnRightClickStart() {};
	virtual void OnRightClickEnd() {};

	virtual void OnMove(const Tga::Vector2f& aMousePos) { aMousePos; };

	Tga::Vector2f GetMouseToWorldCoordinatesVec2(Tga::Vector2f aMousePos) const;
	bool myIsEnabled = true;
	bool myCanBeClicked = true;
	bool myUseColors = true;
	bool myUseDefaultAnimations = true;

	bool myToolTipEnabled = false;
	bool myDebugDrawing = true;

	Tga::Vector2f myHalfSize;
	Tga::Vector2f myPosition;
	Tga::Matrix4x4f myTransform;

	AnimatedSprite mySprite;
	std::unordered_map<Tga::StringId, Tga::Text> myTexts;
	std::vector<Tga::Color> myColors;

	InteractState myInteractState = InteractState::Default;
	Tga::Camera* myCamera = nullptr;
};