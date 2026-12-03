#include "RehearsalCheck.h"
#include "RehearsalGame.h"
#include "PortPerson.h"
#include "Components/CapsuleComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Engine.h"

namespace
{
bool ParseCheckpointStep(const FString &Name, ERehearsalStep &Step)
{
    if (Name.Equals(TEXT("Bakery"), ESearchCase::IgnoreCase))
        Step = ERehearsalStep::Bakery;
    else if (Name.Equals(TEXT("Return"), ESearchCase::IgnoreCase))
        Step = ERehearsalStep::Return;
    else
        return false;
    return true;
}
}

ARehearsalCheck::ARehearsalCheck()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.TickGroup = TG_PostPhysics;
    FString StepName;
    if (FParse::Value(FCommandLine::Get(), TEXT("EwaPauseAt="), StepName))
    {
        bPauseAtCheckpoint = true;
        bConfigurationValid &= ParseCheckpointStep(StepName, CheckpointStep);
    }
    if (FParse::Value(FCommandLine::Get(), TEXT("EwaContinueFrom="), StepName))
    {
        bContinueFromCheckpoint = true;
        bConfigurationValid &= ParseCheckpointStep(StepName, CheckpointStep);
    }
    if (bPauseAtCheckpoint && bContinueFromCheckpoint)
        bConfigurationValid = false;
    FString BridgeStepName;
    const bool bPauseOnBridge = FParse::Value(FCommandLine::Get(), TEXT("EwaPauseOnBridge="), BridgeStepName) ||
                                FParse::Param(FCommandLine::Get(), TEXT("EwaPauseOnBridge"));
    if (bPauseOnBridge)
    {
        if (BridgeStepName.IsEmpty()) BridgeStepName = TEXT("Bakery");
        ERehearsalStep BridgeStep;
        bConfigurationValid &= ParseCheckpointStep(BridgeStepName, BridgeStep) &&
                               FParse::Param(FCommandLine::Get(), TEXT("EwaTest")) &&
                               !bPauseAtCheckpoint && !bContinueFromCheckpoint &&
                               !FParse::Param(FCommandLine::Get(), TEXT("EwaResume")) &&
                               !RehearsalSave::Path().IsEmpty();
    }
    bBusYieldTest = FParse::Param(FCommandLine::Get(), TEXT("EwaBusYieldTest"));
    if (bBusYieldTest)
        bConfigurationValid &= FParse::Param(FCommandLine::Get(), TEXT("EwaTest")) &&
                               !bPauseAtCheckpoint && !bContinueFromCheckpoint &&
                               !FParse::Param(FCommandLine::Get(), TEXT("EwaResume")) &&
                               !bPauseOnBridge && !RehearsalSave::Path().IsEmpty();
}
void ARehearsalCheck::Tick(float D)
{
    Super::Tick(D);
    auto* Game = GetWorld()->GetAuthGameMode<ARehearsalGame>();
    auto* PC = GetWorld()->GetFirstPlayerController();
    if (!Game || !Game->bReady || !PC || !GEngine->GameViewport) return;
    auto Finish = [&](bool OK)
    {
        UE_LOG(LogTemp, Display, TEXT("EWA_TEST %s waypoint=%d phase=%d"), OK ? TEXT("PASS") : TEXT("FAIL"),
               Waypoint, int32(Game->Progress.Step));
        SetActorTickEnabled(false);
        FPlatformMisc::RequestExitWithStatus(false, OK ? 0 : 1, TEXT("Rehearsal test finished"));
    };
    const bool Mic = FParse::Param(FCommandLine::Get(), TEXT("EwaMic"));
    const EMajaChoice ExpectedChoice = Mic ? EMajaChoice::Speak : EMajaChoice::Quiet;
    const bool bResumingEnd = FParse::Param(FCommandLine::Get(), TEXT("EwaResume"));
    FString BridgeStepName;
    const bool bPauseOnBridge = FParse::Value(FCommandLine::Get(), TEXT("EwaPauseOnBridge="), BridgeStepName) ||
                                FParse::Param(FCommandLine::Get(), TEXT("EwaPauseOnBridge"));
    if (bPauseOnBridge && BridgeStepName.IsEmpty()) BridgeStepName = TEXT("Bakery");
    ERehearsalStep BridgeStep = ERehearsalStep::Bakery;
    if (bPauseOnBridge && !ParseCheckpointStep(BridgeStepName, BridgeStep)) { Finish(false); return; }
    const bool bReuseBoardId = FParse::Param(FCommandLine::Get(), TEXT("EwaReuseBoardId"));
    const bool bExpectMissingBoard = bReuseBoardId || FParse::Param(FCommandLine::Get(), TEXT("EwaRemoveBoard"));
    auto ValidEnd = [&]{
        const bool bCorrectStop = bExpectMissingBoard
            ? !Game->Board && Game->bBoardMissing && Game->bBoardAttachmentsRemoved &&
              FCString::Strcmp(Game->Objective(), TEXT("Goal.DoneShelter")) == 0 &&
              (bResumingEnd || bShelterVariantVerified)
            : Game->Board && FVector::Dist2D(Game->Board->GetActorLocation(), Game->Socket) < 70;
        const bool bPropUnchanged = !bReuseBoardId ||
            (Game->bReusedAnchorUntouched && Game->ReusedBoardTestProp &&
             !Game->ReusedBoardTestProp->IsActorBeingDestroyed() && Game->ReusedBoardTestProp->ActorHasTag(TEXT("EwaBoard")) &&
             Game->ReusedBoardTestProp->GetActorTransform().Equals(Game->ReusedBoardTestTransform, .001));
        return Game->Progress.Step == ERehearsalStep::Done && Game->HasBusArrived() && !Game->bSaveWarning &&
               Game->Progress.Choice == ExpectedChoice && Game->Maja->IsHidden() == !Mic && bCorrectStop && bPropUnchanged &&
               (!FParse::Param(FCommandLine::Get(), TEXT("EwaMoveAnchors")) || Game->bRelocatedAnchor) &&
               (!FParse::Param(FCommandLine::Get(), TEXT("EwaReplaceBoard")) || Game->bReplacedAnchor);
    };
    if (!bConfigurationValid) { Finish(false); return; }
    if (bResumingEnd) { Finish(ValidEnd()); return; }
    Age += D;
    if (Age > 100 || RehearsalSave::Path().IsEmpty()) { Finish(false); return; }
    if (bContinueFromCheckpoint && !bRecoveryVerified)
    {
        const bool bCorrectStep = Game->Progress.Step == CheckpointStep;
        const bool bCorrectChoice = Game->Progress.Choice == ExpectedChoice && Game->Maja->IsHidden() == !Mic &&
                                    Game->Maja->GetActorEnableCollision() == Mic;
        const FVector ExpectedPlayer = CheckpointStep == ERehearsalStep::Bakery
            ? ARehearsalGame::Start
            : ARehearsalGame::Bakery + FVector(0, 150, 0);
        const bool bActorsRecovered = FVector::Dist2D(Game->Ewa->GetActorLocation(), ExpectedPlayer) < 70 &&
                                      Game->Lena->GetActorEnableCollision() ==
                                          (CheckpointStep != ERehearsalStep::Return);
        if (!bCorrectStep || !bCorrectChoice || Game->bSaveWarning || !bActorsRecovered)
        {
            UE_LOG(LogTemp, Display,
                   TEXT("EWA_TEST RECOVERY_FAIL source=%s phase=%d choice=%d ewa=%.0f,%.0f lenaCollision=%d saveWarning=%d"),
                   CheckpointStep == ERehearsalStep::Bakery ? TEXT("Bakery") : TEXT("Return"),
                   int32(Game->Progress.Step), int32(Game->Progress.Choice), Game->Ewa->GetActorLocation().X,
                   Game->Ewa->GetActorLocation().Y, Game->Lena->GetActorEnableCollision(), Game->bSaveWarning);
            Finish(false);
            return;
        }
        bRecoveryVerified = true;
        Waypoint = CheckpointStep == ERehearsalStep::Bakery ? 1 : 7;
        UE_LOG(LogTemp, Display, TEXT("EWA_TEST RECOVERY_PASS source=%s phase=%d choice=%s actors=restored"),
               CheckpointStep == ERehearsalStep::Bakery ? TEXT("Bakery") : TEXT("Return"),
               int32(Game->Progress.Step), Mic ? TEXT("Speak") : TEXT("Quiet"));
    }
    if (bPauseAtCheckpoint && Game->Progress.Step == CheckpointStep && Game->Scene == ERehearsalScene::None)
    {
        const bool bChoiceSaved = Game->Progress.Choice == ExpectedChoice && Game->Maja->IsHidden() == !Mic;
        if (!bChoiceSaved || Game->bSaveWarning)
        {
            Finish(false);
            return;
        }
        UE_LOG(LogTemp, Display, TEXT("EWA_TEST CHECKPOINT_PASS target=%s phase=%d choice=%s saved=1"),
               CheckpointStep == ERehearsalStep::Bakery ? TEXT("Bakery") : TEXT("Return"),
               int32(Game->Progress.Step), Mic ? TEXT("Speak") : TEXT("Quiet"));
        Finish(true);
        return;
    }
    if (Game->bBoardMissing && Game->Progress.Step == ERehearsalStep::Return && Game->Scene == ERehearsalScene::None &&
        !bShelterVariantVerified)
    {
        if (FCString::Strcmp(Game->Objective(), TEXT("Goal.ReturnShelter")) != 0 || Game->Board)
        {
            Finish(false);
            return;
        }
        if (Game->Prompt() && FCString::Strcmp(Game->Prompt(), TEXT("Use.Shelter")) == 0)
        {
            bShelterVariantVerified = true;
            UE_LOG(LogTemp, Display, TEXT("EWA_TEST SHELTER_VARIANT PASS objective=Goal.ReturnShelter action=Use.Shelter"));
        }
    }
    auto Key = [&](FKey Button, bool Down)
    {
        if (Held.Contains(Button) == Down) return;
        if (Down) Held.Add(Button); else Held.Remove(Button);
        PC->InputKey(FInputKeyEventArgs(GEngine->GameViewport->Viewport, FInputDeviceId::CreateFromInternalId(0),
                     Button, Down ? IE_Pressed : IE_Released, Down ? 1.f : 0.f, false, FPlatformTime::Cycles64()));
    };
    if (Game->Scene != ERehearsalScene::None)
    {
        if (Game->Line().IsEmpty() || Game->Line().Contains(TEXT("MISSING STRING TABLE"))) { Finish(false); return; }
        if (Game->bBoardMissing && Game->Scene == ERehearsalScene::Install)
        {
            const TCHAR *ExpectedLine = ShelterLineIndex == 0 ? TEXT("Stop.Shelter") : TEXT("Stop.ShelterTomorrow");
            const auto ExpectedText = ARehearsalGame::Text(ExpectedLine);
            if (Game->Line() != ExpectedText) { Finish(false); return; }
        }
        const FKey Button = Game->Choosing() && Mic ? EKeys::F : EKeys::E;
        Key(Button, true); Key(Button, false);
        if (Game->bBoardMissing && Game->Scene == ERehearsalScene::Install)
            ++ShelterLineIndex;
        return;
    }
    if (bPauseOnBridge && Game->Progress.Step == BridgeStep)
    {
        const FVector Position = Game->Ewa->GetActorLocation();
        if (FMath::Abs(Position.X) < 65 && FMath::Abs(Position.Y) < 65)
        {
            FRehearsalProgress Persisted;
            const bool bSavedProgressMatches = RehearsalSave::Load(Persisted) &&
                Persisted.Step == Game->Progress.Step && Persisted.Choice == ExpectedChoice &&
                Game->Progress.Choice == ExpectedChoice;
            if (!bSavedProgressMatches || Game->bSaveWarning) { Finish(false); return; }
            UE_LOG(LogTemp, Display,
                   TEXT("EWA_TEST BRIDGE_CHECKPOINT step=%s choice=%s saved=1 position=%.0f,%.0f"),
                   BridgeStep == ERehearsalStep::Bakery ? TEXT("Bakery") : TEXT("Return"),
                   Mic ? TEXT("Speak") : TEXT("Quiet"), Position.X, Position.Y);
            Finish(true);
            return;
        }
    }
    if (Game->Progress.Step == ERehearsalStep::Done)
    {
        if (bPauseOnBridge) { Finish(false); return; }
        if (bBusYieldTest)
        {
            auto FailBusCheck = [&]()
            {
                UE_LOG(LogTemp, Display,
                       TEXT("EWA_TEST BUS_YIELD_FAIL stop=%s moved=%d yielded=%d resumed=%d arrived=%d"),
                       Game->bBoardMissing ? TEXT("shelter") : TEXT("route"), bBusYieldSawMotion,
                       bBusYieldCleared, bBusYieldResumed, Game->HasBusArrived());
                Finish(false);
            };
            if (!bBusYieldStarted)
            {
                if (Game->HasBusArrived()) { FailBusCheck(); return; }
                FVector StartPosition, BusExtent;
                Game->Bus->GetActorBounds(false, StartPosition, BusExtent);
                auto *Body = Cast<UCapsuleComponent>(Game->Ewa->GetRootComponent());
                if (!Body) { FailBusCheck(); return; }
                Game->Ewa->SetActorLocation(StartPosition + FVector(
                    BusExtent.X + Body->GetScaledCapsuleRadius() + 40, 0, 0));
                BusYieldLastLocation = StartPosition;
                bBusYieldStarted = true;
                return;
            }

            const FVector BusPosition = Game->Bus->GetActorLocation();
            const double Moved = FVector::Dist2D(BusPosition, BusYieldLastLocation);
            if (Moved > 4.)
                bBusYieldSawMotion = true;
            if (bBusYieldCleared && FVector::Dist2D(BusPosition, BusYieldClearLocation) > 20.)
                bBusYieldResumed = true;
            if (bBusYieldSawMotion && !bBusYieldCleared)
                BusYieldStillSeconds = Moved < 1. ? BusYieldStillSeconds + D : 0;
            BusYieldLastLocation = BusPosition;

            if (bBusYieldSawMotion && !bBusYieldCleared && BusYieldStillSeconds >= .5f)
            {
                if (Game->HasBusArrived()) { FailBusCheck(); return; }
                bBusYieldCleared = true;
                BusYieldClearLocation = BusPosition;
                BusYieldStillSeconds = 0;
                Game->Ewa->SetActorLocation(BusPosition + FVector(0, 700, 0));
                return;
            }
            if (Game->HasBusArrived())
            {
                auto *Body = Cast<UCapsuleComponent>(Game->Ewa->GetRootComponent());
                FVector Stop, BusExtent;
                Game->Bus->GetActorBounds(false, Stop, BusExtent);
                if (!bBusYieldCleared || !bBusYieldResumed || !Body)
                {
                    FailBusCheck();
                    return;
                }

                const double TestY = Stop.Y - BusExtent.Y + 6.;
                const FVector SweepStart(Stop.X + BusExtent.X + Body->GetScaledCapsuleRadius() + 80.,
                                         TestY, Game->Ewa->GetActorLocation().Z);
                Game->Ewa->SetActorLocation(SweepStart);
                FHitResult Hit;
                Game->Ewa->AddActorWorldOffset(FVector(-200, 0, 0), true, &Hit);
                const bool bParkedBusBlocked = Hit.IsValidBlockingHit() && Hit.GetActor() == Game->Bus;
                const bool bPassed = bParkedBusBlocked;
                UE_LOG(LogTemp, Display,
                       TEXT("EWA_TEST BUS_YIELD_%s stop=%s waited=1 resumed=1 parked_blocked=%d hit_bus=%d"),
                       bPassed ? TEXT("PASS") : TEXT("FAIL"), Game->bBoardMissing ? TEXT("shelter") : TEXT("route"),
                       bParkedBusBlocked, Hit.GetActor() == Game->Bus);
                Finish(bPassed);
                return;
            }
            return;
        }
        if (Game->HasBusArrived()) Finish(ValidEnd());
        else if (!bBusYieldStarted)
        {
            Game->Ewa->SetActorLocation(Game->Bus->GetActorLocation() + FVector(0, 700, 0));
            bBusYieldStarted = true;
        }
        return;
    }
    static const FVector Points[] = { Game->Flat, {-2750,0,99}, {1300,0,99}, Game->Timetable,
        {1300,0,99}, {2350,0,99}, Game->Bakery, {2350,0,99}, {-1650,0,99}, Game->Socket };
    if (Waypoint >= UE_ARRAY_COUNT(Points)) { Finish(false); return; }
    const FVector Offset = Points[Waypoint] - Game->Ewa->GetActorLocation();
    const bool Reached = Offset.Size2D() < 65;
    const FVector Dir = Offset.GetSafeNormal2D();
    Game->Ewa->ResetView(0);
    Key(EKeys::W, !Reached && Dir.X > .38); Key(EKeys::S, !Reached && Dir.X < -.38);
    Key(EKeys::D, !Reached && Dir.Y > .38); Key(EKeys::A, !Reached && Dir.Y < -.38);
    if (Reached)
    {
        if (Waypoint == 0 || Waypoint == 3 || Waypoint == 6 || Waypoint == 9) { Key(EKeys::E,true); Key(EKeys::E,false); }
        ++Waypoint;
    }
}
