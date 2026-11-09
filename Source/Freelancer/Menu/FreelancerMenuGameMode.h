// Freelancer — main menu game mode.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "FreelancerMenuGameMode.generated.h"

/**
 * Game mode for the main menu level (Lvl_MainMenu).
 *
 * No pawn is spawned: the player only looks at the scene through a fixed camera and uses the menu.
 * Everything the menu does lives in AFreelancerMenuPlayerController and UFreelancerMainMenuWidget.
 * The level picks this mode in its World Settings (GameMode Override).
 */
UCLASS()
class FREELANCER_API AFreelancerMenuGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AFreelancerMenuGameMode();
};
