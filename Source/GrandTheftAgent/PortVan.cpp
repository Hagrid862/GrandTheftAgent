#include "PortVan.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundWave.h"
#include "Components/InputComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

APortVan::APortVan()
{
    PrimaryActorTick.bCanEverTick = true;
    auto *Hull = CreateDefaultSubobject<UBoxComponent>(TEXT("Van collision"));
    Hull->SetBoxExtent(FVector(171, 87, 67));
    Hull->SetCollisionProfileName(TEXT("Pawn"));
    SetRootComponent(Hull);
    Motor = CreateDefaultSubobject<UAudioComponent>(TEXT("Van engine"));
    Motor->SetupAttachment(Hull);
    Motor->bAutoActivate = false;
    Motor->SetVolumeMultiplier(.32f);

    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder"));
    // The map recipe creates these assets before cook. Editor build can precede their creation.
    auto Paint = [](const TCHAR *Name) {
        const FString Path = FString::Printf(TEXT("/Game/Port/MI_%s.MI_%s"), Name, Name);
        return LoadObject<UMaterialInterface>(nullptr, *Path, nullptr, LOAD_NoWarn);
    };
    UMaterialInterface *Ivory = Paint(TEXT("ivory"));
    UMaterialInterface *Dark = Paint(TEXT("navy"));
    UMaterialInterface *Amber = Paint(TEXT("yellow"));
    UMaterialInterface *Glass = Paint(TEXT("glass"));
    UMaterialInterface *Red = Paint(TEXT("red"));
    UMaterialInterface *Rubber = Paint(TEXT("rubber"));
    AddPart(TEXT("Chassis"), Cube.Object, Dark, {0, 0, -36}, {3.55, 1.76, .36});
    AddPart(TEXT("Cargo box"), Cube.Object, Ivory, {-52, 0, 33}, {2.31, 1.76, 1.60});
    AddPart(TEXT("Cab"), Cube.Object, Amber, {113, 0, -2}, {1.09, 1.72, .92});
    AddPart(TEXT("Windscreen"), Cube.Object, Glass, {124, 0, 63}, {.69, 1.65, .43}, {-28, 0, 0});
    AddPart(TEXT("Cab roof"), Cube.Object, Amber, {84, 0, 93}, {.77, 1.77, .13});
    for (int32 Side : {-1, 1})
    {
        AddPart(FString::Printf(TEXT("Side stripe %d"), Side), Cube.Object, Red, {-53., Side * 89., 22.},
                {2.28, .032, .24});
        AddPart(FString::Printf(TEXT("Mirror %d"), Side), Cube.Object, Dark, {116., Side * 99., 52.}, {.22, .20, .16});
        AddPart(FString::Printf(TEXT("Headlight %d"), Side), Cube.Object, Ivory, {170., Side * 62., -4.},
                {.08, .36, .19});
        for (int32 Axle : {-1, 1})
        {
            AddPart(FString::Printf(TEXT("Tyre %d %d"), Side, Axle), Cylinder.Object, Rubber,
                    {Axle * 112., Side * 84., -49.}, {.65, .65, .25}, {0, 0, 90});
        }
    }
    AddPart(TEXT("Roof band"), Cube.Object, Red, {-52, -56, 114}, {2.16, .19, .035});
    AddPart(TEXT("Front grille"), Cube.Object, Dark, {170, 0, -12}, {.06, .72, .16});
    Boom = CreateDefaultSubobject<USpringArmComponent>(TEXT("Chase camera arm"));
    Boom->SetupAttachment(Hull);
    Boom->SetUsingAbsoluteRotation(true);
    Boom->SetRelativeRotation(FRotator(-23, 0, 0));
    Boom->TargetArmLength = 940;
    Boom->TargetOffset = FVector(0, 0, 145);
    Boom->ProbeSize = 11;
    auto *Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Port camera"));
    Camera->SetupAttachment(Boom, USpringArmComponent::SocketName);
    Camera->FieldOfView = 63;
}

UStaticMeshComponent *APortVan::AddPart(const FString &Name, UStaticMesh *Mesh, UMaterialInterface *Material,
                                        FVector Location, FVector Scale, FRotator Rotation)
{
    auto *Part = CreateDefaultSubobject<UStaticMeshComponent>(FName(*Name));
    Part->SetupAttachment(GetRootComponent());
    Part->SetStaticMesh(Mesh);
    if (Material)
        Part->SetMaterial(0, Material);
    Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Part->SetRelativeLocation(Location);
    Part->SetRelativeScale3D(Scale);
    Part->SetRelativeRotation(Rotation);
    return Part;
}

void APortVan::Park()
{
    Speed = 0;
    Boom->SetWorldRotation(FRotator(-23, GetActorRotation().Yaw, 0));
}

void APortVan::BeginPlay()
{
    Super::BeginPlay();
    Handling.ClampToSupportedRanges();
}

void APortVan::PossessedBy(AController *NewController)
{
    Super::PossessedBy(NewController);
    if (!Motor->GetSound())
        Motor->SetSound(LoadObject<USoundWave>(nullptr, TEXT("/Game/Port/S_VanMotor.S_VanMotor")));
    Motor->SetPitchMultiplier(.9f);
    Motor->Play();
}

void APortVan::UnPossessed()
{
    Motor->Stop();
    Super::UnPossessed();
}

void APortVan::Tick(float Delta)
{
    Super::Tick(Delta);
    auto *PC = Cast<APlayerController>(GetController());
    if (!PC)
        return;
    Boom->SetWorldRotation(
        FMath::RInterpTo(Boom->GetComponentRotation(), FRotator(-23, GetActorRotation().Yaw, 0), Delta, 4.f));
    const auto Down = [PC](FKey First, FKey Second) { return PC->IsInputKeyDown(First) || PC->IsInputKeyDown(Second); };
    const float Throttle = int(Down(EKeys::W, EKeys::Up)) - int(Down(EKeys::S, EKeys::Down));
    const float Steering = int(Down(EKeys::D, EKeys::Right)) - int(Down(EKeys::A, EKeys::Left));
    const bool Brake = PC->IsInputKeyDown(EKeys::SpaceBar);
    // Keep sweeps and turning stable when the renderer drops a frame.
    for (float Time = FMath::Min(Delta, .25f); Time > KINDA_SMALL_NUMBER; Time -= 1.f / 60.f)
        Drive(FMath::Min(Time, 1.f / 60.f), Throttle, Steering, Brake);
    Motor->SetPitchMultiplier(.9f + FMath::Abs(Speed) / 1050.f);
}

void APortVan::Drive(float Delta, float Throttle, float Steering, bool Brake)
{
    const float Target = Brake ? 0.f
                               : Throttle * (Throttle < 0.f ? Handling.MaxReverseSpeedCmPerSecond
                                                            : Handling.MaxForwardSpeedCmPerSecond);
    const bool Reversing = Speed * Throttle < 0;
    const float Acceleration = Brake || Reversing ? Handling.BrakingAndReverseDecelerationCmPerSecondSquared
                               : Throttle == 0.f ? Handling.CoastingDecelerationCmPerSecondSquared
                                                 : Handling.ForwardAccelerationCmPerSecondSquared;
    Speed = FMath::FInterpConstantTo(Speed, Target, Delta, Acceleration);
    const float Grip = FMath::Clamp(FMath::Abs(Speed) / Handling.FullGripSpeedCmPerSecond, .0f, 1.f);
    AddActorWorldRotation(
        FRotator(0, Handling.SteeringRateDegreesPerSecond * Grip * Steering * FMath::Sign(Speed) * Delta, 0));
    FHitResult Hit;
    AddActorWorldOffset(GetActorForwardVector() * Speed * Delta, true, &Hit);
    if (Hit.IsValidBlockingHit())
        Speed = 0.f;
}
