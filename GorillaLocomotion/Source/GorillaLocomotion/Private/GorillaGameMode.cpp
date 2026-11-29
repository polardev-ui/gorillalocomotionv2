#include "GorillaGameMode.h"
#include "GorillaPlayer.h"

AGorillaGameMode::AGorillaGameMode()
{
	DefaultPawnClass = AGorillaPlayer::StaticClass();
}
