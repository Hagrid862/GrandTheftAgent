#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "InputCoreTypes.h"
#include "PortDriveCheck.generated.h"
class APlayerController;
class APortGame;
class UBoxComponent;
class ULevelStreaming;
enum class ELevelStreamingState : uint8;
UCLASS(NotBlueprintable, Transient)
class APortDriveCheck : public AActor
{
    GENERATED_BODY()
  public:
    APortDriveCheck();
    void BeginPlay() override;
    void EndPlay(const EEndPlayReason::Type Reason) override;
    void Tick(float DeltaSeconds) override;

  private:
    enum class EStep
    {
        Offer,
        Board,
        ToAla,
        Leave,
        Meet,
        Read,
        BoardAgain,
        ToContact,
        LeaveAgain,
        Decide,
        Return,
        Open,
        Replay,
        Done,
        ToWindow,
        AtWindow,
        DistrictCrossings,
        ToDoor,
        AtDoor,
        ToFile,
        AtFile,
        NewRun,
        BridgeTour,
        StreamOut,
        AwaitStreamOut,
        StreamBack,
        AwaitStreamBack,
        CheckExits
    };
    enum class EExitStep
    {
        TryDefaultExit,
        CheckDefaultExit,
        BlockDoor,
        CheckFallback,
        BlockAll,
        CheckBlocked,
        Drive,
        Stop,
        Retry,
        CheckRecovery,
        Finish
    };
    EExitStep ExitStep = EExitStep::TryDefaultExit;
    UPROPERTY() TArray<TObjectPtr<UBoxComponent>> ExitBlockers;
    UPROPERTY() TObjectPtr<UBoxComponent> RearExitBlocker;
    FVector VanBeforeThrottle;
    void CheckVanExits(APlayerController *PC, APortGame *Game);
    EStep Step = EStep::Offer;
    int32 Run = 0, Point = 0, Frames = 0;
    float Age = 0;
    bool bProfile = false;
#if !UE_BUILD_SHIPPING
    bool bMissingObjectiveTest = false;
    bool bMissingObjectiveInjected = false;
    double MissingObjectiveSetupTime = 0;
    TWeakObjectPtr<ULevelStreaming> MissingObjectiveStream;
#endif
    int32 ProfilePass = 0;
    double LastFrameTime = 0, PeakMiB = 0;
    double SolnyMaxMs = 0, WagiMaxMs = 0;
    double SolnySeconds = 0, WagiSeconds = 0, MaxBridgeSpeed = 0;
    TArray<double> FrameTimes;
    void SampleBridge(const FVector &Position, float Speed);
    void ReportBridge();
    struct
    {
        enum class EPhase : uint8
        {
            WalkToPort,
            WalkToVan,
            EnterVan,
            Drive,
            SettleVehiclePort,
            ExitVan,
            WalkToGrobla,
            SettlePort,
            SettleGrobla
        };
        bool Enabled = false;
        EPhase Phase = EPhase::WalkToPort;
        bool SawVehicleLoaded = false, SawVehicleUnloaded = false, SawVehicleLevelObject = false;
        int32 Cycle = 0;
        TWeakObjectPtr<ULevelStreaming> Stream;
        TWeakObjectPtr<ULevel> LastVisibleLevel;
        TWeakObjectPtr<ULevel> VehicleLoadedLevel;
        double TransitionStart = 0, TransitionMs = -1, SettleUntil = 0;
        double MaxObservedTransitionMs = 0;
        double VehiclePeakSpeedKmh = 0;
        int32 FirstObjects[2]{};
        double FirstMiB[2]{};
    } District;
#if !UE_BUILD_SHIPPING
    struct FDistrictMediaOutput
    {
        FString Path, Window;
        double Deadline = 0;
        bool bAudio = false;
    };
    struct FDistrictMediaWindow
    {
        FString Name;
        bool bStarted = false, bStopped = false, bAudioReady = false, bReady = false, bSawTransition = false;
        int32 FramesRequested = 0, FramesReady = 0;
    };
    struct
    {
        bool Requested = false, Enabled = false, StartupLogged = false, RecordingAudio = false;
        bool AudioWritePending = false;
        bool WarmupFinished = false;
        int32 ActiveWindow = INDEX_NONE, FrameIndex = 0;
        double StartupDeadline = 0, WindowStart = 0, LastFrame = 0, WarmupDeadline = 0, NextOutputCheck = 0;
        FString RunId, ScreenDirectory, AudioName;
        FVector LastPosition = FVector::ZeroVector;
        FDistrictMediaWindow Drive, WalkReturn;
        TArray<FDistrictMediaOutput> PendingOutputs;
    } DistrictMedia;
    void StartDistrictMediaWindow(int32 Window, const FVector &Position, double Now);
    void StopDistrictMediaWindow(const FVector &Position, double Now);
    bool CheckDistrictMediaStartup(double Now);
    void TickDistrictMedia(const FVector &Position, bool Driving, double Now);
    void FailDistrictMedia(const TCHAR *Reason);
#endif
    void DistrictStateChanged(UWorld *World, const ULevelStreaming *Stream, ULevel *LoadedLevel,
                              ELevelStreamingState Before, ELevelStreamingState After);
    void TickDistrict(APlayerController *PC, APortGame *Game);
    FTransform SavedVan;
    bool SawMap = false;
    bool AwaitingCancel = false, Cancelled = false, TriedMovingExit = false, SawEvidence = false;
    TSet<FKey> Held;
    void Key(APlayerController *PC, FKey Button, bool Down);
    void Next(APlayerController *PC, EStep NextStep);
    void Fail(const TCHAR *What);
    void Photo(const TCHAR *Name);
    void Press(APlayerController *PC, FKey Button);
    bool Walk(APlayerController *PC, APortGame *Game, FVector Target, float Radius);
    bool Drive(APlayerController *PC, APortGame *Game, const TArray<FVector2D> &Route);
};
