#include "PortPerson.h"
#include "PortGame.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWave.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
UMaterialInterface *Cloth(const TCHAR *Name)
{
    return LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/Port/MI_%s.MI_%s"), Name, Name),
                                          nullptr, LOAD_NoWarn);
}
} // namespace
APortPerson::APortPerson()
{
    PrimaryActorTick.bCanEverTick = true;
    auto *Capsule = CreateDefaultSubobject<UCapsuleComponent>(TEXT("Body collision"));
    Capsule->InitCapsuleSize(28, 85);
    Capsule->SetCollisionProfileName(TEXT("Pawn"));
    SetRootComponent(Capsule);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Ball(TEXT("/Engine/BasicShapes/Sphere"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Box(TEXT("/Engine/BasicShapes/Cube"));
    auto Part = [&](const TCHAR *Name, FVector XYZ, FVector Size, const TCHAR *Color, bool Rounded = true) {
        auto *Mesh = CreateDefaultSubobject<UStaticMeshComponent>(Name);
        Mesh->SetupAttachment(Capsule);
        Mesh->SetStaticMesh(Rounded ? Ball.Object : Box.Object);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetRelativeLocation(XYZ);
        Mesh->SetRelativeScale3D(Size / 100.);
        if (auto *Mat = Cloth(Color))
            Mesh->SetMaterial(0, Mat);
        return Mesh;
    };
    Coat = Part(TEXT("Jacket"), {0, 0, 14}, {35, 54, 62}, TEXT("green"));
    Part(TEXT("Trousers"), {0, 0, -13}, {29, 40, 25}, TEXT("navy"));
    LeftLeg = Part(TEXT("Left trouser leg"), {0, -12, -46}, {21, 20, 63}, TEXT("navy"));
    RightLeg = Part(TEXT("Right trouser leg"), {0, 12, -46}, {21, 20, 63}, TEXT("navy"));
    Part(TEXT("Left shoe"), {5, -12, -76}, {32, 20, 15}, TEXT("rubber"));
    Part(TEXT("Right shoe"), {5, 12, -76}, {32, 20, 15}, TEXT("rubber"));
    LeftArm = Part(TEXT("Left sleeve"), {0, -27, 12}, {16, 17, 48}, TEXT("green"));
    RightArm = Part(TEXT("Right sleeve"), {0, 27, 12}, {16, 17, 48}, TEXT("green"));
    Part(TEXT("Left hand"), {2, -29, -12}, {12, 12, 17}, TEXT("skin"));
    Part(TEXT("Right hand"), {2, 29, -12}, {12, 12, 17}, TEXT("skin"));
    Part(TEXT("Neck"), {1, 0, 46}, {16, 18, 19}, TEXT("skin"));
    Part(TEXT("Face"), {1, 0, 64}, {26, 28, 33}, TEXT("skin"));
    Part(TEXT("Nose"), {14, 0, 63}, {7, 8, 9}, TEXT("skin"));
    Part(TEXT("Left eye"), {13, -6, 68}, {3, 3, 3}, TEXT("rubber"));
    Part(TEXT("Right eye"), {13, 6, 68}, {3, 3, 3}, TEXT("rubber"));
    Hair = Part(TEXT("Hair"), {-4, 0, 74}, {27, 31, 20}, TEXT("rubber"));
    Cap = Part(TEXT("Cap brim"), {6, 0, 77}, {35, 32, 6}, TEXT("navy"));
    Part(TEXT("Chest pocket"), {13, -10, 25}, {5, 13, 12}, TEXT("navy"), false);
    Part(TEXT("Pocket flap"), {17, -10, 30}, {3, 14, 3}, TEXT("tiles"), false);
    Part(TEXT("Jacket zip"), {17, 0, 15}, {2, 1.3, 36}, TEXT("steel"), false);
    Part(TEXT("Undershirt"), {10, 0, 37}, {13, 17, 12}, TEXT("ivory"));
    Part(TEXT("Left collar"), {10, -8, 37}, {13, 8, 11}, TEXT("navy"), false)->SetRelativeRotation({-20, 12, -24});
    Part(TEXT("Right collar"), {10, 8, 37}, {13, 8, 11}, TEXT("navy"), false)->SetRelativeRotation({-20, -12, 24});
    Part(TEXT("Belt"), {0, 0, -12}, {32, 43, 7}, TEXT("rubber"));
    Part(TEXT("Belt buckle"), {16, 0, -11}, {3, 8, 5}, TEXT("steel"), false);
    Part(TEXT("Mouth"), {12.7, 0, 58}, {2, 7, 1.1}, TEXT("rust"));
    for (int32 Side : {-1, 1})
    {
        Part(Side < 0 ? TEXT("Left ear") : TEXT("Right ear"), {.0, 13. * Side, 64.}, {6, 5, 9}, TEXT("skin"));
        Part(Side < 0 ? TEXT("Left brow") : TEXT("Right brow"), {12., 6. * Side, 70.}, {3, 7, 2}, TEXT("rubber"));
    }
    Ponytail = Part(TEXT("Tied hair"), {-15, 0, 62}, {17, 15, 28}, TEXT("rubber"));
    Glasses = Part(TEXT("Reading glasses"), {14, 0, 68}, {3, 25, 5}, TEXT("glass"), false);
    Headphones = Part(TEXT("Studio headphones"), {0, 0, 48}, {26, 39, 12}, TEXT("navy"));

    Ledger = Part(TEXT("Payroll book"), {3, 33, -11}, {22, 5, 31}, TEXT("red"), false);
    Ledger->SetVisibility(false);
    Arm = CreateDefaultSubobject<USpringArmComponent>(TEXT("Shoulder boom"));
    Arm->SetupAttachment(Capsule);
    Arm->SetUsingAbsoluteRotation(true);
    Arm->TargetArmLength = 490;
    Arm->TargetOffset = {0, 0, 60};
    Arm->SocketOffset = {0, 55, 0};
    Arm->ProbeSize = 9;
    ResetView();
    auto *Cam = CreateDefaultSubobject<UCameraComponent>(TEXT("Shoulder camera"));
    Cam->SetupAttachment(Arm, USpringArmComponent::SocketName);
    Cam->FieldOfView = 67;
}
void APortPerson::Dress(EPortRole Role)
{
    if (Role == EPortRole::Iga || Role == EPortRole::Ewa)
        Footstep = LoadObject<USoundWave>(nullptr, TEXT("/Game/Port/S_Footstep.S_Footstep"));
    const TCHAR *Color = Role == EPortRole::Ewa     ? TEXT("yellow")
                         : Role == EPortRole::Child ? TEXT("signal")
                         : Role == EPortRole::Korda   ? TEXT("wine")
                         : Role == EPortRole::Ala   ? TEXT("yellow")
                         : Role == EPortRole::Radio ? TEXT("brick")
                                                    : TEXT("green");
    if (auto *Mat = Cloth(Color))
        for (auto *Mesh : {Coat.Get(), LeftArm.Get(), RightArm.Get()})
            Mesh->SetMaterial(0, Mat);
    Cap->SetVisibility(Role == EPortRole::Korda || Role == EPortRole::Radio);
    Ponytail->SetVisibility(Role == EPortRole::Iga || Role == EPortRole::Ewa || Role == EPortRole::Child);
    Glasses->SetVisibility(Role == EPortRole::Ala);
    Headphones->SetVisibility(Role == EPortRole::Radio);
    if (Role == EPortRole::Ala)
        Hair->SetRelativeScale3D({.30, .33, .29});
    if (Role == EPortRole::Radio)
    {
        TInlineComponentArray<UStaticMeshComponent *> Parts(this);
        auto *Skin = Cloth(TEXT("skin"));
        auto *Brown = Cloth(TEXT("umber"));
        for (auto *Part : Parts)
            if (Part->GetMaterial(0) == Skin)
                Part->SetMaterial(0, Brown);
    }
    if (auto *Mat = Cloth(Role == EPortRole::Ala ? TEXT("ivory") : TEXT("rubber")))
        Hair->SetMaterial(0, Mat);
    if (Role == EPortRole::Korda)
        Coat->SetRelativeScale3D({.44, .63, .66});
}
void APortPerson::ShowLedger(bool Show)
{
    Ledger->SetVisibility(Show);
}
void APortPerson::ResetView(float Yaw)
{
    Arm->SetWorldRotation(FRotator(-19, Yaw, 0));
}
float APortPerson::ViewYaw() const
{
    return Arm->GetComponentRotation().Yaw;
}
void APortPerson::Face(const FVector &Point)
{
    SetActorRotation(FRotator(0, (Point - GetActorLocation()).Rotation().Yaw, 0));
}
void APortPerson::Tick(float Delta)
{
    Super::Tick(Delta);
    auto *PC = Cast<APlayerController>(GetController());
    if (!PC)
        return;
    auto *Game = GetWorld()->GetAuthGameMode<APortGame>();
    if (bMovementLocked || (Game && Game->Talking()))
        return;
    float MX, MY;
    PC->GetInputMouseDelta(MX, MY);
    auto View = Arm->GetComponentRotation();
    View.Yaw += MX * .22;
    View.Pitch = FMath::Clamp(View.Pitch + MY * .18, -60., -7.);
    Arm->SetWorldRotation(View);
    auto Down = [PC](FKey A, FKey B) { return int(PC->IsInputKeyDown(A) || PC->IsInputKeyDown(B)); };
    FVector Direction(Down(EKeys::W, EKeys::Up) - Down(EKeys::S, EKeys::Down),
                      Down(EKeys::D, EKeys::Right) - Down(EKeys::A, EKeys::Left), 0);
    Direction = FRotator(0, View.Yaw, 0).RotateVector(Direction.GetSafeNormal());
    if (!Direction.IsNearlyZero())
    {
        const float Speed = PC->IsInputKeyDown(EKeys::LeftShift) ? 660 : 385;
        const FVector Offset = Direction * Speed * FMath::Min(Delta, .1f);
        const FVector Before = GetActorLocation();
        FHitResult Hit;
        AddActorWorldOffset(Offset, true, &Hit);
        if (Hit.IsValidBlockingHit())
            AddActorWorldOffset(FVector::VectorPlaneProject(Offset * (1 - Hit.Time), Hit.Normal), true);
        SetActorRotation(FMath::RInterpTo(GetActorRotation(), Direction.Rotation(), Delta, 12));
        const float NextStride = Stride + FVector::Dist2D(Before, GetActorLocation()) * .018;
        if (Footstep && FMath::FloorToInt(NextStride / PI) != FMath::FloorToInt(Stride / PI))
            UGameplayStatics::PlaySound2D(this, Footstep, .47f, Speed > 400 ? 1.06f : .94f);
        Stride = NextStride;
    }
    const float Step = Direction.IsNearlyZero() ? 0 : FMath::Sin(Stride);
    LeftLeg->SetRelativeRotation({Step * 23, 0, 0});
    RightLeg->SetRelativeRotation({-Step * 23, 0, 0});
    LeftArm->SetRelativeRotation({-Step * 15, 0, 0});
    RightArm->SetRelativeRotation({Step * 15, 0, 0});
}
