#pragma once
//#pragma message(__FILE__" was compiled")
// Need to clean up a bunch here

#include <tge/sprite/sprite.h>
#include <tge/stringRegistry/StringRegistry.h>
#include <unordered_map>
#include <tge/math/Quaternion.h>

namespace Tga
{
	struct AnimatedSpriteData;
	class SceneObject;
	struct ScenePropertyDefinition;
}

enum Orientation
{
	Left,
	Right
};

struct SpriteInfo3D
{
	bool loop;
	bool hasLeftAndRight;
	int frames;
	int columns;
	int rows;
	float fps;
	Tga::SpriteSharedData sharedDataRight;
	Tga::SpriteSharedData sharedDataLeft;
	Tga::SpriteSharedData sharedData;
};

class AnimatedSprite
{
public:
	AnimatedSprite(const Tga::AnimatedSpriteData& someSpriteData, const Tga::SceneObject& anObject);
	AnimatedSprite();
	~AnimatedSprite() = default;

	void Update();
	void Update([[maybe_unused]] float aDeltaTime);
	void Render();
	void UpdateAndRender();

	Tga::SpriteSharedData& GetSharedData();
	Tga::Sprite3DInstanceData& GetInstanceData();

	void Init(const Tga::AnimatedSpriteData& someSpriteData, const Tga::SceneObject& anObject);
	void Init(const Tga::AnimatedSpriteData& someSpriteData, const Tga::TRS& aTRS);
	void AddSpriteFromFilePath(std::string& aFilePath);

	void PlayAnimation(Tga::StringId anAnimation);
	Tga::StringId GetCurrentAnimation();

	// vvv Rename GetCurrentFlipBook
	SpriteInfo3D GetSprite();

	// Transform
	void ApplyTransform(Tga::Matrix4x4f aTransform);
	void SetTransform(Tga::Matrix4x4f aTransform);
	const Tga::Matrix4x4f& GetTransform() const;

	void SetTransformFromSceneObject(const Tga::SceneObject& anObject);
	void SetTransformFromTRS(const Tga::TRS& aTRS);

	// Position
	void SetPosition(Tga::Vector3f aPosition);
	void SetPosition(Tga::Vector2f aPosition);
	Tga::Vector2f GetPosVec2() const;
	Tga::Vector3f GetPosition() const;
	
	// Rotation
	void SetRotation(Tga::Vector3f aEuler);
	void SetRotation(Tga::Quaternionf aQuaternion);
	Tga::Quaternionf GetRotation();
	
	// Scale
	void SetScale(Tga::Vector3f aScalar);
	Tga::Vector3f GetScale();
	void SetScaleFromSize(Tga::Vector2f aSize);

	// Pivot
	void SetPivot(Tga::Vector2f aPivot);
	Tga::Vector2f GetPivot();

	// Size
	void SetRawSize(Tga::Vector2f aSize);
	Tga::Vector2f GetRawSize();
	void SetScaledSize(Tga::Vector2f aSize);
	Tga::Vector2f GetScaledSize();

	// Color
	void SetColor(Tga::Color aColor);
	Tga::Color GetColor();

	// FPS
	void SetTemporaryFPS(float anFPS);
	void SetAnimationSpecificFPS(Tga::StringId anAnimationState, float anFPS);

	// Shader
	void SetShader(Tga::SpriteShader* aShader, Tga::StringId anAnimation = ""_tgaid);

	// Frame
	int GetCurrentFrame() const;
	bool GetIsFinished();
	int GetFrameAmount(Tga::StringId aAnimationState);
	void IncreaseSpriteCount(int aFrames = 1);
	void DecreaseSpriteCount(int aFrames = 1);
	// vvv Rename SetCurrentFrame
	void SetSpriteCount(int aCurrentFrame);

private:
	void UpdateTransform();
	
	std::unordered_map<Tga::StringId, SpriteInfo3D> mySprites;
	int myCurrentFrame;
	Tga::StringId myCurrentAnimation = ""_tgaid;
	Orientation myOrientation;
	Tga::Sprite3DInstanceData myInstanceData;
	float myCountdown;
	float myFPS;
	float myUpcomingFPS;
	
	Tga::Vector2f mySize = { 1.f, 1.f };
	Tga::Vector2f myPivot = { 0.5f,0.5f };
	
	Tga::Vector3f myScale = { 1.f,1.f,1.f };
	Tga::Quaternionf myRotation;
	Tga::Vector3f myTranslation;
	
	Tga::TRS myTRS;
	bool myHasTint = false;
	bool myHasOpacity = false;
	float myDarkestValue;
	float myAngle;

	bool myHasFinished = false;
	bool mySlowmo = false;
};