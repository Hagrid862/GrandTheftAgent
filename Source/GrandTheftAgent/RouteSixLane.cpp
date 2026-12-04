#include "RouteSixLane.h"
#include "Components/SplineComponent.h"

ARouteSixLane::ARouteSixLane()
{
    Path = CreateDefaultSubobject<USplineComponent>(TEXT("Lane"));
    SetRootComponent(Path);
    Path->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

FVector ARouteSixLane::Position(float Distance) const
{
    return Path->GetLocationAtDistanceAlongSpline(Distance, ESplineCoordinateSpace::World);
}

FQuat ARouteSixLane::Heading(float Distance) const
{
    return Path->GetQuaternionAtDistanceAlongSpline(Distance, ESplineCoordinateSpace::World);
}

bool ARouteSixLane::HasConnectedStops() const
{
    const float Length = Path->GetSplineLength();
    if (Length <= 0 || !PlacardExit || !ShelterExit || PlacardExit == ShelterExit)
        return false;
    for (const ARouteSixLane *Exit : {PlacardExit.Get(), ShelterExit.Get()})
    {
        if (Exit->PlacardExit || Exit->ShelterExit || Exit->Path->GetSplineLength() <= 0 ||
            !Exit->Position(0).Equals(Position(Length), 1.) || !Exit->Heading(0).Equals(Heading(Length), .001))
            return false;
    }
    return !PlacardExit->Position(PlacardExit->Path->GetSplineLength()).Equals(
        ShelterExit->Position(ShelterExit->Path->GetSplineLength()), 1.);
}
