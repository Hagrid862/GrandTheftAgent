#include "PortDriveCheck.h"
#include "PortVan.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Misc/Paths.h"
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

void APortDriveCheck::Release(APlayerController *PC)
{
    for (const FKey &Button : Held.Array())
        Key(PC, Button, false);
}

void APortDriveCheck::Enter(EStep Next)
{
    Step = Next;
    Age = 0;
    Frames = 0;
}

void APortDriveCheck::Fail(const TCHAR *Reason)
{
    UE_LOG(LogTemp, Error, TEXT("PORT_DRIVE_TEST FAIL run=%d point=%d step=%d %s"), Run, Point, (int32)Step, Reason);
    FPlatformMisc::RequestExitWithStatus(false, 1, TEXT("PortDriveCheck failed"));
    SetActorTickEnabled(false);
}

void APortDriveCheck::Photo(const TCHAR *Name)
{
    FString Dir;
    if (FParse::Value(FCommandLine::Get(), TEXT("PortScreens="), Dir))
        FScreenshotRequest::RequestScreenshot(FPaths::Combine(Dir, FString(Name) + TEXT(".png")), false, false);
}

void APortDriveCheck::Tick(float Delta)
{
    Super::Tick(Delta);
    Age += Delta;
    TotalTime += Delta;
    ++Frames;
    if (TotalTime > 145)
    {
        Fail(TEXT("scenario deadline"));
        return;
    }
    APlayerController *PC = GetWorld()->GetFirstPlayerController();
    APortVan *Van = PC ? Cast<APortVan>(PC->GetPawn()) : nullptr;
    if (!Van || !GEngine->GameViewport)
        return;
    const FVector Pos = Van->GetActorLocation();
    if (Step == EStep::Ready)
    {
        if (Frames == 20)
            Photo(TEXT("01-dispatch"));
        if (Age < 1.f)
            return;
        Origin = Pos;
        if (!Van->InBay() || Van->Delivery != EDelivery::Pickup)
        {
            Fail(TEXT("start bay"));
            return;
        }
        Enter(EStep::Pickup);
    }
    else if (Step == EStep::Pickup)
    {
        Key(PC, EKeys::E, Frames <= 2);
        if (Frames < 5)
            return;
        if (Van->Delivery != EDelivery::Driving)
        {
            Fail(TEXT("pickup through E"));
            return;
        }
        Point = 0;
        bTriedMovingHandoff = false;
        Enter(Run < 2 ? EStep::Route : EStep::Collision);
    }
    else if (Step == EStep::Route)
    {
        static const TArray<FVector2D> Short{{1450, 2080}, {5250, 2150}, {5830, 1850},
                                             {6750, 805},  {9150, 805},  {11740, 0}};
        static const TArray<FVector2D> Quay{{1300, -3450}, {3300, -3760}, {9200, -3760}, {10900, -1250}, {11740, 0}};
        const auto &Path = Run == 0 ? Short : Quay;
        if (Van->Delivery != EDelivery::Driving)
        {
            Fail(TEXT("lost delivery during route"));
            return;
        }
        FVector2D To = Path[Point] - FVector2D(Pos.X, Pos.Y);
        const bool Last = Point == Path.Num() - 1;
        if (!Last && To.Size() < 405)
        {
            ++Point;
            if (Point == 2)
                Photo(Run == 0 ? TEXT("02-warehouses") : TEXT("04-quayside"));
            UE_LOG(LogTemp, Display, TEXT("PORT waypoint route=%d point=%d pos=%.0f,%.0f"), Run, Point, Pos.X, Pos.Y);
            return;
        }
        const float Error = FMath::FindDeltaAngleDegrees(Van->GetActorRotation().Yaw,
                                                         FMath::RadiansToDegrees(FMath::Atan2(To.Y, To.X)));
        const bool Braking = Last && Van->InBay();
        Key(PC, EKeys::SpaceBar, Braking);
        Key(PC, Run == 0 ? EKeys::W : EKeys::Up, !Braking);
        Key(PC, Run == 0 ? EKeys::A : EKeys::Left, !Braking && Error < -3);
        Key(PC, Run == 0 ? EKeys::D : EKeys::Right, !Braking && Error > 3);
        if (Braking && !Van->Stopped() && !bTriedMovingHandoff)
        {
            // An attempted hand-off at road speed must leave the mission active.
            Key(PC, EKeys::E, true);
            bTriedMovingHandoff = true;
        }
        else
            Key(PC, EKeys::E, false);
        if (Braking && Van->Stopped() && Frames > 1)
        {
            Release(PC);
            Enter(EStep::Delivery);
        }
    }
    else if (Step == EStep::Delivery)
    {
        Key(PC, EKeys::E, Frames >= 3 && Frames <= 5);
        if (Frames == 15)
            Photo(TEXT("03-delivery"));
        if (Age < .8f)
            return;
        if (Van->Delivery != EDelivery::Delivered || Van->BestMargin < Van->SecondsLeft)
        {
            Fail(TEXT("delivery result"));
            return;
        }
        UE_LOG(LogTemp, Display, TEXT("PORT route %s passed in %.2fs"), Run == 0 ? TEXT("warehouses") : TEXT("quay"),
               APortVan::SailingTime - Van->SecondsLeft);
        Record = Van->BestMargin;
        Enter(EStep::Restart);
    }
    else if (Step == EStep::Restart)
    {
        Key(PC, EKeys::R, Frames <= 2);
        if (Frames < 6)
            return;
        if (Van->Delivery != EDelivery::Pickup || FVector::Dist(Pos, Origin) > 2.f || Van->Speed != 0 ||
            Van->SecondsLeft != APortVan::SailingTime || Van->BestMargin != Record)
        {
            Fail(TEXT("retry failed to restore start"));
            return;
        }
        ++Run;
        Enter(Run <= 2 ? EStep::Pickup : (Run == 3 ? EStep::FreeRoam : EStep::Finish));
    }
    else if (Step == EStep::Collision)
    {
        const bool Reverse = bCheckedWall && !bReversed;
        Key(PC, EKeys::W, !Reverse);
        Key(PC, EKeys::S, Reverse);
        if (Reverse && Pos.X < 1800 && Van->Speed < -200)
        {
            bReversed = true;
            UE_LOG(LogTemp, Display, TEXT("PORT reversed clear of warehouse"));
        }
        if (Age > 8 && !bCheckedWall)
        {
            if (Pos.X < 1800 || Pos.X > 2440 || FMath::Abs(Van->Speed) > 30)
            {
                Fail(TEXT("warehouse collision"));
                return;
            }
            bCheckedWall = true;
            UE_LOG(LogTemp, Display, TEXT("PORT warehouse collision held at %.0f cm"), Pos.X);
        }
        if (Van->Delivery == EDelivery::Missed)
        {
            Release(PC);
            Photo(TEXT("05-missed"));
            Enter(EStep::Missed);
        }
    }
    else if (Step == EStep::Missed && Age > .6f)
    {
        if (!bCheckedWall || !bReversed || Van->SecondsLeft != 0 || Van->BestMargin != Record)
        {
            Fail(TEXT("timeout state"));
            return;
        }
        Enter(EStep::Restart);
    }
    else if (Step == EStep::FreeRoam)
    {
        Key(PC, EKeys::Up, true);
        if (Pos.X > 1200)
        {
            Release(PC);
            if (Van->Delivery != EDelivery::Pickup || Van->SecondsLeft != APortVan::SailingTime)
            {
                Fail(TEXT("exploration started the timer before pickup"));
                return;
            }
            UE_LOG(LogTemp, Display, TEXT("PORT free exploration and manual retry"));
            Enter(EStep::Restart);
        }
    }
    else if (Step == EStep::Finish && Age > .5f)
    {
        UE_LOG(LogTemp, Display, TEXT("PORT_DRIVE_TEST PASS"));
        FPlatformMisc::RequestExitWithStatus(false, 0, TEXT("PortDriveCheck complete"));
        SetActorTickEnabled(false);
    }
}
