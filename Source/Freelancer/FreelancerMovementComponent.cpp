// Freelancer — suit flight movement.

#include "FreelancerMovementComponent.h"
#include "GameFramework/Character.h"
#include "Components/CapsuleComponent.h"

UFreelancerMovementComponent::UFreelancerMovementComponent()
{
}

bool UFreelancerMovementComponent::IsInFlight() const
{
	return MovementMode == MOVE_Custom && CustomMovementMode == static_cast<uint8>(EFreelancerMoveMode::Flight);
}

EFlightState UFreelancerMovementComponent::GetFlightState() const
{
	if (!IsInFlight())
	{
		return EFlightState::NotFlying;
	}
	return TravelAlpha >= 0.5f ? EFlightState::Travel : EFlightState::Hover;
}

bool UFreelancerMovementComponent::StartFlight()
{
	if (IsInFlight() || !IsFalling() || !CharacterOwner)
	{
		return false;
	}
	SetMovementMode(MOVE_Custom, static_cast<uint8>(EFreelancerMoveMode::Flight));
	return IsInFlight();
}

void UFreelancerMovementComponent::StopFlight()
{
	if (IsInFlight())
	{
		SetMovementMode(MOVE_Falling);
	}
}

bool UFreelancerMovementComponent::WantsToLand() const
{
	// Holding descend always counts; otherwise the suit must actually be moving down.
	// Hovering in place just above the ground (no input) does not land.
	return VerticalInput < 0.f || Velocity.Z < -LandingMinDescentSpeed;
}

float UFreelancerMovementComponent::GetMaxSpeed() const
{
	if (IsInFlight())
	{
		return FMath::Lerp(HoverMaxSpeed, TravelMaxSpeed, TravelAlpha);
	}
	return Super::GetMaxSpeed();
}

bool UFreelancerMovementComponent::ShouldRemainVertical() const
{
	// Keep the capsule upright in every mode. Flight pitch/bank is visual only.
	return true;
}

void UFreelancerMovementComponent::OnMovementModeChanged(EMovementMode PreviousMovementMode, uint8 PreviousCustomMode)
{
	const bool bWasFlying = PreviousMovementMode == MOVE_Custom && PreviousCustomMode == static_cast<uint8>(EFreelancerMoveMode::Flight);
	const bool bIsFlying = IsInFlight();

	if (bIsFlying && !bWasFlying)
	{
		// Jets catch you: cancel the fall, keep any upward and horizontal momentum.
		Velocity.Z = FMath::Max(Velocity.Z, 0.f);
		TravelAlpha = 0.f;

		// In flight the suit faces where the camera looks.
		bSavedOrientRotationToMovement = bOrientRotationToMovement;
		bSavedUseControllerDesiredRotation = bUseControllerDesiredRotation;
		bOrientRotationToMovement = false;
		bUseControllerDesiredRotation = true;
	}
	else if (bWasFlying && !bIsFlying)
	{
		TravelAlpha = 0.f;
		VerticalInput = 0.f;
		bWantsTravel = false;
		bOrientRotationToMovement = bSavedOrientRotationToMovement;
		bUseControllerDesiredRotation = bSavedUseControllerDesiredRotation;
	}

	Super::OnMovementModeChanged(PreviousMovementMode, PreviousCustomMode);
}

void UFreelancerMovementComponent::PhysCustom(float DeltaTime, int32 Iterations)
{
	if (CustomMovementMode == static_cast<uint8>(EFreelancerMoveMode::Flight))
	{
		PhysFlight(DeltaTime, Iterations);
		return;
	}
	Super::PhysCustom(DeltaTime, Iterations);
}

void UFreelancerMovementComponent::PhysFlight(float DeltaTime, int32 Iterations)
{
	if (DeltaTime < MIN_TICK_TIME || !CharacterOwner)
	{
		return;
	}

	// 1. Blend between hover (0) and travel flight (1).
	const float BlendTime = bWantsTravel ? TravelBlendInTime : TravelBlendOutTime;
	TravelAlpha = FMath::FInterpConstantTo(TravelAlpha, bWantsTravel ? 1.f : 0.f, DeltaTime, 1.f / FMath::Max(BlendTime, 0.01f));

	// 2. Hover target: planar move input plus vertical input. Zero input = hold position and altitude.
	const FVector MoveDir = Acceleration.GetSafeNormal2D();
	const FVector HoverTarget = MoveDir * (HoverMaxSpeed * GetAnalogInputModifier())
		+ FVector::UpVector * (VerticalInput * HoverVerticalSpeed);
	const FVector HoverVelocity = FMath::VInterpConstantTo(Velocity, HoverTarget, DeltaTime, HoverAcceleration);

	// 3. Travel target: turn the current heading toward the camera aim at a limited rate and speed up to cruise.
	FVector TravelVelocity = HoverVelocity;
	if (TravelAlpha > 0.f)
	{
		const FVector AimDir = CharacterOwner->GetControlRotation().Vector();
		const FVector CurrentDir = Velocity.SizeSquared() > 1.f ? Velocity.GetSafeNormal() : AimDir;
		const FVector NewDir = FMath::VInterpNormalRotationTo(CurrentDir, AimDir, DeltaTime, TravelTurnRate);
		const float NewSpeed = FMath::FInterpConstantTo(Velocity.Size(), TravelMaxSpeed, DeltaTime, TravelAcceleration);
		TravelVelocity = NewDir * NewSpeed;
	}

	Velocity = FMath::Lerp(HoverVelocity, TravelVelocity, TravelAlpha);

	// 4. Move and resolve collisions.
	Iterations++;
	bJustTeleported = false;

	const FVector OldLocation = UpdatedComponent->GetComponentLocation();
	const FVector Delta = Velocity * DeltaTime;
	// Decide this before moving: after a blocked move the velocity is recomputed and loses its downward part.
	const bool bWantsToLand = WantsToLand();
	FHitResult Hit(1.f);
	SafeMoveUpdatedComponent(Delta, UpdatedComponent->GetComponentQuat(), true, Hit);

	if (Hit.Time < 1.f)
	{
		// Flying down into walkable ground lands, in hover or travel flight.
		if (bWantsToLand && IsValidLandingSpot(UpdatedComponent->GetComponentLocation(), Hit))
		{
			const float RemainingTime = DeltaTime * (1.f - Hit.Time);
			ProcessLanded(Hit, RemainingTime, Iterations);
			return;
		}

		HandleImpact(Hit, DeltaTime, Delta);
		SlideAlongSurface(Delta, 1.f - Hit.Time, Hit.Normal, Hit, true);
	}

	// 5. Floor probe. A shallow descent can slide along the ground without a clean landing hit, which
	// left the suit skimming along at ground height. If we are heading down and walkable floor is
	// within a few centimetres under the capsule, land.
	if (bWantsToLand)
	{
		FFindFloorResult Floor;
		FindFloor(UpdatedComponent->GetComponentLocation(), Floor, false);
		if (Floor.IsWalkableFloor() && Floor.FloorDist <= LandingFloorDistance)
		{
			ProcessLanded(Floor.HitResult, 0.f, Iterations);
			return;
		}
	}

	// Derive velocity from the actual move, so velocity into walls doesn't build up.
	if (!bJustTeleported && !HasAnimRootMotion())
	{
		Velocity = (UpdatedComponent->GetComponentLocation() - OldLocation) / DeltaTime;
	}
}
