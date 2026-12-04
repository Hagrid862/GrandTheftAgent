#include "RehearsalCheck.h"
#include "RehearsalGame.h"
#include "RouteSixLane.h"
#include "PortPerson.h"
#include "Components/CapsuleComponent.h"
#include "Components/SplineComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"

namespace
{
constexpr double BarrierHalfWidth = 25.;

AStaticMeshActor *PlaceBarrier(UWorld *World, FVector Position, FQuat Heading)
{
    auto *Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
    if (!Cube)
        return nullptr;
    auto *Actor = World->SpawnActor<AStaticMeshActor>(Position, Heading.Rotator());
    if (Actor)
    {
        auto *Mesh = Actor->GetStaticMeshComponent();
        Mesh->SetMobility(EComponentMobility::Movable);
        Mesh->SetStaticMesh(Cube);
        Actor->SetActorScale3D(FVector(2. * BarrierHalfWidth / 100.));
        Mesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));
    }
    return Actor;
}
}

bool ARehearsalCheck::CheckParkedCollision(ARehearsalGame *Game) const
{
    auto *Capsule = CastChecked<UCapsuleComponent>(Game->Ewa->GetRootComponent());
    const FVector Forward = Game->Bus->GetActorForwardVector();
    const auto *Mesh = CastChecked<UStaticMeshComponent>(Game->Bus->GetRootComponent());
    const double HalfLength = Mesh->GetStaticMesh()->GetBoundingBox().GetExtent().X * Mesh->GetComponentScale().X;
    Game->Ewa->SetActorLocation(Game->Bus->GetActorLocation() + Forward * (HalfLength + Capsule->GetScaledCapsuleRadius() + 80.));
    FHitResult Hit;
    Game->Ewa->AddActorWorldOffset(-Forward * 200., true, &Hit);
    return Hit.IsValidBlockingHit() && Hit.GetActor() == Game->Bus;
}

TOptional<bool> ARehearsalCheck::CheckBusTrip(ARehearsalGame *Game, float DeltaSeconds)
{
    ARouteSixLane *Approach = Game->BusApproach;
    const bool bShelter = FParse::Param(FCommandLine::Get(), TEXT("EwaRemoveBoard"));
    ARouteSixLane *Exit = bShelter ? Approach->ShelterExit.Get() : Approach->PlacardExit.Get();
    const float SharedLength = Approach->Path->GetSplineLength();
    const float ExitLength = Exit->Path->GetSplineLength();
    const FVector Position = Game->Bus->GetActorLocation();
    const FVector Stop = Exit->Position(ExitLength);
    const FQuat StopHeading = Exit->Heading(ExitLength);
    auto *Body = CastChecked<UStaticMeshComponent>(Game->Bus->GetRootComponent());
    auto *Capsule = CastChecked<UCapsuleComponent>(Game->Ewa->GetRootComponent());
    const double HalfLength = Body->GetStaticMesh()->GetBoundingBox().GetExtent().X * Body->GetComponentScale().X;
    if (BusTrial == EBusTrial::Start)
    {
        if (!Position.Equals(Approach->Position(0), 20.) || bShelter != Game->bBoardMissing)
            return false;
        Game->Ewa->SetActorLocation(Position + Game->Bus->GetActorForwardVector() *
                                    (HalfLength + Capsule->GetScaledCapsuleRadius() + 90.));
        LastBusPosition = Position;
        BusTrial = EBusTrial::WaitForEwa;
        return {};
    }

    const double Moved = FVector::Dist(Position, LastBusPosition);
    LastBusPosition = Position;
    if (Moved > 550. * DeltaSeconds + 2. ||
        Body->OverlapComponent(Capsule->GetComponentLocation(), Capsule->GetComponentQuat(), Capsule->GetCollisionShape()) ||
        (Barrier && Body->OverlapComponent(Barrier->GetActorLocation(), Barrier->GetActorQuat(),
                                           FCollisionShape::MakeBox(FVector(BarrierHalfWidth)))))
        return false;

    if (BusTrial == EBusTrial::WaitForEwa || BusTrial == EBusTrial::WaitForBarrier)
    {
        const bool bWaitingForEwa = BusTrial == EBusTrial::WaitForEwa;
        const FVector Blocker = bWaitingForEwa ? Capsule->GetComponentLocation() : Barrier->GetActorLocation();
        const double BlockerRadius = bWaitingForEwa ? Capsule->GetScaledCapsuleRadius() : BarrierHalfWidth;
        const FVector Local = Game->Bus->GetActorQuat().UnrotateVector(Blocker - Position);
        const double Gap = Local.X - HalfLength - BlockerRadius;
        const bool bAtBumper = Gap >= 0. && Gap <= 15. && FMath::Abs(Local.Y) < 2.;
        StillSeconds = bAtBumper && Moved < .01 ? StillSeconds + DeltaSeconds : 0;
        if (Game->HasBusArrived())
            return false;
        if (StillSeconds < .5f)
            return {};
        StillSeconds = 0;
        if (bWaitingForEwa)
        {
            if (FVector::Dist(Position, Approach->Position(0)) < 45.)
                return false;
            Game->Ewa->SetActorLocation(Position + Game->Bus->GetActorRightVector() * 700.);
            BusTrial = EBusTrial::TakeBranch;
        }
        else
        {
            if (!Barrier->Destroy())
                return false;
            Barrier = nullptr;
            BarrierWaitPosition = Position;
            BusTrial = EBusTrial::Park;
        }
        UE_LOG(LogTemp, Display, TEXT("EWA_TEST BUS_WAIT blocker=%s gap_cm=%.2f x=%.1f y=%.1f"),
               bWaitingForEwa ? TEXT("ewa") : TEXT("barrier"), Gap, Position.X, Position.Y);
        return {};
    }

    if (BusTrial == EBusTrial::TakeBranch)
    {
        if (Position.Equals(Approach->Position(SharedLength * .5f), 10.))
            bSawSharedLeg = true;
        if (bSawSharedLeg && Position.Equals(Approach->Position(SharedLength), 1.))
            bSawJunction = true;
        const float Sample = ExitLength * .30f;
        if (bSawJunction && FVector::Dist(Position, Exit->Position(Sample)) < 10. &&
            Game->Bus->GetActorForwardVector().Dot(Exit->Heading(Sample).GetForwardVector()) > .999)
        {
            UE_LOG(LogTemp, Display, TEXT("EWA_TEST BUS_BRANCH stop=%s x=%.1f y=%.1f yaw=%.1f"),
                   bShelter ? TEXT("shelter") : TEXT("route"), Position.X, Position.Y, Game->Bus->GetActorRotation().Yaw);
            Barrier = PlaceBarrier(GetWorld(), Stop - StopHeading.GetForwardVector() * 25., StopHeading);
            if (!Barrier)
                return false;
            BusTrial = EBusTrial::WaitForBarrier;
        }
        if (Game->HasBusArrived())
            return false;
        return {};
    }

    if (!Game->HasBusArrived())
        return {};
    return FVector::Dist(BarrierWaitPosition, Position) > 20. && Stop.Equals(Position, 1.) &&
           StopHeading.Equals(Game->Bus->GetActorQuat(), .001) && CheckParkedCollision(Game);
}
