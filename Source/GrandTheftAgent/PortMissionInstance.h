#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PortMissionInstance.generated.h"

UCLASS(Blueprintable)
class APortMissionInstance : public AActor
{
    GENERATED_BODY()
  public:
    APortMissionInstance();
    UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="Mission")
    FName InstanceId;
    FName GetInstanceId() const { return InstanceId; }
    bool IsActivated() const { return bCompleted; }
    void Refresh(bool bWasCompleted);
  protected:
    void BeginPlay() override;
  private:
    bool bCompleted = false;
};
