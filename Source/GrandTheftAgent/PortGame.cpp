#include "PortGame.h"
#include "PortVan.h"
#include "PortPerson.h"
#include "PortSpeech.h"
#include "PortDriveCheck.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"

namespace
{
const FVector Start(-665, 310, 99), CarStart(5, -105, 94), BossStart(-433, 406, 99);
const FVector Gate(11780, 390, 99), Accountant(7030, 255, 99), Reporter(9380, -3250, 99);
using L = FSpokenLine;
const L Offer[] = {
    {TEXT("IGA"), TEXT("Pani Basiu, po czwartej. Hamulce zrobię jeszcze dziś.")},
    {TEXT("KORDA"), TEXT("Klientów już masz. Jeszcze tylko klucze do warsztatu.")},
    {TEXT("IGA"), TEXT("Ojciec nie żyje od ośmiu miesięcy. Ile jeszcze będziesz mu naliczał odsetki?")},
    {TEXT("KORDA"), TEXT("Jedź do Ali do trójki. Przywieź księgę wypłat pod bramę siedem. Oddam ci klucze.")},
    {TEXT("IGA"), TEXT("Pokaż. Ten płaski też. Bez niego nawet koła nie napompuję.")},
    {TEXT("KORDA"), TEXT("Jest płaski. Furgon stoi za tobą.")}};
const L Book[] = {
    {TEXT("ALA"), TEXT("Zanim mu ją oddasz, zajrzyj pod spinacz. Wczorajsza zmiana.")},
    {TEXT("IGA"), TEXT("Jan Lis. Dwieście osiemdziesiąt złotych. To mój tata.")},
    {TEXT("ALA"), TEXT("Podpis mój. Pieniądze brał Korda. Co piątek. Za szafkę też mu potrącał.")},
    {TEXT("IGA"), TEXT("Kluczyk do szafki oddałam ci po pogrzebie.")},
    {TEXT("ALA"), TEXT("Wiem. Rysa nagrywa przy żurawiu. Chcą oryginału. Jak go zaniesiesz, powiem to do mikrofonu.")},
    {TEXT("IGA"), TEXT("A klucze zostaną u Kordy. Daj mi tę księgę.")}};
const L Boss[] = {{TEXT("KORDA"), TEXT("Masz płaski. Drzwi trzeba podnieść kolanem.")},
                  {TEXT("IGA"), TEXT("Wiem. Wychowałam się tam. Widziałam wypłatę taty.")},
                  {TEXT("KORDA"), TEXT("W takim razie wiesz, ile kosztują te klucze. Kładź księgę.")}};
const L Radio[] = {
    {TEXT("RYSA"), TEXT("Ala czeka na linii. Mogę podać nazwisko twojego ojca?")},
    {TEXT("IGA"), TEXT("Najpierw powiedz, kiedy umarł. Potem przeczytaj, ile wczoraj wziął.")},
    {TEXT("RYSA"), TEXT("Potrzebuję oryginału. Po ostatnim sprostowaniu już mi nie wierzą. Wchodzimy?")}};
const L Unlock[] = {{TEXT("IGA"), TEXT("Pani Basiu? Już otwarte. Nie, proszę nie dziękować.")}};
const L AtWindowKeys[] = {
    {TEXT("BASIA"),
     TEXT("Dzwoniłam do warsztatu. Dobrze, że odebrałaś. Wagownia twierdzi, że moje piętro stoi puste.")},
    {TEXT("IGA"), TEXT("Pani auto jest na mojej liście. Na pani liście za chwilę też będzie porządek.")},
    {TEXT("BASIA"),
     TEXT("Przejdź pod różowy zegar. Na wprost masz moje drzwi. Odczytaj starą tabliczkę, tę pod czytnikiem.")}};
const L AtWindowRadio[] = {
    {TEXT("BASIA"), TEXT("Słyszałam cię w radiu. Z nazwiskiem ojca mieliście rację. Mojego nie podawaj.")},
    {TEXT("IGA"), TEXT("Tylko do odwołania. Co mam sprawdzić?")},
    {TEXT("BASIA"),
     TEXT("Przejdź pod różowy zegar. Na wprost masz moje drzwi. Odczytaj starą tabliczkę, tę pod czytnikiem.")}};
const L AtDoor[] = {
    {TEXT("IGA"), TEXT("Na blasze jest B-14. Na czytniku B-41. Pani Basiu, od kiedy pani tu mieszka?")},
    {TEXT("BASIA"), TEXT("Od trzydziestu lat. Czterdziestka jedynka to pusta suszarnia. Nawet zamka tam nie ma.")},
    {TEXT("IGA"), TEXT("Wpiszę oba numery. Dołączę imienny rachunek za hamulce. Podpisze go pani sama.")}};
const L AtSubmit[] = {
    {TEXT("BASIA"), TEXT("Rachunek podpiszę. Zgadzam się na okazanie w okienku. Na antenę go nie daję.")},
    {TEXT("WAGOWNIA"),
     TEXT("Odczyt biometryczny wskazuje pusty lokal B-41. Koncesja utrzymuje odmowę do czasu rozpatrzenia odwołania.")},
    {TEXT("IGA"), TEXT("To przyjmij odwołanie. Wydrukuj numer, chcę go dać do ręki właścicielce.")},
    {TEXT("BASIA"), TEXT("G-014. Schowam go z kluczem. Wreszcie mam po co wrócić rano.")}};
TConstArrayView<L> Script(EScene S)
{
    switch (S)
    {
    case EScene::OfficeKeys:
        return MakeArrayView(AtWindowKeys);
    case EScene::OfficeRadio:
        return MakeArrayView(AtWindowRadio);
    case EScene::Plate:
        return MakeArrayView(AtDoor);
    case EScene::Submit:
        return MakeArrayView(AtSubmit);
    case EScene::Offer:
        return MakeArrayView(Offer);
    case EScene::Ledger:
        return MakeArrayView(Book);
    case EScene::Korda:
        return MakeArrayView(Boss);
    case EScene::Radio:
        return MakeArrayView(Radio);
    case EScene::Unlock:
        return MakeArrayView(Unlock);
    default:
        return {};
    }
}
} // namespace
const FVector APortGame::Garage(-335, 675, 99);
const FVector APortGame::Window(11200, 10210, 99), APortGame::Door(4100, 14590, 99);
APortGame::APortGame()
{
    PrimaryActorTick.bCanEverTick = true;
    DefaultPawnClass = APortPerson::StaticClass();
    HUDClass = APortHUD::StaticClass();
    PlayerControllerClass = APortControls::StaticClass();
}
void APortGame::Tick(float Delta)
{
    Super::Tick(Delta);
    if (Iga)
        return;
    APlayerController *PC = GetWorld()->GetFirstPlayerController();
    Iga = PC ? Cast<APortPerson>(PC->GetPawn()) : nullptr;
    if (!Iga)
        return;
    auto Person = [&](FVector Pos, EPortRole Role) {
        auto *P = GetWorld()->SpawnActor<APortPerson>(Pos, FRotator::ZeroRotator);
        check(P);
        P->Dress(Role);
        return P;
    };
    Iga->Dress(EPortRole::Iga);
    Korda = Person(BossStart, EPortRole::Korda);
    Ala = Person(Accountant, EPortRole::Ala);
    Rysa = Person(Reporter, EPortRole::Radio);
    Van = GetWorld()->SpawnActor<APortVan>(CarStart, FRotator::ZeroRotator);
    Shot = GetWorld()->SpawnActor<ACameraActor>();
    Shot->GetCameraComponent()->FieldOfView = 53;
    for (TActorIterator<AActor> It(GetWorld()); It; ++It)
    {
        if (It->ActorHasTag(TEXT("PortShutter")))
        {
            Shutter = *It;
            ShutterClosed = It->GetActorLocation();
        }
        if (It->ActorHasTag(TEXT("GroblaReceipt")))
            ReceiptDisplay = *It;
        if (It->ActorHasTag(TEXT("PortOnAir")))
            OnAirLamp = *It;
    }
    ResetMission();
    UE_LOG(LogTemp, Display, TEXT("GLEBIA ready_s=%.3f"), FPlatformTime::Seconds() - GStartTime);
#if !UE_BUILD_SHIPPING
    if (FParse::Param(FCommandLine::Get(), TEXT("PortDriveTest")) ||
        FParse::Param(FCommandLine::Get(), TEXT("PortBridgeProfile")))
        GetWorld()->SpawnActor<APortDriveCheck>();
#endif
}
void APortGame::EndPlay(const EEndPlayReason::Type Reason)
{
    PortSpeech::Stop();
    Super::EndPlay(Reason);
}
bool APortGame::Driving() const
{
    return Van && Van->IsPlayerControlled();
}
bool APortGame::Near(const FVector &Where, float Radius) const
{
    const APawn *P = Driving() ? static_cast<APawn *>(Van.Get()) : static_cast<APawn *>(Iga.Get());
    return P && FVector::DistSquared2D(P->GetActorLocation(), Where) <= FMath::Square(Radius);
}
APortPerson *APortGame::Contact() const
{
    if (Chapter == EChapter::Ledger)
        return Ala;
    if (Chapter == EChapter::Choose && Iga)
    {
        const FVector Pos = Driving() ? Van->GetActorLocation() : Iga->GetActorLocation();
        return FVector::DistSquared2D(Pos, Gate) < FVector::DistSquared2D(Pos, Reporter) ? Korda.Get() : Rysa.Get();
    }
    return Chapter == EChapter::Offer ? Korda.Get() : nullptr;
}
FSpokenLine APortGame::CurrentLine() const
{
    return Talking() ? Script(Scene)[Page] : L{TEXT(""), TEXT("")};
}
bool APortGame::LastLine() const
{
    return Talking() && Page + 1 == Script(Scene).Num();
}
void APortGame::PresentLine()
{
    const auto Line = CurrentLine();
    UE_LOG(LogTemp, Display, TEXT("PORT dialogue scene=%d line=%d speaker=%s"), int(Scene), Page, Line.Who);
    if (bVoice)
        PortSpeech::Speak(Line.Who, Line.Words);
}
void APortGame::BeginScene(EScene Which)
{
    Scene = Which;
    Page = 0;
    if (InGroblaMission())
    {
        const FVector Site = AppealTarget() + FVector(0, 104, 50);
        Iga->Face(Site);
        FCollisionQueryParams Sight;
        Sight.AddIgnoredActor(Iga);
        FVector Eye = Site;
        for (const FVector &Offset : {FVector(-205, -450, 72), FVector(205, -450, 72), FVector(0, -265, 260)})
        {
            FHitResult Hit;
            if (!GetWorld()->LineTraceSingleByChannel(Hit, Site, Site + Offset, ECC_Camera, Sight))
            {
                Eye = Site + Offset;
                break;
            }
            const FVector Candidate = Site + Offset.GetSafeNormal() * FMath::Max(0., Hit.Distance - 12.);
            if (FVector::DistSquared(Candidate, Site) > FVector::DistSquared(Eye, Site))
                Eye = Candidate;
        }
        const bool Occluded = GetWorld()->OverlapBlockingTestByChannel(Site, FQuat::Identity, ECC_Camera,
                                                                       FCollisionShape::MakeSphere(9), Sight);
        if (Occluded || FVector::DistSquared(Eye, Site) < FMath::Square(90.))
        {
            // Keep the pawn's collision-tested shoulder camera when a parked car covers the reader.
            Iga->ResetView((Site - Iga->GetActorLocation()).Rotation().Yaw);
        }
        else
        {
            Shot->SetActorLocationAndRotation(Eye, (Site - Eye).Rotation());
            GetWorld()->GetFirstPlayerController()->SetViewTargetWithBlend(Shot, .22f);
        }
        PresentLine();
        return;
    }
    auto *Other = Which == EScene::Ledger ? Ala.Get() : Which == EScene::Radio ? Rysa.Get() : Korda.Get();
    const FVector A = Iga->GetActorLocation(), B = Which == EScene::Unlock ? Garage : Other->GetActorLocation();
    const FVector Across = Which == EScene::Unlock ? FVector(1, 0, 0) : (B - A).GetSafeNormal2D();
    Iga->Face(B);
    if (Which != EScene::Unlock)
        Other->Face(A);
    const FVector Focus = (A + B) * .5 + FVector(0, 0, 42);
    const FVector Side = FVector(-Across.Y, Across.X, 0) * FMath::Clamp(FVector::Dist2D(A, B) * 1.6, 255., 525.);
    auto CameraPoint = [&](FVector Offset) {
        FHitResult Hit;
        FCollisionQueryParams Q;
        Q.AddIgnoredActor(Iga);
        Q.AddIgnoredActor(Other);
        const FVector End = Focus + Offset + FVector(0, 0, 42);
        return GetWorld()->LineTraceSingleByChannel(Hit, Focus, End, ECC_Camera, Q)
                   ? Hit.Location - Offset.GetSafeNormal() * 12
                   : End;
    };
    const FVector Lhs = CameraPoint(Side), Rhs = CameraPoint(-Side);
    const FVector Pos = FVector::DistSquared(Lhs, Focus) > FVector::DistSquared(Rhs, Focus) ? Lhs : Rhs;
    if (Which == EScene::Unlock)
    {
        const FVector WorkshopView = Garage + FVector(-320, -540, 133);
        Shot->SetActorLocationAndRotation(WorkshopView, (Garage + FVector(0, 120, 56) - WorkshopView).Rotation());
    }
    else
    {
        Shot->SetActorLocationAndRotation(Pos, (Focus - Pos).Rotation());
    }
    GetWorld()->GetFirstPlayerController()->SetViewTargetWithBlend(Shot, .22f);
    PresentLine();
}
void APortGame::ReturnCamera()
{
    GetWorld()->GetFirstPlayerController()->SetViewTargetWithBlend(Iga, .22f);
}
void APortGame::FinishScene()
{
    const EScene Was = Scene;
    Scene = EScene::None;
    Page = 0;
    PortSpeech::Stop();
    ReturnCamera();
    switch (Was)
    {
    case EScene::OfficeKeys:
    case EScene::OfficeRadio:
        Appeal = EAppeal::Address;
        break;
    case EScene::Plate:
        Appeal = EAppeal::Submit;
        break;
    case EScene::Submit:
        Appeal = EAppeal::Filed;
        if (ReceiptDisplay)
            ReceiptDisplay->SetActorHiddenInGame(false);
        break;
    case EScene::Offer:
        Chapter = EChapter::Ledger;
        Korda->SetActorLocation(Gate);
        Korda->SetActorRotation({0, 180, 0});
        break;
    case EScene::Ledger:
        Chapter = EChapter::Choose;
        Ala->ShowLedger(false);
        Iga->ShowLedger(true);
        break;
    case EScene::Korda:
        Chapter = EChapter::Keys;
        Iga->ShowLedger(false);
        Korda->ShowLedger(true);
        break;
    case EScene::Radio:
        Chapter = EChapter::OnAir;
        Iga->ResetView((Rysa->GetActorLocation() - Iga->GetActorLocation()).Rotation().Yaw);
        Iga->ShowLedger(false);
        Rysa->ShowLedger(true);
        if (OnAirLamp)
            OnAirLamp->SetActorHiddenInGame(false);
        if (bVoice)
            PortSpeech::Speak(
                TEXT("RYSA"),
                TEXT("Tu Radio Rysa. Jan Lis zmarł osiem miesięcy temu. Wczoraj znów podpisał listę płac."));
        break;
    case EScene::Unlock:
        Chapter = EChapter::Home;
        if (Shutter)
        {
            Iga->ResetView((ShutterClosed - Iga->GetActorLocation()).Rotation().Yaw);
            Iga->Face(ShutterClosed);
            Shutter->SetActorEnableCollision(false);
            Shutter->SetActorLocation(ShutterClosed + FVector(0, 0, 290));
        }
        break;
    default:
        break;
    }
    UE_LOG(LogTemp, Display, TEXT("PORT chapter=%d"), int(Chapter));
}
void APortGame::Interact()
{
    if (!Iga || Driving())
        return;
    if (Talking())
    {
        if (LastLine())
            FinishScene();
        else
        {
            ++Page;
            PresentLine();
        }
        return;
    }
    if (InGroblaMission() && Appeal != EAppeal::Filed && Near(AppealTarget(), 275))
    {
        if (Appeal == EAppeal::Window)
            BeginScene(Chapter == EChapter::Home ? EScene::OfficeKeys : EScene::OfficeRadio);
        else
            BeginScene(Appeal == EAppeal::Address ? EScene::Plate : EScene::Submit);
        return;
    }
    if (Chapter == EChapter::Keys && Near(Garage, 285))
    {
        BeginScene(EScene::Unlock);
        return;
    }
    auto *Target = Contact();
    if (!Target || !Near(Target->GetActorLocation(), 290))
        return;
    BeginScene(Chapter == EChapter::Ledger ? EScene::Ledger : Target == Korda ? EScene::Korda : EScene::Radio);
}
void APortGame::Vehicle()
{
    if (!Iga || Talking())
        return;
    auto *PC = GetWorld()->GetFirstPlayerController();
    if (Driving())
    {
        if (!Van->Stopped())
            return;
        const FVector V = Van->GetActorLocation(), Right = Van->GetActorRightVector(),
                      Forward = Van->GetActorForwardVector();
        FVector DoorSide = -Right;
        const APortPerson *Destination = Contact();
        if (Destination && FVector::DistSquared2D(V, Destination->GetActorLocation()) < FMath::Square(850.))
            DoorSide = FVector::DotProduct(Right, Destination->GetActorLocation() - V) > 0 ? Right : -Right;
        for (const FVector &Offset : {DoorSide * 185, -DoorSide * 185, -Forward * 265, Forward * 265})
        {
            const FVector Out(V.X + Offset.X, V.Y + Offset.Y, Start.Z);
            FCollisionQueryParams Q;
            Q.AddIgnoredActor(Iga);
            if (GetWorld()->OverlapBlockingTestByChannel(Out, FQuat::Identity, ECC_Pawn,
                                                         FCollisionShape::MakeCapsule(28, 85), Q))
                continue;
            Van->Park();
            Iga->SetActorLocation(Out);
            Iga->SetActorHiddenInGame(false);
            Iga->SetActorEnableCollision(true);
            PC->Possess(Iga);
            Iga->ResetView();
            return;
        }
    }
    else if (Near(Van->GetActorLocation(), 310))
    {
        Iga->SetActorHiddenInGame(true);
        Iga->SetActorEnableCollision(false);
        Van->Park();
        PC->Possess(Van);
    }
}
void APortGame::Cancel()
{
    if (Scene == EScene::Korda || Scene == EScene::Radio)
    {
        Scene = EScene::None;
        Page = 0;
        PortSpeech::Stop();
        ReturnCamera();
    }
}
void APortGame::Voice()
{
    bVoice = !bVoice;
    if (!bVoice)
        PortSpeech::Stop();
    else if (Talking())
        PresentLine();
}
void APortGame::ResetMission()
{
    if (!Iga)
        return;
    auto *PC = GetWorld()->GetFirstPlayerController();
    Scene = EScene::None;
    Chapter = EChapter::Offer;
    Appeal = EAppeal::Window;
    Page = 0;
    Iga->SetActorHiddenInGame(false);
    Iga->SetActorEnableCollision(true);
    Iga->SetActorLocation(Start);
    PC->Possess(Iga);
    Iga->ResetView();
    Van->SetActorLocationAndRotation(CarStart, FRotator::ZeroRotator);
    Van->Park();
    Korda->SetActorLocation(BossStart);
    Ala->SetActorLocation(Accountant);
    Rysa->SetActorLocation(Reporter);
    Iga->ShowLedger(false);
    Korda->ShowLedger(false);
    Rysa->ShowLedger(false);
    Ala->ShowLedger(true);
    if (Shutter)
    {
        Shutter->SetActorLocation(ShutterClosed);
        Shutter->SetActorEnableCollision(true);
    }
    if (OnAirLamp)
        OnAirLamp->SetActorHiddenInGame(true);
    if (ReceiptDisplay)
        ReceiptDisplay->SetActorHiddenInGame(true);
    BeginScene(EScene::Offer);
}
FString APortGame::Objective() const
{
    if (InGroblaMission())
    {
        switch (Appeal)
        {
        case EAppeal::Window:
            return TEXT("Jedź do wagowni na Grobli");
        case EAppeal::Address:
            return TEXT("Sprawdź drzwi pod zegarem");
        case EAppeal::Submit:
            return TEXT("Złóż odwołanie w wagowni");
        case EAppeal::Filed:
            return TEXT("Basia ma kwit G-014");
        }
    }
    switch (Chapter)
    {
    case EChapter::Offer:
        return TEXT("Porozmawiaj z Kordą");
    case EChapter::Ledger:
        return TEXT("Znajdź Alę pod halą 03");
    case EChapter::Choose:
        return TEXT("Zdecyduj, komu oddasz księgę");
    case EChapter::Keys:
        return TEXT("Otwórz warsztat ojca");
    case EChapter::Home:
        return TEXT("Warsztat znów należy do ciebie");
    default:
        return TEXT("Radio Rysa nadaje na żywo");
    }
}
FString APortGame::Prompt() const
{
    if (!Iga)
        return {};
    if (Driving())
        return Van->Stopped() ? TEXT("F   Wysiądź") : TEXT("Spacja   Hamulec");
    if (InGroblaMission() && Appeal != EAppeal::Filed && Near(AppealTarget(), 275))
    {
        if (Appeal == EAppeal::Window)
            return TEXT("E   Odbierz domofon");
        return Appeal == EAppeal::Address ? TEXT("E   Porównaj tabliczki") : TEXT("E   Złóż odwołanie");
    }
    if (Chapter == EChapter::Keys && Near(Garage, 285))
        return TEXT("E   Otwórz warsztat");
    if (auto *P = Contact(); P && Near(P->GetActorLocation(), 290))
        return P == Ala    ? TEXT("E   Porozmawiaj z Alą")
               : P == Rysa ? TEXT("E   Porozmawiaj z Rysą")
                           : TEXT("E   Porozmawiaj z Kordą");
    if (Near(Van->GetActorLocation(), 310))
        return TEXT("F   Wsiądź za kierownicę");
    return {};
}
void APortControls::SetupInputComponent()
{
    Super::SetupInputComponent();
    InputComponent->BindKey(EKeys::E, IE_Pressed, this, &APortControls::Use);
    InputComponent->BindKey(EKeys::F, IE_Pressed, this, &APortControls::EnterCar);
    InputComponent->BindKey(EKeys::R, IE_Pressed, this, &APortControls::Replay);
    InputComponent->BindKey(EKeys::BackSpace, IE_Pressed, this, &APortControls::Back);
    InputComponent->BindKey(EKeys::V, IE_Pressed, this, &APortControls::Mute);
    InputComponent->BindKey(EKeys::Escape, IE_Pressed, this, &APortControls::Quit);
}
void APortControls::Use()
{
    GetWorld()->GetAuthGameMode<APortGame>()->Interact();
}
void APortControls::EnterCar()
{
    GetWorld()->GetAuthGameMode<APortGame>()->Vehicle();
}
void APortControls::Replay()
{
    GetWorld()->GetAuthGameMode<APortGame>()->ResetMission();
}
void APortControls::Back()
{
    GetWorld()->GetAuthGameMode<APortGame>()->Cancel();
}
void APortControls::Mute()
{
    GetWorld()->GetAuthGameMode<APortGame>()->Voice();
}
void APortControls::Quit()
{
    UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false);
}
