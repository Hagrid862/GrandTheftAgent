#include "PortDriveCheck.h"
#include "PortGame.h"
#include "PortPerson.h"
#include "PortVan.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Level.h"
#include "Engine/LevelStreaming.h"
#include "GameFramework/PlayerController.h"
#include "Misc/App.h"
#include "Streaming/LevelStreamingDelegates.h"
#include "UObject/GarbageCollection.h"
#include "UObject/UObjectIterator.h"

namespace
{
constexpr int32 MeasuredCycles = 3;
constexpr double MaxMedianMs = 16.7, MaxP95Ms = 25, MaxCrossingMs = 100;
constexpr double MaxPeakMiB = 4096, MaxGrowthMiB = 64, MaxTransitionMs = 2000;
constexpr int32 MaxObjectGrowth = 16;
const FName ObjectivePackage(TEXT("/Game/Port/L_GroblaObjectives"));
} // namespace

void APortDriveCheck::BeginPlay()
{
    Super::BeginPlay();
    if (!District.Enabled)
        return;
    for (ULevelStreaming *Stream : GetWorld()->GetStreamingLevels())
    {
        if (Stream && Stream->GetWorldAssetPackageFName() == ObjectivePackage)
        {
            District.Stream = Stream;
            break;
        }
    }
    if (!District.Stream.IsValid() || District.Stream->ShouldBeAlwaysLoaded())
    {
        UE_LOG(LogTemp, Error, TEXT("DISTRICT_PROFILE BLOCKED package=%s reason=%s"), *ObjectivePackage.ToString(),
               District.Stream.IsValid() ? TEXT("always loaded") : TEXT("no streaming descriptor in packaged map"));
        Fail(TEXT("cannot observe district objective streaming"));
        return;
    }
    if (bProfile || FApp::UseFixedTimeStep() || FParse::Param(FCommandLine::Get(), TEXT("NullRHI")))
    {
        Fail(TEXT("district crossings require a separate real-time rendered run"));
        return;
    }
    FLevelStreamingDelegates::OnLevelStreamingStateChanged.AddUObject(this, &APortDriveCheck::DistrictStateChanged);
    UE_LOG(LogTemp, Display, TEXT("DISTRICT_PROFILE limits warmup=1 measured=%d p50_ms=%.1f p95_ms=%.0f "
                                 "wagi_max_ms=%.0f transition_ms=%.0f peak_below_mib=%.0f growth_mib=%.0f objects=%d"),
           MeasuredCycles, MaxMedianMs, MaxP95Ms, MaxCrossingMs, MaxTransitionMs, MaxPeakMiB, MaxGrowthMiB, MaxObjectGrowth);
}

void APortDriveCheck::EndPlay(const EEndPlayReason::Type Reason)
{
    if (District.Enabled)
    {
        FLevelStreamingDelegates::OnLevelStreamingStateChanged.RemoveAll(this);
        auto *PC = GetWorld()->GetFirstPlayerController();
        if (PC && GEngine && GEngine->GameViewport && GEngine->GameViewport->Viewport)
            for (FKey K : Held.Array())
                Key(PC, K, false);
    }
    Super::EndPlay(Reason);
}

void APortDriveCheck::DistrictStateChanged(UWorld *World, const ULevelStreaming *Stream, ULevel *LoadedLevel,
                                          ELevelStreamingState Before, ELevelStreamingState After)
{
    if (World != GetWorld() || Stream != District.Stream.Get() || Step != EStep::DistrictCrossings)
        return;
    const double Now = FPlatformTime::Seconds();
    UE_LOG(LogTemp, Display,
           TEXT("DISTRICT_EVENT cycle=%d mode=%s t_s=%.6f package=%s from=%s to=%s loaded=%d visible=%d"),
           District.Cycle, District.Phase == decltype(District.Phase)::Drive ? TEXT("van") : TEXT("walk"), Now,
           *ObjectivePackage.ToString(), EnumToString(Before), EnumToString(After), LoadedLevel != nullptr,
           Stream->IsLevelVisible());
    if (After == ELevelStreamingState::MakingInvisible ||
        (Before == ELevelStreamingState::Unloaded && After != Before))
        District.TransitionStart = Now;
    if (District.TransitionStart > 0 &&
        (After == ELevelStreamingState::Unloaded || After == ELevelStreamingState::LoadedVisible))
    {
        District.TransitionMs = (Now - District.TransitionStart) * 1000;
        District.MaxObservedTransitionMs = FMath::Max(District.MaxObservedTransitionMs, District.TransitionMs);
        District.TransitionStart = 0;
    }
    if (District.Phase == decltype(District.Phase)::Drive)
    {
        District.SawVehicleLoaded |= After == ELevelStreamingState::LoadedVisible;
        District.SawVehicleUnloaded |= After == ELevelStreamingState::Unloaded;
        if (After == ELevelStreamingState::LoadedVisible && LoadedLevel)
        {
            District.SawVehicleLevelObject = true;
            District.VehicleLoadedLevel = LoadedLevel;
        }
    }
}

void APortDriveCheck::TickDistrict(APlayerController *PC, APortGame *Game)
{
    auto *Stream = District.Stream.Get();
    if (!Stream || Game->Chapter != EChapter::OnAir || Game->Appeal != EAppeal::Address || Game->Talking())
    {
        Fail(TEXT("lost streamed package, controlled pawn or active address objective"));
        return;
    }
    const bool Driving = Game->Driving();
    if (PC->GetPawn() != (Driving ? static_cast<APawn *>(Game->Van.Get()) : static_cast<APawn *>(Game->Iga.Get())))
    {
        Fail(TEXT("lost controlled gameplay pawn during district route"));
        return;
    }
    // Both endpoints lie beyond the streaming hysteresis. The van follows the open Wagi carriageway.
    static const FVector Port(11900, 3000, 0), Grobla(11900, 10100, 0);
    static const TArray<FVector2D> VanRouteToBridge{{10300, -2120}, {10300, 200},  {9300, 800},   {8840, 780},
                                                   {7070, 760},    {5850, 1770},  {5270, 2120},  {1410, 2070},
                                                   {1700, 5000},   {1700, 9100},  {2050, 9650},  {11000, 9650},
                                                   {11900, 9220},  {11900, 6500}, {11900, 3150}};
    // Follow the painted bend around Korda's parked sedan, then pass between the gate posts.
    static const TArray<FVector2D> VanLoopRoute{{11900, 2860}, {13020, 1450}, {12950, 230}, {12400, 0},
                                                {11100, 0}, {10400, 740}, {8840, 780}, {7070, 760},
                                                {5850, 1770}, {5270, 2120}, {1410, 2070}, {1700, 5000},
                                                {1700, 9100}, {2050, 9650}, {11000, 9650}, {11900, 9220},
                                                {11900, 6500}, {11900, 3150}};
    static const TArray<FVector> WalkToVan{{11900, 390, 0}, {10400, 930, 0}, {10300, 200, 0}, {10300, -2120, 0}};
    static const TArray<FVector> WalkWindowToPort{{11900, 9700, 0}, Port};
    static const TArray<FVector> WalkGroblaToPort{{11900, 9220, 0}};
    static const TArray<FVector> WalkToGrobla{{11900, 6500, 0}, {11900, 9220, 0}, Grobla};
    const FVector Position = Driving ? Game->Van->GetActorLocation() : Game->Iga->GetActorLocation();
    const double Now = FPlatformTime::Seconds();
    auto SetPhase = [&](decltype(District.Phase) Phase)
    {
        District.Phase = Phase;
        Age = 0;
    };
    SampleBridge(Position, Driving ? Game->Van->Speed : 0);
    if (District.Phase == decltype(District.Phase)::Drive && Position.X >= 6800 && Position.Y >= 5700 && Position.Y <= 8500)
        District.VehiclePeakSpeedKmh = FMath::Max(District.VehiclePeakSpeedKmh, FMath::Abs(double(Game->Van->Speed)) * .036);
    auto BeginSettle = [&](bool Loaded, decltype(District.Phase) Phase)
    {
        const bool Expected = Stream->IsLevelLoaded() == Loaded && Stream->IsLevelVisible() == Loaded &&
                              Stream->GetLevelStreamingState() ==
                                  (Loaded ? ELevelStreamingState::LoadedVisible : ELevelStreamingState::Unloaded);
        if (!Expected)
        {
            Fail(Loaded ? TEXT("Grobla endpoint reached without loaded visible objective")
                        : TEXT("Port endpoint reached without objective unload"));
            return;
        }
        if (Loaded && District.LastVisibleLevel.GetEvenIfUnreachable())
        {
            Fail(TEXT("previous objective level survived full purge in port"));
            return;
        }
        if (Loaded)
            District.LastVisibleLevel = Stream->GetLoadedLevel();
        SetPhase(Phase);
        District.SettleUntil = Now + 1.0;
        CollectGarbage(GARBAGE_COLLECTION_KEEPFLAGS, true);
    };
    if (District.Phase == decltype(District.Phase)::WalkToPort)
    {
        if (Frames == 1 && (!Stream->IsLevelLoaded() || !Stream->IsLevelVisible()))
        {
            Fail(TEXT("Grobla departure requires the visible objective level"));
            return;
        }
        if (!District.LastVisibleLevel.GetEvenIfUnreachable() && Stream->IsLevelLoaded())
            District.LastVisibleLevel = Stream->GetLoadedLevel();
        const auto &Route = District.Cycle == 0 ? WalkWindowToPort : WalkGroblaToPort;
        if (Point < Route.Num())
        {
            if (Walk(PC, Game, Route[Point], 65))
                ++Point;
            return;
        }
        const FVector WalkTarget = District.Cycle == 0 ? Port : Game->Van->GetActorLocation();
        if (Walk(PC, Game, WalkTarget, District.Cycle == 0 ? 65 : 265))
        {
            Point = 0;
            BeginSettle(false, decltype(District.Phase)::SettlePort);
        }
        return;
    }
    if (District.Phase == decltype(District.Phase)::SettlePort)
    {
        if (Now < District.SettleUntil)
            return;
        if (District.TransitionMs < 0)
        {
            Fail(TEXT("walking route reached port without a completed stream transition"));
            return;
        }
        if (District.LastVisibleLevel.GetEvenIfUnreachable())
        {
            Fail(TEXT("objective level instance survived the unloaded port checkpoint after garbage collection"));
            return;
        }
        District.LastVisibleLevel = nullptr;
        const int32 Objects = [&]() { int32 Count = 0; for (FRawObjectIterator It; It; ++It) ++Count; return Count; }();
        const double PhysicalMiB = double(FPlatformMemory::GetStats().UsedPhysical) / (1024 * 1024);
        PeakMiB = FMath::Max(PeakMiB, PhysicalMiB);
        const int32 ExtraObjects = District.Cycle ? Objects - District.FirstObjects[0] : 0;
        const double ExtraMiB = District.Cycle ? PhysicalMiB - District.FirstMiB[0] : 0;
        UE_LOG(LogTemp, Display,
               TEXT("DISTRICT_CHECKPOINT cycle=%d bank=Port x=%.0f y=%.0f loaded=0 visible=0 transition_ms=%.3f "
                    "chapter=OnAir appeal=Address objective=\"%s\" objects=%d used_physical_mib=%.3f delta_objects=%d delta_mib=%.3f"),
               District.Cycle, Position.X, Position.Y, District.TransitionMs, *Game->Objective(), Objects, PhysicalMiB,
               ExtraObjects, ExtraMiB);
        if (District.Cycle == 0)
        {
            District.FirstObjects[0] = Objects;
            District.FirstMiB[0] = PhysicalMiB;
            SetPhase(decltype(District.Phase)::WalkToVan);
            District.SettleUntil = 0;
            return;
        }
        else if (District.Cycle == 1)
        {
            if (ExtraObjects > MaxObjectGrowth || ExtraMiB > MaxGrowthMiB)
            {
                Fail(TEXT("first-to-last port residency growth exceeded limits"));
                return;
            }
            FrameTimes.Reset();
            PeakMiB = 0;
            SetPhase(decltype(District.Phase)::EnterVan);
            District.SettleUntil = 0;
            return;
        }
        if (District.Cycle > 1 && (ExtraObjects > MaxObjectGrowth || ExtraMiB > MaxGrowthMiB))
        {
            Fail(TEXT("first-to-last port residency growth exceeded limits"));
            return;
        }
        SetPhase(decltype(District.Phase)::EnterVan);
        District.SettleUntil = 0;
        return;
    }
    if (District.Phase == decltype(District.Phase)::WalkToVan)
    {
        if (Point < WalkToVan.Num())
        {
            if (Walk(PC, Game, WalkToVan[Point], 95))
                ++Point;
            return;
        }
        if (Walk(PC, Game, Game->Van->GetActorLocation(), 265))
        {
            SetPhase(decltype(District.Phase)::EnterVan);
            Point = 0;
        }
        return;
    }
    if (District.Phase == decltype(District.Phase)::EnterVan)
    {
        if (!Game->Driving())
        {
            Press(PC, EKeys::F);
            return;
        }
        District.SawVehicleLoaded = false;
        District.SawVehicleUnloaded = false;
        District.SawVehicleLevelObject = false;
        SetPhase(decltype(District.Phase)::Drive);
        Point = 0;
        LastFrameTime = 0;
        return;
    }
    if (District.Phase == decltype(District.Phase)::Drive)
    {
        const auto &Route = District.Cycle == 0 ? VanRouteToBridge : VanLoopRoute;
        if (!Drive(PC, Game, Route))
            return;
        if (!District.SawVehicleLoaded || !District.SawVehicleUnloaded || !District.SawVehicleLevelObject)
        {
            Fail(TEXT("fast van route did not observe a loaded Grobla level instance and its unload"));
            return;
        }
        if (District.VehiclePeakSpeedKmh < 25)
        {
            Fail(TEXT("van crossed Wagi below the required 25 km/h normal-drive threshold"));
            return;
        }
        UE_LOG(LogTemp, Display, TEXT("DISTRICT_VEHICLE cycle=%d top_kmh=%.1f loaded=1 unloaded=1 route=normal-input"),
               District.Cycle, District.VehiclePeakSpeedKmh);
        if (Stream->IsLevelLoaded() || Stream->IsLevelVisible() ||
            Stream->GetLevelStreamingState() != ELevelStreamingState::Unloaded)
        {
            Fail(TEXT("van route did not return the objective package to unloaded state"));
            return;
        }
        SetPhase(decltype(District.Phase)::SettleVehiclePort);
        District.SettleUntil = Now + 1.0;
        CollectGarbage(GARBAGE_COLLECTION_KEEPFLAGS, true);
        return;
    }
    if (District.Phase == decltype(District.Phase)::SettleVehiclePort)
    {
        if (Now < District.SettleUntil)
            return;
        if (District.VehicleLoadedLevel.GetEvenIfUnreachable())
        {
            Fail(TEXT("vehicle crossing unloaded the package but retained its loaded level after purge"));
            return;
        }
        UE_LOG(LogTemp, Display,
               TEXT("DISTRICT_VAN_CHECKPOINT cycle=%d x=%.0f y=%.0f loaded=0 visible=0 transition_ms=%.3f "
                    "chapter=OnAir appeal=Address objective=\"%s\" package=%s"),
               District.Cycle, Game->Van->GetActorLocation().X, Game->Van->GetActorLocation().Y,
               District.MaxObservedTransitionMs, *Game->Objective(), *ObjectivePackage.ToString());
        SetPhase(decltype(District.Phase)::ExitVan);
        District.SettleUntil = 0;
        return;
    }
    if (District.Phase == decltype(District.Phase)::ExitVan)
    {
        if (Game->Driving())
        {
            Press(PC, EKeys::F);
            return;
        }
        SetPhase(decltype(District.Phase)::WalkToGrobla);
        Point = 0;
        LastFrameTime = 0;
        return;
    }
    if (District.Phase == decltype(District.Phase)::WalkToGrobla)
    {
        if (!Walk(PC, Game, WalkToGrobla[Point], 65))
            return;
        if (++Point < WalkToGrobla.Num())
            return;
        if (!Stream->IsLevelLoaded() || !Stream->IsLevelVisible() ||
            Stream->GetLevelStreamingState() != ELevelStreamingState::LoadedVisible)
        {
            Fail(TEXT("walking return did not load the Grobla objective level"));
            return;
        }
        SetPhase(decltype(District.Phase)::SettleGrobla);
        BeginSettle(true, District.Phase);
        return;
    }
    if (District.Phase != decltype(District.Phase)::SettleGrobla || Now < District.SettleUntil)
        return;
    if (!Stream->IsLevelLoaded() || !Stream->IsLevelVisible() || Stream->GetLevelStreamingState() != ELevelStreamingState::LoadedVisible ||
        District.LastVisibleLevel.GetEvenIfUnreachable() != Stream->GetLoadedLevel())
    {
        Fail(TEXT("Grobla objective residency changed during walking checkpoint"));
        return;
    }
    int32 Objects = 0;
    for (FRawObjectIterator It; It; ++It)
        ++Objects;
    const double PhysicalMiB = double(FPlatformMemory::GetStats().UsedPhysical) / (1024 * 1024);
    PeakMiB = FMath::Max(PeakMiB, PhysicalMiB);
    const int32 Bank = 1;
    if (District.Cycle == 1)
    {
        District.FirstObjects[Bank] = Objects;
        District.FirstMiB[Bank] = PhysicalMiB;
    }
    const int32 ExtraObjects = District.Cycle > 1 ? Objects - District.FirstObjects[Bank] : 0;
    const double ExtraMiB = District.Cycle > 1 ? PhysicalMiB - District.FirstMiB[Bank] : 0;
    UE_LOG(LogTemp, Display,
           TEXT("DISTRICT_CHECKPOINT cycle=%d bank=Grobla x=%.0f y=%.0f loaded=1 visible=1 transition_ms=%.3f "
                "chapter=OnAir appeal=Address objective=\"%s\" objects=%d used_physical_mib=%.3f delta_objects=%d delta_mib=%.3f"),
           District.Cycle, Position.X, Position.Y, District.MaxObservedTransitionMs, *Game->Objective(), Objects, PhysicalMiB,
           ExtraObjects, ExtraMiB);
    if (District.MaxObservedTransitionMs > MaxTransitionMs ||
        (District.Cycle == MeasuredCycles && (ExtraObjects > MaxObjectGrowth || ExtraMiB > MaxGrowthMiB)))
    {
        Fail(TEXT("transition latency or first-to-last same-bank growth exceeded limits"));
        return;
    }
    FrameTimes.Sort();
    if (FrameTimes.IsEmpty() || WagiMaxMs <= 0)
    {
        Fail(TEXT("missing crossing frame samples"));
        return;
    }
    auto Q = [&](double Fraction) { return FrameTimes[FMath::CeilToInt(Fraction * FrameTimes.Num()) - 1]; };
    UE_LOG(LogTemp, Display, TEXT("DISTRICT_FRAMES cycle=%d frames=%d p50_ms=%.3f p95_ms=%.3f p99_ms=%.3f "
                                 "max_ms=%.3f wagi_max_ms=%.3f peak_used_physical_mib=%.3f"),
           District.Cycle, FrameTimes.Num(), Q(.50), Q(.95), Q(.99), FrameTimes.Last(), WagiMaxMs, PeakMiB);
    if (District.Cycle && (Q(.50) > MaxMedianMs || Q(.95) > MaxP95Ms || WagiMaxMs > MaxCrossingMs || PeakMiB >= MaxPeakMiB))
    {
        Fail(TEXT("frame time or physical-footprint limit exceeded"));
        return;
    }
    if (District.Cycle == MeasuredCycles)
    {
        UE_LOG(LogTemp, Display, TEXT("DISTRICT_PROFILE PASS walk=1 van=1 loaded_grobla_during_van=1 walk_return=1"));
        SetActorTickEnabled(false);
        FPlatformMisc::RequestExitWithStatus(false, 0, TEXT("District crossings complete"));
        return;
    }
    FrameTimes.Reset();
    PeakMiB = WagiMaxMs = 0;
    District.MaxObservedTransitionMs = 0;
    District.VehiclePeakSpeedKmh = 0;
    District.TransitionMs = -1;
    ++District.Cycle;
    SetPhase(decltype(District.Phase)::WalkToPort);
    District.SettleUntil = 0;
    Point = 0;
    LastFrameTime = 0;
    District.SawVehicleLoaded = District.SawVehicleUnloaded = District.SawVehicleLevelObject = false;
}
