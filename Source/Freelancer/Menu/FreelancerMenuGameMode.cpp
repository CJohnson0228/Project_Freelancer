// Freelancer — main menu game mode.

#include "Menu/FreelancerMenuGameMode.h"
#include "Menu/FreelancerMenuPlayerController.h"

AFreelancerMenuGameMode::AFreelancerMenuGameMode()
{
	// No body to control on the menu, and no HUD: the controller shows the menu widget itself.
	DefaultPawnClass = nullptr;
	PlayerControllerClass = AFreelancerMenuPlayerController::StaticClass();
}
