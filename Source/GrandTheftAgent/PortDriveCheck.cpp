#include "PortDriveCheck.h"
#include "PortGame.h"
#include "PortPerson.h"
#include "PortVan.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"

APortDriveCheck::APortDriveCheck()
{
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
    const auto P = GetWorld()->GetFirstPlayerController()->GetPawn()->GetActorLocation();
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
void APortDriveCheck::Tick(float D)
{
    Super::Tick(D);
    Age += D;
    ++Frames;
    auto *G = GetWorld()->GetAuthGameMode<APortGame>();
    auto *PC = GetWorld()->GetFirstPlayerController();
    if (!G || !PC || !G->Iga || !GEngine->GameViewport)
        return;
    if (Age > 43)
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
        if (Run == 0 && Frames == 55)
            Photo(TEXT("01-korda"));
        if (Age > .95)
            Press(PC, EKeys::E);
        if (G->Chapter == EChapter::Ledger)
            Next(PC, EStep::Board);
        break;
    case EStep::Board:
    case EStep::BoardAgain:
        if (G->Driving())
        {
            Next(PC, Step == EStep::Board ? EStep::ToAla : EStep::ToContact);
            break;
        }
        if (Walk(PC, G, G->Van->GetActorLocation(), 265))
            Press(PC, EKeys::F);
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
            Press(PC, EKeys::R);
        if (G->Scene == EScene::Offer)
        {
            if (!G->Shutter->GetActorEnableCollision() || G->HasBook())
            {
                Fail(TEXT("restart state"));
                return;
            }
            UE_LOG(LogTemp, Display, TEXT("PORT boss ending, entered workshop and reset passed"));
            ++Run;
            Cancelled = false;
            Next(PC, EStep::Offer);
        }
        break;
    case EStep::Done:
        if (Frames == 40)
            Photo(TEXT("05-broadcast"));
        if (Frames > 75)
        {
            UE_LOG(LogTemp, Display, TEXT("PORT radio ending, locked workshop and live transmitter passed"));
            UE_LOG(LogTemp, Display, TEXT("PORT_STORY_TEST PASS"));
            SetActorTickEnabled(false);
            FPlatformMisc::RequestExitWithStatus(false, 0, TEXT("Story checked"));
        }
        break;
    }
}
