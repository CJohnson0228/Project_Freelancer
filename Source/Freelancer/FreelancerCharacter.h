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

	/** Flight: hold to descend while hovering */
	UPROPERTY(EditAnywhere, Category="Input|Flight")
	UInputAction* FlyDescendAction;

	/** Flight: hold to boost into forward flight */
	UPROPERTY(EditAnywhere, Category="Input|Flight")
	UInputAction* FlyBoostAction;

	/** Flight: press to cut the jets and drop */
	UPROPERTY(EditAnywhere, Category="Input|Flight")
	UInputAction* FlyDropAction;

	/** True while a suit is worn. Flight only works in a suit (missions, not hubs or the ship). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Suit")
	bool bSuitEquipped = true;

	// --- Flight camera ---

	/** Camera boom length while walking (cm). */
	UPROPERTY(EditAnywhere, Category="Camera|Flight")
	float WalkArmLength = 400.f;

	/** Camera boom length while flying; it moves further out with speed (cm). */
	UPROPERTY(EditAnywhere, Category="Camera|Flight")
	float FlightArmLength = 550.f;

	/** Extra boom length at full forward speed (cm). */
	UPROPERTY(EditAnywhere, Category="Camera|Flight")
	float FlightArmSpeedBonus = 200.f;

	/** Field of view while walking (degrees). */
	UPROPERTY(EditAnywhere, Category="Camera|Flight")
	float WalkFOV = 90.f;

	/** Field of view at full forward flight speed (degrees). */
	UPROPERTY(EditAnywhere, Category="Camera|Flight")
	float FlightMaxFOV = 110.f;

	/** How quickly the camera eases toward its target length/FOV. */
	UPROPERTY(EditAnywhere, Category="Camera|Flight")
	float CameraInterpSpeed = 4.f;

	// --- Flight animation ---

	/** Looping pose played while hovering. */
	UPROPERTY(EditAnywhere, Category="Animation|Flight")
	TObjectPtr<UAnimSequenceBase> HoverAnim;

	/** Looping pose played in forward (boosted) flight. */
	UPROPERTY(EditAnywhere, Category="Animation|Flight")
	TObjectPtr<UAnimSequenceBase> ForwardAnim;

	/** Cross-fade time between walking, hover and forward poses (seconds). */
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

	virtual void Tick(float DeltaSeconds) override;

protected:

	/** Initialize input action bindings */
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

protected:

	/** Called for movement input */
	void Move(const FInputActionValue& Value);

	/** Called for looking input */
	void Look(const FInputActionValue& Value);

	void FlyDescendStarted();
	void FlyDescendCompleted();
	void FlyBoostStarted();
	void FlyBoostCompleted();
	void FlyDrop();

	/** Push held ascend/descend input to the movement component. */
	void UpdateFlightVerticalInput();

	void UpdateFlightCamera(float DeltaSeconds);
	void DrawFlightDebug() const;

	/** Swap the hover / forward flight loops in and out as the flight state changes. */
	void UpdateFlightAnimation();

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

