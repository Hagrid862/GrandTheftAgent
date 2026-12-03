#pragma once
#include "CoreMinimal.h"

// Version 1 stores these values on disk. Retire a value permanently if its meaning changes.
enum class ERehearsalStep : uint8 { Flat = 0, Bakery = 1, Return = 2, Done = 3 };
enum class EMajaChoice : uint8 { None = 0, Quiet = 1, Speak = 2 };

struct FRehearsalProgress
{
    ERehearsalStep Step = ERehearsalStep::Flat;
    EMajaChoice Choice = EMajaChoice::None;
};

// A blank profile is reserved for ordinary play. QA must supply a separate GUID.
namespace RehearsalSave
{
FString Path();
bool Load(FRehearsalProgress &Progress);
bool Write(FRehearsalProgress Progress);
}
