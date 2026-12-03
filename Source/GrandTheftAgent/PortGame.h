#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "PortGame.generated.h"
class APortPerson;
class APortVan;
class ACameraActor;
enum class EChapter
{
    Offer,
    Ledger,
    Choose,
    Keys,
    Home,
    OnAir
};
enum class EScene
{
    None,
    Offer,
    Ledger,
    Korda,
    Radio,
    Unlock,
    OfficeKeys,
    OfficeRadio,
    Plate,
    Submit
};
enum class EAppeal
{
    Window,
    Address,
    Submit,
    Filed
};
struct FSpokenLine
{
    const TCHAR *Who;
    FString Words;
};
UCLASS()
class APortGame : public AGameModeBase
{
    GENERATED_BODY()
  public:
    APortGame();
    void Tick(float Delta) override;
    void EndPlay(const EEndPlayReason::Type Reason) override;
    void Interact();
    void Vehicle();
    void ResetMission();
    void Cancel();
    void Voice();
    void ToggleLanguage();
    bool Talking() const
    {
        return Scene != EScene::None;
    }
    bool Driving() const;
    FString Objective() const;
    FString Prompt() const;
    FSpokenLine CurrentLine() const;
    bool LastLine() const;
    bool HasBook() const
    {
        return Chapter == EChapter::Choose;
    }
    APortPerson *Contact() const;
    EChapter Chapter = EChapter::Offer;
    EScene Scene = EScene::None;
    int32 Page = 0;
    bool bVoice = true;
    bool bConfirmRehearsalSwitch = false;
    UPROPERTY() TObjectPtr<APortPerson> Iga;
    UPROPERTY() TObjectPtr<APortPerson> Korda;
    UPROPERTY() TObjectPtr<APortPerson> Ala;
    UPROPERTY() TObjectPtr<APortPerson> Rysa;
    UPROPERTY() TObjectPtr<APortVan> Van;
    UPROPERTY() TObjectPtr<AActor> Shutter;
    UPROPERTY() TObjectPtr<AActor> OnAirLamp;
    UPROPERTY() TObjectPtr<AActor> ReceiptDisplay;
    static const FVector Garage, Window, Door;
    EAppeal Appeal = EAppeal::Window;
    bool InGroblaMission() const
    {
        return Chapter == EChapter::Home || Chapter == EChapter::OnAir;
    }
    FVector AppealTarget() const
    {
        return Appeal == EAppeal::Address ? Door : Window;
    }

  private:
    void BeginScene(EScene Which);
    void FinishScene();
    void PresentLine();
    void ReturnCamera();
    bool Near(const FVector &Where, float Radius) const;
    UPROPERTY() TObjectPtr<ACameraActor> Shot;
    FVector ShutterClosed;
};
UCLASS()
class APortControls : public APlayerController
{
    GENERATED_BODY()
  protected:
    void SetupInputComponent() override;

  private:
    void Use();
    void EnterCar();
    void OpenRehearsal();
    void Replay();
    void Back();
    void Mute();
    void ToggleLanguage();
    void Quit();
};
UCLASS()
class APortHUD : public AHUD
{
    GENERATED_BODY()
    void BeginPlay() override;
    void DrawHUD() override;
    UPROPERTY() TObjectPtr<UTexture2D> Portraits;
};
