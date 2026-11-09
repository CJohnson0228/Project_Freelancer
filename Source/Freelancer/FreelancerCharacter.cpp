// Copyright Epic Games, Inc. All Rights Reserved.

#include "FreelancerCharacter.h"
#include "Engine/LocalPlayer.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/Controller.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputActionValue.h"
#include "Freelancer.h"
#include "FreelancerMovementComponent.h"
#include "FlightHeatComponent.h"
#include "Engine/Engine.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequenceBase.h"

AFreelancerCharacter::AFreelancerCharacter(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer.SetDefaultSubobjectClass<UFreelancerMovementComponent>(ACharacter::CharacterMovementComponentName))
{
	PrimaryActorTick.bCanEverTick = true;

	// Set size for collision capsule
	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.0f);
		
	// Don't rotate when the controller rotates. Let that just affect the camera.
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	// Configure character movement
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 500.0f, 0.0f);

	// Note: For faster iteration times these variables, and many more, can be tweaked in the Character Blueprint
	// instead of recompiling to adjust them
	GetCharacterMovement()->JumpZVelocity = 500.f;
	GetCharacterMovement()->AirControl = 0.35f;
	GetCharacterMovement()->MaxWalkSpeed = 500.f;
	GetCharacterMovement()->MinAnalogWalkSpeed = 20.f;
	GetCharacterMovement()->BrakingDecelerationWalking = 2000.f;
	GetCharacterMovement()->BrakingDecelerationFalling = 1500.0f;

	// Create a camera boom (pulls in towards the player if there is a collision)
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 400.0f;
	CameraBoom->bUsePawnControlRotation = true;

	// Create a follow camera
	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;

	// Suit flight heat
	FlightHeat = CreateDefaultSubobject<UFlightHeatComponent>(TEXT("FlightHeat"));

	// Note: The skeletal mesh and anim blueprint references on the Mesh component (inherited from Character) 
	// are set in the derived blueprint asset named ThirdPersonCharacter (to avoid direct content references in C++)
}

void AFreelancerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	// Set up action bindings
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent)) {
		
		// Jumping (jump again in mid-air to hover; jump while flying to drop)
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &AFreelancerCharacter::DoJumpStart);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &AFreelancerCharacter::DoJumpEnd);

		// Flight (any action left unset on the Blueprint is simply not bound)
		if (FlyTravelAction)
		{
			EnhancedInputComponent->BindAction(FlyTravelAction, ETriggerEvent::Started, this, &AFreelancerCharacter::FlyTravelPressed);
		}
		if (FlyHoverAction)
		{
			EnhancedInputComponent->BindAction(FlyHoverAction, ETriggerEvent::Started, this, &AFreelancerCharacter::FlyHoverPressed);
		}
		if (FlyAscendAction)
		{
			EnhancedInputComponent->BindAction(FlyAscendAction, ETriggerEvent::Started, this, &AFreelancerCharacter::FlyAscendStarted);
			EnhancedInputComponent->BindAction(FlyAscendAction, ETriggerEvent::Completed, this, &AFreelancerCharacter::FlyAscendCompleted);
		}
		if (FlyDescendAction)
		{
			EnhancedInputComponent->BindAction(FlyDescendAction, ETriggerEvent::Started, this, &AFreelancerCharacter::FlyDescendStarted);
			EnhancedInputComponent->BindAction(FlyDescendAction, ETriggerEvent::Completed, this, &AFreelancerCharacter::FlyDescendCompleted);
		}

		// Debug
		if (DebugNextSuitAction)
		{
			EnhancedInputComponent->BindAction(DebugNextSuitAction, ETriggerEvent::Started, this, &AFreelancerCharacter::DebugNextSuit);
		}

		// Moving
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AFreelancerCharacter::Move);
		EnhancedInputComponent->BindAction(MouseLookAction, ETriggerEvent::Triggered, this, &AFreelancerCharacter::Look);

		// Looking
		EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &AFreelancerCharacter::Look);
	}
	else
	{
		UE_LOG(LogFreelancer, Error, TEXT("'%s' Failed to find an Enhanced Input component! This template is built to use the Enhanced Input system. If you intend to use the legacy system, then you will need to update this C++ file."), *GetNameSafe(this));
	}
}

void AFreelancerCharacter::Move(const FInputActionValue& Value)
{
	// input is a Vector2D
	FVector2D MovementVector = Value.Get<FVector2D>();

	// route the input
	DoMove(MovementVector.X, MovementVector.Y);
}

void AFreelancerCharacter::Look(const FInputActionValue& Value)
{
	// input is a Vector2D
	FVector2D LookAxisVector = Value.Get<FVector2D>();

	// route the input
	DoLook(LookAxisVector.X, LookAxisVector.Y);
}

void AFreelancerCharacter::DoMove(float Right, float Forward)
{
	if (GetController() != nullptr)
	{
		// find out which way is forward
		const FRotator Rotation = GetController()->GetControlRotation();
		const FRotator YawRotation(0, Rotation.Yaw, 0);

		// get forward vector
		const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);

		// get right vector 
		const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

		// add movement 
		AddMovementInput(ForwardDirection, Forward);
		AddMovementInput(RightDirection, Right);
	}
}

void AFreelancerCharacter::DoLook(float Yaw, float Pitch)
{
	if (GetController() != nullptr)
	{
		// add yaw and pitch input to controller
		AddControllerYawInput(Yaw);
		AddControllerPitchInput(Pitch);
	}
}

void AFreelancerCharacter::DoJumpStart()
{
	UFreelancerMovementComponent* Movement = GetFreelancerMovement();

	// While flying (hover or travel): cut the jets and drop.
	if (Movement && Movement->IsInFlight())
	{
		Movement->StopFlight();
		return;
	}

	// Jump again in mid-air: light the jets and hover.
	if (TryStartFlight())
	{
		return;
	}

	// signal the character to jump
	Jump();
}

void AFreelancerCharacter::DoJumpEnd()
{
	// signal the character to stop jumping
	StopJumping();
}

bool AFreelancerCharacter::TryStartFlight()
{
	UFreelancerMovementComponent* Movement = GetFreelancerMovement();
	if (!Movement || !bSuitEquipped || !Movement->IsFalling() || (FlightHeat && !FlightHeat->CanFly()))
	{
		return false;
	}
	return Movement->StartFlight();
}

UFreelancerMovementComponent* AFreelancerCharacter::GetFreelancerMovement() const
{
	return Cast<UFreelancerMovementComponent>(GetCharacterMovement());
}

void AFreelancerCharacter::FlyDescendStarted()
{
	bDescendHeld = true;
	UpdateFlightVerticalInput();
}

void AFreelancerCharacter::FlyDescendCompleted()
{
	bDescendHeld = false;
	UpdateFlightVerticalInput();
}

void AFreelancerCharacter::FlyAscendStarted()
{
	bAscendHeld = true;
	UpdateFlightVerticalInput();
}

void AFreelancerCharacter::FlyAscendCompleted()
{
	bAscendHeld = false;
	UpdateFlightVerticalInput();
}

void AFreelancerCharacter::FlyTravelPressed()
{
	UFreelancerMovementComponent* Movement = GetFreelancerMovement();
	if (!Movement)
	{
		return;
	}

	// On the ground: sprint (stops by itself when you stop moving or leave the ground).
	if (Movement->IsMovingOnGround())
	{
		SetSprinting(true);
		return;
	}

	// In flight: toggle between travel and hover.
	if (Movement->IsInFlight())
	{
		Movement->SetWantsTravel(!Movement->WantsTravel());
		return;
	}

	// Falling: light the jets straight into travel flight.
	if (TryStartFlight())
	{
		Movement->SetWantsTravel(true);
	}
}

void AFreelancerCharacter::FlyHoverPressed()
{
	UFreelancerMovementComponent* Movement = GetFreelancerMovement();
	if (!Movement)
	{
		return;
	}

	if (Movement->IsInFlight())
	{
		Movement->SetWantsTravel(false);
	}
	else
	{
		TryStartFlight();
	}
}

void AFreelancerCharacter::DebugNextSuit()
{
	if (DebugSuits.IsEmpty() || !GetMesh())
	{
		return;
	}

	// Start from whichever suit is worn now, so the first press always changes something.
	if (DebugSuitIndex == INDEX_NONE)
	{
		DebugSuitIndex = DebugSuits.IndexOfByKey(GetMesh()->GetSkeletalMeshAsset());
	}
	DebugSuitIndex = (DebugSuitIndex + 1) % DebugSuits.Num();

	USkeletalMesh* Suit = DebugSuits[DebugSuitIndex];
	if (!Suit)
	{
		return;
	}

	// Every suit is rigged to the same mannequin skeleton, so the anim blueprint keeps working.
	GetMesh()->SetSkeletalMeshAsset(Suit);
	PlayingFlightState = EFlightState::NotFlying; // re-start the flight loop on the new mesh if flying

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(static_cast<uint64>(GetUniqueID()) + 1, 3.f, FColor::Yellow,
			FString::Printf(TEXT("Suit %d/%d: %s"), DebugSuitIndex + 1, DebugSuits.Num(), *Suit->GetName()));
	}
}

void AFreelancerCharacter::SetSprinting(bool bNewSprinting)
{
	if (bSprinting == bNewSprinting)
	{
		return;
	}
	bSprinting = bNewSprinting;

	// Swap MaxWalkSpeed, remembering the walking value the first time.
	if (WalkSpeed < 0.f)
	{
		WalkSpeed = GetCharacterMovement()->MaxWalkSpeed;
	}
	GetCharacterMovement()->MaxWalkSpeed = bSprinting ? SprintSpeed : WalkSpeed;
}

void AFreelancerCharacter::UpdateSprint()
{
	// Sprint ends when you stop pushing the stick or leave the ground (Anthem-style click-to-sprint).
	const UCharacterMovementComponent* Movement = GetCharacterMovement();
	if (bSprinting && (!Movement->IsMovingOnGround() || Movement->GetCurrentAcceleration().IsNearlyZero()))
	{
		SetSprinting(false);
	}
}

void AFreelancerCharacter::UpdateFlightVerticalInput()
{
	if (UFreelancerMovementComponent* Movement = GetFreelancerMovement())
	{
		Movement->SetVerticalInput((bAscendHeld ? 1.f : 0.f) - (bDescendHeld ? 1.f : 0.f));
	}
}

void AFreelancerCharacter::BeginPlay()
{
	Super::BeginPlay();

	if (GetMesh())
	{
		BaseMeshLocation = GetMesh()->GetRelativeLocation();
		BaseMeshRotation = GetMesh()->GetRelativeRotation().Quaternion();
	}
}

void AFreelancerCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	UpdateSprint();
	UpdateFlightCamera(DeltaSeconds);
	UpdateFlightAnimation();
	UpdateFlightBodyRotation(DeltaSeconds);

	if (bShowFlightDebug && IsLocallyControlled())
	{
		DrawFlightDebug();
	}
}

void AFreelancerCharacter::UpdateFlightAnimation()
{
	// The template anim blueprint (ABP_Unarmed) only knows walking and falling. Rather than editing
	// its graph, we play the flight loops into its "DefaultSlot", which overrides the whole body while
	// a slot animation is playing and blends back to normal locomotion when it stops.
	const UFreelancerMovementComponent* Movement = GetFreelancerMovement();
	UAnimInstance* Anim = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr;
	if (!Movement || !Anim)
	{
		return;
	}

	const EFlightState State = Movement->GetFlightState();
	if (State == PlayingFlightState)
	{
		return;
	}
	PlayingFlightState = State;

	if (State == EFlightState::NotFlying)
	{
		Anim->StopSlotAnimation(FlightAnimBlendTime, FlightAnimSlot);
		return;
	}

	UAnimSequenceBase* Sequence = State == EFlightState::Travel ? TravelAnim.Get() : HoverAnim.Get();
	if (!Sequence)
	{
		return;
	}

	// Playing a new animation in the same slot cross-fades out the previous one.
	UAnimMontage* Montage = Anim->PlaySlotAnimationAsDynamicMontage(Sequence, FlightAnimSlot, FlightAnimBlendTime, FlightAnimBlendTime);
	if (Montage)
	{
		// Dynamic montages have one section, "Default". Pointing it at itself loops until we stop it.
		Anim->Montage_SetNextSection(FName("Default"), FName("Default"), Montage);
	}
}

void AFreelancerCharacter::UpdateFlightBodyRotation(float DeltaSeconds)
{
	// The capsule always stays upright (it is what collides), so flight orientation is purely visual:
	// we rotate the mesh. Everything here is in actor space, where X is the way the suit faces and Z is up.
	USkeletalMeshComponent* MeshComp = GetMesh();
	const UFreelancerMovementComponent* Movement = GetFreelancerMovement();
	if (!MeshComp || !Movement)
	{
		return;
	}

	FQuat Target = FQuat::Identity;
	if (Movement->IsInFlight())
	{
		const FVector LocalVelocity = GetActorQuat().UnrotateVector(GetVelocity());

		// Hover / strafe: stay upright, but tip the body's up axis toward the horizontal velocity,
		// up to HoverMaxLean at full hover speed. Forward motion pitches, sideways motion rolls.
		const FVector Planar(LocalVelocity.X, LocalVelocity.Y, 0.f);
		const float LeanFraction = Movement->HoverMaxSpeed > 0.f
			? FMath::Clamp(Planar.Size() / Movement->HoverMaxSpeed, 0.f, 1.f)
			: 0.f;
		const float LeanRadians = FMath::DegreesToRadians(HoverMaxLean * LeanFraction);
		const FVector LeanUp = (FVector::UpVector + Planar.GetSafeNormal() * FMath::Tan(LeanRadians)).GetSafeNormal();
		const FQuat HoverRotation = FQuat::FindBetweenNormals(FVector::UpVector, LeanUp);

		// Travel: head leads. Turn the body so its up axis (head) points along the velocity, which
		// puts the suit belly-down in level flight, head-up when climbing, head-down when diving.
		FQuat TravelRotation = HoverRotation;
		if (LocalVelocity.Size() > TravelAlignMinSpeed)
		{
			TravelRotation = FQuat::FindBetweenNormals(FVector::UpVector, LocalVelocity.GetSafeNormal());
		}

		Target = FQuat::Slerp(HoverRotation, TravelRotation, Movement->GetTravelAlpha());
	}

	BodyRotation = FMath::QInterpTo(BodyRotation, Target, DeltaSeconds, BodyRotationInterpSpeed);

	// Rotate about the capsule centre (the actor origin) rather than the mesh's own origin at the feet,
	// so a horizontal body stays centred on the capsule instead of swinging out in front of it.
	MeshComp->SetRelativeLocationAndRotation(BodyRotation.RotateVector(BaseMeshLocation), BodyRotation * BaseMeshRotation);
}

void AFreelancerCharacter::UpdateFlightCamera(float DeltaSeconds)
{
	const UFreelancerMovementComponent* Movement = GetFreelancerMovement();
	if (!Movement || !CameraBoom || !FollowCamera)
	{
		return;
	}

	const bool bFlying = Movement->IsInFlight();
	const float SpeedFraction = (bFlying && Movement->TravelMaxSpeed > 0.f)
		? FMath::Clamp(GetVelocity().Size() / Movement->TravelMaxSpeed, 0.f, 1.f)
		: 0.f;

	const float TargetArm = bFlying ? FlightArmLength + FlightArmSpeedBonus * SpeedFraction : WalkArmLength;
	const float TargetFOV = bFlying ? FMath::Lerp(WalkFOV, FlightMaxFOV, SpeedFraction) : WalkFOV;

	CameraBoom->TargetArmLength = FMath::FInterpTo(CameraBoom->TargetArmLength, TargetArm, DeltaSeconds, CameraInterpSpeed);
	FollowCamera->SetFieldOfView(FMath::FInterpTo(FollowCamera->FieldOfView, TargetFOV, DeltaSeconds, CameraInterpSpeed));
	CameraBoom->bEnableCameraLag = bFlying;
	CameraBoom->CameraLagSpeed = 12.f;
}

void AFreelancerCharacter::DrawFlightDebug() const
{
	if (!GEngine)
	{
		return;
	}
	const UFreelancerMovementComponent* Movement = GetFreelancerMovement();
	if (!Movement)
	{
		return;
	}

	const TCHAR* StateName = TEXT("Ground");
	switch (Movement->GetFlightState())
	{
	case EFlightState::Hover:  StateName = GetVelocity().Size2D() > 100.f ? TEXT("STRAFE") : TEXT("HOVER"); break;
	case EFlightState::Travel: StateName = TEXT("TRAVEL"); break;
	default:                    StateName = Movement->IsFalling() ? TEXT("Falling") : TEXT("Ground"); break;
	}

	const float SpeedKmh = GetVelocity().Size() * 0.036f; // cm/s -> km/h
	const float Heat = FlightHeat ? FlightHeat->GetHeat() : 0.f;
	const bool bOverheated = FlightHeat && FlightHeat->IsOverheated();

	const FString Line = FString::Printf(TEXT("Flight: %s  |  travel %.2f  |  %.0f km/h (%.0f cm/s)  |  alt %.0f cm  |  heat %.0f%s"),
		StateName, Movement->GetTravelAlpha(), SpeedKmh, GetVelocity().Size(), GetActorLocation().Z, Heat,
		bOverheated ? TEXT("  OVERHEATED") : TEXT(""));

	GEngine->AddOnScreenDebugMessage(static_cast<uint64>(GetUniqueID()), 0.f,
		bOverheated ? FColor::Red : FColor::Cyan, Line);
}
