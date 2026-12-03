#include "PortMissionInstance.h"
#include "PortGame.h"
#include "Components/StaticMeshComponent.h"
#include "UObject/ConstructorHelpers.h"

APortMissionInstance::APortMissionInstance()
{
    auto* Indicator = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Indicator"));
    SetRootComponent(Indicator);
    Indicator->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Indicator->SetGenerateOverlapEvents(false);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Mesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
    Indicator->SetStaticMesh(Mesh.Object);
}
void APortMissionInstance::BeginPlay()
{
    Super::BeginPlay();
    if (const auto* Game = GetWorld()->GetAuthGameMode<APortGame>())
        Refresh(Game->HasCompletedMissionInstance(InstanceId));
}
void APortMissionInstance::Refresh(bool bWasCompleted)
{
    bCompleted = bWasCompleted;
    SetActorHiddenInGame(bCompleted || InstanceId.IsNone());
}
