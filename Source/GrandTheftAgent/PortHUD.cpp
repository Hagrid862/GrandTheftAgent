#include "PortGame.h"
#include "PortPerson.h"
#include "PortText.h"
#include "PortVan.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Texture2D.h"

namespace
{
FString HUDText(const TCHAR *Key)
{
    return PortText::UI(Key).ToString();
}
}

void APortHUD::BeginPlay()
{
    Super::BeginPlay();
    Portraits = LoadObject<UTexture2D>(nullptr, TEXT("/Game/Port/T_DockPortraits.T_DockPortraits"));
}

void APortHUD::DrawHUD()
{
    Super::DrawHUD();
    auto *G = GetWorld()->GetAuthGameMode<APortGame>();
    auto *PC = GetOwningPlayerController();
    if (!Canvas || !PC || !PC->GetPawn() || !G || !G->Iga || !GEngine)
        return;
    const float S = FMath::Min(Canvas->SizeX / 1280.f, Canvas->SizeY / 800.f), W = Canvas->SizeX / S,
                H = Canvas->SizeY / S;
    const FLinearColor Ink(.014, .025, .033, .95), White(.98, .95, .86), Yellow(1, .70, .22), Blue(.40, .83, .94),
        Pale(.72, .79, .80);
    UFont *Font = GEngine->GetMediumFont();
    auto Rect = [&](float X, float Y, float Width, float Height, FLinearColor C) {
        DrawRect(C, X * S, Y * S, Width * S, Height * S);
    };
    auto Text = [&](const FString &T, float X, float Y, float Size, FLinearColor C) {
        DrawText(T, C, X * S, Y * S, Font, Size * S);
    };
    auto WidthOf = [&](const FString &T, float Size) {
        float Width, Height;
        GetTextSize(T, Width, Height, Font, Size);
        return Width;
    };
    auto Wrap = [&](const FString &T, float Max, float Size) {
        TArray<FString> Words, Lines;
        T.ParseIntoArrayWS(Words);
        FString Row;
        for (const FString &Word : Words)
        {
            const FString Candidate = Row.IsEmpty() ? Word : Row + TEXT(" ") + Word;
            if (!Row.IsEmpty() && WidthOf(Candidate, Size) > Max)
            {
                Lines.Add(Row);
                Row = Word;
            }
            else
                Row = Candidate;
        }
        if (!Row.IsEmpty())
            Lines.Add(Row);
        return Lines;
    };
    const bool End = G->InGroblaMission();
    const FString Chapter = HUDText(End ? TEXT("Chapter.TwoDoorNumbers") : TEXT("Chapter.DeadShift"));
    const FString Objective = G->Talking() ? HUDText(TEXT("Character.Iga")) : G->Objective();
    const FString Language = HUDText(TEXT("Controls.Language"));
    const TCHAR *NoteKey = nullptr;
    if (!G->Talking())
    {
        switch (G->Chapter)
        {
        case EChapter::Ledger:
            NoteKey = TEXT("Note.Ledger");
            break;
        case EChapter::Choose:
            NoteKey = TEXT("Note.Choose");
            break;
        case EChapter::Keys:
            NoteKey = TEXT("Note.Keys");
            break;
        case EChapter::Home:
        case EChapter::OnAir:
            switch (G->Appeal)
            {
            case EAppeal::Window:
                NoteKey = G->Chapter == EChapter::Home ? TEXT("Note.WindowHome") : TEXT("Note.WindowOnAir");
                break;
            case EAppeal::Address:
                NoteKey = TEXT("Note.Address");
                break;
            case EAppeal::Submit:
                NoteKey = TEXT("Note.Submit");
                break;
            case EAppeal::Filed:
                NoteKey = TEXT("Note.Filed");
                break;
            default:
                NoteKey = G->Chapter == EChapter::Home ? TEXT("Note.Home") : TEXT("Note.OnAir");
                break;
            }
            break;
        default:
            break;
        }
    }
    const FString Note = NoteKey ? HUDText(NoteKey) : FString();
    const float LanguageWidth = WidthOf(Language, 1.f);
    const float CardWidth = FMath::Max(480.f, 36.f + FMath::Max3(WidthOf(Chapter, 1.04f) + 32.f + LanguageWidth,
                                                                 WidthOf(Objective, 1.65f), WidthOf(Note, .90f)));
    Rect(25, 23, CardWidth, G->Talking() ? 73 : 99, Ink);
    Rect(25, 23, 5, G->Talking() ? 73 : 99, Yellow);
    Text(Chapter, 43, 32, 1.04, Yellow);
    Text(Language, 25 + CardWidth - 18 - LanguageWidth, 32, 1.f, White);
    Text(Objective, 43, 58, 1.65, White);
    if (!G->Talking() || G->Scene == EScene::Offer)
    {
        const FString Link = HUDText(TEXT("Rehearsal.Enter"));
        const float Top = G->Talking() ? 100.f : 126.f;
        Rect(25, Top, WidthOf(Link, 1.f) + 32, 26, Ink);
        Text(Link, 41, Top + 4, 1.f, Blue);
    }
    if (!Note.IsEmpty())
        Text(Note, 43, 98, .90, Pale);
    if (G->Talking())
    {
        const FSpokenLine Line = G->CurrentLine();
        const float Width = FMath::Min(W - 60.f, 1000.f), X = (W - Width) / 2;
        constexpr float PortraitSize = 138;
        const bool ShowPortrait =
            Portraits && FCString::Strcmp(Line.Who, TEXT("BASIA")) && FCString::Strcmp(Line.Who, TEXT("WAGOWNIA"));
        const float Column = ShowPortrait ? PortraitSize + 27 : 26;
        const auto Lines = Wrap(Line.Words, Width - Column - 24, 1.72);
        const float Height = 112 + Lines.Num() * 29, Y = H - Height - 26;
        Rect(X, Y, Width, Height, Ink);
        Rect(X, Y, 5, Height, Yellow);
        if (ShowPortrait)
        {
            const FString Who = Line.Who;
            const int32 Index = Who == TEXT("IGA") ? 0 : Who == TEXT("KORDA") ? 1 : Who == TEXT("ALA") ? 2 : 3;
            const float ArtY = Y + (Height - PortraitSize) / 2;
            DrawTexture(Portraits, (X + 7) * S, ArtY * S, PortraitSize * S, PortraitSize * S, (Index % 2) * .5f + .002f,
                        (Index / 2) * .5f + .002f, .496f, .496f, FLinearColor::White, BLEND_Opaque);
        }
        const bool PhoneCall = (G->Scene == EScene::Offer && G->Page == 0) || G->Scene == EScene::Unlock;
        const FString Speaker = PhoneCall ? HUDText(TEXT("Speaker.Phone"))
                                : FCString::Strcmp(Line.Who, TEXT("WAGOWNIA")) == 0 ? HUDText(TEXT("Speaker.WeighHouse"))
                                                                                   : FString(Line.Who);
        Text(Speaker, X + Column, Y + 12, 1.25, Yellow);
        for (int i = 0; i < Lines.Num(); ++i)
            Text(Lines[i], X + Column, Y + 44 + i * 29, 1.72, White);
        const bool Choice = G->Scene == EScene::Korda || G->Scene == EScene::Radio;
        const FString Next = HUDText(Choice && G->LastLine() ? TEXT("Dialogue.HandOver")
                                : G->Scene == EScene::Unlock ? TEXT("Dialogue.OpenDoor") : TEXT("Dialogue.Continue"));
        Text(Next, X + Column, Y + Height - 37, 1.14, White);
        if (Choice)
            Text(HUDText(TEXT("Dialogue.WalkAway")), X + Column + WidthOf(Next, 1.14f) + 30, Y + Height - 37, 1.12, Pale);
        const FString Voice = HUDText(G->bVoice ? TEXT("Dialogue.Mute") : TEXT("Dialogue.Unmute"));
        Text(Voice, X + Width - 24 - WidthOf(Voice, 1.f), Y + Height - 37, 1.0, Pale);
    }
    else
    {
        const FVector Player = PC->GetPawn()->GetActorLocation();
        const bool Expanded = PC->IsInputKeyDown(EKeys::Tab);
        const float Zoom = Expanded ? 3.15f : 1.f;
        const float MX = Expanded ? (W - 208 * Zoom) / 2 : 27, MY = Expanded ? (H - 158 * Zoom) / 2 : H - 211;
        Rect(MX, MY, 208 * Zoom, 158 * Zoom, Ink);
        auto Map = [&](FVector Pos) {
            return FVector2D(MX + (52 + Pos.Y * .0079) * Zoom, MY + (117 - Pos.X * .00615) * Zoom);
        };
        auto CanalA = Map({14100, 5700, 0}), CanalB = Map({-1700, 8500, 0});
        Rect(CanalA.X, CanalA.Y, CanalB.X - CanalA.X, CanalB.Y - CanalA.Y, FLinearColor(.035, .18, .23));
        auto Road = [&](const TArray<FVector> &Points) {
            for (int i = 1; i < Points.Num(); ++i)
            {
                auto A = Map(Points[i - 1]), B = Map(Points[i]);
                DrawLine(A.X * S, A.Y * S, B.X * S, B.Y * S, Pale, 2 * S);
            }
        };
        Road({{0, 0, 0}, {1580, 2080, 0}, {5310, 2080, 0}, {6750, 760, 0}, {8950, 760, 0}, {11740, 0, 0}});
        Road({{0, 0, 0}, {1600, -3480, 0}, {9050, -3480, 0}, {11740, 0, 0}});
        Road({{1700, 2080, 0}, {1700, 13400, 0}, {11900, 13400, 0}, {11900, 2850, 0}, {13020, 1450, 0}, {11900, 0, 0}});
        Road({{1700, 9600, 0}, {11900, 9600, 0}});
        if (Expanded)
        {
            Text(HUDText(TEXT("Map.BasinSeven")), MX + 34, MY + 58, .96, Yellow);
            Text(HUDText(TEXT("Map.Grobla")), MX + 409, MY + 58, .96, Blue);
            auto BridgeLabel = [&](FVector Where, const TCHAR *Key) {
                const FVector2D Bridge = Map(Where);
                const FString Label = HUDText(Key);
                const float Width = WidthOf(Label, 1.f);
                const float X = Bridge.X - Width / 2;
                Rect(X - 4, Bridge.Y + 3, Width + 8, 20, Ink);
                Text(Label, X, Bridge.Y + 5, 1.f, Blue);
            };
            BridgeLabel({11900, 7100, 0}, TEXT("Map.WeighHouseBridge"));
            BridgeLabel({1700, 7100, 0}, TEXT("Map.SaltBridge"));
        }
        auto Mark = [&](FVector Where, const TCHAR *Badge, const TCHAR *NameKey, FLinearColor C, bool WorldMarker = true) {
            auto Dot = Map(Where);
            Rect(Dot.X - 7, Dot.Y - 7, 15, 15, Ink);
            Text(Badge, Dot.X - 5, Dot.Y - 8, .95, C);
            FVector2D Seen;
            if (WorldMarker && !Expanded && PC->ProjectWorldLocationToScreen(Where + FVector(0, 0, 120), Seen))
            {
                Seen /= S;
                if (Seen.X > 90 && Seen.X < W - 90 && Seen.Y > 130 && Seen.Y < H - 105)
                {
                    const int Metres = FMath::RoundToInt32(FVector::Dist2D(Player, Where) / 100.);
                    const FString Label = FText::Format(PortText::UI(TEXT("Marker.Distance")), PortText::UI(NameKey),
                                                        FText::AsNumber(Metres)).ToString();
                    const float TW = WidthOf(Label, 1.05f);
                    const float Left = FMath::Clamp(float(Seen.X) - TW / 2, 14.f, W - TW - 14.f);
                    Rect(Left - 7, Seen.Y - 4, TW + 14, 24, Ink);
                    Text(Label, Left, Seen.Y, 1.05, C);
                }
            }
        };
        if (!G->Driving())
            Mark(G->Van->GetActorLocation(), TEXT("F"), TEXT("Marker.Van"), Pale,
                 FVector::DistSquared2D(Player, G->Van->GetActorLocation()) < FMath::Square(1800.));
        if (G->Chapter == EChapter::Ledger)
            Mark(G->Ala->GetActorLocation(), TEXT("A"), TEXT("Marker.Ala"), Yellow);
        if (G->Chapter == EChapter::Choose)
        {
            Mark(G->Korda->GetActorLocation(), TEXT("K"), TEXT("Marker.Korda"), Yellow);
            Mark(G->Rysa->GetActorLocation(), TEXT("R"), TEXT("Marker.Radio"), Blue);
        }
        if (G->Chapter == EChapter::Keys)
            Mark(APortGame::Garage, TEXT("W"), TEXT("Marker.Shop"), Yellow);
        if (End && G->Appeal != EAppeal::Filed)
            Mark(G->AppealTarget(), G->Appeal == EAppeal::Address ? TEXT("B") : TEXT("O"),
                 G->Appeal == EAppeal::Address ? TEXT("Marker.Clock") : TEXT("Marker.Appeals"), Blue);
        auto Dot = Map(Player);
        Rect(Dot.X - 3, Dot.Y - 3, 7, 7, FLinearColor::White);
        Text(HUDText(Expanded ? TEXT("Map.Title") : TEXT("Map.Show")), MX + 12, MY + 5, .88, Yellow);
        const TCHAR *Legend = End ? (G->Appeal == EAppeal::Filed ? TEXT("Map.Receipt")
                                     : G->Appeal == EAppeal::Address ? TEXT("Map.Clock") : TEXT("Map.WeighHouse"))
                              : G->Chapter == EChapter::Choose ? TEXT("Map.Choice")
                              : G->Chapter == EChapter::Ledger ? TEXT("Map.Ala") : TEXT("Map.Shop");
        Text(HUDText(Legend), MX + 12, MY + 158 * Zoom - 25, .94, White);
        const FString Prompt = G->Prompt();
        if (!Prompt.IsEmpty())
        {
            const float TW = WidthOf(Prompt, 1.43f);
            Rect((W - TW) / 2 - 15, H - 111, TW + 30, 46, Ink);
            Text(Prompt, (W - TW) / 2, H - 101, 1.43, Yellow);
        }
        Rect(25, H - 46, W - 50, 31, Ink);
        Text(HUDText(G->Driving() ? TEXT("Controls.Drive") : TEXT("Controls.Walk")), 39, H - 40, 1.02, White);
        const FString Restart = HUDText(G->Appeal == EAppeal::Filed ? TEXT("Controls.Replay") : TEXT("Controls.Restart"));
        Text(Restart, W - 39 - WidthOf(Restart, 1.f), H - 40, 1.0, Pale);
        if (G->Chapter == EChapter::OnAir && G->Appeal == EAppeal::Window && !Expanded)
        {
            Rect(W - 440, 23, 415, 80, Ink);
            Text(HUDText(TEXT("Radio.Station")), W - 425, 30, 1.10, Blue);
            Text(HUDText(TEXT("Radio.Death")), W - 425, 55, 1.2, White);
            Text(HUDText(TEXT("Radio.Signature")), W - 425, 77, 1.2, White);
        }
    }
    if (G->bConfirmRehearsalSwitch && !G->Talking())
    {
        const auto Lines = Wrap(HUDText(TEXT("Rehearsal.Confirm")), W - 160, 1.2);
        const float Height = 38 + Lines.Num() * 27;
        const float X = 60, Y = (H - Height) / 2;
        Rect(X, Y, W - 120, Height, Ink);
        Rect(X, Y, 5, Height, Yellow);
        for (int32 Index = 0; Index < Lines.Num(); ++Index)
            Text(Lines[Index], X + 24, Y + 16 + Index * 27, 1.2, White);
    }
    if (G->Scene == EScene::Ledger && G->Page >= 1)
    {
        const FString Location = HUDText(TEXT("Ledger.Location")), Signature = HUDText(TEXT("Ledger.Signature"));
        const float Width = FMath::Max3(307.f, WidthOf(Location, .96f) + 30.f, WidthOf(Signature, 1.17f) + 30.f);
        const float X = (W - Width) / 2;
        Rect(X, 130, Width, 142, FLinearColor(.9, .83, .65, .98));
        Text(Location, X + 15, 143, .96, Ink);
        Text(HUDText(TEXT("Ledger.Title")), X + 15, 165, 1.45, Ink);
        Rect(X + 15, 198, Width - 30, 2, Ink);
        Text(HUDText(TEXT("Ledger.Entry")), X + 15, 207, 1.2, Ink);
        Text(Signature, X + 15, 238, 1.17, Ink);
    }
}
