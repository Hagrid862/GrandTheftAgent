#include "PortGame.h"
#include "PortVan.h"
#include "PortPerson.h"
#include "PortSpeech.h"
#include "PortText.h"
#include "PortDriveCheck.h"
#include "PortMissionInstance.h"
#include "EwaEntryCheck.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "Engine/LevelStreaming.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"

namespace
{
const FVector Start(-665, 310, 99), CarStart(5, -105, 94), BossStart(-433, 406, 99);
const FVector Gate(11780, 390, 99), Accountant(7030, 255, 99), Reporter(9380, -3250, 99);

constexpr FPortScriptLine Offer[] = {
    {TEXT("IGA"), TEXT("Offer.Brakes")},
    {TEXT("KORDA"), TEXT("Offer.Customers")},
    {TEXT("IGA"), TEXT("Offer.Interest")},
    {TEXT("KORDA"), TEXT("Offer.Payroll")},
    {TEXT("IGA"), TEXT("Offer.FlatKey")},
    {TEXT("KORDA"), TEXT("Offer.Van")},
};
constexpr FPortScriptLine Book[] = {
    {TEXT("ALA"), TEXT("Ledger.PaperClip")},
    {TEXT("IGA"), TEXT("Ledger.FathersPay")},
    {TEXT("ALA"), TEXT("Ledger.Signature")},
    {TEXT("IGA"), TEXT("Ledger.LockerKey")},
    {TEXT("ALA"), TEXT("Ledger.Witness")},
    {TEXT("IGA"), TEXT("Ledger.HandItOver")},
};
constexpr FPortScriptLine Boss[] = {
    {TEXT("KORDA"), TEXT("Gate.FlatKey")},
    {TEXT("IGA"), TEXT("Gate.Payroll")},
    {TEXT("KORDA"), TEXT("Gate.Price")},
};
constexpr FPortScriptLine Radio[] = {
    {TEXT("RYSA"), TEXT("Radio.Name")},
    {TEXT("IGA"), TEXT("Radio.Dates")},
    {TEXT("RYSA"), TEXT("Radio.Original")},
};
constexpr FPortScriptLine Unlock[] = {
    {TEXT("IGA"), TEXT("Workshop.Open")},
};
constexpr FPortScriptLine AtWindowKeys[] = {
    {TEXT("BASIA"), TEXT("WindowKeys.Phone")},
    {TEXT("IGA"), TEXT("WindowKeys.Repairs")},
    {TEXT("BASIA"), TEXT("Window.FindDoor")},
};
constexpr FPortScriptLine AtWindowRadio[] = {
    {TEXT("BASIA"), TEXT("WindowRadio.Privacy")},
    {TEXT("IGA"), TEXT("WindowRadio.Appeal")},
    {TEXT("BASIA"), TEXT("Window.FindDoor")},
};
constexpr FPortScriptLine AtDoor[] = {
    {TEXT("IGA"), TEXT("Door.Numbers")},
    {TEXT("BASIA"), TEXT("Door.DryingRoom")},
    {TEXT("IGA"), TEXT("Door.Invoice")},
};
constexpr FPortScriptLine AtSubmit[] = {
    {TEXT("BASIA"), TEXT("Appeal.Consent")},
    {TEXT("WAGOWNIA"), TEXT("Appeal.Refusal")},
    {TEXT("IGA"), TEXT("Appeal.PrintNumber")},
    {TEXT("BASIA"), TEXT("Appeal.Receipt")},
};

FString DialogString(const TCHAR *Key)
{
    return PortText::Dialog(Key).ToString();
}

void SpeakBroadcast(bool bOnlyIfSpeaking = false)
{
    PortSpeech::Speak(TEXT("RYSA"), DialogString(TEXT("Radio.Broadcast")), bOnlyIfSpeaking);
}

TConstArrayView<FPortScriptLine> Script(EScene S)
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
    if (!Iga)
    {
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
            if (It->ActorHasTag(TEXT("PortOnAir")))
                OnAirLamp = *It;
        }
        for (ULevelStreaming *Level : GetWorld()->GetStreamingLevels())
        {
            if (Level && Level->GetWorldAssetPackageName().EndsWith(TEXT("/L_GroblaObjectives")))
            {
                DistrictStreaming = Level;
                Level->OnLevelShown.AddDynamic(this, &APortGame::RestoreDistrictPresentation);
                bDistrictRequestedVisible = Level->GetShouldBeVisibleFlag();
                break;
            }
        }
        if (!DistrictStreaming)
            UE_LOG(LogTemp, Error, TEXT("PORT missing streamed level /Game/Port/L_GroblaObjectives"));
#if !UE_BUILD_SHIPPING
        const bool bDistrictMediaTest = FParse::Param(FCommandLine::Get(), TEXT("PortDistrictMedia"));
        if (bDistrictMediaTest)
            bVoice = false;
#endif
        ResetMission();
        UE_LOG(LogTemp, Display, TEXT("GLEBIA ready_s=%.3f"), FPlatformTime::Seconds() - GStartTime);
#if !UE_BUILD_SHIPPING
        if (FParse::Param(FCommandLine::Get(), TEXT("PortDriveTest")) ||
            FParse::Param(FCommandLine::Get(), TEXT("PortBridgeProfile")) ||
            FParse::Param(FCommandLine::Get(), TEXT("PortDistrictProfile")) || bDistrictMediaTest)
            GetWorld()->SpawnActor<APortDriveCheck>();
        if (FParse::Param(FCommandLine::Get(), TEXT("EwaEntryTest")))
            GetWorld()->SpawnActor<AEwaEntryCheck>();
#endif
    }
    UpdateDistrictStreaming();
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
void APortGame::UpdateDistrictStreaming()
{
    if (!DistrictStreaming || !Iga)
        return;

    const APawn *Player = Driving() ? static_cast<APawn *>(Van.Get()) : static_cast<APawn *>(Iga.Get());
    if (!Player)
        return;

    const FVector DistrictCenter(6150, 13200, 0);
    constexpr double LoadRadius = 7200;
    constexpr double UnloadRadius = 9600;
    const bool bWithinLoadRadius =
        FVector::DistSquared2D(Player->GetActorLocation(), DistrictCenter) <= FMath::Square(LoadRadius);
    const bool bOutsideUnloadRadius =
        FVector::DistSquared2D(Player->GetActorLocation(), DistrictCenter) >= FMath::Square(UnloadRadius);
    const bool bShouldBeVisible =
        bDistrictRequestedVisible ? !bOutsideUnloadRadius : bWithinLoadRadius;

    if (bShouldBeVisible == bDistrictRequestedVisible)
        return;

    bDistrictRequestedVisible = bShouldBeVisible;
    DistrictStreaming->SetShouldBeLoaded(bShouldBeVisible);
    DistrictStreaming->SetShouldBeVisible(bShouldBeVisible);
    UE_LOG(LogTemp, Display, TEXT("PORT district objectives visible=%d position=%s"), bShouldBeVisible,
           *Player->GetActorLocation().ToCompactString());
}

bool APortGame::HasCompletedMissionInstance(FName InstanceId) const
{
    return MissionInstanceCompletionCounts.Contains(InstanceId);
}

bool APortGame::CompleteMissionInstance(FName InstanceId)
{
    if (InstanceId.IsNone() || HasCompletedMissionInstance(InstanceId))
        return false;
    MissionInstanceCompletionCounts.Add(InstanceId, 1);
    RestoreDistrictPresentation();
    return true;
}

void APortGame::RestoreDistrictPresentation()
{
    if (!DistrictStreaming || !DistrictStreaming->GetLoadedLevel())
        return;
    for (AActor* Actor : DistrictStreaming->GetLoadedLevel()->Actors)
    {
        if (!IsValid(Actor))
            continue;
        if (auto* Site = Cast<APortMissionInstance>(Actor))
            Site->Refresh(HasCompletedMissionInstance(Site->GetInstanceId()));
        if (Actor->ActorHasTag(TEXT("GroblaReceipt")))
        {
            ReceiptDisplay = Actor;
            Actor->SetActorHiddenInGame(Appeal != EAppeal::Filed);
        }
    }
}

int32 APortGame::GetMissionInstanceCompletionCount(FName InstanceId) const
{
    const int32 *Count = MissionInstanceCompletionCounts.Find(InstanceId);
    return Count ? *Count : 0;
}

int32 APortGame::GetLoadedMissionInstanceCount() const
{
    int32 Count = 0;
    for (TActorIterator<APortMissionInstance> It(GetWorld()); It; ++It)
        ++Count;
    return Count;
}

bool APortGame::IsDistrictLoaded() const
{
    return DistrictStreaming && DistrictStreaming->IsLevelLoaded();
}

bool APortGame::IsDistrictVisible() const
{
    return DistrictStreaming && DistrictStreaming->IsLevelVisible();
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
    if (!Talking())
        return {TEXT(""), {}};
    const FPortScriptLine &Line = Script(Scene)[Page];
    return {Line.Who, DialogString(Line.Key)};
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
        CompleteMissionInstance(TEXT("Grobla.Window"));
        Appeal = EAppeal::Address;
        break;
    case EScene::Plate:
        CompleteMissionInstance(TEXT("Grobla.Door"));
        Appeal = EAppeal::Submit;
        break;
    case EScene::Submit:
        Appeal = EAppeal::Filed;
        if (ReceiptDisplay.IsValid())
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
            SpeakBroadcast();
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
    bConfirmRehearsalSwitch = false;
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
    if (InGroblaMission() && Appeal != EAppeal::Filed && IsDistrictVisible() && Near(AppealTarget(), 275))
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
TOptional<FVector> APortGame::FindVanExit() const
{
    const FVector V = Van->GetActorLocation(), Right = Van->GetActorRightVector(), Forward = Van->GetActorForwardVector();
    FVector DoorSide = -Right;
    const APortPerson *Destination = Contact();
    if (Destination && FVector::DistSquared2D(V, Destination->GetActorLocation()) < FMath::Square(850.))
        DoorSide = FVector::DotProduct(Right, Destination->GetActorLocation() - V) > 0 ? Right : -Right;

    const auto *Body = CastChecked<UCapsuleComponent>(Iga->GetRootComponent());
    const FCollisionShape Shape = Body->GetCollisionShape();
    FCollisionQueryParams Query;
    Query.AddIgnoredActor(Iga);
    Query.AddIgnoredActor(Van);
    const FVector Center(V.X, V.Y, Start.Z);
    for (const FVector &Offset : {DoorSide * 185, -DoorSide * 185, -Forward * 265, Forward * 265})
    {
        const FVector Out(Center.X + Offset.X, Center.Y + Offset.Y, Center.Z);
        if (!GetWorld()->SweepTestByChannel(Center, Out, FQuat::Identity, Body->GetCollisionObjectType(), Shape, Query))
            return Out;
    }
    return {};
}
void APortGame::Vehicle()
{
    bConfirmRehearsalSwitch = false;
    if (!Iga || Talking())
        return;
    auto *PC = GetWorld()->GetFirstPlayerController();
    if (Driving())
    {
        if (!Van->Stopped())
            return;
        const TOptional<FVector> Out = FindVanExit();
        if (!Out.IsSet())
            return;
        Van->Park();
        Iga->SetActorLocation(Out.GetValue());
        Iga->SetActorHiddenInGame(false);
        Iga->SetActorEnableCollision(true);
        PC->Possess(Iga);
        Iga->ResetView();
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
    if (bConfirmRehearsalSwitch)
    {
        bConfirmRehearsalSwitch = false;
        return;
    }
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
void APortGame::ToggleLanguage()
{
    PortText::ToggleLanguage();
    if (!bVoice)
        return;
    if (Talking())
        PresentLine();
    else if (Chapter == EChapter::OnAir && Appeal == EAppeal::Window)
        SpeakBroadcast(true);
}
void APortGame::ResetMission()
{
    if (!Iga)
        return;
    auto *PC = GetWorld()->GetFirstPlayerController();
    Scene = EScene::None;
    bConfirmRehearsalSwitch = false;
    Chapter = EChapter::Offer;
    Appeal = EAppeal::Window;
    Page = 0;
    MissionInstanceCompletionCounts.Reset();
    RestoreDistrictPresentation();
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
    if (ReceiptDisplay.IsValid())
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
            return DialogString(TEXT("Objective.WeighHouse"));
        case EAppeal::Address:
            return DialogString(TEXT("Objective.Door"));
        case EAppeal::Submit:
            return DialogString(TEXT("Objective.Appeal"));
        case EAppeal::Filed:
            return DialogString(TEXT("Objective.Receipt"));
        }
    }
    switch (Chapter)
    {
    case EChapter::Offer:
        return DialogString(TEXT("Objective.Korda"));
    case EChapter::Ledger:
        return DialogString(TEXT("Objective.Ala"));
    case EChapter::Choose:
        return DialogString(TEXT("Objective.Choose"));
    case EChapter::Keys:
        return DialogString(TEXT("Objective.Unlock"));
    case EChapter::Home:
        return DialogString(TEXT("Objective.Home"));
    default:
        return DialogString(TEXT("Objective.OnAir"));
    }
}
FString APortGame::Prompt() const
{
    if (!Iga)
        return {};
    if (Driving())
    {
        if (!Van->Stopped())
            return DialogString(TEXT("Prompt.Brake"));
        return DialogString(FindVanExit().IsSet() ? TEXT("Prompt.ExitVan") : TEXT("Prompt.ExitBlocked"));
    }
    if (InGroblaMission() && Appeal != EAppeal::Filed && IsDistrictVisible() && Near(AppealTarget(), 275))
    {
        if (Appeal == EAppeal::Window)
            return DialogString(TEXT("Prompt.Intercom"));
        return DialogString(Appeal == EAppeal::Address ? TEXT("Prompt.Door") : TEXT("Prompt.Appeal"));
    }
    if (Chapter == EChapter::Keys && Near(Garage, 285))
        return DialogString(TEXT("Prompt.Unlock"));
    if (auto *P = Contact(); P && Near(P->GetActorLocation(), 290))
        return DialogString(P == Ala ? TEXT("Prompt.Ala") : P == Rysa ? TEXT("Prompt.Rysa") : TEXT("Prompt.Korda"));
    if (Near(Van->GetActorLocation(), 310))
        return DialogString(TEXT("Prompt.EnterVan"));
    return {};
}
void APortControls::SetupInputComponent()
{
    Super::SetupInputComponent();
    InputComponent->BindKey(EKeys::E, IE_Pressed, this, &APortControls::Use);
    InputComponent->BindKey(EKeys::Q, IE_Pressed, this, &APortControls::OpenRehearsal);
    InputComponent->BindKey(EKeys::F, IE_Pressed, this, &APortControls::EnterCar);
    InputComponent->BindKey(EKeys::R, IE_Pressed, this, &APortControls::Replay);
    InputComponent->BindKey(EKeys::BackSpace, IE_Pressed, this, &APortControls::Back);
    InputComponent->BindKey(EKeys::V, IE_Pressed, this, &APortControls::Mute);
    InputComponent->BindKey(EKeys::L, IE_Pressed, this, &APortControls::ToggleLanguage);
    InputComponent->BindKey(EKeys::Escape, IE_Pressed, this, &APortControls::Quit);
}
void APortControls::OpenRehearsal()
{
    auto *Game = GetWorld()->GetAuthGameMode<APortGame>();
    if (!Game || !Game->Iga || (Game->Talking() && Game->Scene != EScene::Offer))
        return;
    if (Game->Chapter != EChapter::Offer && !Game->bConfirmRehearsalSwitch)
    {
        Game->bConfirmRehearsalSwitch = true;
        return;
    }
    UGameplayStatics::OpenLevel(this, TEXT("/Game/Port/L_Rehearsal"));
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
void APortControls::ToggleLanguage()
{
    GetWorld()->GetAuthGameMode<APortGame>()->ToggleLanguage();
}
void APortControls::Quit()
{
    UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false);
}
