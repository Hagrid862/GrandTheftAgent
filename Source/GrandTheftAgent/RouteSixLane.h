#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RouteSixLane.generated.h"

class USplineComponent;

UCLASS()
class ARouteSixLane : public AActor
{
    GENERATED_BODY()
  public:
    ARouteSixLane();
    UPROPERTY(VisibleAnywhere) TObjectPtr<USplineComponent> Path;
    UPROPERTY(EditInstanceOnly) TObjectPtr<ARouteSixLane> PlacardExit;
    UPROPERTY(EditInstanceOnly) TObjectPtr<ARouteSixLane> ShelterExit;

    FVector Position(float Distance) const;
    FQuat Heading(float Distance) const;
    bool HasConnectedStops() const;
};
