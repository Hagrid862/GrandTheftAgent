#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "PortVan.generated.h"
class USpringArmComponent;
class UAudioComponent;
class UStaticMesh;
class UMaterialInterface;

USTRUCT(BlueprintType)
struct FPortVanHandlingParameters
{
    GENERATED_BODY()

    UPROPERTY(EditDefaultsOnly, Category = "Van|Handling",
              meta = (ClampMin = "500", ClampMax = "1800", UIMin = "500", UIMax = "1800",
                      DisplayName = "Maximum forward speed (cm/s)"))
    float MaxForwardSpeedCmPerSecond = 1250.f;

    UPROPERTY(EditDefaultsOnly, Category = "Van|Handling",
              meta = (ClampMin = "150", ClampMax = "700", UIMin = "150", UIMax = "700",
                      DisplayName = "Maximum reverse speed (cm/s)"))
    float MaxReverseSpeedCmPerSecond = 450.f;

    UPROPERTY(EditDefaultsOnly, Category = "Van|Handling",
              meta = (ClampMin = "200", ClampMax = "1600", UIMin = "200", UIMax = "1600",
                      DisplayName = "Forward acceleration (cm/s^2)"))
    float ForwardAccelerationCmPerSecondSquared = 800.f;

    UPROPERTY(EditDefaultsOnly, Category = "Van|Handling",
              meta = (ClampMin = "500", ClampMax = "3000", UIMin = "500", UIMax = "3000",
                      DisplayName = "Braking and reverse deceleration (cm/s^2)"))
    float BrakingAndReverseDecelerationCmPerSecondSquared = 2200.f;

    UPROPERTY(EditDefaultsOnly, Category = "Van|Handling",
              meta = (ClampMin = "100", ClampMax = "1200", UIMin = "100", UIMax = "1200",
                      DisplayName = "Coasting deceleration (cm/s^2)"))
    float CoastingDecelerationCmPerSecondSquared = 640.f;

    UPROPERTY(EditDefaultsOnly, Category = "Van|Handling",
              meta = (ClampMin = "30", ClampMax = "180", UIMin = "30", UIMax = "180",
                      DisplayName = "Steering rate (degrees/s)"))
    float SteeringRateDegreesPerSecond = 106.f;

    UPROPERTY(EditDefaultsOnly, Category = "Van|Handling",
              meta = (ClampMin = "100", ClampMax = "600", UIMin = "100", UIMax = "600",
                      DisplayName = "Full steering grip speed (cm/s)"))
    float FullGripSpeedCmPerSecond = 300.f;

    UPROPERTY(EditDefaultsOnly, Category = "Van|Handling",
              meta = (ClampMin = "20", ClampMax = "100", UIMin = "20", UIMax = "100",
                      DisplayName = "Stopped threshold (cm/s)"))
    float StoppedThresholdCmPerSecond = 55.f;

    void ClampToSupportedRanges()
    {
        MaxForwardSpeedCmPerSecond = FMath::Clamp(MaxForwardSpeedCmPerSecond, 500.f, 1800.f);
        MaxReverseSpeedCmPerSecond = FMath::Clamp(MaxReverseSpeedCmPerSecond, 150.f, 700.f);
        ForwardAccelerationCmPerSecondSquared = FMath::Clamp(ForwardAccelerationCmPerSecondSquared, 200.f, 1600.f);
        BrakingAndReverseDecelerationCmPerSecondSquared =
            FMath::Clamp(BrakingAndReverseDecelerationCmPerSecondSquared, 500.f, 3000.f);
        CoastingDecelerationCmPerSecondSquared = FMath::Clamp(CoastingDecelerationCmPerSecondSquared, 100.f, 1200.f);
        SteeringRateDegreesPerSecond = FMath::Clamp(SteeringRateDegreesPerSecond, 30.f, 180.f);
        FullGripSpeedCmPerSecond = FMath::Clamp(FullGripSpeedCmPerSecond, 100.f, 600.f);
        StoppedThresholdCmPerSecond = FMath::Clamp(StoppedThresholdCmPerSecond, 20.f, 100.f);
    }
};

// DefaultGame.ini may override a value with:
// [/Script/GrandTheftAgent.PortVan]
// Handling=(MaxForwardSpeedCmPerSecond=1350.0)
UCLASS(Config = Game)
class APortVan : public APawn
{
    GENERATED_BODY()
  public:
    APortVan();
    void BeginPlay() override;
    void Tick(float DeltaSeconds) override;
    float Speed = 0.f;
    bool Stopped() const
    {
        return FMath::Abs(Speed) < Handling.StoppedThresholdCmPerSecond;
    }
    void Park();
    void PossessedBy(AController *NewController) override;
    void UnPossessed() override;

  private:
    UPROPERTY(Config, EditDefaultsOnly, Category = "Van|Handling")
    FPortVanHandlingParameters Handling;
    UPROPERTY() TObjectPtr<USpringArmComponent> Boom;
    UPROPERTY() TObjectPtr<UAudioComponent> Motor;
    void Drive(float Delta, float Throttle, float Steering, bool Brake);
    UStaticMeshComponent *AddPart(const FString &Name, UStaticMesh *Mesh, UMaterialInterface *Material,
                                  FVector Location, FVector Scale, FRotator Rotation = FRotator::ZeroRotator);
};
