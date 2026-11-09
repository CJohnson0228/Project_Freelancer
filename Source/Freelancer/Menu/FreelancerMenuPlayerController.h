// Freelancer — main menu player controller.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "FreelancerMenuPlayerController.generated.h"

class UFreelancerMainMenuWidget;

/**
 * Runs the main menu: shows the menu widget, switches input to UI (mouse cursor, gamepad focus), and
 * looks through the level's menu camera (a CameraActor tagged "MenuCamera").
 *
 * The menu buttons call back into this controller, so the "what happens" code is all in one place.
 */
UCLASS()
class FREELANCER_API AFreelancerMenuPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	/** Level that New Game opens. The prologue will go here; for now it is the flight test level. */
	UPROPERTY(EditAnywhere, Category="Menu")
	TSoftObjectPtr<UWorld> NewGameLevel = TSoftObjectPtr<UWorld>(FSoftObjectPath(TEXT("/Game/ThirdPerson/Lvl_ThirdPerson.Lvl_ThirdPerson")));

	/** Tag of the CameraActor the menu looks through. */
	UPROPERTY(EditAnywhere, Category="Menu")
	FName MenuCameraTag = FName("MenuCamera");

	void StartNewGame();
	void ContinueGame();
	void OpenSettings();
	void QuitGame();

	/** True when there is a save to continue from. No save system yet, so always false. */
	bool HasSaveGame() const { return false; }

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY()
	TObjectPtr<UFreelancerMainMenuWidget> MenuWidget;
};
