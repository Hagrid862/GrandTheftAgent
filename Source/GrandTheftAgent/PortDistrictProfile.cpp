#include "PortDriveCheck.h"
#include "PortGame.h"
#include "PortPerson.h"
#include "PortVan.h"
#include "Audio.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Level.h"
#include "Engine/LevelStreaming.h"
#include "AudioDeviceManager.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "Misc/App.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Streaming/LevelStreamingDelegates.h"
#include "UObject/GarbageCollection.h"
#include "UObject/UObjectIterator.h"
#if !UE_BUILD_SHIPPING
#include "AudioMixerBlueprintLibrary.h"
#include "UnrealClient.h"
#endif

namespace
{
constexpr int32 MeasuredCycles = 3;
constexpr double MaxMedianMs = 16.7, MaxP95Ms = 25, MaxCrossingMs = 100;
constexpr double MaxPeakMiB = 4096, MaxGrowthMiB = 64, MaxTransitionMs = 2000;
constexpr int32 MaxObjectGrowth = 16;
const FName ObjectivePackage(TEXT("/Game/Port/L_GroblaObjectives"));
} // namespace

#if !UE_BUILD_SHIPPING
namespace
{
uint32 ReadMediaU32LE(const uint8 *Bytes)
{
    return uint32(Bytes[0]) | (uint32(Bytes[1]) << 8) | (uint32(Bytes[2]) << 16) | (uint32(Bytes[3]) << 24);
}

bool IsCompletePcmWav(const FString &Path)
{
    TArray<uint8> Bytes;
    if (!FFileHelper::LoadFileToArray(Bytes, *Path) || Bytes.Num() < 44 ||
        FMemory::Memcmp(Bytes.GetData(), "RIFF", 4) != 0 || FMemory::Memcmp(Bytes.GetData() + 8, "WAVE", 4) != 0 ||
        uint64(ReadMediaU32LE(Bytes.GetData() + 4)) + 8 != uint64(Bytes.Num()))
        return false;

    FWaveModInfo WaveInfo;
    if (!WaveInfo.ReadWaveInfo(Bytes.GetData(), Bytes.Num()) || !WaveInfo.pMasterSize || !WaveInfo.pWaveDataSize ||
        !WaveInfo.pFormatTag || !WaveInfo.pChannels || !WaveInfo.pSamplesPerSec || !WaveInfo.pBitsPerSample ||
        !WaveInfo.pBlockAlign)
        return false;
    return *WaveInfo.pMasterSize + uint64(8) == uint64(Bytes.Num()) &&
           *WaveInfo.pFormatTag == FWaveModInfo::WAVE_INFO_FORMAT_PCM && *WaveInfo.pChannels > 0 &&
           *WaveInfo.pSamplesPerSec > 0 && *WaveInfo.pBitsPerSample == 16 &&
           *WaveInfo.pBlockAlign == *WaveInfo.pChannels * sizeof(int16) && *WaveInfo.pWaveDataSize > 0 &&
           WaveInfo.SampleDataSize == *WaveInfo.pWaveDataSize && WaveInfo.SampleDataEnd <= WaveInfo.WaveDataEnd &&
           WaveInfo.SampleDataSize % *WaveInfo.pBlockAlign == 0;
}

bool IsCompletePng(const FString &Path)
{
    TArray<uint8> Bytes;
    static const uint8 Signature[] = {0x89, 'P', 'N', 'G', 0x0d, 0x0a, 0x1a, 0x0a};
    static const uint8 EndChunk[] = {0x00, 0x00, 0x00, 0x00, 'I', 'E', 'N', 'D', 0xae, 0x42, 0x60, 0x82};
    return FFileHelper::LoadFileToArray(Bytes, *Path) && Bytes.Num() >= 33 &&
           FMemory::Memcmp(Bytes.GetData(), Signature, sizeof(Signature)) == 0 &&
           FMemory::Memcmp(Bytes.GetData() + Bytes.Num() - sizeof(EndChunk), EndChunk, sizeof(EndChunk)) == 0;
}
} // namespace

void APortDriveCheck::FailDistrictMedia(const TCHAR *Reason)
{
    DistrictMedia.Enabled = false;
    UE_LOG(LogTemp, Error, TEXT("DISTRICT_MEDIA FAIL run=%s reason=%s"), *DistrictMedia.RunId, Reason);
    FPlatformMisc::RequestExitWithStatus(false, 1, TEXT("District media collection failed"));
}

bool APortDriveCheck::CheckDistrictMediaStartup(double Now)
{
    if (!DistrictMedia.Enabled)
        return false;
    if (DistrictMedia.StartupLogged)
        return true;
    if (GEngine && FAudioDeviceManager::GetAudioMixerDeviceFromWorldContext(this))
    {
        DistrictMedia.StartupLogged = true;
        UE_LOG(LogTemp, Display, TEXT("DISTRICT_MEDIA READY run=%s audio=engine-mixer-master viewport=game"),
               *DistrictMedia.RunId);
        return true;
    }
    if (Now >= DistrictMedia.StartupDeadline)
    {
        UE_LOG(LogTemp, Error,
               TEXT("DISTRICT_MEDIA SKIP run=%s reason=audio-mixer-unavailable startup_timeout_s=5"),
               *DistrictMedia.RunId);
        FailDistrictMedia(TEXT("audio-mixer-unavailable"));
    }
    return false;
}

void APortDriveCheck::StartDistrictMediaWindow(int32 WindowIndex, const FVector &Position, double Now)
{
    auto &Window = WindowIndex == 0 ? DistrictMedia.Drive : DistrictMedia.WalkReturn;
    Window.Name = WindowIndex == 0 ? TEXT("drive") : TEXT("walk_return");
    Window.bStarted = true;
    DistrictMedia.ActiveWindow = WindowIndex;
    DistrictMedia.FrameIndex = 0;
    DistrictMedia.WindowStart = Now;
    DistrictMedia.LastFrame = Now - .5;
    DistrictMedia.LastPosition = Position;
    DistrictMedia.AudioName = FString::Printf(TEXT("PortDistrictMedia_%s_cycle0_%s"), *DistrictMedia.RunId,
                                              *Window.Name);
    UAudioMixerBlueprintLibrary::StartRecordingOutput(this, WindowIndex == 0 ? 8.f : 10.f, nullptr);
    DistrictMedia.RecordingAudio = true;
    const int32 SeamY = WindowIndex == 0 ? 5510 : 8870;
    const int32 PreRollCm = FMath::Abs(FMath::RoundToInt(Position.Y) - SeamY);
    const int32 PostRollCm = WindowIndex == 0 ? 1010 : 930;
    UE_LOG(LogTemp, Display,
           TEXT("DISTRICT_MEDIA WINDOW_START run=%s window=%s cycle=0 driver=%s package=%s seam_y=%d "
                "pre_roll_cm=%d post_roll_cm=%d t_s=%.6f x=%.0f y=%.0f audio_source=engine-master-output"),
           *DistrictMedia.RunId, *Window.Name, WindowIndex == 0 ? TEXT("van") : TEXT("walker"),
           *ObjectivePackage.ToString(), SeamY, PreRollCm, PostRollCm, Now, Position.X, Position.Y);
}

void APortDriveCheck::StopDistrictMediaWindow(const FVector &Position, double Now)
{
    if (DistrictMedia.ActiveWindow == INDEX_NONE)
        return;
    auto &Window = DistrictMedia.ActiveWindow == 0 ? DistrictMedia.Drive : DistrictMedia.WalkReturn;
    if (DistrictMedia.RecordingAudio)
    {
        UAudioMixerBlueprintLibrary::StopRecordingOutput(this, EAudioRecordingExportType::WavFile,
                                                         DistrictMedia.AudioName, TEXT(""), nullptr);
        DistrictMedia.RecordingAudio = false;
        const FString AudioPath = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("BouncedWavFiles"),
                                                  DistrictMedia.AudioName + TEXT(".wav"));
        DistrictMedia.PendingOutputs.Add({AudioPath, Window.Name, Now + 8.0, true});
        DistrictMedia.AudioWritePending = true;
        UE_LOG(LogTemp, Display,
               TEXT("DISTRICT_MEDIA AUDIO_STOP run=%s window=%s t_s=%.6f x=%.0f y=%.0f file=%s"),
               *DistrictMedia.RunId, *Window.Name, Now, Position.X, Position.Y, *AudioPath);
    }
    Window.bStopped = true;
    DistrictMedia.ActiveWindow = INDEX_NONE;
    UE_LOG(LogTemp, Display,
           TEXT("DISTRICT_MEDIA WINDOW_STOP run=%s window=%s elapsed_s=%.3f frames=%d transition_seen=%d "
                "t_s=%.6f x=%.0f y=%.0f"),
           *DistrictMedia.RunId, *Window.Name, Now - DistrictMedia.WindowStart, Window.FramesRequested,
           Window.bSawTransition, Now, Position.X, Position.Y);
    if (!Window.bSawTransition)
    {
        UE_LOG(LogTemp, Warning,
               TEXT("DISTRICT_MEDIA TRANSITION_MISSING run=%s window=%s package=%s t_s=%.6f x=%.0f y=%.0f"),
               *DistrictMedia.RunId, *Window.Name, *ObjectivePackage.ToString(), Now, Position.X, Position.Y);
        FailDistrictMedia(Window.Name == TEXT("drive") ? TEXT("drive-stream-unload-missing")
                                                        : TEXT("walk-return-stream-load-missing"));
    }
}

void APortDriveCheck::TickDistrictMedia(const FVector &Position, bool Driving, double Now)
{
    DistrictMedia.LastPosition = Position;
    if (!DistrictMedia.Enabled)
        return;
    if (!DistrictMedia.StartupLogged)
        return;

    if (Now >= DistrictMedia.NextOutputCheck)
    {
        DistrictMedia.NextOutputCheck = Now + .2;
        for (int32 Index = DistrictMedia.PendingOutputs.Num() - 1; Index >= 0; --Index)
        {
            auto &Output = DistrictMedia.PendingOutputs[Index];
            const int64 Size = IFileManager::Get().FileSize(*Output.Path);
            const bool bReady = Size > 0 && (Output.bAudio ? IsCompletePcmWav(Output.Path) : IsCompletePng(Output.Path));
            if (bReady)
            {
                auto &Window = Output.Window == TEXT("drive") ? DistrictMedia.Drive : DistrictMedia.WalkReturn;
                if (Output.bAudio)
                {
                    Window.bAudioReady = true;
                    DistrictMedia.AudioWritePending = false;
                }
                else
                    ++Window.FramesReady;
                UE_LOG(LogTemp, Display,
                       TEXT("DISTRICT_MEDIA OUTPUT_READY run=%s window=%s kind=%s bytes=%lld file=%s finalized=1"),
                       *DistrictMedia.RunId, *Output.Window, Output.bAudio ? TEXT("audio") : TEXT("viewport-frame"),
                       Size, *Output.Path);
                DistrictMedia.PendingOutputs.RemoveAtSwap(Index);
            }
            else if (Now >= Output.Deadline)
            {
                const bool bAudioOutput = Output.bAudio;
                const FString FailedPath = Output.Path;
                const FString FailedWindow = Output.Window;
                UE_LOG(LogTemp, Error,
                       TEXT("DISTRICT_MEDIA OUTPUT_UNAVAILABLE run=%s window=%s kind=%s file=%s timeout_s=8"),
                       *DistrictMedia.RunId, *FailedWindow,
                       bAudioOutput ? TEXT("audio-wav-finalization") : TEXT("viewport-png-finalization"), *FailedPath);
                if (DistrictMedia.RecordingAudio)
                    StopDistrictMediaWindow(Position, Now);
                FailDistrictMedia(bAudioOutput ? TEXT("master-audio-output-not-finalized")
                                               : TEXT("viewport-frame-not-finalized"));
                return;
            }
        }
    }

    auto MarkReady = [&](FDistrictMediaWindow &Window)
    {
        if (Window.bStarted && Window.bStopped && Window.bSawTransition && Window.bAudioReady && Window.FramesRequested > 0 &&
            Window.FramesReady == Window.FramesRequested && !Window.bReady)
        {
            Window.bReady = true;
            UE_LOG(LogTemp, Display,
                   TEXT("DISTRICT_MEDIA WINDOW_READY run=%s window=%s audio=1 viewport_frames=%d"),
                   *DistrictMedia.RunId, *Window.Name, Window.FramesReady);
        }
    };
    MarkReady(DistrictMedia.Drive);
    MarkReady(DistrictMedia.WalkReturn);
    if (DistrictMedia.Drive.bReady && DistrictMedia.WalkReturn.bReady)
    {
        DistrictMedia.Enabled = false;
        UE_LOG(LogTemp, Display,
               TEXT("DISTRICT_MEDIA COMPLETE run=%s windows=drive,walk_return cycle=0 audio=master "
                    "frames=game-viewport"),
               *DistrictMedia.RunId);
        FPlatformMisc::RequestExitWithStatus(false, 0, TEXT("District media collection complete"));
        return;
    }
    if (DistrictMedia.WarmupFinished && Now >= DistrictMedia.WarmupDeadline)
    {
        DistrictMedia.Enabled = false;
        UE_LOG(LogTemp, Warning,
               TEXT("DISTRICT_MEDIA INCOMPLETE run=%s drive_ready=%d walk_return_ready=%d cutoff_s=10"),
               *DistrictMedia.RunId, DistrictMedia.Drive.bReady, DistrictMedia.WalkReturn.bReady);
        FailDistrictMedia(TEXT("warmup-window-deadline-exceeded"));
        return;
    }

    const bool bDriveZone = Position.X >= 11000 && Position.Y > 4500 && Position.Y <= 6500;
    const bool bWalkZone = Position.X >= 11000 && Position.Y >= 7900 && Position.Y < 9800;
    if (District.Cycle == 0 && DistrictMedia.ActiveWindow == INDEX_NONE && !DistrictMedia.AudioWritePending)
    {
        if (District.Phase == decltype(District.Phase)::Drive && Driving && bDriveZone &&
            !DistrictMedia.Drive.bStarted)
            StartDistrictMediaWindow(0, Position, Now);
        else if (District.Phase == decltype(District.Phase)::WalkToGrobla && !Driving && bWalkZone &&
                 !DistrictMedia.WalkReturn.bStarted)
            StartDistrictMediaWindow(1, Position, Now);
    }
    if (DistrictMedia.ActiveWindow == INDEX_NONE)
        return;

    auto &Window = DistrictMedia.ActiveWindow == 0 ? DistrictMedia.Drive : DistrictMedia.WalkReturn;
    if (Now - DistrictMedia.LastFrame >= .5 && DistrictMedia.FrameIndex < 24)
    {
        const FString FileName = FString::Printf(TEXT("PortDistrictMedia_%s_cycle0_%s_%02d.png"),
                                                 *DistrictMedia.RunId, *Window.Name, DistrictMedia.FrameIndex++);
        const FString Path = FPaths::Combine(DistrictMedia.ScreenDirectory, FileName);
        FScreenshotRequest::RequestScreenshot(Path, false, false, false, FIntRect(), true);
        Window.FramesRequested++;
        DistrictMedia.PendingOutputs.Add({Path, Window.Name, Now + 8.0, false});
        DistrictMedia.LastFrame = Now;
        UE_LOG(LogTemp, Display,
               TEXT("DISTRICT_MEDIA FRAME_REQUEST run=%s window=%s frame=%d t_s=%.6f x=%.0f y=%.0f "
                    "source=game-viewport file=%s"),
               *DistrictMedia.RunId, *Window.Name, Window.FramesRequested, Now, Position.X, Position.Y, *Path);
    }

    const bool bExitedCapture = DistrictMedia.ActiveWindow == 0 ? Position.Y <= 4500 : Position.Y >= 9800;
    const double MaxWindowSeconds = DistrictMedia.ActiveWindow == 0 ? 8.0 : 10.0;
    if (Now - DistrictMedia.WindowStart >= MaxWindowSeconds || bExitedCapture)
        StopDistrictMediaWindow(Position, Now);
}
#endif

void APortDriveCheck::BeginPlay()
{
    Super::BeginPlay();
#if !UE_BUILD_SHIPPING
    const bool bMediaFlag = FParse::Param(FCommandLine::Get(), TEXT("PortDistrictMedia"));
    if (bMediaFlag && !District.Enabled)
    {
        DistrictMedia.RunId = FGuid::NewGuid().ToString(EGuidFormats::Digits);
        UE_LOG(LogTemp, Error,
               TEXT("DISTRICT_MEDIA FAIL run=%s reason=PortDistrictMedia-requires-PortDistrictProfile"),
               *DistrictMedia.RunId);
        FPlatformMisc::RequestExitWithStatus(false, 1, TEXT("PortDistrictMedia requires PortDistrictProfile"));
        return;
    }
#endif
    if (!District.Enabled)
        return;
#if !UE_BUILD_SHIPPING
    DistrictMedia.Requested = bMediaFlag;
    if (DistrictMedia.Requested)
    {
        DistrictMedia.RunId = FGuid::NewGuid().ToString(EGuidFormats::Digits);
        DistrictMedia.StartupDeadline = FPlatformTime::Seconds() + 5.0;
        auto *MediaGame = GetWorld()->GetAuthGameMode<APortGame>();
        if (!MediaGame)
        {
            UE_LOG(LogTemp, Error, TEXT("DISTRICT_MEDIA SKIP run=%s reason=game-mode-unavailable"),
                   *DistrictMedia.RunId);
            FailDistrictMedia(TEXT("game-mode-unavailable"));
        }
        else if (!GEngine || !GEngine->GameViewport || !GEngine->GameViewport->Viewport)
        {
            UE_LOG(LogTemp, Error,
                   TEXT("DISTRICT_MEDIA SKIP run=%s reason=game-viewport-unavailable"), *DistrictMedia.RunId);
            FailDistrictMedia(TEXT("game-viewport-unavailable"));
        }
        else
        {
            if (MediaGame->bVoice)
                MediaGame->Voice();
            FParse::Value(FCommandLine::Get(), TEXT("PortScreens="), DistrictMedia.ScreenDirectory);
            if (DistrictMedia.ScreenDirectory.IsEmpty())
                DistrictMedia.ScreenDirectory = FPaths::Combine(FPaths::ScreenShotDir(), TEXT("PortDistrictMedia"));
            DistrictMedia.ScreenDirectory = FPaths::ConvertRelativePathToFull(DistrictMedia.ScreenDirectory);
            if (!IFileManager::Get().MakeDirectory(*DistrictMedia.ScreenDirectory, true))
            {
                UE_LOG(LogTemp, Error,
                       TEXT("DISTRICT_MEDIA SKIP run=%s reason=screenshot-directory-unavailable path=%s"),
                       *DistrictMedia.RunId, *DistrictMedia.ScreenDirectory);
                FailDistrictMedia(TEXT("screenshot-directory-unavailable"));
            }
            else
            {
                DistrictMedia.Enabled = true;
                UE_LOG(LogTemp, Display,
                       TEXT("DISTRICT_MEDIA STARTUP run=%s timeout_s=5 screenshot_source=game-viewport "
                            "audio_source=engine-master-output screen_dir=%s audio_dir=%s"),
                       *DistrictMedia.RunId, *DistrictMedia.ScreenDirectory,
                       *FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("BouncedWavFiles")));
            }
        }
    }
#endif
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
#if !UE_BUILD_SHIPPING
    if (DistrictMedia.RecordingAudio)
        StopDistrictMediaWindow(DistrictMedia.LastPosition, FPlatformTime::Seconds());
#endif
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
#if !UE_BUILD_SHIPPING
    if (District.Cycle == 0 && DistrictMedia.Enabled && DistrictMedia.ActiveWindow != INDEX_NONE &&
        Stream == District.Stream.Get())
    {
        auto &Window = DistrictMedia.ActiveWindow == 0 ? DistrictMedia.Drive : DistrictMedia.WalkReturn;
        const bool bExpectedTransition = DistrictMedia.ActiveWindow == 0
                                             ? After == ELevelStreamingState::Unloaded
                                             : Before == ELevelStreamingState::Unloaded &&
                                                   After == ELevelStreamingState::Loading;
        Window.bSawTransition |= bExpectedTransition;
        auto *Game = GetWorld()->GetAuthGameMode<APortGame>();
        const FVector Position = Game && Game->Driving() ? Game->Van->GetActorLocation()
                                                          : Game && Game->Iga ? Game->Iga->GetActorLocation()
                                                                              : FVector::ZeroVector;
        UE_LOG(LogTemp, Display,
               TEXT("DISTRICT_MEDIA STREAM_EVENT run=%s window=%s cycle=0 transition=%s from=%s to=%s "
                    "expected=%d t_s=%.6f x=%.0f y=%.0f package=%s"),
               *DistrictMedia.RunId, *Window.Name, EnumToString(After), EnumToString(Before), EnumToString(After),
               bExpectedTransition, Now, Position.X, Position.Y, *ObjectivePackage.ToString());
    }
#endif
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
#if !UE_BUILD_SHIPPING
    if (DistrictMedia.Requested)
        TickDistrictMedia(Position, Driving, Now);
#endif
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
        if (District.Cycle == 1)
        {
            District.FirstObjects[0] = Objects;
            District.FirstMiB[0] = PhysicalMiB;
        }
        const int32 ExtraObjects = District.Cycle > 1 ? Objects - District.FirstObjects[0] : 0;
        const double ExtraMiB = District.Cycle > 1 ? PhysicalMiB - District.FirstMiB[0] : 0;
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
#if !UE_BUILD_SHIPPING
    if (District.Cycle == 1 && DistrictMedia.Enabled)
    {
        DistrictMedia.WarmupFinished = true;
        DistrictMedia.WarmupDeadline = Now + 10.0;
    }
#endif
    SetPhase(decltype(District.Phase)::WalkToPort);
    District.SettleUntil = 0;
    Point = 0;
    LastFrameTime = 0;
    District.SawVehicleLoaded = District.SawVehicleUnloaded = District.SawVehicleLevelObject = false;
}
