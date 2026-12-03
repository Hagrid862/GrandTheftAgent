#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "PortGame.generated.h"

UCLASS()
class APortGame : public AGameModeBase
{
    GENERATED_BODY()
  public:
    APortGame();

  protected:
    void BeginPlay() override;
};

UCLASS()
class APortHUD : public AHUD
{
    GENERATED_BODY()
    void DrawHUD() override;
};
