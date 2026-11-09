// Freelancer — suit flight heat.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "FlightHeatComponent.generated.h"

class UFreelancerMovementComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnOverheatChanged, bool, bOverheated);

/**
 * Heat limit on suit flight.
 *
 * Flying builds heat (forward flight faster than hover). Reaching MaxHeat overheats the suit:
 * the jets cut out and you fall. You can't fly again until heat cools to RecoverFraction * MaxHeat.
 * Cooling starts CoolDelay seconds after you stop flying and is fastest on the ground.
 *
 * Per-suit elements (Bulwark runs hot, Phantom cools fast, ...) will tune these values later.
 */
UCLASS(ClassGroup=(Freelancer), meta=(BlueprintSpawnableComponent))
class FREELANCER_API UFlightHeatComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UFlightHeatComponent();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Heat", meta=(ClampMin="1"))
	float MaxHeat = 100.f;

	/** Heat per second while hovering. 100 / 5 = 20 s of pure hover. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Heat", meta=(ClampMin="0"))
	float HoverHeatPerSecond = 5.f;

	/** Heat per second at full forward flight. 100 / 12 ≈ 8 s of pure forward flight. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Heat", meta=(ClampMin="0"))
	float ForwardHeatPerSecond = 12.f;

	/** Cooling per second while standing or walking. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Heat", meta=(ClampMin="0"))
	float GroundCoolPerSecond = 25.f;

	/** Cooling per second while falling or jumping (not flying). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Heat", meta=(ClampMin="0"))
	float AirCoolPerSecond = 8.f;

	/** Seconds after flight ends before cooling starts. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Heat", meta=(ClampMin="0", ForceUnits="s"))
	float CoolDelay = 0.75f;

	/** After overheating, heat must cool to this fraction of MaxHeat before you can fly again. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Heat", meta=(ClampMin="0", ClampMax="1"))
	float RecoverFraction = 0.35f;

	UPROPERTY(BlueprintAssignable, Category="Heat")
	FOnOverheatChanged OnOverheatChanged;

	UFUNCTION(BlueprintPure, Category="Heat")
	float GetHeat() const { return Heat; }

	UFUNCTION(BlueprintPure, Category="Heat")
	float GetHeatFraction() const { return MaxHeat > 0.f ? Heat / MaxHeat : 0.f; }

	UFUNCTION(BlueprintPure, Category="Heat")
	bool IsOverheated() const { return bOverheated; }

	/** True if the suit is cool enough to start flying. */
	UFUNCTION(BlueprintPure, Category="Heat")
	bool CanFly() const { return !bOverheated; }

protected:
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	void SetOverheated(bool bNewOverheated);

	UPROPERTY(Transient)
	TObjectPtr<UFreelancerMovementComponent> Movement;

	float Heat = 0.f;
	float TimeSinceFlight = 0.f;
	bool bOverheated = false;
};
