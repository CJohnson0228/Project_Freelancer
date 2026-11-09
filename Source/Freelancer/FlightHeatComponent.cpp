// Freelancer — suit flight heat.

#include "FlightHeatComponent.h"
#include "FreelancerMovementComponent.h"
#include "GameFramework/Character.h"

UFlightHeatComponent::UFlightHeatComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	// Tick after movement so this frame's flight state is final.
	PrimaryComponentTick.TickGroup = TG_PostPhysics;
}

void UFlightHeatComponent::BeginPlay()
{
	Super::BeginPlay();
	if (const ACharacter* Character = Cast<ACharacter>(GetOwner()))
	{
		Movement = Cast<UFreelancerMovementComponent>(Character->GetCharacterMovement());
	}
}

void UFlightHeatComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (!Movement)
	{
		return;
	}

	if (Movement->IsInFlight())
	{
		TimeSinceFlight = 0.f;
		const float Rate = FMath::Lerp(HoverHeatPerSecond, ForwardHeatPerSecond, Movement->GetTravelAlpha());
		Heat = FMath::Min(Heat + Rate * DeltaTime, MaxHeat);

		if (Heat >= MaxHeat)
		{
			SetOverheated(true);
			Movement->StopFlight();
		}
		return;
	}

	TimeSinceFlight += DeltaTime;
	if (TimeSinceFlight >= CoolDelay && Heat > 0.f)
	{
		const float Rate = Movement->IsMovingOnGround() ? GroundCoolPerSecond : AirCoolPerSecond;
		Heat = FMath::Max(Heat - Rate * DeltaTime, 0.f);
	}

	if (bOverheated && Heat <= MaxHeat * RecoverFraction)
	{
		SetOverheated(false);
	}
}

void UFlightHeatComponent::SetOverheated(bool bNewOverheated)
{
	if (bOverheated != bNewOverheated)
	{
		bOverheated = bNewOverheated;
		OnOverheatChanged.Broadcast(bOverheated);
	}
}
