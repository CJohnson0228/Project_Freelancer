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
	return BoostAlpha >= 0.5f ? EFlightState::Forward : EFlightState::Hover;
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

float UFreelancerMovementComponent::GetMaxSpeed() const
{
	if (IsInFlight())
	{
		return FMath::Lerp(HoverMaxSpeed, ForwardMaxSpeed, BoostAlpha);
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
		BoostAlpha = 0.f;

		// In flight the suit faces where the camera looks.
		bSavedOrientRotationToMovement = bOrientRotationToMovement;
		bSavedUseControllerDesiredRotation = bUseControllerDesiredRotation;
		bOrientRotationToMovement = false;
		bUseControllerDesiredRotation = true;
	}
	else if (bWasFlying && !bIsFlying)
	{
		BoostAlpha = 0.f;
		VerticalInput = 0.f;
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

	// 1. Blend between hover (0) and forward flight (1).
	const float BlendTime = bWantsBoost ? BoostBlendInTime : BoostBlendOutTime;
	BoostAlpha = FMath::FInterpConstantTo(BoostAlpha, bWantsBoost ? 1.f : 0.f, DeltaTime, 1.f / FMath::Max(BlendTime, 0.01f));

	// 2. Hover target: planar move input plus vertical input. Zero input = hold position and altitude.
	const FVector MoveDir = Acceleration.GetSafeNormal2D();
	const FVector HoverTarget = MoveDir * (HoverMaxSpeed * GetAnalogInputModifier())
		+ FVector::UpVector * (VerticalInput * HoverVerticalSpeed);
	const FVector HoverVelocity = FMath::VInterpConstantTo(Velocity, HoverTarget, DeltaTime, HoverAcceleration);

	// 3. Forward target: turn the current heading toward the camera aim at a limited rate and speed up to cruise.
	FVector ForwardVelocity = HoverVelocity;
	if (BoostAlpha > 0.f)
	{
		const FVector AimDir = CharacterOwner->GetControlRotation().Vector();
		const FVector CurrentDir = Velocity.SizeSquared() > 1.f ? Velocity.GetSafeNormal() : AimDir;
		const FVector NewDir = FMath::VInterpNormalRotationTo(CurrentDir, AimDir, DeltaTime, ForwardTurnRate);
		const float NewSpeed = FMath::FInterpConstantTo(Velocity.Size(), ForwardMaxSpeed, DeltaTime, ForwardAcceleration);
		ForwardVelocity = NewDir * NewSpeed;
	}

	Velocity = FMath::Lerp(HoverVelocity, ForwardVelocity, BoostAlpha);

	// 4. Move and resolve collisions.
	Iterations++;
	bJustTeleported = false;

	const FVector OldLocation = UpdatedComponent->GetComponentLocation();
	const FVector Delta = Velocity * DeltaTime;
	FHitResult Hit(1.f);
	SafeMoveUpdatedComponent(Delta, UpdatedComponent->GetComponentQuat(), true, Hit);

	if (Hit.Time < 1.f)
	{
		// Land when hovering down onto a walkable surface.
		const bool bDescending = Velocity.Z <= 0.f;
		const bool bHovering = BoostAlpha < 0.5f;
		if (bHovering && bDescending && IsValidLandingSpot(UpdatedComponent->GetComponentLocation(), Hit))
		{
			const float RemainingTime = DeltaTime * (1.f - Hit.Time);
			ProcessLanded(Hit, RemainingTime, Iterations);
			return;
		}

		HandleImpact(Hit, DeltaTime, Delta);
		SlideAlongSurface(Delta, 1.f - Hit.Time, Hit.Normal, Hit, true);
	}

	// Derive velocity from the actual move, so velocity into walls doesn't build up.
	if (!bJustTeleported && !HasAnimRootMotion())
	{
		Velocity = (UpdatedComponent->GetComponentLocation() - OldLocation) / DeltaTime;
	}
}
