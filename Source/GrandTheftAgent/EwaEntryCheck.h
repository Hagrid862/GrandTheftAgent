#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EwaEntryCheck.generated.h"

UCLASS(NotBlueprintable, Transient)
class AEwaEntryCheck : public AActor
{
    GENERATED_BODY()
  public:
    AEwaEntryCheck();
    void Tick(float DeltaSeconds) override;

  private:
    float Age = 0;
    bool bSent = false;
};
