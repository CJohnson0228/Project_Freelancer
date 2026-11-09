// Freelancer — suit flight movement.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "FreelancerMovementComponent.generated.h"

/** Custom movement modes (stored in CustomMovementMode when MovementMode == MOVE_Custom). */
UENUM(BlueprintType)
enum class EFreelancerMoveMode : uint8
{
	None   = 0 UMETA(Hidden),
	Flight = 1,
};

/** Which flight state dominates the blend right now (for anims, HUD and gameplay). */
UENUM(BlueprintType)
enum class EFlightState : uint8
{
	NotFlying,
	Hover,
	Forward,
};

/**
 * Character movement with a suit flight mode.
 *
 * Flight has two states that blend continuously:
 *  - Hover: slow, strafes on move input, ascends/descends on vertical input, holds altitude, faces the camera.
 *  - Forward: boost held. Fast, steers toward where the camera looks, with a limited turn rate.
 * BoostAlpha (0 = hover, 1 = forward) blends between them over BoostBlendInTime / BoostBlendOutTime.
 *
 * Landing: descend onto a walkable surface while hovering.
 * All tuning is EditAnywhere so it can be adjusted on the character Blueprint without recompiling.
 */
UCLASS(ClassGroup=(Freelancer), meta=(BlueprintSpawnableComponent))
class FREELANCER_API UFreelancerMovementComponent : public UCharacterMovementComponent
{
	GENERATED_BODY()

public:
	UFreelancerMovementComponent();

	// --- Hover tuning ---

	/** Max horizontal speed while hovering (cm/s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Flight|Hover", meta=(ClampMin="0", ForceUnits="cm/s"))
	float HoverMaxSpeed = 600.f;

	/** Max vertical speed while hovering (cm/s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Flight|Hover", meta=(ClampMin="0", ForceUnits="cm/s"))
	float HoverVerticalSpeed = 600.f;

	/** How fast hover velocity approaches its target, including braking out of forward flight (cm/s²). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Flight|Hover", meta=(ClampMin="0"))
	float HoverAcceleration = 2500.f;

	// --- Forward flight tuning ---

	/** Cruise speed in forward flight (cm/s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Flight|Forward", meta=(ClampMin="0", ForceUnits="cm/s"))
	float ForwardMaxSpeed = 2500.f;

	/** How fast forward flight reaches cruise speed (cm/s²). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Flight|Forward", meta=(ClampMin="0"))
	float ForwardAcceleration = 3000.f;

	/** Max rate the flight direction turns toward the camera's aim (degrees/s). Lower = wider arcs. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Flight|Forward", meta=(ClampMin="0"))
	float ForwardTurnRate = 120.f;

	// --- Blend ---

	/** Seconds to go from hover to full forward flight when boost is held. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Flight|Blend", meta=(ClampMin="0.01", ForceUnits="s"))
	float BoostBlendInTime = 0.5f;

	/** Seconds to go from forward flight back to hover when boost is released. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Flight|Blend", meta=(ClampMin="0.01", ForceUnits="s"))
	float BoostBlendOutTime = 0.8f;

	// --- Landing ---

	/** Moving down faster than this counts as "trying to land" even without holding descend. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Flight|Landing", meta=(ClampMin="0", ForceUnits="cm/s"))
	float LandingMinDescentSpeed = 50.f;

	/** While descending, land when walkable floor is this close under the capsule. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Flight|Landing", meta=(ClampMin="0", ForceUnits="cm"))
	float LandingFloorDistance = 15.f;

	// --- Control ---

	/** Enter flight. Only valid while falling (jump, then jump again). Returns true if flight started. */
	UFUNCTION(BlueprintCallable, Category="Flight")
	bool StartFlight();

	/** Leave flight and fall. */
	UFUNCTION(BlueprintCallable, Category="Flight")
	void StopFlight();

	/** Hold to blend into forward flight. */
	UFUNCTION(BlueprintCallable, Category="Flight")
	void SetWantsBoost(bool bInWantsBoost) { bWantsBoost = bInWantsBoost; }

	/** -1 = descend, 0 = hold altitude, +1 = ascend. */
	UFUNCTION(BlueprintCallable, Category="Flight")
	void SetVerticalInput(float InVertical) { VerticalInput = FMath::Clamp(InVertical, -1.f, 1.f); }

	// --- Queries ---

	UFUNCTION(BlueprintPure, Category="Flight")
	bool IsInFlight() const;

	UFUNCTION(BlueprintPure, Category="Flight")
	EFlightState GetFlightState() const;

	/** 0 = pure hover, 1 = full forward flight. */
	UFUNCTION(BlueprintPure, Category="Flight")
	float GetBoostAlpha() const { return BoostAlpha; }

	//~ UCharacterMovementComponent
	virtual float GetMaxSpeed() const override;
	virtual bool ShouldRemainVertical() const override;

protected:
	virtual void PhysCustom(float DeltaTime, int32 Iterations) override;
	virtual void OnMovementModeChanged(EMovementMode PreviousMovementMode, uint8 PreviousCustomMode) override;

private:
	void PhysFlight(float DeltaTime, int32 Iterations);

	/** True when the pilot is heading down (descend held, or sinking), so touching ground should land. */
	bool WantsToLand() const;

	float BoostAlpha = 0.f;
	float VerticalInput = 0.f;
	bool bWantsBoost = false;

	/** Rotation settings saved on entering flight and restored on leaving. */
	bool bSavedOrientRotationToMovement = true;
	bool bSavedUseControllerDesiredRotation = false;
};
