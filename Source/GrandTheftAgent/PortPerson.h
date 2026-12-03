#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "PortPerson.generated.h"

class USpringArmComponent;
class USoundWave;
class UStaticMeshComponent;

enum class EPortRole
{
    Iga,
    Korda,
    Ala,
    Radio,
    Ewa,
    Child
};
UCLASS()
class APortPerson : public APawn
{
    GENERATED_BODY()
  public:
    APortPerson();
    virtual void Tick(float DeltaSeconds) override;
    bool bMovementLocked = false;
    void Dress(EPortRole Role);
    void Face(const FVector &Point);
    void ResetView(float Yaw = 0);
    float ViewYaw() const;
    void ShowLedger(bool Show);

  private:
    UPROPERTY() TObjectPtr<USpringArmComponent> Arm;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Coat;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Cap;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Hair;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> LeftLeg;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> RightLeg;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> LeftArm;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> RightArm;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Ledger;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Ponytail;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Glasses;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Headphones;
    UPROPERTY() TObjectPtr<USoundWave> Footstep;
    float Stride = 0;
};
