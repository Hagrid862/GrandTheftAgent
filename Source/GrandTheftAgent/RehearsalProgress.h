#pragma once
#include "CoreMinimal.h"

enum class ERehearsalStep : uint8 { Flat, Bakery, Return, Done };
enum class EMajaChoice : uint8 { None, Quiet, Speak };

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
