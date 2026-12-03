#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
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
    float Age = 0;
    TSet<FKey> Held;
};
