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
	Travel,
};

/**
 * Character movement with a suit flight mode.
 *
 * Flight has two states that blend continuously:
 *  - Hover: slow, strafes on move input, ascends/descends on vertical input, holds altitude, faces the camera.
 *    (Hovering while moving is "strafe flight"; the character leans into it visually.)
 *  - Travel: toggled on. Fast, steers toward where the camera looks, with a limited turn rate.
 * TravelAlpha (0 = hover, 1 = travel) blends between them over TravelBlendInTime / TravelBlendOutTime.
 *
 * Landing: fly down onto a walkable surface (hover or travel).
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

	/** How fast hover velocity approaches its target, including braking out of travel flight (cm/s²). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Flight|Hover", meta=(ClampMin="0"))
	float HoverAcceleration = 2500.f;

	// --- Travel flight tuning ---

	/** Cruise speed in travel flight (cm/s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Flight|Travel", meta=(ClampMin="0", ForceUnits="cm/s"))
	float TravelMaxSpeed = 2500.f;

	/** How fast travel flight reaches cruise speed (cm/s²). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Flight|Travel", meta=(ClampMin="0"))
	float TravelAcceleration = 3000.f;

	/** Max rate the flight direction turns toward the camera's aim (degrees/s). Lower = wider arcs. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Flight|Travel", meta=(ClampMin="0"))
	float TravelTurnRate = 120.f;

	// --- Blend ---

	/** Seconds to go from hover to full travel flight. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Flight|Blend", meta=(ClampMin="0.01", ForceUnits="s"))
	float TravelBlendInTime = 0.5f;

	/** Seconds to go from travel flight back to hover. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Flight|Blend", meta=(ClampMin="0.01", ForceUnits="s"))
	float TravelBlendOutTime = 0.8f;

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

	/** true = blend into travel flight, false = blend back to hover. Cleared when flight ends. */
	UFUNCTION(BlueprintCallable, Category="Flight")
	void SetWantsTravel(bool bInWantsTravel) { bWantsTravel = bInWantsTravel; }

	UFUNCTION(BlueprintPure, Category="Flight")
	bool WantsTravel() const { return bWantsTravel; }

	/** -1 = descend, 0 = hold altitude, +1 = ascend. */
	UFUNCTION(BlueprintCallable, Category="Flight")
	void SetVerticalInput(float InVertical) { VerticalInput = FMath::Clamp(InVertical, -1.f, 1.f); }

	// --- Queries ---

	UFUNCTION(BlueprintPure, Category="Flight")
	bool IsInFlight() const;

	UFUNCTION(BlueprintPure, Category="Flight")
	EFlightState GetFlightState() const;

	/** 0 = pure hover, 1 = full travel flight. */
	UFUNCTION(BlueprintPure, Category="Flight")
	float GetTravelAlpha() const { return TravelAlpha; }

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

	float TravelAlpha = 0.f;
	float VerticalInput = 0.f;
	bool bWantsTravel = false;

	/** Rotation settings saved on entering flight and restored on leaving. */
	bool bSavedOrientRotationToMovement = true;
	bool bSavedUseControllerDesiredRotation = false;
};
