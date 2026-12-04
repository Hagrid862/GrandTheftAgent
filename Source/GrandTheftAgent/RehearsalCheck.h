#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RehearsalProgress.h"
#include "RehearsalCheck.generated.h"

class ARehearsalGame;
enum class EBusTrial { Start, WaitForEwa, TakeBranch, WaitForBarrier, Park };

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
    bool bMovedPlayerAside = false;
    TOptional<bool> CheckBusTrip(ARehearsalGame *Game, float DeltaSeconds);
    bool CheckParkedCollision(ARehearsalGame *Game) const;
    EBusTrial BusTrial = EBusTrial::Start;
    bool bSawSharedLeg = false, bSawJunction = false;
    float StillSeconds = 0;
    FVector LastBusPosition, BarrierWaitPosition;
    UPROPERTY() TObjectPtr<AActor> Barrier;
};
