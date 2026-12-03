#include "../RehearsalProgress.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "HAL/PlatformFileManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace
{
constexpr uint8 ExpectedMagic0 = 'E';
constexpr uint8 ExpectedMagic1 = 'W';
constexpr uint8 ExpectedVersion = 1;
constexpr uint8 ExpectedChecksumSeed = 0xB7;

TArray<uint8> MakeRecord(uint8 Step, uint8 Choice, uint8 Version = ExpectedVersion)
{
    return {ExpectedMagic0, ExpectedMagic1, Version, Step, Choice,
            uint8(ExpectedChecksumSeed ^ Step ^ (Choice << 3))};
}

bool SameState(const FRehearsalProgress &Left, const FRehearsalProgress &Right)
{
    return Left.Step == Right.Step && Left.Choice == Right.Choice;
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRehearsalSaveDiskCompatibilityTest,
    "GrandTheftAgent.RehearsalSave.DiskCompatibility",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FRehearsalSaveDiskCompatibilityTest::RunTest(const FString &Parameters)
{
    const FString File = RehearsalSave::Path();
    if (File.IsEmpty() || !File.Contains(TEXT("/QA/Ewa-")))
    {
        AddError(TEXT("Run with -EwaTest and a unique -EwaTestProfile=<32 hex digits>; refusing a non-QA save path."));
        return false;
    }

    auto &Disk = IPlatformFile::GetPlatformPhysical();
    if (!Disk.CreateDirectoryTree(*FPaths::GetPath(File)))
    {
        AddError(TEXT("Could not create the isolated QA save directory."));
        return false;
    }

    const FString InterruptedSwap = File + TEXT(".interrupted");
    if (Disk.FileExists(*File) || Disk.FileExists(*InterruptedSwap))
    {
        AddError(TEXT("The QA slot already contains files; choose a fresh profile."));
        return false;
    }
    auto RemoveArtifacts = [&]()
    {
        Disk.DeleteFile(*File);
        Disk.DeleteFile(*InterruptedSwap);
    };

    bool bOK = true;
    auto Check = [&](bool Condition, const TCHAR *Message)
    {
        if (!Condition)
        {
            AddError(Message);
            bOK = false;
        }
    };
    auto Install = [&](const TArray<uint8> &Bytes)
    {
        return FFileHelper::SaveArrayToFile(Bytes, *File);
    };
    auto CheckRejectedWithoutChanging = [&](const TCHAR *Label, const TArray<uint8> &Bytes)
    {
        Check(Install(Bytes), TEXT("Could not write malformed fixture."));
        FRehearsalProgress Sentinel{ERehearsalStep::Return, EMajaChoice::Speak};
        const FRehearsalProgress Original = Sentinel;
        const bool bLoaded = RehearsalSave::Load(Sentinel);
        Check(!bLoaded, Label);
        TArray<uint8> After;
        Check(FFileHelper::LoadFileToArray(After, *File) && After == Bytes, TEXT("A rejected load changed the disk record."));
        Check(SameState(Sentinel, Original), TEXT("Rejected save changed the caller's progress."));
    };

    static_assert(uint8(ERehearsalStep::Flat) == 0 && uint8(ERehearsalStep::Return) == 2);
    static_assert(uint8(EMajaChoice::None) == 0);
    // Frozen v1 byte codes: Bakery=1, Quiet=1 and Done=3, Speak=2.
    const TArray<uint8> ActiveBytes = MakeRecord(1, 1);
    const TArray<uint8> ExpectedActive{0x45, 0x57, 0x01, 0x01, 0x01, 0xBE};
    Check(ActiveBytes == ExpectedActive, TEXT("The frozen active-save fixture changed."));
    Check(RehearsalSave::Write({ERehearsalStep::Bakery, EMajaChoice::Quiet}),
          TEXT("Could not write active progress with the production writer."));
    TArray<uint8> Actual;
    Check(FFileHelper::LoadFileToArray(Actual, *File), TEXT("Could not read the active save from disk."));
    Check(Actual == ExpectedActive, TEXT("The active save bytes differ from the frozen v1 format."));
    FRehearsalProgress Loaded{ERehearsalStep::Flat, EMajaChoice::None};
    Check(RehearsalSave::Load(Loaded), TEXT("Could not load active progress."));
    Check(SameState(Loaded, {ERehearsalStep::Bakery, EMajaChoice::Quiet}),
          TEXT("Active progress did not round-trip."));

    const TArray<uint8> DoneBytes = MakeRecord(3, 2);
    const TArray<uint8> ExpectedDone{0x45, 0x57, 0x01, 0x03, 0x02, 0xA4};
    Check(DoneBytes == ExpectedDone, TEXT("The frozen completed-save fixture changed."));
    Check(RehearsalSave::Write({ERehearsalStep::Done, EMajaChoice::Speak}),
          TEXT("Could not write completed progress with the production writer."));
    Check(FFileHelper::LoadFileToArray(Actual, *File), TEXT("Could not read the completed save from disk."));
    Check(Actual == ExpectedDone, TEXT("The completed save bytes differ from the frozen v1 format."));
    Loaded = {};
    Check(RehearsalSave::Load(Loaded), TEXT("Could not load completed progress."));
    Check(SameState(Loaded, {ERehearsalStep::Done, EMajaChoice::Speak}),
          TEXT("Completed progress did not round-trip."));

    // A missing file is a playable new game and does not overwrite the caller's state.
    RemoveArtifacts();
    FRehearsalProgress MissingSentinel{ERehearsalStep::Return, EMajaChoice::Quiet};
    Check(RehearsalSave::Load(MissingSentinel), TEXT("A missing save should load as a new game."));
    Check(SameState(MissingSentinel, {ERehearsalStep::Return, EMajaChoice::Quiet}),
          TEXT("A missing save changed the caller's initial progress."));
    Check(!Disk.FileExists(*File), TEXT("Loading a missing save unexpectedly created a file."));

    CheckRejectedWithoutChanging(TEXT("Bad magic was accepted."), {0x58, 0x57, 1, 1, 1, 0xBE});
    CheckRejectedWithoutChanging(TEXT("A future format version was accepted."), MakeRecord(1, 1, 2));
    CheckRejectedWithoutChanging(TEXT("A truncated save was accepted."), {0x45, 0x57, 1, 1, 1});
    CheckRejectedWithoutChanging(TEXT("An oversized save was accepted."), {0x45, 0x57, 1, 1, 1, 0xBE, 0});
    CheckRejectedWithoutChanging(TEXT("A checksum mismatch was accepted."), {0x45, 0x57, 1, 1, 1, 0});
    CheckRejectedWithoutChanging(TEXT("An unknown step code was accepted."), MakeRecord(4, 1));
    CheckRejectedWithoutChanging(TEXT("A missing choice at Bakery was accepted."), MakeRecord(1, 0));
    CheckRejectedWithoutChanging(TEXT("An unknown choice code was accepted."), MakeRecord(1, 3));
    CheckRejectedWithoutChanging(TEXT("A choice on the Flat step was accepted."), MakeRecord(0, 1));

    // An abandoned partial temporary file must not replace the last valid canonical save.
    Check(RehearsalSave::Write({ERehearsalStep::Return, EMajaChoice::Quiet}),
          TEXT("Could not seed the last known good save."));
    TArray<uint8> LastGood;
    Check(FFileHelper::LoadFileToArray(LastGood, *File), TEXT("Could not snapshot the last known good save."));
    Check(FFileHelper::SaveArrayToFile(TArray<uint8>{0x45, 0x57, 1}, *InterruptedSwap),
          TEXT("Could not create the simulated interrupted-swap temporary file."));
    Loaded = {};
    Check(RehearsalSave::Load(Loaded), TEXT("An abandoned swap file hid the last known good save."));
    Check(SameState(Loaded, {ERehearsalStep::Return, EMajaChoice::Quiet}),
          TEXT("An abandoned swap file changed the loaded progress."));
    Check(FFileHelper::LoadFileToArray(Actual, *File) && Actual == LastGood,
          TEXT("The canonical save changed during the interrupted-swap simulation."));

    // Invalid replacement requests leave the last known good disk record intact.
    Check(!RehearsalSave::Write({ERehearsalStep::Flat, EMajaChoice::Speak}),
          TEXT("The production writer accepted an invalid state."));
    Check(FFileHelper::LoadFileToArray(Actual, *File) && Actual == LastGood,
          TEXT("A rejected write damaged the last known good record."));

    RemoveArtifacts();
    return bOK;
}

#endif
