// Freelancer — placeholder for the pocket pet dancing in the menu scene.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "FreelancerMenuPet.generated.h"

class UStaticMeshComponent;

/**
 * Stand-in for the pet until it has a model and animations: a small mesh that hops, sways and spins
 * to a beat. Put any mesh on Body (it defaults to the engine sphere when spawned by the level script).
 */
UCLASS()
class FREELANCER_API AFreelancerMenuPet : public AActor
{
	GENERATED_BODY()

public:
	AFreelancerMenuPet();

	virtual void Tick(float DeltaSeconds) override;

	/** Beats per minute of the little dance. */
	UPROPERTY(EditAnywhere, Category="Dance")
	float BeatsPerMinute = 110.f;

	/** Hop height on each beat (cm). */
	UPROPERTY(EditAnywhere, Category="Dance")
	float HopHeight = 6.f;

	/** Side-to-side sway (degrees). */
	UPROPERTY(EditAnywhere, Category="Dance")
	float SwayDegrees = 15.f;

	/** Full turn every this many beats (0 = no spin). */
	UPROPERTY(EditAnywhere, Category="Dance")
	float BeatsPerSpin = 8.f;

protected:
	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UStaticMeshComponent> Body;

private:
	float Time = 0.f;
};
