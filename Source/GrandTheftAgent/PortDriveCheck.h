#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "InputCoreTypes.h"
#include "PortDriveCheck.generated.h"

class APortVan;
class APlayerController;

// Spawned by -PortDriveTest in a Development build. It operates the player's keyboard bindings.
UCLASS(NotBlueprintable, Transient)
class APortDriveCheck : public AActor
{
    GENERATED_BODY()
  public:
    APortDriveCheck();
    void Tick(float DeltaSeconds) override;

  private:
    enum class EStep
    {
        Ready,
        Pickup,
        Route,
        Delivery,
        Restart,
        Collision,
        Missed,
        FreeRoam,
        Finish
    };
    EStep Step = EStep::Ready;
    int32 Run = 0;
    int32 Point = 0;
    int32 Frames = 0;
    float Age = 0;
    float TotalTime = 0;
    float Record = -1;
    FVector Origin;
    bool bTriedMovingHandoff = false;
    bool bCheckedWall = false;
    bool bReversed = false;
    TSet<FKey> Held;
    void Key(APlayerController *PC, FKey Key, bool Down);
    void Release(APlayerController *PC);
    void Enter(EStep Next);
    void Fail(const TCHAR *Reason);
    void Photo(const TCHAR *Name);
};
