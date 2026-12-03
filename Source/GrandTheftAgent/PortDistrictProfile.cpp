#include "PortDriveCheck.h"
#include "PortGame.h"
#include "PortPerson.h"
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
           TEXT("DISTRICT_EVENT cycle=%d destination=%s t_s=%.6f package=%s from=%s to=%s loaded=%d visible=%d"),
           District.Cycle, District.Returning ? TEXT("Grobla") : TEXT("Port"), Now, *ObjectivePackage.ToString(),
           EnumToString(Before), EnumToString(After), LoadedLevel != nullptr, Stream->IsLevelVisible());
    if ((!District.Returning && After == ELevelStreamingState::MakingInvisible) ||
        (District.Returning && Before == ELevelStreamingState::Unloaded && After != Before))
        District.TransitionStart = Now;
    if (District.TransitionStart > 0 &&
        ((!District.Returning && After == ELevelStreamingState::Unloaded) ||
         (District.Returning && After == ELevelStreamingState::LoadedVisible)))
        District.TransitionMs = (Now - District.TransitionStart) * 1000;
}

void APortDriveCheck::TickDistrict(APlayerController *PC, APortGame *Game)
{
    auto *Stream = District.Stream.Get();
    if (!Stream || PC->GetPawn() != Game->Iga || Game->Chapter != EChapter::OnAir ||
        Game->Appeal != EAppeal::Address || Game->Talking())
    {
        Fail(TEXT("lost streamed package, controlled pawn or active address objective"));
        return;
    }
    const bool Returning = District.Returning;
    if (Frames == 1 && !Returning)
    {
        if (!Stream->IsLevelLoaded() || !Stream->IsLevelVisible())
        {
            Fail(TEXT("Grobla departure requires the visible objective level"));
            return;
        }
        District.LastVisibleLevel = Stream->GetLoadedLevel();
    }
    // Both endpoints lie beyond the streaming hysteresis. Follow the open Wagi carriageway.
    static const FVector Mid(11900, 9700, 0), Port(11900, 3000, 0), Grobla(11900, 10100, 0);
    const FVector Position = Game->Iga->GetActorLocation();
    const double Now = FPlatformTime::Seconds();
    const bool ExpectedState = Stream->IsLevelLoaded() == Returning && Stream->IsLevelVisible() == Returning &&
        Stream->GetLevelStreamingState() == (Returning ? ELevelStreamingState::LoadedVisible : ELevelStreamingState::Unloaded);
    if (District.SettleUntil == 0)
    {
        SampleBridge(Position, 0);
        if (Point == 0 && !Returning)
        {
            if (Walk(PC, Game, Mid, 65))
                ++Point;
            return;
        }
        if (!Walk(PC, Game, Returning ? Grobla : Port, 65))
            return;
        if (!ExpectedState || District.TransitionMs < 0)
        {
            Fail(TEXT("endpoint reached without completed hide/unload or load/show events"));
            return;
        }
        // Stop route timing here. Both checkpoints use the same full purge and wall-clock dwell.
        LastFrameTime = 0;
        CollectGarbage(GARBAGE_COLLECTION_KEEPFLAGS, true);
        District.SettleUntil = FPlatformTime::Seconds() + 1.0;
        return;
    }
    if (Now < District.SettleUntil)
        return;
    if (!ExpectedState || (!Returning && District.LastVisibleLevel.GetEvenIfUnreachable()))
    {
        Fail(TEXT("objective level residency changed or previous level survived full purge in port"));
        return;
    }
    int32 Objects = 0;
    for (FRawObjectIterator It; It; ++It)
        ++Objects;
    const double PhysicalMiB = double(FPlatformMemory::GetStats().UsedPhysical) / (1024 * 1024);
    PeakMiB = FMath::Max(PeakMiB, PhysicalMiB);
    const int32 Bank = Returning ? 1 : 0;
    if (District.Cycle == 1)
    {
        District.FirstObjects[Bank] = Objects;
        District.FirstMiB[Bank] = PhysicalMiB;
    }
    const int32 ExtraObjects = District.Cycle ? Objects - District.FirstObjects[Bank] : 0;
    const double ExtraMiB = District.Cycle ? PhysicalMiB - District.FirstMiB[Bank] : 0;
    UE_LOG(LogTemp, Display,
           TEXT("DISTRICT_CHECKPOINT cycle=%d bank=%s x=%.0f y=%.0f loaded=%d visible=%d transition_ms=%.3f "
                "chapter=OnAir appeal=Address objective=\"%s\" objects=%d used_physical_mib=%.3f delta_objects=%d delta_mib=%.3f"),
           District.Cycle, Returning ? TEXT("Grobla") : TEXT("Port"), Position.X, Position.Y, Stream->IsLevelLoaded(),
           Stream->IsLevelVisible(), District.TransitionMs, *Game->Objective(), Objects, PhysicalMiB, ExtraObjects, ExtraMiB);
    if (District.TransitionMs > MaxTransitionMs ||
        (District.Cycle == MeasuredCycles && (ExtraObjects > MaxObjectGrowth || ExtraMiB > MaxGrowthMiB)))
    {
        Fail(TEXT("transition latency or first-to-last same-bank growth exceeded limits"));
        return;
    }
    if (Returning)
    {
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
            UE_LOG(LogTemp, Display, TEXT("DISTRICT_PROFILE PASS"));
            SetActorTickEnabled(false);
            FPlatformMisc::RequestExitWithStatus(false, 0, TEXT("District crossings complete"));
            return;
        }
        FrameTimes.Reset();
        PeakMiB = WagiMaxMs = 0;
        ++District.Cycle;
    }
    District.Returning = !Returning;
    District.SettleUntil = District.TransitionStart = 0;
    District.TransitionMs = -1;
    Next(PC, EStep::DistrictCrossings);
}
