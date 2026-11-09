// Freelancer — main menu player controller.

#include "Menu/FreelancerMenuPlayerController.h"
#include "Menu/FreelancerMainMenuWidget.h"
#include "Camera/CameraActor.h"
#include "Components/Button.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"

void AFreelancerMenuPlayerController::BeginPlay()
{
	Super::BeginPlay();

	if (!IsLocalController())
	{
		return;
	}

	// Look through the menu camera placed in the level.
	TArray<AActor*> Cameras;
	UGameplayStatics::GetAllActorsWithTag(this, MenuCameraTag, Cameras);
	if (Cameras.Num() > 0)
	{
		SetViewTarget(Cameras[0]);
	}

	// Build and show the menu.
	MenuWidget = CreateWidget<UFreelancerMainMenuWidget>(this, UFreelancerMainMenuWidget::StaticClass());
	if (MenuWidget)
	{
		MenuWidget->SetContinueEnabled(HasSaveGame());
		MenuWidget->AddToViewport();

		// UI-only input: the mouse works on the buttons, and the gamepad/keyboard navigates them
		// starting from the first button.
		FInputModeUIOnly InputMode;
		InputMode.SetWidgetToFocus(MenuWidget->GetFirstButton() ? MenuWidget->GetFirstButton()->TakeWidget() : MenuWidget->TakeWidget());
		InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		SetInputMode(InputMode);
		bShowMouseCursor = true;
	}
}

void AFreelancerMenuPlayerController::StartNewGame()
{
	if (NewGameLevel.IsNull())
	{
		return;
	}
	// Leaving the menu: give input back to the game before the level changes.
	SetInputMode(FInputModeGameOnly());
	bShowMouseCursor = false;
	UGameplayStatics::OpenLevelBySoftObjectPtr(this, NewGameLevel);
}

void AFreelancerMenuPlayerController::ContinueGame()
{
	// Save/load does not exist yet; the button stays disabled until it does.
}

void AFreelancerMenuPlayerController::OpenSettings()
{
	if (MenuWidget)
	{
		MenuWidget->ShowStatus(FText::FromString(TEXT("Settings are not built yet.")));
	}
}

void AFreelancerMenuPlayerController::QuitGame()
{
	UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false);
}
