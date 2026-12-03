#include "PortVan.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Components/InputComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
constexpr float BayRadius = 670.f;
const FVector Dispatch(-300, 10, 90);
const FVector Ramp(11740, 0, 90);
} // namespace

APortVan::APortVan()
{
    PrimaryActorTick.bCanEverTick = true;
    Hull = CreateDefaultSubobject<UBoxComponent>(TEXT("Van collision"));
    Hull->SetBoxExtent(FVector(171, 87, 67));
    Hull->SetCollisionProfileName(TEXT("Pawn"));
    SetRootComponent(Hull);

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
    Reel = AddPart(TEXT("Film canister"), Cylinder.Object, Dark, {-55, 0, 121}, {.78, .78, .13});
    Reel->SetVisibility(false);

    auto *Arm = CreateDefaultSubobject<USpringArmComponent>(TEXT("Port camera arm"));
    Arm->SetupAttachment(Hull);
    Arm->SetUsingAbsoluteRotation(true);
    Arm->SetRelativeRotation(FRotator(-55, 0, 0));
    Arm->TargetArmLength = 5450;
    Arm->TargetOffset = FVector(950, 0, 70);
    Arm->bDoCollisionTest = false;
    auto *Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Port camera"));
    Camera->SetupAttachment(Arm, USpringArmComponent::SocketName);
    Camera->FieldOfView = 63;
}

UStaticMeshComponent *APortVan::AddPart(const FString &Name, UStaticMesh *Mesh, UMaterialInterface *Material,
                                        FVector Location, FVector Scale, FRotator Rotation)
{
    auto *Part = CreateDefaultSubobject<UStaticMeshComponent>(FName(*Name));
    Part->SetupAttachment(Hull);
    Part->SetStaticMesh(Mesh);
    if (Material)
        Part->SetMaterial(0, Material);
    Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Part->SetRelativeLocation(Location);
    Part->SetRelativeScale3D(Scale);
    Part->SetRelativeRotation(Rotation);
    return Part;
}

void APortVan::BeginPlay()
{
    Super::BeginPlay();
    Start = GetActorTransform();
    Restart();
}

void APortVan::SetupPlayerInputComponent(UInputComponent *Input)
{
    Super::SetupPlayerInputComponent(Input);
    Input->BindKey(EKeys::E, IE_Pressed, this, &APortVan::Interact);
    Input->BindKey(EKeys::R, IE_Pressed, this, &APortVan::Restart);
    Input->BindKey(EKeys::Escape, IE_Pressed, this, &APortVan::QuitGame);
}

FVector APortVan::Destination() const
{
    return Delivery == EDelivery::Pickup ? Dispatch : Ramp;
}

bool APortVan::InBay() const
{
    return FVector::DistSquared2D(GetActorLocation(), Destination()) < FMath::Square(BayRadius);
}

void APortVan::Interact()
{
    if (!InBay() || !Stopped())
        return;
    if (Delivery == EDelivery::Pickup)
    {
        Delivery = EDelivery::Driving;
        Reel->SetVisibility(true);
        UE_LOG(LogTemp, Display, TEXT("PORT pickup"));
    }
    else if (Delivery == EDelivery::Driving)
    {
        Delivery = EDelivery::Delivered;
        Speed = 0.f;
        BestMargin = FMath::Max(BestMargin, SecondsLeft);
        Reel->SetVisibility(false);
        UE_LOG(LogTemp, Display, TEXT("PORT delivered margin=%.2f"), SecondsLeft);
    }
}

void APortVan::Restart()
{
    SetActorTransform(Start, false, nullptr, ETeleportType::TeleportPhysics);
    Delivery = EDelivery::Pickup;
    Speed = 0.f;
    SecondsLeft = SailingTime;
    Reel->SetVisibility(false);
}

void APortVan::QuitGame()
{
    UKismetSystemLibrary::QuitGame(this, Cast<APlayerController>(GetController()), EQuitPreference::Quit, false);
}

void APortVan::Tick(float Delta)
{
    Super::Tick(Delta);
    if (Delivery == EDelivery::Delivered || Delivery == EDelivery::Missed)
        return;
    if (Delivery == EDelivery::Driving)
    {
        SecondsLeft = FMath::Max(0.f, SecondsLeft - Delta);
        if (SecondsLeft == 0.f)
        {
            Delivery = EDelivery::Missed;
            Speed = 0.f;
            UE_LOG(LogTemp, Display, TEXT("PORT missed sailing"));
            return;
        }
    }
    auto *PC = Cast<APlayerController>(GetController());
    if (!PC)
        return;
    const auto Down = [PC](FKey First, FKey Second) { return PC->IsInputKeyDown(First) || PC->IsInputKeyDown(Second); };
    const float Throttle = int(Down(EKeys::W, EKeys::Up)) - int(Down(EKeys::S, EKeys::Down));
    const float Steering = int(Down(EKeys::D, EKeys::Right)) - int(Down(EKeys::A, EKeys::Left));
    const bool Brake = PC->IsInputKeyDown(EKeys::SpaceBar);
    // Keep sweeps and turning stable when the renderer drops a frame.
    for (float Time = FMath::Min(Delta, .25f); Time > KINDA_SMALL_NUMBER; Time -= 1.f / 60.f)
        Drive(FMath::Min(Time, 1.f / 60.f), Throttle, Steering, Brake);
}

void APortVan::Drive(float Delta, float Throttle, float Steering, bool Brake)
{
    const float Target = Brake ? 0.f : Throttle * (Throttle < 0.f ? 450.f : 1250.f);
    const bool Reversing = Speed * Throttle < 0;
    const float Acceleration = Brake || Reversing ? 2200.f : (Throttle == 0.f ? 640.f : 800.f);
    Speed = FMath::FInterpConstantTo(Speed, Target, Delta, Acceleration);
    const float Grip = FMath::Clamp(FMath::Abs(Speed) / 300.f, .0f, 1.f);
    AddActorWorldRotation(FRotator(0, 106.f * Grip * Steering * FMath::Sign(Speed) * Delta, 0));
    FHitResult Hit;
    AddActorWorldOffset(GetActorForwardVector() * Speed * Delta, true, &Hit);
    if (Hit.IsValidBlockingHit())
        Speed = 0.f;
}
