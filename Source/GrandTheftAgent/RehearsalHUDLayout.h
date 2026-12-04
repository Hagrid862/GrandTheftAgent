#pragma once

#include "CoreMinimal.h"

class FCanvas;
class UCanvas;
class UFont;

namespace RehearsalHUD
{
struct FPanelField
{
    FString Text;
    UFont *Font;
    FLinearColor Color;
};

struct FLine
{
    FPanelField Field;
    float OffsetY;
};

struct FPanel
{
    FPanel(FCanvas &Canvas, FIntPoint Viewport, TConstArrayView<FPanelField> Fields, bool bAtBottom = false);
    FBox2D DrawLine(UCanvas &Canvas, const FLine &Line) const;

    FVector2D Position, Size;
    float TextInset, Scale;
    TArray<FLine, TInlineAllocator<8>> Lines;
};
}
