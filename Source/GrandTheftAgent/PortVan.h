#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "PortVan.generated.h"

class UBoxComponent;
class UStaticMesh;
class UMaterialInterface;

enum class EDelivery
{
    Pickup,
    Driving,
    Delivered,
    Missed
};

UCLASS()
class APortVan : public APawn
{
    GENERATED_BODY()

  public:
    APortVan();
    void Tick(float DeltaSeconds) override;
    EDelivery Delivery = EDelivery::Pickup;
    static constexpr float SailingTime = 26.f;
    float SecondsLeft = SailingTime;
    float BestMargin = -1.f;
    float Speed = 0.f;
    bool InBay() const;
    bool Stopped() const
    {
        return FMath::Abs(Speed) < 70.f;
    }
    FVector Destination() const;

  protected:
    void BeginPlay() override;
    void SetupPlayerInputComponent(UInputComponent *Input) override;

  private:
    UPROPERTY() TObjectPtr<UBoxComponent> Hull;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Reel;
    FTransform Start;
    void Drive(float Delta, float Throttle, float Steering, bool Brake);
    void Interact();
    void Restart();
    void QuitGame();
    UStaticMeshComponent *AddPart(const FString &Name, UStaticMesh *Mesh, UMaterialInterface *Material,
                                  FVector Location, FVector Scale, FRotator Rotation = FRotator::ZeroRotator);
};
