#include "PortDriveCheck.h"
#include "PortGame.h"
#include "PortPerson.h"
#include "PortText.h"
#include "PortVan.h"
#include "Components/BoxComponent.h"

void APortDriveCheck::CheckVanExits(APlayerController *PC, APortGame *G)
{
    if (Held.Contains(EKeys::F))
    {
        Key(PC, EKeys::F, false);
        return;
    }

    auto ExitOrBoard = [&](EExitStep AfterInput) {
        Key(PC, EKeys::F, true);
        ExitStep = AfterInput;
    };
    const FTransform Van = G->Van->GetActorTransform();
    auto Block = [&](FVector LocalPosition, FVector HalfSize) {
        auto *Box = NewObject<UBoxComponent>(this);
        Box->InitBoxExtent(HalfSize);
        Box->SetCollisionProfileName(TEXT("BlockAll"));
        Box->SetGenerateOverlapEvents(false);
        Box->SetWorldLocationAndRotation(Van.TransformPosition(LocalPosition), Van.GetRotation());
        Box->RegisterComponent();
        return Box;
    };
    auto AtExit = [&](FVector LocalPosition) {
        return PC->GetPawn() == G->Iga && PC->GetViewTarget() == G->Iga && !G->Iga->IsHidden() &&
               G->Iga->GetActorEnableCollision() &&
               FVector::Dist(G->Iga->GetActorLocation(), Van.TransformPosition(LocalPosition)) < 10.;
    };
    const bool InVan = PC->GetPawn() == G->Van && PC->GetViewTarget() == G->Van &&
                       G->Iga->IsHidden() && !G->Iga->GetActorEnableCollision();

    switch (ExitStep)
    {
    case EExitStep::TryDefaultExit:
        ExitOrBoard(EExitStep::CheckDefaultExit);
        break;
    case EExitStep::CheckDefaultExit:
        if (!AtExit({0, -185, 0}))
            return Fail(TEXT("unobstructed driver's door did not use the expected exit"));
        ExitOrBoard(EExitStep::BlockDoor);
        break;
    case EExitStep::BlockDoor:
        if (!InVan)
            return Fail(TEXT("could not reboard after the unobstructed exit"));
        // The hull ends at 87 cm. This wall clears the 28 cm capsule at the 185 cm landing spot.
        ExitBlockers.Add(Block({0, -125, 0}, {65, 7, 90}));
        ExitOrBoard(EExitStep::CheckFallback);
        break;
    case EExitStep::CheckFallback:
        if (!AtExit({0, 185, 0}))
            return Fail(TEXT("blocked driver's door did not use the opposite side"));
        ExitOrBoard(EExitStep::BlockAll);
        break;
    case EExitStep::BlockAll:
        if (!InVan)
            return Fail(TEXT("could not reboard after the fallback exit"));
        ExitBlockers.Add(Block({0, 185, 0}, {60, 16, 90}));
        ExitBlockers.Add(Block({265, 0, 0}, {16, 60, 90}));
        RearExitBlocker = Block({-265, 0, 0}, {16, 60, 90});
        ExitOrBoard(EExitStep::CheckBlocked);
        break;
    case EExitStep::CheckBlocked:
        if (!InVan || !G->Prompt().StartsWith(PortText::IsPolish() ? TEXT("Za ciasno") : TEXT("No room")))
            return Fail(TEXT("blocked exit lost van control or showed the wrong prompt"));
        VanBeforeThrottle = Van.GetLocation();
        Key(PC, EKeys::W, true);
        ExitStep = EExitStep::Drive;
        break;
    case EExitStep::Drive:
        if (FVector::DotProduct(Van.GetLocation() - VanBeforeThrottle, G->Van->GetActorForwardVector()) > 2.)
        {
            Key(PC, EKeys::W, false);
            Key(PC, EKeys::SpaceBar, true);
            ExitStep = EExitStep::Stop;
        }
        break;
    case EExitStep::Stop:
        if (G->Van->Speed == 0)
        {
            Key(PC, EKeys::SpaceBar, false);
            if (G->Prompt() != PortText::Dialog(TEXT("Prompt.ExitBlocked")).ToString())
                return Fail(TEXT("van moved out of the blocked fixture"));
            RearExitBlocker->DestroyComponent();
            RearExitBlocker = nullptr;
            ExitStep = EExitStep::Retry;
        }
        break;
    case EExitStep::Retry:
        if (G->Prompt() != PortText::Dialog(TEXT("Prompt.ExitVan")).ToString())
            return Fail(TEXT("clearing the rear exit did not restore the get-out prompt"));
        ExitOrBoard(EExitStep::CheckRecovery);
        break;
    case EExitStep::CheckRecovery:
        if (!AtExit({-265, 0, 0}))
            return Fail(TEXT("retry failed to put Iga at the freed rear exit"));
        for (auto &Box : ExitBlockers)
            Box->DestroyComponent();
        ExitBlockers.Reset();
        ExitOrBoard(EExitStep::Finish);
        break;
    case EExitStep::Finish:
        if (!InVan)
            return Fail(TEXT("could not reboard after recovering the exit"));
        UE_LOG(LogTemp, Display, TEXT("PORT_VAN_EXIT PASS fallback, blocked, throttle and rear exit"));
        Next(PC, EStep::ToAla);
        break;
    }
}
