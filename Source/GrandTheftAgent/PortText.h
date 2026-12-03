#pragma once

#include "Internationalization/Text.h"

struct FPortScriptLine
{
    const TCHAR* Who;
    const TCHAR* Key;
};

namespace PortText
{
void Register();
FText Dialog(const TCHAR* Key);
FText UI(const TCHAR* Key);
bool IsPolish();
void ToggleLanguage();
}
