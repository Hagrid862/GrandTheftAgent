#include "RehearsalGame.h"
#include "RehearsalCheck.h"
#include "RouteSixLane.h"
#include "PortPerson.h"
#include "PortSpeech.h"
#include "PortText.h"
#include "Components/InputComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SplineComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/TextRenderActor.h"
#include "Components/TextRenderComponent.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"

const FVector ARehearsalGame::Start(-2750, 190, 99), ARehearsalGame::Flat(-2750, -422, 99),
    ARehearsalGame::Bakery(2350, -360, 99), ARehearsalGame::Socket(-1650, 390, 99),
    ARehearsalGame::Timetable(1300, 728, 99);
namespace
{
constexpr double Reach = 185;
const FVector MajaChair(-2750, -611, 101), LenaBakery(2350, -443, 70), LenaStop(-1560, 365, 70);
constexpr FPortScriptLine Room[] = {{TEXT("Pawel"), TEXT("Room.Radio")}, {TEXT("Maja"), TEXT("Room.Socks")}};
constexpr FPortScriptLine Quiet[] = {{TEXT("Ewa"), TEXT("Quiet.Pause")}, {TEXT("Pawel"), TEXT("Quiet.Leave")}};
constexpr FPortScriptLine Mic[] = {{TEXT("Maja"), TEXT("Mic.Room")}, {TEXT("Pawel"), TEXT("Mic.Heard")}};
constexpr FPortScriptLine Children[] = {{TEXT("Lena"), TEXT("Bakery.Rain")}, {TEXT("Driver"), TEXT("Bakery.Board")},
                               {TEXT("Lena"), TEXT("Bakery.Carry")}};
constexpr FPortScriptLine ChildrenAtShelter[] = {{TEXT("Lena"), TEXT("Bakery.Rain")},
                                                {TEXT("Driver"), TEXT("Bakery.Meet")}};
constexpr FPortScriptLine Mount[] = {{TEXT("Lena"), TEXT("Stop.Here")}, {TEXT("Driver"), TEXT("Stop.Tomorrow")}};
constexpr FPortScriptLine Shelter[] = {{TEXT("Lena"), TEXT("Stop.Shelter")}, {TEXT("Driver"), TEXT("Stop.ShelterTomorrow")}};
constexpr FPortScriptLine Detour[] = {{TEXT("Timetable"), TEXT("Timetable.Entry")}};
TConstArrayView<FPortScriptLine> Lines(ERehearsalScene Scene, bool bBoardMissing = false)
{
    switch (Scene)
    {
    case ERehearsalScene::Curtain: return MakeArrayView(Room);
    case ERehearsalScene::Private: return MakeArrayView(Quiet);
    case ERehearsalScene::OnMic: return MakeArrayView(Mic);
    case ERehearsalScene::Children: return bBoardMissing ? MakeArrayView(ChildrenAtShelter) : MakeArrayView(Children);
    case ERehearsalScene::Install: return bBoardMissing ? MakeArrayView(Shelter) : MakeArrayView(Mount);
    case ERehearsalScene::Timetable: return MakeArrayView(Detour);
    default: return {};
    }
}

AStaticMeshActor *ReplaceTaggedBoard(UWorld *World, AActor *OldActor)
{
    auto *OldMesh = Cast<AStaticMeshActor>(OldActor);
    if (!OldMesh || !OldMesh->GetStaticMeshComponent()->GetStaticMesh())
        return nullptr;
    auto *NewActor = World->SpawnActor<AStaticMeshActor>(OldActor->GetActorLocation(), OldActor->GetActorRotation());
    if (!NewActor)
        return nullptr;

    auto *OldComponent = OldMesh->GetStaticMeshComponent();
    auto *NewComponent = NewActor->GetStaticMeshComponent();
    NewComponent->SetMobility(OldComponent->Mobility);
    NewComponent->SetStaticMesh(OldComponent->GetStaticMesh());
    for (int32 Index = 0; Index < OldComponent->GetNumMaterials(); ++Index)
        NewComponent->SetMaterial(Index, OldComponent->GetMaterial(Index));
    NewComponent->SetCollisionProfileName(OldComponent->GetCollisionProfileName());
    NewActor->SetActorScale3D(OldActor->GetActorScale3D());
    NewActor->Tags = OldActor->Tags;

    TArray<AActor *> AttachedActors;
    OldActor->GetAttachedActors(AttachedActors);
    for (AActor *Attached : AttachedActors)
        Attached->AttachToActor(NewActor, FAttachmentTransformRules::KeepWorldTransform);
    TArray<AActor *> NewAttachedActors;
    NewActor->GetAttachedActors(NewAttachedActors);
    const bool bCopiedContents = NewComponent->GetStaticMesh() == OldComponent->GetStaticMesh() &&
                                 NewActor->Tags == OldActor->Tags && NewAttachedActors.Num() == AttachedActors.Num();
    if (!bCopiedContents)
    {
        for (AActor *Attached : NewAttachedActors)
            Attached->AttachToActor(OldActor, FAttachmentTransformRules::KeepWorldTransform);
        NewActor->Destroy();
        return nullptr;
    }
    OldActor->Tags.Remove(TEXT("EwaBoard"));
    if (!OldActor->Destroy())
    {
        OldActor->Tags.Add(TEXT("EwaBoard"));
        for (AActor *Attached : AttachedActors)
            Attached->AttachToActor(OldActor, FAttachmentTransformRules::KeepWorldTransform);
        NewActor->Destroy();
        return nullptr;
    }
    return NewActor;
}

bool IsRouteSixBoard(AActor *Candidate)
{
    auto *SignActor = Cast<AStaticMeshActor>(Candidate);
    if (!SignActor || SignActor->GetStaticMeshComponent()->Mobility != EComponentMobility::Movable ||
        !SignActor->GetStaticMeshComponent()->GetStaticMesh())
        return false;

    TArray<AActor *> AttachedActors;
    Candidate->GetAttachedActors(AttachedActors);
    int32 NumberSigns = 0;
    int32 Handles = 0;
    for (AActor *Attached : AttachedActors)
    {
        if (auto *TextActor = Cast<ATextRenderActor>(Attached))
        {
            const auto *Text = TextActor->GetTextRender();
            if (!Text || !Text->Text.IsCultureInvariant() || Text->Text.ToString() != TEXT("6"))
                return false;
            ++NumberSigns;
            continue;
        }

        auto *Handle = Cast<AStaticMeshActor>(Attached);
        if (!Handle || Handle->GetStaticMeshComponent()->Mobility != EComponentMobility::Movable ||
            !Handle->GetStaticMeshComponent()->GetStaticMesh() ||
            !Handle->GetActorScale3D().Equals(FVector(.08, .05, .58), .01))
            return false;
        ++Handles;
    }
    return NumberSigns == 2 && Handles == 1 && AttachedActors.Num() == 3;
}
}

ARehearsalGame::ARehearsalGame()
{
    PrimaryActorTick.bCanEverTick = true;
    DefaultPawnClass = APortPerson::StaticClass();
    PlayerControllerClass = ARehearsalControls::StaticClass();
    HUDClass = ARehearsalHUD::StaticClass();
}

void ARehearsalGame::Tick(float D)
{
    Super::Tick(D);
    if (!bReady)
    {
        auto *PC = GetWorld()->GetFirstPlayerController();
        Ewa = PC ? Cast<APortPerson>(PC->GetPawn()) : nullptr;
        if (!Ewa)
            return;
        bProtectSave = !RehearsalSave::Load(Progress);
        bSaveWarning = bProtectSave;
#if !UE_BUILD_SHIPPING
        const bool bRemoveBoard = FParse::Param(FCommandLine::Get(), TEXT("EwaRemoveBoard"));
        const bool bReuseBoardId = FParse::Param(FCommandLine::Get(), TEXT("EwaReuseBoardId"));
        const bool bMoveAnchors = FParse::Param(FCommandLine::Get(), TEXT("EwaMoveAnchors"));
        const bool bReplaceBoard = FParse::Param(FCommandLine::Get(), TEXT("EwaReplaceBoard"));
#else
        constexpr bool bReuseBoardId = false;
#endif
        TArray<AActor *> Curtains, Boards, Buses, Approaches;
        for (TActorIterator<AActor> It(GetWorld()); It; ++It)
        {
            if (It->ActorHasTag(TEXT("EwaCurtain"))) Curtains.Add(*It);
            if (It->ActorHasTag(TEXT("EwaBoard"))) Boards.Add(*It);
            if (It->ActorHasTag(TEXT("EwaBus"))) Buses.Add(*It);
            if (It->ActorHasTag(TEXT("EwaBusApproach"))) Approaches.Add(*It);
        }
        if (Curtains.Num() > 1 || Boards.Num() > 1 || Buses.Num() > 1)
        {
            UE_LOG(LogTemp, Error,
                   TEXT("REHEARSAL duplicate stable actor tag. curtain=%d board=%d bus=%d step=%d choice=%d. "
                        "Fix the level tags. The save and all actors were left unchanged."),
                   Curtains.Num(), Boards.Num(), Buses.Num(), int32(Progress.Step), int32(Progress.Choice));
            bProtectSave = bSaveWarning = true;
            bSetupFailed = true;
            SetActorTickEnabled(false);
            return;
        }
        BusApproach = Approaches.Num() == 1 ? Cast<ARouteSixLane>(Approaches[0]) : nullptr;
        if (Curtains.IsEmpty() || Buses.IsEmpty() || !BusApproach || !BusApproach->HasConnectedStops() ||
            !BusApproach->Position(0).Equals(Buses[0]->GetActorLocation(), 1.))
        {
            UE_LOG(LogTemp, Error, TEXT("REHEARSAL missing actor or disconnected bus route. step=%d choice=%d. Save retained."),
                   int32(Progress.Step), int32(Progress.Choice));
            bProtectSave = bSaveWarning = true;
            bSetupFailed = true;
            SetActorTickEnabled(false);
            return;
        }
#if !UE_BUILD_SHIPPING
        if ((bRemoveBoard || bReuseBoardId) && Boards.Num() == 1)
        {
            TArray<AActor *> AttachedActors;
            Boards[0]->GetAttachedActors(AttachedActors);
            int32 DestroyedAttachments = 0;
            for (AActor *Attached : AttachedActors)
                DestroyedAttachments += Attached->Destroy() ? 1 : 0;
            const bool bBoardRemoved = Boards[0]->Destroy();
            bBoardAttachmentsRemoved = AttachedActors.Num() == 3 && DestroyedAttachments == AttachedActors.Num() &&
                                       bBoardRemoved;
            if (bBoardRemoved)
                Boards.Reset();
            UE_LOG(LogTemp, Display, TEXT("EWA_TEST BOARD_REMOVAL children=%d complete=%d"), AttachedActors.Num(),
                   bBoardAttachmentsRemoved);
            if (bReuseBoardId && bBoardRemoved)
            {
                auto *Prop = GetWorld()->SpawnActor<AStaticMeshActor>(FVector(9000, 9000, 200), FRotator::ZeroRotator);
                auto *Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
                if (Prop && Cube)
                {
                    Prop->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
                    Prop->GetStaticMeshComponent()->SetStaticMesh(Cube);
                    Prop->SetActorScale3D(FVector(1));
                    Prop->Tags.Add(TEXT("EwaBoard"));
                    ReusedBoardTestProp = Prop;
                    ReusedBoardTestTransform = Prop->GetActorTransform();
                    Boards.Add(Prop);
                }
                UE_LOG(LogTemp, Display, TEXT("EWA_TEST BOARD_ID_REUSED prop_created=%d old_attachments_removed=%d"),
                       Prop && Cube, bBoardAttachmentsRemoved);
            }
        }
        if (bMoveAnchors)
        {
            TArray<AActor *> Anchors = Curtains;
            Anchors.Append(Boards);
            Anchors.Append(Buses);
            for (AActor *Anchor : Anchors)
                Anchor->SetActorLocation(Anchor->GetActorLocation() + FVector(80, 60, 0));
            BusApproach->Path->SetLocationAtSplinePoint(0, Buses[0]->GetActorLocation(), ESplineCoordinateSpace::World);
            bRelocatedAnchor = Anchors.Num() == 3;
        }
        if (bReplaceBoard && Boards.Num() == 1)
        {
            const uint32 OldId = Boards[0]->GetUniqueID();
            auto *Replacement = ReplaceTaggedBoard(GetWorld(), Boards[0]);
            if (Replacement)
            {
                Boards.Reset();
                for (TActorIterator<AActor> It(GetWorld()); It; ++It)
                    if (It->ActorHasTag(TEXT("EwaBoard")))
                        Boards.Add(*It);
                bReplacedAnchor = Boards.Num() == 1 && Boards[0] == Replacement;
                TArray<AActor *> AttachedActors;
                Replacement->GetAttachedActors(AttachedActors);
                UE_LOG(LogTemp, Display,
                       TEXT("EWA_TEST BOARD_REPLACEMENT old_actor=%u new_actor=%u attachments=%d success=%d"), OldId,
                       Replacement->GetUniqueID(), AttachedActors.Num(), bReplacedAnchor);
            }
        }
#endif
        const bool bRouteBoardPresent = Boards.Num() == 1 && IsRouteSixBoard(Boards[0]);
        if (Boards.IsEmpty() || !bRouteBoardPresent)
        {
            bBoardMissing = true;
            if (Boards.IsEmpty())
            {
                UE_LOG(LogTemp, Warning,
                       TEXT("REHEARSAL route sign is missing. Continuing at checkpoint step=%d choice=%d without it."),
                       int32(Progress.Step), int32(Progress.Choice));
            }
            else
            {
                UE_LOG(LogTemp, Warning,
                       TEXT("REHEARSAL actor reused EwaBoard tag but lacks the route-six sign contents. "
                            "Leaving that actor unchanged and continuing at sheltered stop step=%d choice=%d."),
                       int32(Progress.Step), int32(Progress.Choice));
            }
            if (bReuseBoardId && Boards.Num() == 1 && Boards[0] == ReusedBoardTestProp)
            {
                ReusedBoardTestProp = Boards[0];
                bReusedAnchorUntouched = !ReusedBoardTestProp->IsActorBeingDestroyed() &&
                                         ReusedBoardTestProp->GetActorTransform().Equals(ReusedBoardTestTransform);
                UE_LOG(LogTemp, Display,
                       TEXT("EWA_TEST BOARD_ID_REUSE_REJECTED progress=%d choice=%d unchanged=%d"), int32(Progress.Step),
                       int32(Progress.Choice), bReusedAnchorUntouched);
            }
        }
        else if (bReuseBoardId)
            UE_LOG(LogTemp, Error, TEXT("EWA_TEST BOARD_ID_REUSE unexpectedly matched the route-sign identity"));
        Curtain = Curtains[0];
        Bus = Buses[0];
        auto *BusCollider = Cast<UStaticMeshComponent>(Bus->GetRootComponent());
        if (!BusCollider || !BusCollider->GetStaticMesh())
        {
            UE_LOG(LogTemp, Error, TEXT("REHEARSAL route-six bus has no primitive root collision component"));
            bProtectSave = bSaveWarning = true;
            bSetupFailed = true;
            SetActorTickEnabled(false);
            return;
        }
        BusCollider->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        BusCollider->SetCollisionObjectType(ECC_WorldDynamic);
        BusCollider->SetCollisionResponseToAllChannels(ECR_Ignore);
        BusCollider->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
        Board = bRouteBoardPresent ? Boards[0] : nullptr;
        ClosedCurtain = Curtain->GetActorLocation();
        BusHalfSize = BusCollider->GetStaticMesh()->GetBoundingBox().GetExtent() * BusCollider->GetComponentScale().GetAbs();
        if (Board)
            BoardAtBakery = Board->GetActorLocation();
        Ewa->Dress(EPortRole::Ewa);
        auto Person = [&](FVector Where, EPortRole Role, double Size, float Yaw) {
            auto *P = GetWorld()->SpawnActor<APortPerson>(Where, FRotator(0, Yaw, 0));
            check(P);
            P->Dress(Role);
            P->SetActorScale3D(FVector(Size));
            return P;
        };
        Maja = Person(MajaChair, EPortRole::Child, .68, 90);
        Lena = Person(LenaBakery, EPortRole::Child, .78, 80);
        Person({2190, -451, 61}, EPortRole::Korda, .66, 75);
        Person({2545, -485, 93}, EPortRole::Ala, 1, 115);
        bReady = true;
        Arrange(true);
        const auto *Capsule = CastChecked<UCapsuleComponent>(Ewa->GetRootComponent());
        if (BusCollider->OverlapComponent(Capsule->GetComponentLocation(), Capsule->GetComponentQuat(),
                                          Capsule->GetCollisionShape()))
        {
            UE_LOG(LogTemp, Error, TEXT("REHEARSAL parked route-six bus overlaps Ewa at spawn or checkpoint restore"));
            bProtectSave = bSaveWarning = true;
            bSetupFailed = true;
            SetActorTickEnabled(false);
            return;
        }
#if !UE_BUILD_SHIPPING
        if (FParse::Param(FCommandLine::Get(), TEXT("EwaTest")))
            GetWorld()->SpawnActor<ARehearsalCheck>();
#endif
    }
    if (Progress.Step == ERehearsalStep::Return)
        FollowEwa();
    if (Progress.Step == ERehearsalStep::Done && !HasBusArrived())
        DriveBus(D);
}

void ARehearsalGame::EndPlay(const EEndPlayReason::Type Reason)
{
    PortSpeech::Stop();
    Super::EndPlay(Reason);
}

FString ARehearsalGame::Text(const TCHAR *Key)
{
    return FText::FromStringTable(TEXT("Port.Rehearsal"), Key).ToString();
}
bool ARehearsalGame::Near(FVector P) const
{
    return Ewa && FVector::DistSquared2D(P, Ewa->GetActorLocation()) <= FMath::Square(Reach);
}
ARouteSixLane *ARehearsalGame::SelectedBusExit() const
{
    return bBoardMissing ? BusApproach->ShelterExit.Get() : BusApproach->PlacardExit.Get();
}
bool ARehearsalGame::HasBusArrived() const
{
    return Bus && BusLane && BusLane == SelectedBusExit() && DistanceOnLane >= BusLane->Path->GetSplineLength() &&
           Bus->GetActorLocation().Equals(BusLane->Position(DistanceOnLane), 1.);
}
void ARehearsalGame::DriveBus(float DeltaSeconds)
{
    constexpr float Speed = 550, MaxStep = 10;
    float Remaining = Speed * DeltaSeconds;
    const FCollisionQueryParams Query(SCENE_QUERY_STAT(RouteSixTraffic), false, Bus);
    while (Remaining > 0)
    {
        const float Length = BusLane->Path->GetSplineLength();
        const float Step = FMath::Min(Remaining, MaxStep);
        const float NextDistance = FMath::Min(DistanceOnLane + Step, Length);
        const FVector Next = BusLane->Position(NextDistance);
        const FQuat Heading = BusLane->Heading(NextDistance);
        // Enclose the turning corners for the whole sweep. Keep a centimetre
        // of clearance when straight and leave the parked bus blocking pawns.
        const double Margin = 1. + BusHalfSize.Size2D() * Bus->GetActorQuat().AngularDistance(Heading);
        const FCollisionShape Shape = FCollisionShape::MakeBox(BusHalfSize + FVector(Margin, Margin, 0));
        if (GetWorld()->SweepTestByChannel(Bus->GetActorLocation(), Next, Bus->GetActorQuat(),
                                           ECC_WorldDynamic, Shape, Query))
            return;
        Bus->SetActorLocationAndRotation(Next, Heading);
        DistanceOnLane = NextDistance;
        if (DistanceOnLane == Length)
        {
            if (BusLane == BusApproach)
            {
                BusLane = SelectedBusExit();
                DistanceOnLane = 0;
            }
            return;
        }
        Remaining -= Step;
    }
}
bool ARehearsalGame::Choosing() const
{
    return Scene == ERehearsalScene::Curtain && Page == UE_ARRAY_COUNT(Room) - 1;
}
FVector ARehearsalGame::Destination() const
{
    switch (Progress.Step)
    {
    case ERehearsalStep::Flat: return Flat;
    case ERehearsalStep::Bakery: return Bakery;
    default: return Socket;
    }
}
const TCHAR *ARehearsalGame::Objective() const
{
    switch (Progress.Step)
    {
    case ERehearsalStep::Flat: return TEXT("Goal.Flat");
    case ERehearsalStep::Bakery: return TEXT("Goal.Bakery");
    case ERehearsalStep::Return: return bBoardMissing ? TEXT("Goal.ReturnShelter") : TEXT("Goal.Return");
    case ERehearsalStep::Done: return bBoardMissing ? TEXT("Goal.DoneShelter") : TEXT("Goal.Done");
    default: return TEXT("Goal.Done");
    }
}
const TCHAR *ARehearsalGame::Prompt() const
{
    if (Near(Destination()))
    {
        switch (Progress.Step)
        {
        case ERehearsalStep::Flat: return TEXT("Use.Curtain");
        case ERehearsalStep::Bakery: return TEXT("Use.Children");
        case ERehearsalStep::Return: return bBoardMissing ? TEXT("Use.Shelter") : TEXT("Use.Board");
        default: break;
        }
    }
    return Near(Timetable) ? TEXT("Use.Timetable") : nullptr;
}
FString ARehearsalGame::Line() const
{
    if (Scene == ERehearsalScene::Replay)
        return Text(TEXT("Replay.Question"));
    if (Scene == ERehearsalScene::None)
        return {};
    return Text(Lines(Scene, bBoardMissing)[Page].Key);
}
FString ARehearsalGame::Speaker() const
{
    if (Scene == ERehearsalScene::Replay || Scene == ERehearsalScene::None)
        return {};
    return Text(*(TEXT("Who.") + FString(Lines(Scene, bBoardMissing)[Page].Who)));
}
void ARehearsalGame::Speak()
{
    if (bVoice && !Speaker().IsEmpty())
        PortSpeech::Speak(*Speaker(), Line());
}
void ARehearsalGame::BeginScene(ERehearsalScene NewScene)
{
    PortSpeech::Stop();
    Scene = NewScene;
    Page = 0;
    Ewa->bMovementLocked = Scene != ERehearsalScene::None;
    Speak();
}
void ARehearsalGame::SetProgress(FRehearsalProgress State)
{
    Progress = State;
    bSaveWarning = bProtectSave || !RehearsalSave::Write(Progress);
    if (bSaveWarning)
        UE_LOG(LogTemp, Warning, TEXT("REHEARSAL checkpoint was not saved"));
    Arrange(false);
}
void ARehearsalGame::Arrange(bool bResuming)
{
    const auto Step = Progress.Step;
    Curtain->SetActorLocation(ClosedCurtain + FVector(Step == ERehearsalStep::Flat ? 0 : -295, 0, 0));
    Maja->SetActorLocation(Step == ERehearsalStep::Flat ? MajaChair : FVector(-2530, -310, 65));
    Maja->SetActorHiddenInGame(Progress.Choice == EMajaChoice::Quiet);
    Maja->SetActorEnableCollision(Progress.Choice != EMajaChoice::Quiet);
    Trail.Reset();
    Lena->SetActorEnableCollision(Step != ERehearsalStep::Return);
    Lena->SetActorLocation(Step == ERehearsalStep::Done ? LenaStop : LenaBakery);
    if (Board)
        Board->SetActorLocation(Step == ERehearsalStep::Done ? FVector(Socket.X, Socket.Y, 115) : BoardAtBakery);
    if (Step != ERehearsalStep::Done || bResuming)
    {
        BusLane = Step == ERehearsalStep::Done ? SelectedBusExit() : BusApproach.Get();
        DistanceOnLane = Step == ERehearsalStep::Done ? BusLane->Path->GetSplineLength() : 0;
        Bus->SetActorLocationAndRotation(BusLane->Position(DistanceOnLane), BusLane->Heading(DistanceOnLane));
    }
    if (bResuming)
    {
        const FVector Position = Step == ERehearsalStep::Return ? Bakery + FVector(0, 150, 0) :
                                 Step == ERehearsalStep::Done ? Socket + FVector(0, -490, 0) : Start;
        Ewa->SetActorLocation(Position);
        const float Yaw = Step == ERehearsalStep::Flat ? -90.f : Step == ERehearsalStep::Return ? 170.f :
                          Step == ERehearsalStep::Done ? 90.f : 0.f;
        Ewa->ResetView(Yaw);
        Ewa->SetActorRotation({0, Yaw, 0});
    }
}
void ARehearsalGame::FollowEwa()
{
    // Follow the player's footprints through the bridge rails, even after a detour.
    const FVector P = Ewa->GetActorLocation();
    if (Trail.IsEmpty() || FVector::DistSquared2D(P, Trail.Last()) > FMath::Square(28.))
        Trail.Add(P);
    if (Trail.Num() > 5)
    {
        const FVector Foot = Trail[0];
        Lena->Face(Foot);
        Lena->SetActorLocation(FVector(Foot.X, Foot.Y, 70));
        Trail.RemoveAt(0, 1, EAllowShrinking::No);
    }
    if (Board)
        Board->SetActorLocation(Lena->GetActorLocation() + Lena->GetActorRightVector() * 33 + FVector(0, 0, 45));
}
void ARehearsalGame::Use()
{
    if (!bReady) return;
    if (Scene == ERehearsalScene::Replay)
    {
        BeginScene(ERehearsalScene::None);
        // Keep the previous run if its replacement cannot be written.
        if (RehearsalSave::Write({}))
        {
            bProtectSave = bSaveWarning = false;
            Progress = {};
            Arrange(true);
        }
        else
            bSaveWarning = true;
        return;
    }
    if (Choosing())
    {
        BeginScene(ERehearsalScene::Private);
        return;
    }
    if (Scene != ERehearsalScene::None)
    {
        if (++Page < Lines(Scene, bBoardMissing).Num())
        {
            Speak();
            return;
        }
        const ERehearsalScene End = Scene;
        BeginScene(ERehearsalScene::None);
        if (End == ERehearsalScene::Private || End == ERehearsalScene::OnMic)
            SetProgress({ERehearsalStep::Bakery, End == ERehearsalScene::Private ? EMajaChoice::Quiet : EMajaChoice::Speak});
        else if (End == ERehearsalScene::Children)
            SetProgress({ERehearsalStep::Return, Progress.Choice});
        else if (End == ERehearsalScene::Install)
            SetProgress({ERehearsalStep::Done, Progress.Choice});
        return;
    }
    if (Near(Timetable))
    {
        BeginScene(ERehearsalScene::Timetable);
        return;
    }
    if (!Near(Destination()))
        return;
    switch (Progress.Step)
    {
    case ERehearsalStep::Flat:
        Curtain->SetActorLocation(ClosedCurtain + FVector(-295, 0, 0));
        Ewa->ResetView((Maja->GetActorLocation() - Ewa->GetActorLocation()).Rotation().Yaw);
        BeginScene(ERehearsalScene::Curtain);
        break;
    case ERehearsalStep::Bakery: BeginScene(ERehearsalScene::Children); break;
    case ERehearsalStep::Return:
        Ewa->ResetView((Socket - Ewa->GetActorLocation()).Rotation().Yaw);
        BeginScene(ERehearsalScene::Install);
        break;
    default: break;
    }
}
void ARehearsalGame::Alternate()
{
    if (Choosing())
        BeginScene(ERehearsalScene::OnMic);
}
void ARehearsalGame::Back()
{
    if (Scene == ERehearsalScene::Replay)
        BeginScene(ERehearsalScene::None);
}
void ARehearsalGame::Replay()
{
    if (bReady && Scene == ERehearsalScene::None)
        BeginScene(ERehearsalScene::Replay);
}
void ARehearsalGame::SwitchEpisode()
{
    if (bSetupFailed || (bReady && Scene == ERehearsalScene::None))
        UGameplayStatics::OpenLevel(this, TEXT("/Game/Port/L_Quayside"));
}
void ARehearsalGame::Language()
{
    PortText::ToggleLanguage();
    Speak();
}
void ARehearsalGame::Voice()
{
    bVoice = !bVoice;
    if (bVoice) Speak(); else PortSpeech::Stop();
}

void ARehearsalControls::SetupInputComponent()
{
    Super::SetupInputComponent();
    InputComponent->BindKey(EKeys::E, IE_Pressed, this, &ARehearsalControls::Use);
    InputComponent->BindKey(EKeys::F, IE_Pressed, this, &ARehearsalControls::Alternate);
    InputComponent->BindKey(EKeys::BackSpace, IE_Pressed, this, &ARehearsalControls::Back);
    InputComponent->BindKey(EKeys::R, IE_Pressed, this, &ARehearsalControls::Replay);
    InputComponent->BindKey(EKeys::Q, IE_Pressed, this, &ARehearsalControls::SwitchEpisode);
    InputComponent->BindKey(EKeys::L, IE_Pressed, this, &ARehearsalControls::Language);
    InputComponent->BindKey(EKeys::V, IE_Pressed, this, &ARehearsalControls::Voice);
    InputComponent->BindKey(EKeys::Escape, IE_Pressed, this, &ARehearsalControls::Quit);
}
void ARehearsalControls::Use() { GetWorld()->GetAuthGameMode<ARehearsalGame>()->Use(); }
void ARehearsalControls::Alternate() { GetWorld()->GetAuthGameMode<ARehearsalGame>()->Alternate(); }
void ARehearsalControls::Back() { GetWorld()->GetAuthGameMode<ARehearsalGame>()->Back(); }
void ARehearsalControls::Replay() { GetWorld()->GetAuthGameMode<ARehearsalGame>()->Replay(); }
void ARehearsalControls::SwitchEpisode() { GetWorld()->GetAuthGameMode<ARehearsalGame>()->SwitchEpisode(); }
void ARehearsalControls::Language() { GetWorld()->GetAuthGameMode<ARehearsalGame>()->Language(); }
void ARehearsalControls::Voice() { GetWorld()->GetAuthGameMode<ARehearsalGame>()->Voice(); }
void ARehearsalControls::Quit() { UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false); }
