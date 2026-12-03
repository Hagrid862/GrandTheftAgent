#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RehearsalProgress.h"
#include "RehearsalCheck.generated.h"

UCLASS(Transient)
class ARehearsalCheck : public AActor
{
    GENERATED_BODY()
  public:
    ARehearsalCheck();
    void Tick(float DeltaSeconds) override;
  private:
    int32 Waypoint = 0;
    int32 ShelterLineIndex = 0;
    float Age = 0;
    TSet<FKey> Held;
    ERehearsalStep CheckpointStep = ERehearsalStep::Flat;
    bool bPauseAtCheckpoint = false;
    bool bContinueFromCheckpoint = false;
    bool bConfigurationValid = true;
    bool bRecoveryVerified = false;
    bool bShelterVariantVerified = false;
    bool bBusYieldTest = false;
    bool bBusYieldStarted = false, bBusYieldSawMotion = false, bBusYieldCleared = false, bBusYieldResumed = false;
    float BusYieldStillSeconds = 0;
    FVector BusYieldLastLocation, BusYieldClearLocation;
};
