#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "RehearsalProgress.h"
#include "RehearsalGame.generated.h"

class APortPerson;
class ARouteSixLane;
enum class ERehearsalScene { None, Curtain, Private, OnMic, Children, Install, Timetable, Replay };

UCLASS()
class ARehearsalGame : public AGameModeBase
{
    GENERATED_BODY()
  public:
    ARehearsalGame();
    void Tick(float DeltaSeconds) override;
    void EndPlay(const EEndPlayReason::Type Reason) override;
    void Use();
    void Alternate();
    void Back();
    void Replay();
    void SwitchEpisode();
    void Language();
    void Voice();
    bool Choosing() const;
    const TCHAR *Prompt() const;
    const TCHAR *Objective() const;
    FString Line() const;
    FString Speaker() const;
    FVector Destination() const;
    bool HasBusArrived() const;
    static FString Text(const TCHAR *Key);
    static const FVector Flat, Bakery, Socket, Timetable, Start;
    FRehearsalProgress Progress;
    ERehearsalScene Scene = ERehearsalScene::None;
    bool bReady = false, bVoice = true, bSaveWarning = false, bSetupFailed = false;
    bool bBoardMissing = false, bBoardAttachmentsRemoved = false, bReusedAnchorUntouched = false;
    bool bRelocatedAnchor = false, bReplacedAnchor = false;
    UPROPERTY() TObjectPtr<APortPerson> Ewa;
    UPROPERTY() TObjectPtr<APortPerson> Maja;
    UPROPERTY() TObjectPtr<APortPerson> Lena;
    UPROPERTY() TObjectPtr<AActor> Board;
    UPROPERTY() TObjectPtr<AActor> Bus;
    UPROPERTY() TObjectPtr<ARouteSixLane> BusApproach;
    UPROPERTY() TObjectPtr<AActor> ReusedBoardTestProp;
    FTransform ReusedBoardTestTransform;

  private:
    bool Near(FVector P) const;
    void BeginScene(ERehearsalScene NewScene);
    void Speak();
    void SetProgress(FRehearsalProgress State);
    void Arrange(bool bResuming);
    void FollowEwa();
    void DriveBus(float DeltaSeconds);
    ARouteSixLane *SelectedBusExit() const;
    int32 Page = 0;
    bool bProtectSave = false;
    UPROPERTY() TObjectPtr<AActor> Curtain;
    FVector ClosedCurtain, BoardAtBakery, BusHalfSize;
    UPROPERTY() TObjectPtr<ARouteSixLane> BusLane;
    float DistanceOnLane = 0;
    TArray<FVector> Trail;
};

UCLASS()
class ARehearsalControls : public APlayerController
{
    GENERATED_BODY()
    void SetupInputComponent() override;
    void Use();
    void Alternate();
    void Back();
    void Replay();
    void SwitchEpisode();
    void Language();
    void Voice();
    void Quit();
};

UCLASS()
class ARehearsalHUD : public AHUD
{
    GENERATED_BODY()
    void DrawHUD() override;
};
