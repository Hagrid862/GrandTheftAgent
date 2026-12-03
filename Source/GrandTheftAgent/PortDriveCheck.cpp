#include "PortDriveCheck.h"
#include "PortGame.h"
#include "PortMissionInstance.h"
#include "PortPerson.h"
#include "PortText.h"
#include "PortVan.h"
#include "Components/TextRenderComponent.h"
#include "EngineUtils.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LevelStreaming.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"
#if !UE_BUILD_SHIPPING
#include <cstdio>
#endif

#if !UE_BUILD_SHIPPING
namespace
{
const FName MissingObjectivePackage(TEXT("/Game/Port/L_GroblaObjectives_Missing"));

void MissingObjectiveError(const FString &Message)
{
    UE_LOG(LogTemp, Error, TEXT("%s"), *Message);
    std::fprintf(stderr, "%s\n", TCHAR_TO_UTF8(*Message));
}
}
#endif

APortDriveCheck::APortDriveCheck()
{
    bProfile = FParse::Param(FCommandLine::Get(), TEXT("PortBridgeProfile"));
#if !UE_BUILD_SHIPPING
    bMissingObjectiveTest = FParse::Param(FCommandLine::Get(), TEXT("PortMissingObjectiveTest"));
    if (bMissingObjectiveTest)
        Run = 1;
#endif
    District.Enabled = FParse::Param(FCommandLine::Get(), TEXT("PortDistrictProfile"));
    if (bProfile)
        Run = 2;
    else if (District.Enabled)
        Run = 1; // Take the radio branch through the ordinary mission interactions.
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.TickGroup = TG_PostPhysics;
}
void APortDriveCheck::Key(APlayerController *PC, FKey Button, bool Down)
{
    if (Held.Contains(Button) == Down)
        return;
    if (Down)
        Held.Add(Button);
    else
        Held.Remove(Button);
    PC->InputKey(FInputKeyEventArgs(GEngine->GameViewport->Viewport, FInputDeviceId::CreateFromInternalId(0), Button,
                                    Down ? IE_Pressed : IE_Released, Down ? 1.f : 0.f, false,
                                    FPlatformTime::Cycles64()));
}
void APortDriveCheck::Next(APlayerController *PC, EStep NewStep)
{
    for (FKey K : Held.Array())
        Key(PC, K, false);
    Step = NewStep;
    Age = 0;
    Frames = 0;
    Point = 0;
    const FVector Position = PC->GetPawn()->GetActorLocation();
    UE_LOG(LogTemp, Display, TEXT("PORT test run=%d step=%d pos=%.0f,%.0f"), Run, int(Step), Position.X, Position.Y);
}
void APortDriveCheck::Fail(const TCHAR *What)
{
    const APawn *Pawn = GetWorld()->GetFirstPlayerController()->GetPawn();
    const FVector P = Pawn ? Pawn->GetActorLocation() : FVector::ZeroVector;
    if (District.Enabled)
        UE_LOG(LogTemp, Error, TEXT("DISTRICT_PROFILE FAIL cycle=%d reason=%s"), District.Cycle, What);
    UE_LOG(LogTemp, Error, TEXT("PORT_STORY_TEST FAIL %s step=%d run=%d point=%d pos=%.0f,%.0f"), What, int(Step), Run,
           Point, P.X, P.Y);
    SetActorTickEnabled(false);
    FPlatformMisc::RequestExitWithStatus(false, 1, TEXT("Story check failed"));
}
void APortDriveCheck::Photo(const TCHAR *Name)
{
    FString Dir;
    if (FParse::Value(FCommandLine::Get(), TEXT("PortScreens="), Dir))
        FScreenshotRequest::RequestScreenshot(FPaths::Combine(Dir, FString(Name) + TEXT(".png")), false, false);
}
void APortDriveCheck::Press(APlayerController *PC, FKey K)
{
    Key(PC, K, Frames % 14 == 1);
}
bool APortDriveCheck::Walk(APlayerController *PC, APortGame *G, FVector Target, float Radius)
{
    FVector To = Target - G->Iga->GetActorLocation();
    const bool Reached = To.SizeSquared2D() < FMath::Square(Radius);
    To = FRotator(0, G->Iga->ViewYaw(), 0).UnrotateVector(To).GetSafeNormal2D();
    Key(PC, EKeys::LeftShift, !Reached);
    Key(PC, EKeys::W, !Reached && To.X > .38);
    Key(PC, EKeys::S, !Reached && To.X < -.38);
    Key(PC, EKeys::D, !Reached && To.Y > .38);
    Key(PC, EKeys::A, !Reached && To.Y < -.38);
    return Reached;
}
bool APortDriveCheck::Drive(APlayerController *PC, APortGame *G, const TArray<FVector2D> &Route)
{
    const FVector P = G->Van->GetActorLocation();
    FVector2D To = Route[Point] - FVector2D(P.X, P.Y);
    const bool Last = Point == Route.Num() - 1;
    if (!Last && To.Size() < 380)
    {
        ++Point;
        return false;
    }
    const bool Brake = Last && To.Size() < 480;
    const double Err =
        FMath::FindDeltaAngleDegrees(G->Van->GetActorRotation().Yaw, FMath::RadiansToDegrees(FMath::Atan2(To.Y, To.X)));
    Key(PC, EKeys::W, !Brake);
    Key(PC, EKeys::SpaceBar, Brake);
    Key(PC, EKeys::A, !Brake && Err < -3);
    Key(PC, EKeys::D, !Brake && Err > 3);
    return Brake && G->Van->Stopped();
}
void APortDriveCheck::SampleBridge(const FVector &Position, float Speed)
{
    const double Now = FPlatformTime::Seconds();
    if (LastFrameTime != 0)
    {
        const double Ms = (Now - LastFrameTime) * 1000;
        FrameTimes.Add(Ms);
        if (Position.Y >= 5700 && Position.Y <= 8500)
        {
            double &Peak = Position.X < 6800 ? SolnyMaxMs : WagiMaxMs;
            Peak = FMath::Max(Peak, Ms);
            double &CrossingTime = Position.X < 6800 ? SolnySeconds : WagiSeconds;
            CrossingTime += Ms / 1000.;
            MaxBridgeSpeed = FMath::Max(MaxBridgeSpeed, FMath::Abs(double(Speed)) * .036);
        }
    }
    LastFrameTime = Now;
    if (Frames % 30 == 1)
        PeakMiB = FMath::Max(PeakMiB, double(FPlatformMemory::GetStats().UsedPhysical) / (1024 * 1024));
}
void APortDriveCheck::ReportBridge()
{
    FrameTimes.Sort();
    if (FrameTimes.IsEmpty())
        return;
    auto Q = [&](double Fraction) { return FrameTimes[FMath::CeilToInt(Fraction * FrameTimes.Num()) - 1]; };
    UE_LOG(LogTemp, Display,
           TEXT("GROBLA_PROFILE pass=%d frames=%d p50_ms=%.2f p95_ms=%.2f p99_ms=%.2f max_ms=%.2f solny_max_ms=%.2f "
                "wagi_max_ms=%.2f rss_mib=%.0f"),
           ++ProfilePass, FrameTimes.Num(), Q(.50), Q(.95), Q(.99), FrameTimes.Last(), SolnyMaxMs, WagiMaxMs, PeakMiB);
    UE_LOG(LogTemp, Display, TEXT("GROBLA_CROSSINGS pass=%d solny_s=%.2f wagi_s=%.2f top_kmh=%.1f"), ProfilePass,
           SolnySeconds, WagiSeconds, MaxBridgeSpeed);
    SolnySeconds = WagiSeconds = MaxBridgeSpeed = 0;
    FrameTimes.Reset();
    LastFrameTime = 0;
    SolnyMaxMs = WagiMaxMs = PeakMiB = 0;
}

void APortDriveCheck::Tick(float D)
{
    Super::Tick(D);
#if !UE_BUILD_SHIPPING
    if (DistrictMedia.Enabled && !CheckDistrictMediaStartup(FPlatformTime::Seconds()))
        return;
#endif
    Age += D;
    ++Frames;
    auto *G = GetWorld()->GetAuthGameMode<APortGame>();
    auto *PC = GetWorld()->GetFirstPlayerController();
    if (!G || !PC || !G->Iga || !GEngine->GameViewport)
        return;
    if (Age > 68)
    {
        Fail(TEXT("step deadline"));
        return;
    }
    static const TArray<FVector2D> Shed{{1410, 2070}, {5270, 2120}, {5850, 1770}, {7070, 760}};
    static const TArray<FVector2D> Gate{{8840, 780}, {10400, 930}, {11800, 30}};
    static const TArray<FVector2D> Radio{{9300, 800}, {10300, 200}, {10300, -2120}, {9400, -3490}};
    static const TArray<FVector> Home{{12280, 260, 0},  {12300, 895, 0}, {11240, 895, 0},
                                      {10250, 1050, 0}, {6700, 790, 0},  {5720, 2080, 0},
                                      {1650, 2080, 0},  {460, 590, 0},   {-335, 650, 0}};
    switch (Step)
    {
    case EStep::Offer:
        if (!G->Shutter || !G->OnAirLamp || G->Driving())
        {
            Fail(TEXT("initial world"));
            return;
        }
        if (Run == 0 && (Frames == 8 || Frames == 22 || Frames == 40))
        {
            FString StartLanguage;
            FParse::Value(FCommandLine::Get(), TEXT("language="), StartLanguage);
            const bool StartedPolish = StartLanguage.StartsWith(TEXT("pl"));
            const bool ExpectPolish = Frames == 22 ? !StartedPolish : StartedPolish;
            const auto* Sign = G->OnAirLamp->FindComponentByClass<UTextRenderComponent>();
            const FString Subtitle(G->CurrentLine().Words);
            if (PortText::IsPolish() != ExpectPolish || !Sign ||
                Sign->Text.ToString() != (ExpectPolish ? TEXT("NA ANTENIE") : TEXT("ON AIR")) ||
                !Subtitle.Contains(ExpectPolish ? TEXT("hamulce") : TEXT("brakes")) ||
                !G->Objective().Contains(ExpectPolish ? TEXT("Kordą") : TEXT("Korda")) ||
                !PortText::UI(TEXT("Window.Title")).ToString().StartsWith(ExpectPolish ? TEXT("Stan wody") : TEXT("Waterline")))
            {
                UE_LOG(LogTemp, Error, TEXT("PORT language pl=%d subtitle=%s objective=%s sign=%s title=%s"),
                       PortText::IsPolish(), *Subtitle, *G->Objective(), Sign ? *Sign->Text.ToString() : TEXT("(missing)"),
                       *PortText::UI(TEXT("Window.Title")).ToString());
                Fail(TEXT("language, opening subtitle, objective, title or cooked sign"));
                return;
            }
        }
        if (Run == 0 && (Frames == 12 || Frames == 30 || Frames == 14 || Frames == 32))
            Key(PC, EKeys::L, Frames == 12 || Frames == 30);
        if (Run == 0 && Frames == 55)
            Photo(TEXT("01-korda"));
        if (Age > .95)
            Press(PC, EKeys::E);
        if (G->Chapter == EChapter::Ledger)
            Next(PC, EStep::Board);
        break;
    case EStep::Board:
    case EStep::BoardAgain:
        if (Step == EStep::Board && Run == 0 && Frames <= 3)
        {
            if (Frames == 1)
                Key(PC, EKeys::Q, true);
            else if (Frames == 2)
            {
                Key(PC, EKeys::Q, false);
                if (!G->bConfirmRehearsalSwitch)
                {
                    Fail(TEXT("switching away from an active Waterline run needs confirmation"));
                    return;
                }
                Key(PC, EKeys::E, true);
            }
            else
            {
                Key(PC, EKeys::E, false);
                if (G->bConfirmRehearsalSwitch)
                {
                    Fail(TEXT("playing on left the episode switch armed"));
                    return;
                }
            }
            break;
        }
        if (G->Driving())
        {
            if (Run == 0 && Step == EStep::Board)
                Next(PC, EStep::CheckExits);
            else
                Next(PC, Run == 2 ? EStep::BridgeTour : Step == EStep::Board ? EStep::ToAla : EStep::ToContact);
            break;
        }
        if (Walk(PC, G, G->Van->GetActorLocation(), 265))
            Press(PC, EKeys::F);
        break;
    case EStep::CheckExits:
        CheckVanExits(PC, G);
        break;
    case EStep::ToAla:
        if (!G->Driving())
        {
            Fail(TEXT("exited moving van"));
            return;
        }
        if (!TriedMovingExit && G->Van->Speed > 750)
        {
            Key(PC, EKeys::F, true);
            TriedMovingExit = true;
        }
        else
            Key(PC, EKeys::F, false);
        if (Run == 0 && Frames == 130)
            Photo(TEXT("02-drive"));
        if (Drive(PC, G, Shed))
            Next(PC, EStep::Leave);
        break;
    case EStep::Leave:
    case EStep::LeaveAgain:
        if (G->Driving())
            Press(PC, EKeys::F);
        else
            Next(PC, Step == EStep::Leave ? EStep::Meet : EStep::Decide);
        break;
    case EStep::Meet:
        if (G->Talking())
        {
            Next(PC, EStep::Read);
            break;
        }
        if (Walk(PC, G, G->Ala->GetActorLocation(), 200))
            Press(PC, EKeys::E);
        break;
    case EStep::Read:
        if (G->Page == 2 && !SawEvidence)
        {
            SawEvidence = true;
            Photo(TEXT("03-ledger"));
        }
        Press(PC, EKeys::E);
        if (G->Chapter == EChapter::Choose)
        {
            if (!SawEvidence || !G->HasBook())
            {
                Fail(TEXT("ledger clue"));
                return;
            }
            Next(PC, EStep::BoardAgain);
        }
        break;
    case EStep::ToContact:
        if (Drive(PC, G, Run == 0 ? Gate : Radio))
            Next(PC, EStep::LeaveAgain);
        break;
    case EStep::Decide: {
        if (G->Chapter == EChapter::Keys)
        {
            if (!Cancelled || Run)
            {
                Fail(TEXT("unexpected keys"));
                return;
            }
            Next(PC, EStep::Return);
            break;
        }
        if (G->Chapter == EChapter::OnAir)
        {
            if (!Run || !Cancelled || G->OnAirLamp->IsHidden() || !G->Shutter->GetActorEnableCollision())
            {
                Fail(TEXT("radio consequence"));
                return;
            }
            Next(PC, EStep::Done);
            break;
        }
        if (AwaitingCancel)
        {
            Key(PC, EKeys::BackSpace, false);
            if (G->Talking() || G->Chapter != EChapter::Choose || !G->HasBook())
            {
                Fail(TEXT("could not leave with book"));
                return;
            }
            AwaitingCancel = false;
            Cancelled = true;
        }
        if (!G->Talking())
        {
            if (Walk(PC, G, (Run == 0 ? G->Korda : G->Rysa)->GetActorLocation(), 200))
                Press(PC, EKeys::E);
        }
        else if (!Cancelled && G->LastLine())
        {
            Key(PC, EKeys::E, false);
            Key(PC, EKeys::BackSpace, true);
            AwaitingCancel = true;
        }
        else
        {
            Key(PC, EKeys::BackSpace, false);
            Press(PC, EKeys::E);
        }
        break;
    }
    case EStep::Return:
        if (Walk(PC, G, Home[Point], Point == Home.Num() - 1 ? 145 : 95))
        {
            if (++Point == Home.Num())
                Next(PC, EStep::Open);
        }
        break;
    case EStep::Open:
        Press(PC, EKeys::E);
        if (G->Chapter == EChapter::Home)
        {
            if (G->Shutter->GetActorEnableCollision() || !G->OnAirLamp->IsHidden())
            {
                Fail(TEXT("garage consequence"));
                return;
            }
            Next(PC, EStep::Replay);
        }
        break;
    case EStep::Replay:
        if (Frames == 45)
            Photo(TEXT("04-garage"));
        if (Frames > 55 && Walk(PC, G, FVector(-335, 1200, 0), 80))
            Next(PC, EStep::ToWindow);
        break;
    case EStep::Done:
        if (Frames == 40)
            Photo(TEXT("05-broadcast"));
        if (Frames > 55)
            Next(PC, EStep::ToWindow);
        break;
    case EStep::ToWindow: {
        static const TArray<FVector> Solny{{-335, 430, 0},  {665, 430, 0},    {1700, 2100, 0},
                                           {1700, 9600, 0}, {11200, 9600, 0}, APortGame::Window};
        static const TArray<FVector> Wagi{{9180, -3910, 0}, {10300, -3900, 0}, {10600, -1700, 0},
                                          {12950, 340, 0},  {13000, 2300, 0},  {11900, 3500, 0},
                                          {11900, 9500, 0}, {11200, 9800, 0},  APortGame::Window};
        const auto &Route = Run ? Wagi : Solny;
        if (Walk(PC, G, Route[Point], 95) && ++Point == Route.Num())
            Next(PC, EStep::AtWindow);
        break;
    }
    case EStep::AtWindow:
        if (G->Talking() && G->Scene != (Run ? EScene::OfficeRadio : EScene::OfficeKeys))
        {
            Fail(TEXT("wrong branch at window"));
            return;
        }
        Press(PC, EKeys::E);
        if (G->Appeal == EAppeal::Address)
            Next(PC, District.Enabled ? EStep::DistrictCrossings : EStep::StreamOut);
        break;
    case EStep::DistrictCrossings:
        TickDistrict(PC, G);
        break;
    case EStep::ToDoor:
    case EStep::ToFile: {
        static const TArray<FVector> ToDoor{
            {11200, 9770, 0}, {12200, 9770, 0}, {12200, 13400, 0}, {4100, 13400, 0}, APortGame::Door};
        static const TArray<FVector> ToFile{
            {4100, 13400, 0}, {12200, 13400, 0}, {12200, 9750, 0}, {11200, 9750, 0}, APortGame::Window};
        const bool GoingToDoor = Step == EStep::ToDoor;
        const auto &Route = GoingToDoor ? ToDoor : ToFile;
        if (Walk(PC, G, Route[Point], 100) && ++Point == Route.Num())
            Next(PC, GoingToDoor ? EStep::AtDoor : EStep::AtFile);
        break;
    }
    case EStep::AtDoor:
        if (Run == 1 && Frames == 1)
        {
            SavedVan = G->Van->GetActorTransform();
            G->Van->SetActorLocation(APortGame::Door + FVector(0, 104, 0));
        }
        if (Run == 1 && G->Scene == EScene::Plate && Frames == 26)
        {
            if (PC->GetViewTarget() != G->Iga)
            {
                Fail(TEXT("camera inside parked van"));
                return;
            }
            UE_LOG(LogTemp, Display, TEXT("GROBLA obstructed reader used shoulder camera"));
        }
        if (Run == 0 && Frames == 12)
            Photo(TEXT("06-address"));
        Press(PC, EKeys::E);
        if (G->Appeal == EAppeal::Submit)
        {
            if (Run == 1)
                G->Van->SetActorTransform(SavedVan);
            Next(PC, EStep::ToFile);
        }
        break;
    case EStep::AtFile:
        Press(PC, EKeys::E);
        if (G->Appeal == EAppeal::Filed && Frames > 135)
        {
            if (G->Talking() || !G->ReceiptDisplay.IsValid() || G->ReceiptDisplay->IsHidden() ||
                G->Shutter->GetActorEnableCollision() != bool(Run))
            {
                Fail(TEXT("receipt or prologue consequence"));
                return;
            }
            if (G->GetLoadedMissionInstanceCount() != 2 ||
                G->GetMissionInstanceCompletionCount(TEXT("Grobla.Window")) != 1 ||
                G->GetMissionInstanceCompletionCount(TEXT("Grobla.Door")) != 1)
            {
                Fail(TEXT("mission instances did not complete exactly once"));
                return;
            }
            for (TActorIterator<APortMissionInstance> It(GetWorld()); It; ++It)
            {
                const FName Id = It->GetInstanceId();
                if (!It->IsActivated() ||
                    (Id != TEXT("Grobla.Window") && Id != TEXT("Grobla.Door")))
                {
                    Fail(TEXT("mission instance ID or activated state"));
                    return;
                }
            }
            UE_LOG(LogTemp, Display, TEXT("GROBLA receipt G-014, ledger branch %d preserved"), Run);
            if (Run == 0)
                Photo(TEXT("07-receipt"));
            Next(PC, EStep::StreamOut);
        }
        break;
    case EStep::StreamOut: {
        static const TArray<FVector> Route{{11900, 9700, 0}, {11900, 6500, 0}, {11900, 3000, 0}};
        if (Walk(PC, G, Route[Point], 100) && ++Point == Route.Num())
            Next(PC, EStep::AwaitStreamOut);
        break;
    }
    case EStep::AwaitStreamOut:
        if (!G->IsDistrictLoaded() && !G->IsDistrictVisible() && G->GetLoadedMissionInstanceCount() == 0)
        {
#if !UE_BUILD_SHIPPING
            if (bMissingObjectiveTest)
            {
                const FName OriginalPackage(TEXT("/Game/Port/L_GroblaObjectives"));
                ULevelStreaming *Stream = nullptr;
                for (ULevelStreaming *Candidate : GetWorld()->GetStreamingLevels())
                {
                    if (Candidate && Candidate->GetWorldAssetPackageFName() == OriginalPackage)
                    {
                        Stream = Candidate;
                        break;
                    }
                }
                if (G->Chapter != EChapter::OnAir || G->Appeal != EAppeal::Address || !Stream)
                {
                    Fail(TEXT("missing-package setup requires the unloaded Grobla descriptor during Address appeal"));
                    return;
                }
                Stream->SetWorldAssetByPackageName(MissingObjectivePackage);
                MissingObjectiveStream = Stream;
                bMissingObjectiveInjected = true;
                MissingObjectiveSetupTime = FPlatformTime::Seconds();
                MissingObjectiveError(FString::Printf(
                    TEXT("PORT_MISSING_DEPENDENCY SETUP original=%s missing=%s chapter=OnAir appeal=Address "
                         "loaded=0 visible=0"),
                    *OriginalPackage.ToString(), *MissingObjectivePackage.ToString()));
            }
#endif
            UE_LOG(LogTemp, Display, TEXT("GROBLA objectives unloaded; session state retained window=%d door=%d"),
                   G->GetMissionInstanceCompletionCount(TEXT("Grobla.Window")),
                   G->GetMissionInstanceCompletionCount(TEXT("Grobla.Door")));
            Next(PC, EStep::StreamBack);
        }
        break;
    case EStep::StreamBack: {
        static const TArray<FVector> Route{
            {11900, 6500, 0}, {11900, 9500, 0}, {11900, 13400, 0}, {4100, 13400, 0}, APortGame::Door};
        if (Walk(PC, G, Route[Point], 100) && ++Point == Route.Num())
            Next(PC, EStep::AwaitStreamBack);
        break;
    }
    case EStep::AwaitStreamBack: {
#if !UE_BUILD_SHIPPING
        if (bMissingObjectiveTest && bMissingObjectiveInjected)
        {
            ULevelStreaming *Stream = MissingObjectiveStream.Get();
            const auto State = Stream ? Stream->GetLevelStreamingState() : ELevelStreamingState::Unloaded;
            if (State == ELevelStreamingState::FailedToLoad)
            {
                if (G->Chapter != EChapter::OnAir || G->Appeal != EAppeal::Address || !Stream ||
                    Stream->GetWorldAssetPackageFName() != MissingObjectivePackage || G->IsDistrictLoaded() ||
                    G->IsDistrictVisible())
                {
                    Fail(TEXT("engine reported a failed Grobla package request in an unexpected state"));
                    return;
                }
                MissingObjectiveError(FString::Printf(
                    TEXT("PORT_MISSING_DEPENDENCY ENGINE_FAILURE state=FailedToLoad package=%s "
                         "chapter=OnAir appeal=Address"),
                    *MissingObjectivePackage.ToString()));
                MissingObjectiveError(FString::Printf(
                    TEXT("PORT_MISSING_DEPENDENCY PASS observed=engine-failure elapsed_s=%.3f"),
                    FPlatformTime::Seconds() - MissingObjectiveSetupTime));
                SetActorTickEnabled(false);
                FPlatformMisc::RequestExitWithStatus(false, 0, TEXT("Missing objective package failure observed"));
                return;
            }
            if (FPlatformTime::Seconds() - MissingObjectiveSetupTime > 20.0)
            {
                Fail(TEXT("engine did not report the missing Grobla package failure within 20 seconds"));
                return;
            }
        }
#endif
        if (!G->IsDistrictLoaded() || !G->IsDistrictVisible() || G->GetLoadedMissionInstanceCount() != 2)
            break;

        const bool bFiled = G->Appeal == EAppeal::Filed;
        if ((!bFiled && G->Appeal != EAppeal::Address) || !G->ReceiptDisplay.IsValid() ||
            G->ReceiptDisplay->IsHidden() == bFiled)
        {
            Fail(TEXT("reloaded district receipt or active objective"));
            return;
        }
        TSet<FName> Sites;
        for (TActorIterator<APortMissionInstance> It(GetWorld()); It; ++It)
        {
            const FName Id = It->GetInstanceId();
            const bool bExpected = Id == TEXT("Grobla.Window") || bFiled;
            if (It->IsActivated() != bExpected || It->IsHidden() != bExpected ||
                G->GetMissionInstanceCompletionCount(Id) != int32(bExpected))
            {
                Fail(TEXT("reloaded mission instances differ from their individual scene results"));
                return;
            }
            Sites.Add(Id);
        }
        if (!Sites.Contains(TEXT("Grobla.Window")) || !Sites.Contains(TEXT("Grobla.Door")))
        {
            Fail(TEXT("missing authored instance"));
            return;
        }
        UE_LOG(LogTemp, Display, TEXT("GROBLA objective stream reload PASS branch=%d filed=%d"), Run, bFiled);
        Next(PC, bFiled ? EStep::NewRun : EStep::AtDoor);
        break;
    }
    case EStep::NewRun:
        if (Frames > 20)
            Press(PC, EKeys::R);
        if (G->Scene == EScene::Offer)
        {
            if (!G->Shutter->GetActorEnableCollision() || G->HasBook() || G->Appeal != EAppeal::Window)
            {
                Fail(TEXT("restart state"));
                return;
            }
            if (!bProfile)
                ++Run;
            Cancelled = false;
            Next(PC, EStep::Offer);
        }
        break;
    case EStep::BridgeTour: {
        static const TArray<FVector2D> Route{{1510, 2070},  {1700, 5000},  {1700, 9100},  {2050, 9650},
                                             {11000, 9650}, {11900, 9220}, {11900, 6500}, {11900, 3400}};
        if (bProfile)
            SampleBridge(G->Van->GetActorLocation(), G->Van->Speed);
        if (!bProfile && Point == 2 && !Held.Contains(EKeys::Tab))
            Key(PC, EKeys::Tab, true);
        if (Point == 2 && G->Van->GetActorLocation().Y > 6800 && !SawMap)
        {
            Photo(TEXT("08-bridges"));
            SawMap = true;
        }
        if (Point == 3)
            Key(PC, EKeys::Tab, false);
        if (Drive(PC, G, Route))
        {
            if (bProfile)
            {
                ReportBridge();
                if (ProfilePass == 1)
                {
                    Next(PC, EStep::NewRun);
                    break;
                }
                UE_LOG(LogTemp, Display, TEXT("GROBLA_PROFILE PASS"));
            }
            UE_LOG(LogTemp, Display, TEXT("GROBLA both bridges driven"));
            UE_LOG(LogTemp, Display, TEXT("PORT_STORY_TEST PASS"));
            SetActorTickEnabled(false);
            FPlatformMisc::RequestExitWithStatus(false, 0, TEXT("Glebia checked"));
        }
        break;
    }
    }
}
