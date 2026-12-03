#include "PortGame.h"
#include "PortVan.h"
#include "PortDriveCheck.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "GameFramework/PlayerController.h"

APortGame::APortGame()
{
    DefaultPawnClass = APortVan::StaticClass();
    HUDClass = APortHUD::StaticClass();
}

void APortGame::BeginPlay()
{
    Super::BeginPlay();
#if !UE_BUILD_SHIPPING
    if (FParse::Param(FCommandLine::Get(), TEXT("PortDriveTest")))
        GetWorld()->SpawnActor<APortDriveCheck>();
#endif
}

void APortHUD::DrawHUD()
{
    Super::DrawHUD();
    const APortVan *Van = Cast<APortVan>(GetOwningPawn());
    if (!Canvas || !Van || !GEngine)
        return;
    const float S = FMath::Min(Canvas->SizeX / 1280.f, Canvas->SizeY / 800.f);
    const float W = Canvas->SizeX / S, H = Canvas->SizeY / S;
    const FLinearColor Ink(.024f, .057f, .072f, .95f), Cream(1, .93f, .77f), Amber(1, .67f, .18f);
    const FLinearColor Sea(.35f, .83f, .78f), Muted(.69f, .76f, .76f);
    auto Box = [&](float X, float Y, float Width, float Height, FLinearColor Color) {
        DrawRect(Color, X * S, Y * S, Width * S, Height * S);
    };
    auto Label = [&](const FString &Text, float X, float Y, float Size, FLinearColor Color) {
        DrawText(Text, Color, X * S, Y * S, GEngine->GetMediumFont(), Size * S * 1.35f);
    };
    Box(26, 24, 394, 115, Ink);
    Box(26, 24, 5, 115, Amber);
    Label(TEXT("BASEN SIEDEM   /   KINO NA WYSPIE"), 44, 36, .87f, Amber);
    const bool Pickup = Van->Delivery == EDelivery::Pickup;
    const bool Active = Pickup || Van->Delivery == EDelivery::Driving;
    Label(Pickup ? TEXT("Odbierz ostatnią szpulę") : TEXT("Prom przy bramie 7"), 44, 61, 1.47f, Cream);
    const auto Remaining = FMath::CeilToInt(Van->SecondsLeft);
    FString Status =
        Pickup
            ? TEXT("Dyspozytornia   •   port filmowy")
            : FString::Printf(TEXT("Do odpłynięcia   0:%02d     /     %d m"), Remaining,
                              FMath::RoundToInt32(FVector::Dist2D(Van->GetActorLocation(), Van->Destination()) * .01));
    Label(Status, 44, 106, .90f, Muted);

    // Harbour plan. Both paths remain visible at the fork; the dot uses world coordinates.
    float MX = W - 224, MY = 24;
    Box(MX, MY, 198, 168, Ink);
    Label(TEXT("PLAN NABRZEŻA"), MX + 15, MY + 9, .82f, Cream);
    auto P = [&](float X, float Y) { return FVector2D(MX + 90 + Y * .018f, MY + 130 - X * .0073f); };
    auto Line = [&](FVector2D A, FVector2D B, FLinearColor C, float Width) {
        DrawLine(A.X * S, A.Y * S, B.X * S, B.Y * S, C, Width * S);
    };
    auto Route = [&](std::initializer_list<FVector2D> Points, FLinearColor Color) {
        auto It = Points.begin();
        FVector2D Prev = P(It->X, It->Y);
        for (++It; It != Points.end(); ++It)
        {
            FVector2D Next = P(It->X, It->Y);
            Line(Prev, Next, Color, 3);
            Prev = Next;
        }
    };
    Route({{0, 0}, {1700, -3400}, {9000, -3400}, {11740, 0}}, Sea);
    Route({{0, 0}, {1750, 2050}, {5450, 2050}, {6650, 650}, {9000, 650}, {11740, 0}}, Amber);
    FVector2D Goal = P(Van->Destination().X, Van->Destination().Y);
    Box(Goal.X - 4, Goal.Y - 4, 8, 8, Amber);
    const auto Pos = Van->GetActorLocation();
    const auto Marker = P(Pos.X, Pos.Y);
    Box(Marker.X - 4, Marker.Y - 4, 8, 8, FLinearColor::White);
    Label(TEXT("Nabrzeże"), MX + 12, MY + 142, .74f, Sea);
    Label(TEXT("Magazyny"), MX + 104, MY + 142, .74f, Amber);

    if (Active)
    {
        Box(26, H - 61, 650, 37, Ink);
        Label(TEXT("WASD / strzałki  jazda     Spacja  hamulec     R  od nowa     Esc  wyjdź"), 40, H - 52, .83f,
              Cream);
        FString Prompt;
        if (Van->InBay())
            Prompt = !Van->Stopped() ? TEXT("Spacja   Zatrzymaj furgon")
                                     : (Pickup ? TEXT("E   Odbierz szpulę z zakończeniem filmu")
                                               : TEXT("E   Przekaż szpulę załodze"));
        else if (Pickup)
            Prompt = TEXT("Wróć do dyspozytorni przy starcie");
        else if (Van->GetActorLocation().X < 2000)
            Prompt = TEXT("Kino czeka. W lewo nabrzeżem lub w prawo przez magazyny.");
        if (!Prompt.IsEmpty())
        {
            Box(26, H - 118, 665, 49, Ink);
            Label(Prompt, 42, H - 105, .99f, Amber);
        }
    }
    else
    {
        const bool Won = Van->Delivery == EDelivery::Delivered;
        const float X = (W - 540) / 2, Y = (H - 190) / 2;
        Box(X, Y, 540, 190, Ink);
        Box(X, Y, 540, 5, Won ? Sea : Amber);
        Label(Won ? TEXT("KURS ZAKOŃCZONY") : TEXT("KONIEC KURSU"), X + 24, Y + 20, .9f, Amber);
        Label(Won ? TEXT("Film dotrze na seans") : TEXT("Prom odpłynął"), X + 24, Y + 49, 1.9f, Cream);
        FString Result =
            Won ? FString::Printf(TEXT("Zapas %.1f s     /     rekord sesji %.1f s"), Van->SecondsLeft, Van->BestMargin)
                : TEXT("Z ostatnią szpulą musisz zdążyć przed odpłynięciem.");
        Label(Result, X + 24, Y + 108, .95f, Muted);
        Label(TEXT("R   Jeszcze jeden kurs                 Esc   Wyjdź"), X + 24, Y + 149, .95f, Cream);
    }
}
