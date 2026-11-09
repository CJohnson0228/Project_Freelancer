// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Logging/LogMacros.h"
#include "FreelancerMovementComponent.h"
#include "FreelancerCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UFreelancerMovementComponent;
class UFlightHeatComponent;
class UInputAction;
class UAnimSequenceBase;
class USkeletalMesh;
struct FInputActionValue;

DECLARE_LOG_CATEGORY_EXTERN(LogTemplateCharacter, Log, All);

/**
 *  A simple player-controllable third person character
 *  Implements a controllable orbiting camera
 */
UCLASS(abstract)
class AFreelancerCharacter : public ACharacter
{
	GENERATED_BODY()

	/** Camera boom positioning the camera behind the character */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	USpringArmComponent* CameraBoom;

	/** Follow camera */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	UCameraComponent* FollowCamera;

	/** Suit flight heat limit */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	UFlightHeatComponent* FlightHeat;
	
protected:

	/** Jump Input Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* JumpAction;

	/** Move Input Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* MoveAction;

	/** Look Input Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* LookAction;

	/** Mouse Look Input Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* MouseLookAction;

	// Flight controls follow Anthem's defaults:
	//   Jump (Space / A): jump; in mid-air, hover; while flying, cut the jets and drop.
	//   Travel (Shift / L3): on the ground, sprint; in the air, toggle travel flight.
	//   Hover (R3): in the air, hover (from a fall or from travel flight).
	//   Ascend / Descend (E / Q): hold while hovering to change altitude (keyboard only for now).

	/** Flight: on the ground sprint, in the air toggle travel flight */
	UPROPERTY(EditAnywhere, Category="Input|Flight")
	UInputAction* FlyTravelAction;

	/** Flight: in the air, hover */
	UPROPERTY(EditAnywhere, Category="Input|Flight")
	UInputAction* FlyHoverAction;

	/** Flight: hold to rise while hovering */
	UPROPERTY(EditAnywhere, Category="Input|Flight")
	UInputAction* FlyAscendAction;

	/** Flight: hold to sink while hovering */
	UPROPERTY(EditAnywhere, Category="Input|Flight")
	UInputAction* FlyDescendAction;

	/** Debug: switch to the next suit in DebugSuits (Tab / D-pad right) */
	UPROPERTY(EditAnywhere, Category="Input|Debug")
	UInputAction* DebugNextSuitAction;

	/** Debug: suit meshes to cycle through for testing. All share the mannequin skeleton. */
	UPROPERTY(EditAnywhere, Category="Suit|Debug")
	TArray<TObjectPtr<USkeletalMesh>> DebugSuits;

	/** True while a suit is worn. Flight only works in a suit (missions, not hubs or the ship). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Suit")
	bool bSuitEquipped = true;

	/** Ground speed while sprinting (cm/s). Walking speed is the movement component's MaxWalkSpeed. */
	UPROPERTY(EditAnywhere, Category="Movement")
	float SprintSpeed = 800.f;

	// --- Flight body orientation (visual only; the collision capsule stays upright) ---

	/** How far the body leans into hover/strafe movement at full hover speed (degrees). */
	UPROPERTY(EditAnywhere, Category="Animation|Flight")
	float HoverMaxLean = 20.f;

	/** Below this speed, travel flight keeps the hover lean instead of lining up with velocity (cm/s). */
	UPROPERTY(EditAnywhere, Category="Animation|Flight")
	float TravelAlignMinSpeed = 100.f;

	/** How quickly the body turns toward its target orientation. */
	UPROPERTY(EditAnywhere, Category="Animation|Flight")
	float BodyRotationInterpSpeed = 6.f;

	// --- Flight camera ---

	/** Camera boom length while walking (cm). */
	UPROPERTY(EditAnywhere, Category="Camera|Flight")
	float WalkArmLength = 400.f;

	/** Camera boom length while flying; it moves further out with speed (cm). */
	UPROPERTY(EditAnywhere, Category="Camera|Flight")
	float FlightArmLength = 550.f;

	/** Extra boom length at full travel speed (cm). */
	UPROPERTY(EditAnywhere, Category="Camera|Flight")
	float FlightArmSpeedBonus = 200.f;

	/** Field of view while walking (degrees). */
	UPROPERTY(EditAnywhere, Category="Camera|Flight")
	float WalkFOV = 90.f;

	/** Field of view at full travel flight speed (degrees). */
	UPROPERTY(EditAnywhere, Category="Camera|Flight")
	float FlightMaxFOV = 110.f;

	/** How quickly the camera eases toward its target length/FOV. */
	UPROPERTY(EditAnywhere, Category="Camera|Flight")
	float CameraInterpSpeed = 4.f;

	// --- Flight animation ---

	/** Looping pose played while hovering. */
	UPROPERTY(EditAnywhere, Category="Animation|Flight")
	TObjectPtr<UAnimSequenceBase> HoverAnim;

	/** Looping pose played in travel flight. Authored upright: the code tips the body to face along the velocity. */
	UPROPERTY(EditAnywhere, Category="Animation|Flight")
	TObjectPtr<UAnimSequenceBase> TravelAnim;

	/** Cross-fade time between walking, hover and travel poses (seconds). */
	UPROPERTY(EditAnywhere, Category="Animation|Flight")
	float FlightAnimBlendTime = 0.3f;

	/** Anim blueprint slot the flight poses play in. ABP_Unarmed has "DefaultSlot". */
	UPROPERTY(EditAnywhere, Category="Animation|Flight")
	FName FlightAnimSlot = FName("DefaultSlot");

	/** Show an on-screen flight debug readout (state, speed, heat). */
	UPROPERTY(EditAnywhere, Category="Debug")
	bool bShowFlightDebug = true;

public:

	/** Constructor */
	AFreelancerCharacter(const FObjectInitializer& ObjectInitializer);

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

protected:

	/** Initialize input action bindings */
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

protected:

	/** Called for movement input */
	void Move(const FInputActionValue& Value);

	/** Called for looking input */
	void Look(const FInputActionValue& Value);

	void FlyTravelPressed();
	void FlyHoverPressed();
	void FlyAscendStarted();
	void FlyAscendCompleted();
	void FlyDescendStarted();
	void FlyDescendCompleted();

	/** Light the jets if we are airborne, wearing a suit, and not overheated. */
	bool TryStartFlight();

	/** Swap the character's mesh to the next entry in DebugSuits. */
	void DebugNextSuit();

	void SetSprinting(bool bNewSprinting);
	void UpdateSprint();

	/** Push held ascend/descend input to the movement component. */
	void UpdateFlightVerticalInput();

	void UpdateFlightCamera(float DeltaSeconds);
	void DrawFlightDebug() const;

	/** Swap the hover / travel flight loops in and out as the flight state changes. */
	void UpdateFlightAnimation();

	/** Lean into hover/strafe movement; in travel flight point the head along the velocity. */
	void UpdateFlightBodyRotation(float DeltaSeconds);

	/** The mesh's relative transform from the Blueprint, captured at BeginPlay. */
	FVector BaseMeshLocation = FVector::ZeroVector;
	FQuat BaseMeshRotation = FQuat::Identity;

	/** Current extra rotation applied to the mesh, about the capsule centre, in actor space. */
	FQuat BodyRotation = FQuat::Identity;

	bool bSprinting = false;

	/** Index into DebugSuits of the suit being worn (none until the first switch). */
	int32 DebugSuitIndex = INDEX_NONE;

	/** MaxWalkSpeed from the Blueprint, restored when sprinting stops (-1 until first sprint). */
	float WalkSpeed = -1.f;

	/** Flight state whose animation is currently playing. */
	EFlightState PlayingFlightState = EFlightState::NotFlying;

	bool bAscendHeld = false;
	bool bDescendHeld = false;

public:

	/** Handles move inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoMove(float Right, float Forward);

	/** Handles look inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoLook(float Yaw, float Pitch);

	/** Handles jump pressed inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoJumpStart();

	/** Handles jump pressed inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoJumpEnd();

public:

	/** Returns CameraBoom subobject **/
	FORCEINLINE class USpringArmComponent* GetCameraBoom() const { return CameraBoom; }

	/** Returns FollowCamera subobject **/
	FORCEINLINE class UCameraComponent* GetFollowCamera() const { return FollowCamera; }

	/** Returns the suit flight movement component **/
	UFreelancerMovementComponent* GetFreelancerMovement() const;

	/** Returns FlightHeat subobject **/
	FORCEINLINE UFlightHeatComponent* GetFlightHeat() const { return FlightHeat; }
};

