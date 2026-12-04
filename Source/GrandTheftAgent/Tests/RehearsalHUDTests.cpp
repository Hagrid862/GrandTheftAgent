#if WITH_DEV_AUTOMATION_TESTS

#include "../RehearsalHUDLayout.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Internationalization/StringTableCore.h"
#include "Internationalization/StringTableRegistry.h"
#include "Kismet/KismetRenderingLibrary.h"
#include "Misc/AutomationTest.h"

namespace
{
FString WithoutSpacing(const FString &Text)
{
    FString Glyphs;
    for (TCHAR Ch : Text)
        if (!FChar::IsWhitespace(Ch))
            Glyphs.AppendChar(Ch);
    return Glyphs;
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRehearsalHUDTest, "GrandTheftAgent.RehearsalHUD.RenderedText",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::NonNullRHI | EAutomationTestFlags::EngineFilter)

bool FRehearsalHUDTest::RunTest(const FString &Parameters)
{
    using namespace RehearsalHUD;
    const auto Table = FStringTableRegistry::Get().FindStringTable(TEXT("Port.Rehearsal"));
    if (!TestTrue(TEXT("Rehearsal text table is registered"), Table.IsValid()))
        return false;
    UWorld *World = nullptr;
    for (const FWorldContext &Context : GEngine->GetWorldContexts())
        if (Context.WorldType == EWorldType::Editor)
            World = Context.World();
    if (!TestNotNull(TEXT("Editor world for offscreen rendering"), World))
        return false;

    for (const bool bPolish : {false, true})
    {
        TMap<FString, FString> Copy;
        Table->EnumerateSourceStrings([&](const FString &Key, const FString &English)
        {
            Copy.Add(Key, bPolish ? Table->GetMetaData(Key, TEXT("pl")) : English);
            return true;
        });
        auto Field = [&](const FString &Key, UFont *Font)
        {
            const FString Text = Copy.FindRef(Key);
            TestFalse(Key + TEXT(" has copy"), Text.IsEmpty());
            return FPanelField{Text, Font, FLinearColor::White};
        };
        UFont *Small = GEngine->GetSmallFont(), *Medium = GEngine->GetMediumFont();
        for (const FIntPoint Size : {FIntPoint(320, 240), FIntPoint(320, 320), FIntPoint(640, 480), FIntPoint(1280, 800)})
        {
            const FString Case = FString::Printf(TEXT("%s %dx%d"), bPolish ? TEXT("pl") : TEXT("en"), Size.X, Size.Y);
            auto *Target = UKismetRenderingLibrary::CreateRenderTarget2D(World, Size.X, Size.Y, RTF_RGBA8);
            UCanvas *Canvas = nullptr;
            FVector2D TargetSize;
            FDrawToRenderTargetContext Context;
            UKismetRenderingLibrary::BeginDrawCanvasToRenderTarget(World, Target, Canvas, TargetSize, Context);
            if (!TestNotNull(Case + TEXT(" has a rendering canvas"), Canvas))
                return false;
            TestEqual(Case + TEXT(" target size"), TargetSize, FVector2D(Size));

            FBox2D UpperPanels(ForceInit), LowerPanels(ForceInit);
            int32 Wrapped = 0;
            auto Check = [&](const FString &Key, TConstArrayView<FPanelField> Fields, bool bAtBottom = false)
            {
                const FPanel Panel(*Canvas->Canvas, Size, Fields, bAtBottom);
                const FVector2D End = Panel.Position + Panel.Size;
                const FString Label = Case + TEXT(" ") + Key;
                TestTrue(Label + TEXT(" panel fits viewport"), Panel.Position.X >= 0 && Panel.Position.Y >= 0 &&
                         End.X <= Size.X && End.Y <= Size.Y);
                (bAtBottom ? LowerPanels : UpperPanels) += FBox2D(Panel.Position, End);
                double PreviousEnd = Panel.Position.Y;
                FString Expected, Drawn;
                for (const FPanelField &Entry : Fields)
                    Expected += WithoutSpacing(Entry.Text);
                for (const FLine &Line : Panel.Lines)
                {
                    const FBox2D Bounds = Panel.DrawLine(*Canvas, Line);
                    TestTrue(Label + TEXT(" visible, separate row inside panel: ") + Line.Field.Text,
                             Bounds.Max.X > Bounds.Min.X && Bounds.Max.Y > Bounds.Min.Y &&
                             Bounds.Min.X > Panel.Position.X && Bounds.Max.X < End.X && Bounds.Min.Y > PreviousEnd &&
                             Bounds.Max.Y < End.Y);
                    PreviousEnd = Bounds.Max.Y;
                    Drawn += WithoutSpacing(Line.Field.Text);
                }
                TestEqual(Label + TEXT(" preserves text and order"), Drawn, Expected);
                Wrapped += Panel.Lines.Num() > Fields.Num();
            };
            Check(TEXT("Setup.Unavailable"), {Field(TEXT("Setup.Unavailable"), Small), Field(TEXT("Setup.Return"), Small)});
            Check(TEXT("Replay.Question"), {Field(TEXT("Replay.Question"), Medium), Field(TEXT("Replay.Hint"), Small)}, true);
            for (const auto &Pair : Copy)
            {
                const FString &Key = Pair.Key;
                if (Key.StartsWith(TEXT("Goal.")))
                    Check(Key, {Field(Key, Medium), Field(TEXT("Controls"), Small), Field(TEXT("Save.Warning"), Small)});
                else if (Key.StartsWith(TEXT("Use.")))
                    Check(Key, {Field(Key, Medium)}, true);
                else if (Key.StartsWith(TEXT("Who.")))
                    Check(Key, {Field(Key, Small), Field(TEXT("Room.Socks"), Medium), Field(TEXT("Choice"), Small)}, true);
                else if (!Key.StartsWith(TEXT("Sign.")) && !Key.StartsWith(TEXT("Setup.")) && !Key.StartsWith(TEXT("Replay.")) &&
                         Key != TEXT("Controls") && Key != TEXT("Save.Warning") && Key != TEXT("Choice") && Key != TEXT("Continue"))
                    Check(Key, {Field(TEXT("Who.Timetable"), Small), Field(Key, Medium), Field(TEXT("Continue"), Small)}, true);
            }
            const double Gap = LowerPanels.Min.Y - UpperPanels.Max.Y;
            TestTrue(Case + TEXT(" upper and lower panels are separate"), Gap > 0);
            if (Size.X == 320)
                TestTrue(Case + TEXT(" exercised wrapping"), Wrapped > 0);
            UKismetRenderingLibrary::EndDrawCanvasToRenderTarget(World, Context);

            // All cases share a target. Any glyph in the margins or between the two panels is a spill.
            TArray<FColor> Pixels;
            if (!TestTrue(Case + TEXT(" readback"), UKismetRenderingLibrary::ReadRenderTarget(World, Target, Pixels)) ||
                !TestEqual(Case + TEXT(" pixel count"), Pixels.Num(), Size.X * Size.Y))
                return false;
            int32 UpperInk = 0, LowerInk = 0, Spilled = 0;
            for (int32 Index = 0; Index < Pixels.Num(); ++Index)
            {
                if (Pixels[Index].R < 64)
                    continue;
                const FVector2D Pixel(Index % Size.X + .5, Index / Size.X + .5);
                if (UpperPanels.IsInside(Pixel))
                    ++UpperInk;
                else if (LowerPanels.IsInside(Pixel))
                    ++LowerInk;
                else
                    ++Spilled;
            }
            TestTrue(Case + TEXT(" rendered both panels' text"), UpperInk > 0 && LowerInk > 0);
            TestEqual(Case + TEXT(" spilled pixels"), Spilled, 0);
            AddInfo(FString::Printf(TEXT("%s: %d wrapped panels, %.1f px clear between panels"),
                                    *Case, Wrapped, Gap));
        }
    }
    return !HasAnyErrors();
}
#endif
