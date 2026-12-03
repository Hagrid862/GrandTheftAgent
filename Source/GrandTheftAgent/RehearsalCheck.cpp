#include "RehearsalCheck.h"
#include "RehearsalGame.h"
#include "PortPerson.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Engine.h"

ARehearsalCheck::ARehearsalCheck()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.TickGroup = TG_PostPhysics;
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
    auto ValidEnd = [&]{
        return Game->Progress.Step == ERehearsalStep::Done && Game->HasBusArrived() && !Game->bSaveWarning &&
               Game->Progress.Choice == (Mic ? EMajaChoice::Speak : EMajaChoice::Quiet) &&
               Game->Maja->IsHidden() == !Mic && FVector::Dist2D(Game->Board->GetActorLocation(), Game->Socket) < 70;
    };
    if (FParse::Param(FCommandLine::Get(), TEXT("EwaResume"))) { Finish(ValidEnd()); return; }
    Age += D;
    if (Age > 100 || RehearsalSave::Path().IsEmpty()) { Finish(false); return; }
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
        const FKey Button = Game->Choosing() && Mic ? EKeys::F : EKeys::E;
        Key(Button, true); Key(Button, false);
        return;
    }
    if (Game->Progress.Step == ERehearsalStep::Done)
    {
        if (Game->HasBusArrived()) Finish(ValidEnd());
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
