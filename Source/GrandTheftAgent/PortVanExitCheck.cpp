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
        SavedVan = G->Van->GetActorTransform();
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
        ExitBlockers.Add(Block({0, -125, 0}, {125, 7, 90}));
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
        ExitBlockers.Add(Block({0, 185, 0}, {125, 16, 90}));
        ExitBlockers.Add(Block({265, 0, 0}, {16, 60, 90}));
        // The rear landing moves 78 cm toward the front wall before we retry it.
        RearExitBlocker = Block({-245, 0, 0}, {68, 60, 90});
        ExitOrBoard(EExitStep::CheckBlocked);
        break;
    case EExitStep::CheckBlocked:
        if (!InVan || !G->Prompt().StartsWith(PortText::IsPolish() ? TEXT("Za ciasno") : TEXT("No room")))
            return Fail(TEXT("blocked exit lost van control or showed the wrong prompt"));
        VanBeforeThrottle = SavedVan.GetLocation();
        Key(PC, EKeys::W, true);
        ExitStep = EExitStep::Drive;
        break;
    case EExitStep::Drive:
    {
        const float Travel = FVector::DotProduct(G->Van->GetActorLocation() - VanBeforeThrottle,
                                                  G->Van->GetActorForwardVector());
        if (Travel > 2.f && G->Van->Speed == 0.f)
        {
            if (Travel < 55.f || Travel > 110.f)
                return Fail(TEXT("van stopped outside the expected front-obstacle contact range"));
            Key(PC, EKeys::W, false);
            VanBeforeThrottle = G->Van->GetActorLocation();
            ExitStep = EExitStep::Stop;
        }
        else if (Travel > 120.f)
        {
            Key(PC, EKeys::W, false);
            return Fail(TEXT("van did not stop at the front obstacle within the bounded test distance"));
        }
        break;
    }
    case EExitStep::Stop:
        if (G->Van->Speed == 0)
        {
            if (FVector::Dist(G->Van->GetActorLocation(), VanBeforeThrottle) > 1.f)
                return Fail(TEXT("van drifted after reaching the front obstacle"));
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
        G->Van->SetActorTransform(SavedVan);
        G->Van->Speed = 0.f;
        UE_LOG(LogTemp, Display, TEXT("PORT_VAN_EXIT PASS fallback, blocked, throttle and rear exit"));
        Next(PC, EStep::ToAla);
        break;
    }
}
