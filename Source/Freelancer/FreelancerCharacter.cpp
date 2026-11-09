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
		
		// Jumping
		// Jumping (jump again in mid-air to start flying; hold in flight to ascend)
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &AFreelancerCharacter::DoJumpStart);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &AFreelancerCharacter::DoJumpEnd);

		// Flight
		if (FlyDescendAction)
		{
			EnhancedInputComponent->BindAction(FlyDescendAction, ETriggerEvent::Started, this, &AFreelancerCharacter::FlyDescendStarted);
			EnhancedInputComponent->BindAction(FlyDescendAction, ETriggerEvent::Completed, this, &AFreelancerCharacter::FlyDescendCompleted);
		}
		if (FlyBoostAction)
		{
			EnhancedInputComponent->BindAction(FlyBoostAction, ETriggerEvent::Started, this, &AFreelancerCharacter::FlyBoostStarted);
			EnhancedInputComponent->BindAction(FlyBoostAction, ETriggerEvent::Completed, this, &AFreelancerCharacter::FlyBoostCompleted);
		}
		if (FlyDropAction)
		{
			EnhancedInputComponent->BindAction(FlyDropAction, ETriggerEvent::Started, this, &AFreelancerCharacter::FlyDrop);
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
	bAscendHeld = true;
	UFreelancerMovementComponent* Movement = GetFreelancerMovement();

	// Jump again in mid-air: light the jets
	if (Movement && bSuitEquipped && Movement->IsFalling() && (!FlightHeat || FlightHeat->CanFly()))
	{
		Movement->StartFlight();
	}

	if (Movement && Movement->IsInFlight())
	{
		UpdateFlightVerticalInput();
		return;
	}

	// signal the character to jump
	Jump();
}

void AFreelancerCharacter::DoJumpEnd()
{
	bAscendHeld = false;
	UpdateFlightVerticalInput();

	// signal the character to stop jumping
	StopJumping();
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

void AFreelancerCharacter::FlyBoostStarted()
{
	if (UFreelancerMovementComponent* Movement = GetFreelancerMovement())
	{
		Movement->SetWantsBoost(true);
	}
}

void AFreelancerCharacter::FlyBoostCompleted()
{
	if (UFreelancerMovementComponent* Movement = GetFreelancerMovement())
	{
		Movement->SetWantsBoost(false);
	}
}

void AFreelancerCharacter::FlyDrop()
{
	if (UFreelancerMovementComponent* Movement = GetFreelancerMovement())
	{
		Movement->StopFlight();
	}
}

void AFreelancerCharacter::UpdateFlightVerticalInput()
{
	if (UFreelancerMovementComponent* Movement = GetFreelancerMovement())
	{
		Movement->SetVerticalInput((bAscendHeld ? 1.f : 0.f) - (bDescendHeld ? 1.f : 0.f));
	}
}

void AFreelancerCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	UpdateFlightCamera(DeltaSeconds);
	UpdateFlightAnimation();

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

	UAnimSequenceBase* Sequence = State == EFlightState::Forward ? ForwardAnim.Get() : HoverAnim.Get();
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

void AFreelancerCharacter::UpdateFlightCamera(float DeltaSeconds)
{
	const UFreelancerMovementComponent* Movement = GetFreelancerMovement();
	if (!Movement || !CameraBoom || !FollowCamera)
	{
		return;
	}

	const bool bFlying = Movement->IsInFlight();
	const float SpeedFraction = (bFlying && Movement->ForwardMaxSpeed > 0.f)
		? FMath::Clamp(GetVelocity().Size() / Movement->ForwardMaxSpeed, 0.f, 1.f)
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
	case EFlightState::Hover:   StateName = TEXT("HOVER"); break;
	case EFlightState::Forward: StateName = TEXT("FORWARD"); break;
	default:                    StateName = Movement->IsFalling() ? TEXT("Falling") : TEXT("Ground"); break;
	}

	const float SpeedKmh = GetVelocity().Size() * 0.036f; // cm/s -> km/h
	const float Heat = FlightHeat ? FlightHeat->GetHeat() : 0.f;
	const bool bOverheated = FlightHeat && FlightHeat->IsOverheated();

	const FString Line = FString::Printf(TEXT("Flight: %s  |  boost %.2f  |  %.0f km/h (%.0f cm/s)  |  alt %.0f cm  |  heat %.0f%s"),
		StateName, Movement->GetBoostAlpha(), SpeedKmh, GetVelocity().Size(), GetActorLocation().Z, Heat,
		bOverheated ? TEXT("  OVERHEATED") : TEXT(""));

	GEngine->AddOnScreenDebugMessage(static_cast<uint64>(GetUniqueID()), 0.f,
		bOverheated ? FColor::Red : FColor::Cyan, Line);
}
