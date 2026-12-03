#include "PortGame.h"
#include "PortPerson.h"
#include "PortVan.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Texture2D.h"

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
    auto Wrap = [&](const FString &T, float Max, float Size) {
        TArray<FString> Words, Lines;
        T.ParseIntoArrayWS(Words);
        FString Row;
        for (const FString &Word : Words)
        {
            const FString Candidate = Row.IsEmpty() ? Word : Row + TEXT(" ") + Word;
            float TW, TH;
            GetTextSize(Candidate, TW, TH, Font, Size);
            if (!Row.IsEmpty() && TW > Max)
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
    const bool End = G->Chapter == EChapter::Home || G->Chapter == EChapter::OnAir;
    Rect(25, 23, 480, G->Talking() ? 73 : 99, Ink);
    Rect(25, 23, 5, G->Talking() ? 73 : 99, Yellow);
    Text(End ? TEXT("GŁĘBIA 2123    /    DWIE TABLICZKI") : TEXT("GŁĘBIA 2123    /    MARTWA ZMIANA"), 43, 32, 1.04,
         Yellow);
    Text(G->Talking() ? FString(TEXT("Iga Lis  •  mechaniczka portowa")) : G->Objective(), 43, 58, 1.65, White);
    if (!G->Talking())
    {
        FString Note;
        switch (G->Chapter)
        {
        case EChapter::Ledger:
            Note = TEXT("Korda chce księgę wypłat. Szukaj biura kadr przy hali 03.");
            break;
        case EChapter::Choose:
            Note = TEXT("Korda ma klucze. Radio Rysa chce ujawnić listę.");
            break;
        case EChapter::Keys:
            Note = TEXT("Masz klucze Kordy. Wróć do garażu przy starcie.");
            break;
        case EChapter::Home:
            Note = TEXT("Księga została u Kordy. Brama warsztatu jest otwarta.");
            break;
        case EChapter::OnAir:
            Note = TEXT("Lista poszła na antenę. Klucze nadal ma Korda.");
            break;
        default:
            break;
        }
        if (End)
        {
            if (G->Appeal == EAppeal::Window)
                Note = G->Chapter == EChapter::Home ? TEXT("Warsztat jest twój. Basia dzwoni z Grobli.")
                                                    : TEXT("Ala zeznała w radiu. Basia czeka na Grobli.");
            if (G->Appeal == EAppeal::Address)
                Note = TEXT("Basia prosi o numer na blasze pod czytnikiem.");
            if (G->Appeal == EAppeal::Submit)
                Note = TEXT("Lokal B-14. Czytnik przypisał pustą suszarnię B-41.");
            if (G->Appeal == EAppeal::Filed)
                Note = TEXT("Wniosek przyjęty. Możesz zostać w mieście.");
        }
        Text(Note, 43, 98, .90, Pale);
    }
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
        Text(PhoneCall ? TEXT("IGA LIS    /    TELEFON DO KLIENTKI") : Line.Who, X + Column, Y + 12, 1.25, Yellow);
        for (int i = 0; i < Lines.Num(); ++i)
            Text(Lines[i], X + Column, Y + 44 + i * 29, 1.72, White);
        const bool Choice = G->Scene == EScene::Korda || G->Scene == EScene::Radio;
        const TCHAR *Next = Choice && G->LastLine()      ? TEXT("E   Oddaj księgę")
                            : G->Scene == EScene::Unlock ? TEXT("E   Podnieś bramę")
                                                         : TEXT("E   Dalej");
        Text(Next, X + Column, Y + Height - 37, 1.14, White);
        if (Choice)
            Text(TEXT("Backspace   Odejdź z księgą"), X + Column + 195, Y + Height - 37, 1.12, Pale);
        Text(G->bVoice ? TEXT("V   Wycisz głos") : TEXT("V   Włącz głos"), X + Width - 160, Y + Height - 37, 1.0, Pale);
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
            Text(TEXT("BASEN SIEDEM"), MX + 34, MY + 58, .96, Yellow);
            Text(TEXT("GROBLA"), MX + 409, MY + 58, .96, Blue);
            const auto NorthBridge = Map({11900, 7100, 0});
            const auto SouthBridge = Map({1700, 7100, 0});
            Text(TEXT("7   Most Wagi"), NorthBridge.X - 37, NorthBridge.Y + 5, .88, Blue);
            Text(TEXT("LIS   Most Solny"), SouthBridge.X - 37, SouthBridge.Y + 5, .88, Blue);
        }
        auto Mark = [&](FVector Where, const TCHAR *Badge, const TCHAR *Name, FLinearColor C, bool WorldMarker = true) {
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
                    FString Label = FString::Printf(TEXT("%s   %d m"), Name, Metres);
                    float TW, TH;
                    GetTextSize(Label, TW, TH, Font, 1.05);
                    Rect(Seen.X - TW / 2 - 7, Seen.Y - 4, TW + 14, 24, Ink);
                    Text(Label, Seen.X - TW / 2, Seen.Y, 1.05, C);
                }
            }
        };
        if (!G->Driving())
            Mark(G->Van->GetActorLocation(), TEXT("F"), TEXT("Furgon Igi"), Pale,
                 FVector::DistSquared2D(Player, G->Van->GetActorLocation()) < FMath::Square(1800.));
        if (G->Chapter == EChapter::Ledger)
            Mark(G->Ala->GetActorLocation(), TEXT("A"), TEXT("Ala / hala 03"), Yellow);
        if (G->Chapter == EChapter::Choose)
        {
            Mark(G->Korda->GetActorLocation(), TEXT("K"), TEXT("Korda / brama 7"), Yellow);
            Mark(G->Rysa->GetActorLocation(), TEXT("R"), TEXT("Radio Rysa"), Blue);
        }
        if (G->Chapter == EChapter::Keys)
            Mark(APortGame::Garage, TEXT("W"), TEXT("Warsztat Lis"), Yellow);
        if (End && G->Appeal != EAppeal::Filed)
            Mark(G->AppealTarget(), G->Appeal == EAppeal::Address ? TEXT("B") : TEXT("O"),
                 G->Appeal == EAppeal::Address ? TEXT("B-14 / zegar") : TEXT("Wagownia / odwołania"), Blue);
        auto Dot = Map(Player);
        Rect(Dot.X - 3, Dot.Y - 3, 7, 7, FLinearColor::White);
        Text(Expanded ? TEXT("GŁĘBIA  /  PLAN ULIC") : TEXT("Tab   Plan ulic"), MX + 12, MY + 5, .88, Yellow);
        Text(End                              ? (G->Appeal == EAppeal::Filed     ? TEXT("G-014   Wniosek przyjęty")
                                                 : G->Appeal == EAppeal::Address ? TEXT("B   Klatka pod zegarem")
                                                                                 : TEXT("O   Wagownia"))
             : G->Chapter == EChapter::Choose ? TEXT("K  Korda       R  Radio")
             : G->Chapter == EChapter::Ledger ? TEXT("A  Ala, hala 03")
                                              : TEXT("W  Warsztat Lis"),
             MX + 12, MY + 158 * Zoom - 25, .94, White);
        const FString Prompt = G->Prompt();
        if (!Prompt.IsEmpty())
        {
            float TW, TH;
            GetTextSize(Prompt, TW, TH, Font, 1.43);
            Rect((W - TW) / 2 - 15, H - 111, TW + 30, 46, Ink);
            Text(Prompt, (W - TW) / 2, H - 101, 1.43, Yellow);
        }
        Rect(25, H - 46, W - 50, 31, Ink);
        Text(G->Driving()
                 ? TEXT("WASD / strzałki   Jazda       Spacja   Hamulec       F   Wysiądź po zatrzymaniu")
                 : TEXT("WASD   Ruch       Mysz   Rozglądaj się       Shift   Bieg       F   Furgon       E   Rozmowa"),
             39, H - 40, 1.02, White);
        Text(G->Appeal == EAppeal::Filed ? TEXT("R   Zagraj ponownie     Esc   Wyjdź")
                                         : TEXT("R   Od początku     Esc   Wyjdź"),
             W - 265, H - 40, 1.0, Pale);
        if (G->Chapter == EChapter::OnAir && G->Appeal == EAppeal::Window && !Expanded)
        {
            Rect(W - 440, 23, 415, 80, Ink);
            Text(TEXT("●  RADIO RYSA     88,7 FM"), W - 425, 30, 1.10, Blue);
            Text(TEXT("Jan Lis zmarł osiem miesięcy temu."), W - 425, 55, 1.2, White);
            Text(TEXT("Wczoraj znów podpisał listę płac."), W - 425, 77, 1.2, White);
        }
    }
    if (G->Scene == EScene::Ledger && G->Page >= 1)
    {
        const float X = (W - 307) / 2;
        Rect(X, 130, 307, 142, FLinearColor(.9, .83, .65, .98));
        Text(TEXT("ZAKŁAD PORTOWY   /   HALA 03"), X + 15, 143, .96, Ink);
        Text(TEXT("LISTA WYPŁAT"), X + 15, 165, 1.45, Ink);
        Rect(X + 15, 198, 276, 2, Ink);
        Text(TEXT("WCZORAJ     /     JAN LIS"), X + 15, 207, 1.2, Ink);
        Text(TEXT("280,00 zł      Podpis: J. Lis"), X + 15, 238, 1.17, Ink);
    }
}
