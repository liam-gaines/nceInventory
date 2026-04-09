#include "stdafx.h"
#include "AnimatedSprite.h"

// Need to clean up a bunch here and adjust to new TGE features, but after that we can use this for sprites

#include <tge/scene/ScenePropertyTypes.h>
#include <tge/script/BaseProperties.h>
#include <tge/texture/TextureManager.h>
#include <tge/engine.h>
#include <tge/error/ErrorManager.h>
#include <nlohmann/json.hpp>
#include <tge/sprite/sprite.h>
#include <fstream>
#include <tge/drawers/SpriteDrawer.h>
#include <tge/graphics/GraphicsEngine.h>
#include <tge/scene/SceneObject.h>

AnimatedSprite::AnimatedSprite() :
	myFPS(1.f / 24.f),
	myUpcomingFPS(0.f),
	myCurrentAnimation(Tga::StringRegistry::RegisterOrGetString("Static")),
	myOrientation(Orientation::Right),
	myHasFinished(false),
	mySlowmo(false) {
}

AnimatedSprite::AnimatedSprite(const Tga::AnimatedSpriteData& someSpriteData, const Tga::SceneObject& anObject)
{
	Init(someSpriteData, anObject);
}

void AnimatedSprite::Update()
{
	auto it = mySprites.find(myCurrentAnimation);
	if (it == mySprites.end())
		return;

	if (!myHasFinished)
	{
		// SWITCHING FRAMES
		if (myCountdown >= myFPS)
		{
			myCountdown = 0.f;
			// IF WE'VE REACHED THE FINAL FRAME OF THE ANIMATION
			if (myCurrentFrame >= it->second.frames - 1)
			{
				myCurrentFrame = 0;

				if (!it->second.loop)
				{
					myHasFinished = true;
				}
			}
			// ADD TO THE SPRITE COUNT - THIS KEEPS TRACK OF WHICH FRAME WE'RE ON IN THE ANIMATION
			else
			{
				myCurrentFrame++;
			}
		}
		
		if (mySlowmo)
		{
			myCountdown += Tga::Engine::GetInstance()->GetDeltaTime() * 0.3f;
		}
		else
		{
			myCountdown += Tga::Engine::GetInstance()->GetDeltaTime();
		}

		// THE RECT LOOKS AT HOW MANY FRAMES ARE IN THE SPRITESHEET AND WHICH FRAME WE'RE CURRENTLY ON
		// AND THEN CREATES A RECT BASED ON THAT TO ENSURE WE GET THE RIGHT FRAME
		int currentRow = myCurrentFrame / mySprites.find(myCurrentAnimation)->second.columns;

		float rectHorizontal = 1.f / static_cast<float>(mySprites.find(myCurrentAnimation)->second.columns);
		float rectVertical = 1.f / static_cast<float>(mySprites.find(myCurrentAnimation)->second.rows);
		myInstanceData.myTextureRect = {
			static_cast<float>(myCurrentFrame - mySprites.find(myCurrentAnimation)->second.columns * currentRow) * rectHorizontal,
			static_cast<float>(currentRow) * rectVertical,
			(static_cast<float>(myCurrentFrame - mySprites.find(myCurrentAnimation)->second.columns * currentRow) * rectHorizontal + rectHorizontal),
			(static_cast<float>(currentRow) * rectVertical + rectVertical) };

		if (mySprites.find(myCurrentAnimation)->second.hasLeftAndRight)
		{

			switch (myOrientation)
			{
			case Orientation::Right:
			{
				mySprites.find(myCurrentAnimation)->second.sharedData = mySprites.find(myCurrentAnimation)->second.sharedDataRight;
				break;
			}
			case Orientation::Left:
			{
				mySprites.find(myCurrentAnimation)->second.sharedData = mySprites.find(myCurrentAnimation)->second.sharedDataLeft;
				break;
			}
			}
		}
		else if (myOrientation == Orientation::Left)
		{

			myInstanceData.myTextureRect = {
			(static_cast<float>(myCurrentFrame - mySprites.find(myCurrentAnimation)->second.columns * currentRow) * rectHorizontal + rectHorizontal),
			static_cast<float>(currentRow) * rectVertical,
			static_cast<float>(myCurrentFrame - mySprites.find(myCurrentAnimation)->second.columns * currentRow)* rectHorizontal,
			(static_cast<float>(currentRow) * rectVertical + rectVertical) };
		}
		return;
	}


	if (mySprites.find(myCurrentAnimation)->second.hasLeftAndRight)
	{
		myInstanceData.myTextureRect = { 0.f, 0.f, 1.f, 1.f };
		
		switch (myOrientation)
		{
		case Orientation::Right:
		{
			mySprites.find(myCurrentAnimation)->second.sharedData = mySprites.find(myCurrentAnimation)->second.sharedDataRight;
			break;
		}
		case Orientation::Left:
		{
			mySprites.find(myCurrentAnimation)->second.sharedData = mySprites.find(myCurrentAnimation)->second.sharedDataLeft;
			break;
		}
		}
	}
	else if (myOrientation == Orientation::Left)
	{
		myInstanceData.myTextureRect = { 1.f, 0.f, 0.f, 1.f };
	}
}

void AnimatedSprite::Update(float aDeltaTime)
{
	aDeltaTime;
	Update();
}


void AnimatedSprite::Render()
{
	if (mySprites.find(myCurrentAnimation) == mySprites.end())
		return;

	Tga::Engine::GetInstance()->GetGraphicsEngine().GetSpriteDrawer().Draw(GetSharedData(), myInstanceData);
}

void AnimatedSprite::UpdateAndRender()
{
	if (mySprites.find(myCurrentAnimation) == mySprites.end())
		return;

	Update();
	Render();
}

//void AnimatedSprite::SetSharedData(const Tga::SpriteSharedData& someSharedData)
//{
//	mySprites.find(myCurrentAnimation)->second.sharedData = someSharedData;
//}

SpriteInfo3D AnimatedSprite::GetSprite()
{
	return mySprites.find(myCurrentAnimation)->second;
}

Tga::SpriteSharedData& AnimatedSprite::GetSharedData()
{
	return mySprites.find(myCurrentAnimation)->second.sharedData;
}

Tga::Sprite3DInstanceData& AnimatedSprite::GetInstanceData()
{
	return myInstanceData;
}

void AnimatedSprite::Init(const Tga::AnimatedSpriteData& someSpriteData, const Tga::SceneObject& anObject)
{
	auto& engine = *Tga::Engine::GetInstance();
	auto& textureManager = engine.GetTextureManager();

	Tga::SceneSprite spriteValues;
	std::string defaultPath;
	std::string stringPath;
	std::string renamedStringPath;
	std::string animationName;
	std::string texturePath;
	Tga::Texture* texture;
	Tga::SpriteSharedData sharedData;

	myCurrentFrame = -1;
	SpriteInfo3D spriteInfo;
	spriteInfo.frames = 1;
	spriteInfo.hasLeftAndRight = false;

	// DEFAULT ORIENTATION
	myOrientation = Orientation::Right;
	// TINT IS TURNED OFF BY DEFAULT AND DARKEST VALUE IS 0.2f IN EVERY COLOR CHANNEL
	myHasTint = false;
	myHasOpacity = false;
	myDarkestValue = 0.2f;

	//bool animate = true;
	mySprites.clear();

	// LOOP THROUGH THE PROPERTIES TO FIND THE ACTUAL SPRITE
	for (int i = 0; i < someSpriteData.sprites.size(); i++)
	{
		const Tga::SpriteAnimationData& sprite = someSpriteData.sprites[i];

		spriteValues = sprite.sprite;
		defaultPath = spriteValues.textures[0].GetString();
		texturePath = defaultPath;

		texture = textureManager.TryGetTexture(texturePath.c_str());
		sharedData.myTexture = texture;
		spriteInfo.sharedData = sharedData;
		spriteInfo.fps = 1.f / sprite.fps;

		mySize = sprite.cropSize;
		myPivot = spriteValues.pivot;
		myInstanceData.myIsHidden = false;
		myInstanceData.myTransform = Tga::Matrix4x4f::CreateFromScale(Tga::Vector3f{ spriteValues.size.x, spriteValues.size.y, 0.f });

		spriteInfo.frames = sprite.frames;
		spriteInfo.rows = sprite.rows;
		spriteInfo.columns = sprite.columns;
		spriteInfo.loop = sprite.loop;
		spriteInfo.hasLeftAndRight = sprite.hasLeftAndRight;

		mySprites.emplace(sprite.name, spriteInfo);
		if (i == someSpriteData.defaultIndex)
		{
			mySprites.emplace("Default"_tgaid, spriteInfo);
		}
	}

	if (someSpriteData.defaultIndex != -1)
		PlayAnimation("Default"_tgaid);

	SetTransformFromSceneObject(anObject);
}

void AnimatedSprite::Init(const Tga::AnimatedSpriteData& someSpriteData, const Tga::TRS& aTRS)
{
	auto& engine = *Tga::Engine::GetInstance();
	auto& textureManager = engine.GetTextureManager();

	Tga::SceneSprite spriteValues;
	std::string defaultPath;
	std::string stringPath;
	std::string renamedStringPath;
	std::string animationName;
	std::string texturePath;
	Tga::Texture* texture;
	Tga::SpriteSharedData sharedData;

	myCurrentFrame = -1;
	SpriteInfo3D spriteInfo;
	spriteInfo.frames = 1;
	spriteInfo.hasLeftAndRight = false;

	// DEFAULT ORIENTATION
	myOrientation = Orientation::Right;
	// TINT IS TURNED OFF BY DEFAULT AND DARKEST VALUE IS 0.2f IN EVERY COLOR CHANNEL
	myHasTint = false;
	myHasOpacity = false;
	myDarkestValue = 0.2f;

	//bool animate = true;
	mySprites.clear();

	// LOOP THROUGH THE PROPERTIES TO FIND THE ACTUAL SPRITE
	for (int i = 0; i < someSpriteData.sprites.size(); i++)
	{
		const Tga::SpriteAnimationData& sprite = someSpriteData.sprites[i];

		spriteValues = sprite.sprite;
		defaultPath = spriteValues.textures[0].GetString();
		texturePath = defaultPath;

		texture = textureManager.TryGetTexture(texturePath.c_str());
		sharedData.myTexture = texture;
		spriteInfo.sharedData = sharedData;
		spriteInfo.fps = 1.f / sprite.fps;

		mySize = sprite.cropSize;
		myPivot = spriteValues.pivot;
		myInstanceData.myIsHidden = false;
		myInstanceData.myTransform = Tga::Matrix4x4f::CreateFromScale(Tga::Vector3f{ spriteValues.size.x, spriteValues.size.y, 0.f });

		spriteInfo.frames = sprite.frames;
		spriteInfo.rows = sprite.rows;
		spriteInfo.columns = sprite.columns;
		spriteInfo.loop = sprite.loop;
		spriteInfo.hasLeftAndRight = sprite.hasLeftAndRight;

		mySprites.emplace(sprite.name, spriteInfo);
		if (i == someSpriteData.defaultIndex)
		{
			mySprites.emplace("Default"_tgaid, spriteInfo);
		}
	}

	PlayAnimation("Default"_tgaid);

	myRotation = Tga::Quaternionf(aTRS.rotation);
	myScale = aTRS.scale;
	myTranslation = aTRS.translation + Tga::Vector3f{ someSpriteData.localPos.x, someSpriteData.localPos.y, 0.f };
	myTRS = aTRS;
	myInstanceData.myTransform = Tga::SpriteTransformFromTRS(myTRS, mySize, myPivot);
}

void AnimatedSprite::AddSpriteFromFilePath(std::string& aFilePath)
{
	auto& engine = *Tga::Engine::GetInstance();
	auto& textureManager = engine.GetTextureManager();

	std::string texturePath;
	Tga::Texture* texture;
	Tga::SpriteSharedData sharedData;

	myCurrentFrame = -1;
	SpriteInfo3D spriteInfo;
	spriteInfo.frames = 1;
	spriteInfo.hasLeftAndRight = false;

	// DEFAULT ORIENTATION
	myOrientation = Orientation::Right;

	texturePath = aFilePath;

	texture = textureManager.TryGetTexture(texturePath.c_str());
	sharedData.myTexture = texture;
	spriteInfo.sharedData = sharedData;
	spriteInfo.fps = myFPS;

	mySize = texture->myImageSize;
	myPivot = Tga::Vector2f{ 0.5f, 0.5f };
	myScale = Tga::Vector3f{ 1.f,1.f,1.f };

	myInstanceData.myIsHidden = false;
	myInstanceData.myTransform = Tga::Matrix4x4f::CreateFromScale(Tga::Vector3f{ mySize.x, mySize.y, 0.f });

	mySprites.emplace(Tga::StringRegistry::RegisterOrGetString("Static"), spriteInfo);
}

void AnimatedSprite::PlayAnimation(Tga::StringId anAnimation)
{
	if (myCurrentAnimation == anAnimation && !myHasFinished)
	{
		return;
	}
	if (mySprites.find(anAnimation) != mySprites.end())
	{
		myCurrentAnimation = anAnimation;
		myCountdown = 0.f;
		myCurrentFrame = 0;
		myFPS = mySprites.find(anAnimation)->second.fps;
		myHasFinished = false;
	}
	else
	{
		ERROR_PRINT("Tried to play an animation that does not exist!");
	}
}

Tga::StringId AnimatedSprite::GetCurrentAnimation()
{
	return mySprites.find(myCurrentAnimation)->first;
}

void AnimatedSprite::SetPosition(const Tga::Vector3f aPosition)
{
	myTranslation = aPosition;
	UpdateTransform();
}

void AnimatedSprite::SetPosition(const Tga::Vector2f aPosition)
{
	myTranslation.x = aPosition.x;
	myTranslation.y = aPosition.y;
	UpdateTransform();
}

Tga::Vector2f AnimatedSprite::GetPosVec2() const
{
	return Tga::Vector2f{ myTranslation.x, myTranslation.y };
}

Tga::Vector3f AnimatedSprite::GetPosition() const
{
	return myTranslation;
}

void AnimatedSprite::SetRawSize(const Tga::Vector2f aSize)
{
	mySize = aSize;
	UpdateTransform();
}

Tga::Vector2f AnimatedSprite::GetRawSize()
{
	return mySize;
}

Tga::Vector2f AnimatedSprite::GetScaledSize()
{
	return Tga::Vector2f{ std::abs(mySize.x * myScale.x), std::abs(mySize.y * myScale.y) };
}

void AnimatedSprite::SetScaledSize(const Tga::Vector2f aSize)
{
	mySize.x = aSize.x / myScale.x;
	mySize.y = aSize.y / myScale.y;
	UpdateTransform();
}

void AnimatedSprite::SetTransformFromSceneObject(const Tga::SceneObject& anObject)
{
	myTranslation = anObject.GetTransform().GetPosition();
	myRotation = anObject.GetTransform().GetRotationAsQuaternion();
	myScale = anObject.GetScale();
	UpdateTransform();
}

void AnimatedSprite::SetTransformFromTRS(const Tga::TRS& aTRS)
{
	myTranslation = aTRS.translation;
	myRotation = Tga::Quaternionf(aTRS.rotation);
	myScale = aTRS.scale;
	UpdateTransform();
}

void AnimatedSprite::SetScale(const Tga::Vector3f aScalar)
{
	myScale = aScalar;
	UpdateTransform();
}

void AnimatedSprite::ApplyTransform(Tga::Matrix4x4f aTransform)
{
	myInstanceData.myTransform.ApplyTransform(aTransform);
	Tga::Vector3f scale = myInstanceData.myTransform.GetScale();
	SetScaleFromSize(Tga::Vector2f{ scale.x, scale.y });
	myRotation = myInstanceData.myTransform.GetRotationAsQuaternion();
	myTranslation = myInstanceData.myTransform.GetPosition();
}

void AnimatedSprite::SetTransform(Tga::Matrix4x4f aTransform)
{
	myTranslation = aTransform.GetPosition();
	myRotation = aTransform.GetRotationAsQuaternion();
	UpdateTransform();
}

const Tga::Matrix4x4f& AnimatedSprite::GetTransform() const
{ 
	return myInstanceData.myTransform; 
}

void AnimatedSprite::UpdateTransform()
{
	Tga::Matrix4x4f pivotMatrix = Tga::Matrix4x4f::CreateFromTranslation(Tga::Vector3f{ mySize.x * myPivot.x * myScale.x, mySize.y * -myPivot.y * myScale.y, 1.f } *-1.f);
	Tga::Matrix4x4f scale = Tga::Matrix4x4f::CreateFromScale(Tga::Vector3f{ mySize.x, mySize.y, 1.f }*myScale);
	Tga::Matrix4x4f rotation = Tga::Matrix4x4f::CreateFromRotation(myRotation);

	Tga::Matrix4x4f translation = Tga::Matrix4x4f::CreateFromTranslation(myTranslation);

	Tga::Matrix4x4f transform = scale * pivotMatrix * rotation * translation;

	myInstanceData.myTransform = transform;
}

void AnimatedSprite::SetRotation(Tga::Vector3f aEuler)
{
	myRotation = Tga::Quaternionf(aEuler);
	UpdateTransform();
}

void AnimatedSprite::SetRotation(Tga::Quaternionf aQuaternion)
{
	myRotation = aQuaternion;
	UpdateTransform();
}

Tga::Quaternionf AnimatedSprite::GetRotation()
{
	return myRotation;
}

Tga::Vector3f AnimatedSprite::GetScale()
{
	return myScale;
}

void AnimatedSprite::SetScaleFromSize(Tga::Vector2f aSize)
{
	myScale.x = aSize.x / mySize.x;
	myScale.y = aSize.y / mySize.y;
	UpdateTransform();
}

void AnimatedSprite::SetPivot(Tga::Vector2f aPivot)
{
	myPivot = aPivot;
}

Tga::Vector2f AnimatedSprite::GetPivot()
{
	return myPivot;
}

void AnimatedSprite::SetColor(Tga::Color aColor)
{
	myInstanceData.myColor = aColor;
}

Tga::Color AnimatedSprite::GetColor()
{
	return myInstanceData.myColor;
}

void AnimatedSprite::SetTemporaryFPS(const float anFPS)
{
	myFPS = anFPS;
	myUpcomingFPS = anFPS;
}

void AnimatedSprite::SetAnimationSpecificFPS(Tga::StringId anAnimationState, const float anFPS)
{
	if (mySprites.find(anAnimationState) != mySprites.end())
	{
 		mySprites.find(anAnimationState)->second.fps = anFPS;
	}
}

//void AnimatedSprite::SetCurrentFrame(float aRect, int aFrameAmount)
//{
//	myCurrentFrame = aRect * aFrameAmount;
//}

int AnimatedSprite::GetCurrentFrame() const
{
	return myCurrentFrame;
}

bool AnimatedSprite::GetIsFinished()
{
	// IF WE'VE REACHED THE FINAL FRAME OF THE ANIMATION
	return (myCurrentFrame >= mySprites.find(myCurrentAnimation)->second.frames - 1);
}

void AnimatedSprite::SetShader(Tga::SpriteShader* aShader, Tga::StringId anAnimation)
{
	auto it = mySprites.find(anAnimation);

	if (anAnimation == ""_tgaid)
	{
		for (auto& sprite : mySprites | std::views::values)
		{
			sprite.sharedData.myCustomShader = aShader;
			sprite.sharedDataLeft.myCustomShader = aShader;
			sprite.sharedDataRight.myCustomShader = aShader;
		}
	}
	else if (it != mySprites.end())
	{
		it->second.sharedData.myCustomShader = aShader;
		it->second.sharedDataLeft.myCustomShader = aShader;
		it->second.sharedDataRight.myCustomShader = aShader;
	}
	else
	{
		ERROR_PRINT("Tried to set shader to an animation that does not exist! No worries tho I'm just tellin' ya");
	}
}

int AnimatedSprite::GetFrameAmount(const Tga::StringId aAnimationState)
{
	return mySprites.find(aAnimationState)->second.frames - 1;
}


void AnimatedSprite::IncreaseSpriteCount(const int aFrames)
{
	myCurrentFrame += aFrames;

	if (myCurrentFrame >= mySprites.find(myCurrentAnimation)->second.frames - 1)
	{
		myCurrentFrame = mySprites.find(myCurrentAnimation)->second.frames - 1;
	}

	const int currentRow = myCurrentFrame / mySprites.find(myCurrentAnimation)->second.columns;

	const float rectHorizontal = 1.f / static_cast<float>(mySprites.find(myCurrentAnimation)->second.columns);
	const float rectVertical = 1.f / static_cast<float>(mySprites.find(myCurrentAnimation)->second.rows);
	myInstanceData.myTextureRect = {
		static_cast<float>(myCurrentFrame - mySprites.find(myCurrentAnimation)->second.columns * currentRow) * rectHorizontal,
		static_cast<float>(currentRow) * rectVertical,
		(static_cast<float>(myCurrentFrame - mySprites.find(myCurrentAnimation)->second.columns * currentRow) * rectHorizontal + rectHorizontal),
		(static_cast<float>(currentRow) * rectVertical + rectVertical) };
}

void AnimatedSprite::DecreaseSpriteCount(const int aFrames)
{
	myCurrentFrame -= aFrames;

	if (myCurrentFrame < 0)
	{
		myCurrentFrame = 0;
	}

	const int currentRow = myCurrentFrame / mySprites.find(myCurrentAnimation)->second.columns;

	const float rectHorizontal = 1.f / static_cast<float>(mySprites.find(myCurrentAnimation)->second.columns);
	const float rectVertical = 1.f / static_cast<float>(mySprites.find(myCurrentAnimation)->second.rows);
	myInstanceData.myTextureRect = {
		static_cast<float>(myCurrentFrame - mySprites.find(myCurrentAnimation)->second.columns * currentRow) * rectHorizontal,
		static_cast<float>(currentRow) * rectVertical,
		(static_cast<float>(myCurrentFrame - mySprites.find(myCurrentAnimation)->second.columns * currentRow) * rectHorizontal + rectHorizontal),
		(static_cast<float>(currentRow) * rectVertical + rectVertical) };
}

void AnimatedSprite::SetSpriteCount(const int aCurrentFrame)
{
	myCurrentFrame = aCurrentFrame;

	if (myCurrentFrame < 0)
	{
		myCurrentFrame = 0;
	}
	else if (myCurrentFrame >= mySprites.find(myCurrentAnimation)->second.frames - 1)
	{
		myCurrentFrame = mySprites.find(myCurrentAnimation)->second.frames - 1;
	}

	const int currentRow = myCurrentFrame / mySprites.find(myCurrentAnimation)->second.columns;

	const float rectHorizontal = 1.f / static_cast<float>(mySprites.find(myCurrentAnimation)->second.columns);
	const float rectVertical = 1.f / static_cast<float>(mySprites.find(myCurrentAnimation)->second.rows);
	myInstanceData.myTextureRect = {
		static_cast<float>(myCurrentFrame - mySprites.find(myCurrentAnimation)->second.columns * currentRow) * rectHorizontal,
		static_cast<float>(currentRow) * rectVertical,
		(static_cast<float>(myCurrentFrame - mySprites.find(myCurrentAnimation)->second.columns * currentRow) * rectHorizontal + rectHorizontal),
		(static_cast<float>(currentRow) * rectVertical + rectVertical) };
}
