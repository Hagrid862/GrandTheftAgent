#include "RehearsalGame.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"

void ARehearsalHUD::DrawHUD()
{
    Super::DrawHUD();
    const auto* Game = GetWorld()->GetAuthGameMode<ARehearsalGame>();
    if (!Canvas || !Game || (!Game->bReady && !Game->bSetupFailed))
        return;
    const float S = FMath::Clamp(Canvas->SizeX / 1280.f, .65f, 1.6f);
    const float X = 24 * S, W = Canvas->SizeX - X * 2;
    const FLinearColor Panel(.025f, .045f, .06f, .95f);
    const FLinearColor Gold(1, .78f, .43f);
    auto Text = [&](const TCHAR* Key) { return ARehearsalGame::Text(Key); };
    DrawRect(Panel, X, X, W, 78 * S);
    if (Game->bSetupFailed)
    {
        DrawText(Text(TEXT("Setup.Unavailable")), FLinearColor::White, X + 14*S, X + 8*S,
                 GEngine->GetSmallFont(), S);
        DrawText(Text(TEXT("Setup.Return")), Gold, X + 14*S, X + 42*S, GEngine->GetSmallFont(), S);
        return;
    }
    DrawText(Text(Game->Objective()), FLinearColor::White, X + 14*S, X + 10*S, GEngine->GetMediumFont(), S);
    DrawText(Text(TEXT("Controls")), Gold, X + 14*S, X + 44*S, GEngine->GetSmallFont(), S);
    if (Game->bSaveWarning)
        DrawText(Text(TEXT("Save.Warning")), FLinearColor::Yellow, X, X+86*S, GEngine->GetSmallFont(), S);
    const TCHAR* Prompt = Game->Prompt();
    if (Game->Scene == ERehearsalScene::None && !Prompt)
        return;
    const float Y = Canvas->SizeY - 112 * S;
    DrawRect(Panel, X, Y, W, 94 * S);
    if (Game->Scene == ERehearsalScene::None)
    {
        DrawText(Text(Prompt), FLinearColor::White, X+14*S, Y+30*S, GEngine->GetMediumFont(), S);
        return;
    }
    DrawText(Game->Speaker(), Gold, X+14*S, Y+7*S, GEngine->GetSmallFont(), S);
    DrawText(Game->Line(), FLinearColor::White, X+14*S, Y+29*S, GEngine->GetMediumFont(), S);
    const FString Hint = Game->Choosing() ? Text(TEXT("Choice")) :
                         Game->Scene == ERehearsalScene::Replay ? Text(TEXT("Replay.Hint")) : Text(TEXT("Continue"));
    DrawText(Hint, Gold, X+14*S, Y+62*S, GEngine->GetSmallFont(), S);
}
