#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "PortVan.generated.h"
class USpringArmComponent;
class UAudioComponent;
class UStaticMesh;
class UMaterialInterface;
UCLASS()
class APortVan : public APawn
{
    GENERATED_BODY()
  public:
    APortVan();
    void Tick(float DeltaSeconds) override;
    float Speed = 0.f;
    bool Stopped() const
    {
        return FMath::Abs(Speed) < 55;
    }
    void Park();
    void PossessedBy(AController *NewController) override;
    void UnPossessed() override;

  private:
    UPROPERTY() TObjectPtr<USpringArmComponent> Boom;
    UPROPERTY() TObjectPtr<UAudioComponent> Motor;
    void Drive(float Delta, float Throttle, float Steering, bool Brake);
    UStaticMeshComponent *AddPart(const FString &Name, UStaticMesh *Mesh, UMaterialInterface *Material,
                                  FVector Location, FVector Scale, FRotator Rotation = FRotator::ZeroRotator);
};
