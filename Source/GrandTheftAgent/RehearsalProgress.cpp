#include "RehearsalProgress.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformFileManager.h"
#include "Misc/Paths.h"

FString RehearsalSave::Path()
{
    FString Slot(TEXT("Ewa.sav"));
    if (FParse::Param(FCommandLine::Get(), TEXT("EwaTest")))
    {
        FString Profile;
        FGuid Id;
        if (!FParse::Value(FCommandLine::Get(), TEXT("EwaTestProfile="), Profile) ||
            !FGuid::ParseExact(Profile, EGuidFormats::Digits, Id))
            return {};
        Slot = TEXT("QA/Ewa-") + Id.ToString() + TEXT(".sav");
    }
    return IFileManager::Get().ConvertToAbsolutePathForExternalAppForWrite(
        *FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("SaveGames"), Slot));
}

namespace
{
constexpr int32 RecordSize = 6;
bool ValidState(FRehearsalProgress State)
{
    if (State.Step == ERehearsalStep::Flat)
        return State.Choice == EMajaChoice::None;
    return State.Step <= ERehearsalStep::Done && (State.Choice == EMajaChoice::Quiet || State.Choice == EMajaChoice::Speak);
}
}

bool RehearsalSave::Load(FRehearsalProgress &Progress)
{
    const FString File = Path();
    if (File.IsEmpty())
        return false;
    auto &Disk = IPlatformFile::GetPlatformPhysical();
    if (!Disk.FileExists(*File))
        return true;
    TUniquePtr<IFileHandle> Handle(Disk.OpenRead(*File));
    uint8 Bytes[RecordSize];
    if (!Handle || Handle->Size() != RecordSize || !Handle->Read(Bytes, RecordSize) ||
        Bytes[0] != 'E' || Bytes[1] != 'W' || Bytes[2] != 1 || Bytes[5] != uint8(0xB7 ^ Bytes[3] ^ (Bytes[4] << 3)))
        return false;
    const FRehearsalProgress Saved{ERehearsalStep(Bytes[3]), EMajaChoice(Bytes[4])};
    if (!ValidState(Saved))
        return false;
    Progress = Saved;
    return true;
}

bool RehearsalSave::Write(FRehearsalProgress Progress)
{
    const FString File = Path();
    if (File.IsEmpty() || !ValidState(Progress))
        return false;
    auto &Disk = IPlatformFile::GetPlatformPhysical();
    if (!Disk.CreateDirectoryTree(*FPaths::GetPath(File)))
        return false;
    const FString Temp = File + TEXT(".") + FGuid::NewGuid().ToString();
    const uint8 Step = uint8(Progress.Step), Choice = uint8(Progress.Choice);
    const uint8 Bytes[RecordSize]{'E', 'W', 1, Step, Choice, uint8(0xB7 ^ Step ^ (Choice << 3))};
    TUniquePtr<IFileHandle> Handle(Disk.OpenWrite(*Temp));
    const bool Written = Handle && Handle->Write(Bytes, RecordSize) && Handle->Flush(true);
    Handle.Reset();
    // Darwin rename replaces the old file atomically within the same directory.
    if (Written && Disk.MoveFile(*File, *Temp))
        return true;
    Disk.DeleteFile(*Temp);
    return false;
}
