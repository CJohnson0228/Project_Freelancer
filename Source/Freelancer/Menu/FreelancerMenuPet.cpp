// Freelancer — placeholder for the pocket pet dancing in the menu scene.

#include "Menu/FreelancerMenuPet.h"
#include "Components/StaticMeshComponent.h"

AFreelancerMenuPet::AFreelancerMenuPet()
{
	PrimaryActorTick.bCanEverTick = true;

	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	Body->SetupAttachment(Root);
	Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AFreelancerMenuPet::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Time += DeltaSeconds;

	// Beat phase: 0..1 once per beat.
	const float Beats = Time * BeatsPerMinute / 60.f;
	const float Phase = FMath::Frac(Beats);

	// Hop: a quick arc on every beat (abs of a sine looks like bouncing).
	const float Hop = HopHeight * FMath::Abs(FMath::Sin(Phase * PI));

	// Sway left on one beat, right on the next.
	const float Sway = SwayDegrees * FMath::Sin(Beats * PI);

	// Slow spin.
	const float Spin = BeatsPerSpin > 0.f ? 360.f * Beats / BeatsPerSpin : 0.f;

	// Animate the body relative to the actor, so the actor can be placed anywhere.
	Body->SetRelativeLocationAndRotation(FVector(0.f, 0.f, Hop), FRotator(0.f, Spin, Sway));
}
