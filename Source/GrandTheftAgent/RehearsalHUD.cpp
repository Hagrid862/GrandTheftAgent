#include "RehearsalGame.h"
#include "RehearsalHUDLayout.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"

RehearsalHUD::FPanel::FPanel(FCanvas &Canvas, FIntPoint Viewport, TConstArrayView<FPanelField> Fields, bool bAtBottom)
{
    // Keep the normal font size on narrow windows while leaving room for both panels on short ones.
    Scale = FMath::Min3(FMath::Clamp(Viewport.X / 1280.f, 1.f, 1.6f), Viewport.X / 320.f, Viewport.Y / 320.f);
    TextInset = 14 * Scale;
    Position.X = 24 * Scale;
    Size.X = Viewport.X - 2 * Position.X;
    const float PaddingY = 10 * Scale;
    float Bottom = PaddingY;
    TArray<FWrappedStringElement> Wrapped;
    for (const FPanelField &Field : Fields)
    {
        if (Field.Text.IsEmpty())
            continue;
        FTextSizingParameters Params(Field.Font, Scale, Scale);
        Params.DrawXL = Size.X - 2 * TextInset;
        Wrapped.Reset();
        Canvas.WrapString(Params, 0, Field.Text, Wrapped);
        for (int32 Index = 0; Index < Wrapped.Num(); ++Index)
        {
            if (!Lines.IsEmpty())
                Bottom += (Index == 0 ? 8.f : 2.f) * Scale;
            auto &Row = Wrapped[Index];
            Lines.Add({{MoveTemp(Row.Value), Field.Font, Field.Color}, Bottom});
            Bottom += Row.LineExtent.Y;
        }
    }
    Size.Y = Bottom + PaddingY;
    Position.Y = bAtBottom ? Viewport.Y - 18 * Scale - Size.Y : 24 * Scale;
}

FBox2D RehearsalHUD::FPanel::DrawLine(UCanvas &Canvas, const FLine &Line) const
{
    const FVector2D Origin = Position + FVector2D(TextInset, Line.OffsetY);
    FCanvasTextStringViewItem Item(Origin, Line.Field.Text, Line.Field.Font, Line.Field.Color);
    Item.Scale = FVector2D(Scale, Scale);
    Canvas.DrawItem(Item);
    return FBox2D(Origin, Origin + Item.DrawnSize);
}

void ARehearsalHUD::DrawHUD()
{
    Super::DrawHUD();
    const auto *Game = GetWorld()->GetAuthGameMode<ARehearsalGame>();
    if (!Canvas || !Canvas->Canvas || Canvas->SizeX <= 0 || Canvas->SizeY <= 0 || !Game ||
        (!Game->bReady && !Game->bSetupFailed))
        return;

    using namespace RehearsalHUD;
    const FIntPoint Viewport(Canvas->SizeX, Canvas->SizeY);
    const FLinearColor Background(.025f, .045f, .06f, .95f), Gold(1, .78f, .43f);
    UFont *Small = GEngine->GetSmallFont(), *Medium = GEngine->GetMediumFont();
    auto Text = [](const TCHAR *Key) { return ARehearsalGame::Text(Key); };
    auto DrawPanel = [&](TConstArrayView<FPanelField> Fields, bool bAtBottom = false)
    {
        const FPanel Panel(*Canvas->Canvas, Viewport, Fields, bAtBottom);
        DrawRect(Background, Panel.Position.X, Panel.Position.Y, Panel.Size.X, Panel.Size.Y);
        for (const FLine &Line : Panel.Lines)
            Panel.DrawLine(*Canvas, Line);
    };

    if (Game->bSetupFailed)
    {
        DrawPanel({{Text(TEXT("Setup.Unavailable")), Small, FLinearColor::White}, {Text(TEXT("Setup.Return")), Small, Gold}});
        return;
    }
    DrawPanel({{Text(Game->Objective()), Medium, FLinearColor::White}, {Text(TEXT("Controls")), Small, Gold},
               {Game->bSaveWarning ? Text(TEXT("Save.Warning")) : FString(), Small, FLinearColor::Yellow}});
    if (Game->Scene == ERehearsalScene::None)
    {
        if (const TCHAR *Prompt = Game->Prompt())
            DrawPanel({{Text(Prompt), Medium, FLinearColor::White}}, true);
        return;
    }
    const FString Hint = Game->Choosing() ? Text(TEXT("Choice")) :
                         Game->Scene == ERehearsalScene::Replay ? Text(TEXT("Replay.Hint")) : Text(TEXT("Continue"));
    DrawPanel({{Game->Speaker(), Small, Gold}, {Game->Line(), Medium, FLinearColor::White}, {Hint, Small, Gold}}, true);
}
