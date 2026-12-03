#include "EwaEntryCheck.h"
#include "PortGame.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMisc.h"
#include "InputCoreTypes.h"
#include "InputKeyEventArgs.h"

AEwaEntryCheck::AEwaEntryCheck()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.TickGroup = TG_PostPhysics;
}

void AEwaEntryCheck::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    auto *Game = GetWorld()->GetAuthGameMode<APortGame>();
    auto *PC = GetWorld()->GetFirstPlayerController();
    if (!Game || !Game->Iga || !PC || !GEngine->GameViewport)
        return;

    if (!bSent)
    {
        if (Game->Chapter != EChapter::Offer || Game->Scene != EScene::Offer)
        {
            UE_LOG(LogTemp, Error, TEXT("EWA_ENTRY_Q FAIL: expected the opening Waterline scene"));
            FPlatformMisc::RequestExitWithStatus(false, 1, TEXT("Ewa entry precondition failed"));
            return;
        }
        const FInputKeyEventArgs Press(GEngine->GameViewport->Viewport, FInputDeviceId::CreateFromInternalId(0),
                                       EKeys::Q, IE_Pressed, 1.f, false, FPlatformTime::Cycles64());
        PC->InputKey(Press);
        const FInputKeyEventArgs Release(GEngine->GameViewport->Viewport, FInputDeviceId::CreateFromInternalId(0),
                                         EKeys::Q, IE_Released, 0.f, false, FPlatformTime::Cycles64());
        PC->InputKey(Release);
        bSent = true;
        UE_LOG(LogTemp, Display, TEXT("EWA_ENTRY_Q SENT from=/Game/Port/L_Quayside"));
        return;
    }

    Age += DeltaSeconds;
    if (Age > 12.f)
    {
        UE_LOG(LogTemp, Error, TEXT("EWA_ENTRY_Q FAIL: the opening map did not change"));
        FPlatformMisc::RequestExitWithStatus(false, 1, TEXT("Ewa entry did not change map"));
    }
}
