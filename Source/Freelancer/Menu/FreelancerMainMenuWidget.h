// Freelancer — main menu widget, built in C++ (no Widget Blueprint).

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "FreelancerMainMenuWidget.generated.h"

class UButton;
class UTextBlock;
class UVerticalBox;
class AFreelancerMenuPlayerController;

/**
 * The main menu: title, then New Game / Continue / Settings / Quit, down the left side of the screen
 * (the scene sits on the right), plus a status line for messages.
 *
 * The widget tree is built in code in NativeOnInitialized, which keeps the whole menu readable in one
 * file. A designer version can later be a Widget Blueprint that reparents to this class.
 * Clicks forward to AFreelancerMenuPlayerController, which owns what each button does.
 * Gamepad/keyboard: Up/Down move between buttons, A/Enter presses.
 */
UCLASS()
class FREELANCER_API UFreelancerMainMenuWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Grey out Continue when there is no save. */
	void SetContinueEnabled(bool bEnabled);

	/** Show a short message under the buttons. */
	void ShowStatus(const FText& Message);

	/** The button that gets focus first (for gamepad navigation). */
	UButton* GetFirstButton() const { return NewGameButton; }

protected:
	virtual void NativeOnInitialized() override;

private:
	/** Make a menu button with a text label and add it to the button column. */
	UButton* AddMenuButton(UVerticalBox* Column, const FText& Label);

	AFreelancerMenuPlayerController* GetMenuController() const;

	UFUNCTION()
	void HandleNewGame();

	UFUNCTION()
	void HandleContinue();

	UFUNCTION()
	void HandleSettings();

	UFUNCTION()
	void HandleQuit();

	UPROPERTY()
	TObjectPtr<UButton> NewGameButton;

	UPROPERTY()
	TObjectPtr<UButton> ContinueButton;

	UPROPERTY()
	TObjectPtr<UButton> SettingsButton;

	UPROPERTY()
	TObjectPtr<UButton> QuitButton;

	UPROPERTY()
	TObjectPtr<UTextBlock> StatusText;
};
